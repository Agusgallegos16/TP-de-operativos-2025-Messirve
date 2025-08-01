#include "conexiones_kernel.h"
t_log* logger;
t_config_kernel* config_kernel;
uint32_t proximo_pid = 1;
pthread_mutex_t mutex_pid;
sig_atomic_t g_shutdown_flag = 0;
pthread_mutex_t g_mutex_lista_hilos;;
t_list* g_lista_hilos;
int socket_servidor_dispatch = -1;
int socket_servidor_interrupt = -1;
int socket_servidor_io = -1;
pthread_mutex_t g_mutex_sockets_activos;
t_list* g_sockets_cpu_activos;
t_list* g_sockets_io_activos;
pthread_mutex_t g_mutex_finalizacion_proceso;

t_args_servidores* lanzar_hilos_conexion(t_planificadores* planificador, t_io_manager* io_manager){
    t_args_servidores* args = malloc(sizeof(t_args_servidores));
    args->planificador = planificador;
    args->io_manager = io_manager;

    pthread_t* hilo_servidor_dispatch = malloc(sizeof(pthread_t));;
    pthread_create(hilo_servidor_dispatch, NULL, (void*)servidor_dispatch, (void*)args);
    
    pthread_mutex_lock(&g_mutex_lista_hilos);
    list_add(g_lista_hilos, hilo_servidor_dispatch);
    pthread_mutex_unlock(&g_mutex_lista_hilos);
    log_debug(logger, "Creado hilo 'servidor dispatch' con ID Ptr: %p", hilo_servidor_dispatch);

    pthread_t* hilo_servidor_interrupt = malloc(sizeof(pthread_t));;
    pthread_create(hilo_servidor_interrupt, NULL, (void*)servidor_interrupt, (void*)args);
    
    pthread_mutex_lock(&g_mutex_lista_hilos);
    list_add(g_lista_hilos, hilo_servidor_interrupt);
    pthread_mutex_unlock(&g_mutex_lista_hilos);
    log_debug(logger, "Creado hilo 'servidor interrupt' con ID Ptr: %p", hilo_servidor_interrupt);

    pthread_t* hilo_servidor_io = malloc(sizeof(pthread_t));;
    pthread_create(hilo_servidor_io, NULL, (void*)servidor_io, (void*)args);
    
    pthread_mutex_lock(&g_mutex_lista_hilos);
    list_add(g_lista_hilos, hilo_servidor_io);
    pthread_mutex_unlock(&g_mutex_lista_hilos);
    log_debug(logger, "Creado hilo 'servidor io' con ID Ptr: %p", hilo_servidor_io);

    return args;
}

//Hilo IO
void atender_conexion_io(void* args){
    t_args_conexion_io* argumentos = (t_args_conexion_io*)args;
    int socket_io_device = argumentos->socket_cliente;
    t_io_manager* io_manager = argumentos->io_manager;
    free(argumentos);

    uint8_t header;
    t_buffer* buffer = NULL;
    if (paquete_recibir(socket_io_device, &header, &buffer) <= 0) {
        //log_error(logger, "Fallo al recibir el handshake de un dispositivo de I/O.");
        close(socket_io_device);
    }else{
    if(header == HEADER_dispositivo_io) {
        char* nombre_dispositivo = buffer_read_string(buffer);
        registrar_dispositivo_io(io_manager, nombre_dispositivo, socket_io_device);
        free(nombre_dispositivo);
    } else {
        //log_warning(logger, "Paquete inesperado (header %d) en handshake de I/O.", header);
        close(socket_io_device); // Cerramos si no es lo que esperábamos
        }
    buffer_destroy(buffer);
    }
    log_debug(logger, "Hilo de atención de conexión I/O finalizado.");
}

void servidor_io(void* arg){
    t_args_servidores* argumentos = (t_args_servidores*)arg;
    t_io_manager* io_manager = argumentos->io_manager;
    socket_servidor_io = iniciar_servidor(config_kernel->puerto_escucha_io);
    while(!g_shutdown_flag) {
        // Fase 1: Validamos que quien se conecta es un módulo de I/O
        int socket_cliente = esperar_atender_cliente(socket_servidor_io, logger, "IO");
        if (g_shutdown_flag) break;
        if (socket_cliente != -1) {
            // Fase 2: Obtenemos el nombre del dispositivo en un hilo separado
            t_args_conexion_io* args = malloc(sizeof(t_args_conexion_io));
            args->socket_cliente = socket_cliente;
            args->io_manager = io_manager;

            pthread_t* hilo_atencion = malloc(sizeof(pthread_t));;
            pthread_create(hilo_atencion, NULL, (void*)atender_conexion_io, (void*)args);
            
            pthread_mutex_lock(&g_mutex_lista_hilos);
            list_add(g_lista_hilos, hilo_atencion);
            pthread_mutex_unlock(&g_mutex_lista_hilos);
            log_debug(logger, "Creado hilo 'atencion io' con ID Ptr: %p", hilo_atencion);
        }
    }
    log_debug(logger, "Hilo Servidor IO finalizado.");
}

// Hilo que atiende a una nueva conexión en el puerto DISPATCH
void* atender_conexion_dispatch(void* args){
    t_args_conexion_cpu* argumentos = (t_args_conexion_cpu*)args;
    int socket_dispatch = argumentos->socket_cliente;
    t_planificadores* planificador = argumentos->planificador;
    t_io_manager* io_manager = argumentos->io_manager;
    free(argumentos);

    // Handshake: Recibir el ID de la CPU
    uint8_t header_handshake;
    t_buffer* buffer_handshake = NULL;
    paquete_recibir(socket_dispatch, &header_handshake, &buffer_handshake);
    if(header_handshake == HEADER_HANDSHAKE_CPU) {
        char* id_cpu = malloc(buffer_handshake->size);
        buffer_read(buffer_handshake, id_cpu, buffer_handshake->size);
        log_debug(logger, "Recibido ID '%s' en conexión DISPATCH.", id_cpu);
        registrar_socket_cpu(planificador, id_cpu, socket_dispatch, -1);
        free(id_cpu);
        buffer_destroy(buffer_handshake);
    } else {
        //log_warning(logger, "Fallo el handshake para CPU id (%d) ", socket_dispatch);
        close(socket_dispatch);
        buffer_destroy(buffer_handshake);
        return NULL;
    }
    pthread_mutex_lock(&g_mutex_sockets_activos);
    list_add(g_sockets_cpu_activos, &socket_dispatch);
    pthread_mutex_unlock(&g_mutex_sockets_activos);
    while(1){
        uint8_t header;
        t_buffer* buffer = NULL;
        if (paquete_recibir(socket_dispatch, &header, &buffer) <= 0){
            //log_error(logger, "Se perdió la conexión con una CPU (socket %d).", socket_dispatch);
            eliminar_cpu(planificador, socket_dispatch); 
            buffer_destroy(buffer);
            break; 
        }
        switch(header){
            case HEADER_instruccion_INIT_PROC:{
                uint32_t pid_padre, tamanio_nuevo;
                buffer_read(buffer, &pid_padre, sizeof(uint32_t));
                buffer_read(buffer, &tamanio_nuevo, sizeof(uint32_t));
                char* path_nuevo_proceso = buffer_read_string(buffer);
                
                if(path_nuevo_proceso == NULL){
                    //log_error(logger, "error init proc");
                } 
                log_info(logger, "## PID: %d - Solicito syscall: INIT_PROC", pid_padre);
                log_debug(logger, "INIT. PROC PID: %d, TAMANIO: %d, PATH: %s", pid_padre, tamanio_nuevo, path_nuevo_proceso);
                manejar_init_proc(path_nuevo_proceso, tamanio_nuevo, planificador);
                free(path_nuevo_proceso);
                break;
            }
            case HEADER_instruccion_EXIT: {
                uint32_t pid;
                uint32_t pc;

                buffer_read(buffer, &pid, sizeof(uint32_t));
                buffer_read(buffer, &pc, sizeof(uint32_t));
            
                log_info(logger, "## PID: %d - Solicito syscall: EXIT", pid);

                t_pcb* pcb = buscar_pcb_global(planificador, io_manager, pid);
                pthread_mutex_lock(&pcb->mutex_pcb);
                pcb->programCounter = pc;

                pthread_mutex_unlock(&pcb->mutex_pcb);
                manejar_syscall_exit(planificador, io_manager, pcb);
                break;
            }
            case HEADER_instruccion_IO: {
                uint32_t pid;
                uint32_t pc;
                uint32_t tiempo_bloqueo;
                uint32_t tiempo_ejecutado;
                
                buffer_read(buffer, &pid, sizeof(uint32_t));
                buffer_read(buffer, &pc, sizeof(uint32_t));
                buffer_read(buffer, &tiempo_bloqueo, sizeof(uint32_t));
                buffer_read(buffer, &tiempo_ejecutado, sizeof(uint32_t));
                char* nombre_dispositivo = buffer_read_string(buffer);

                log_info(logger, "## PID: %d - Solicito syscall: IO", pid);
                
                t_pcb* pcb = buscar_pcb_global(planificador, io_manager, pid);
                
                if(pcb){
                pthread_mutex_lock(&pcb->mutex_pcb);
                pcb->programCounter = pc;
                pthread_mutex_unlock(&pcb->mutex_pcb);
                if (strcmp(config_kernel->algoritmo_corto_plazo, "SJF") == 0 || strcmp(config_kernel->algoritmo_corto_plazo, "SRT") == 0) {
                    actualizar_burst_estimado(pcb, tiempo_ejecutado, false);
                }
                manejar_IO(planificador, io_manager, pcb, nombre_dispositivo, tiempo_bloqueo);
                }
                free(nombre_dispositivo);
                break;
            }
            case HEADER_instruccion_DUMP_MEMORY: {
                uint32_t pid;
                uint32_t pc;
                uint32_t tiempo_ejecutado;

                buffer_read(buffer, &pid, sizeof(uint32_t));
                buffer_read(buffer, &pc, sizeof(uint32_t));
                buffer_read(buffer, &tiempo_ejecutado, sizeof(uint32_t));

                log_info(logger, "## PID: %d - Solicito syscall: DUMP MEMORY", pid);
                
                t_pcb* pcb = buscar_pcb_global(planificador, io_manager, pid);
                
                pthread_mutex_lock(&pcb->mutex_pcb);
                pcb->programCounter = pc;
                pthread_mutex_unlock(&pcb->mutex_pcb);

                if (strcmp(config_kernel->algoritmo_corto_plazo, "SJF") == 0 || strcmp(config_kernel->algoritmo_corto_plazo, "SRT") == 0) {
                actualizar_burst_estimado(pcb, tiempo_ejecutado, false);
                }

                manejar_dump_memory(planificador, io_manager, pcb);
                
                break;
            }
            case HEADER_interrupcion_desalojar: {
                uint32_t pid;
                uint32_t pc;
                uint32_t tiempo_ejecutado;

                buffer_read(buffer, &pid, sizeof(uint32_t));
                buffer_read(buffer, &pc, sizeof(uint32_t));
                buffer_read(buffer, &tiempo_ejecutado, sizeof(uint32_t)); 

                t_pcb* pcb = buscar_pcb_global(planificador, io_manager,  pid);
                pthread_mutex_lock(&pcb->mutex_pcb);
                pcb->programCounter = pc;
                pcb->desalojo_en_curso = false;
                if (strcmp(config_kernel->algoritmo_corto_plazo, "SJF") == 0 || strcmp(config_kernel->algoritmo_corto_plazo, "SRT") == 0){
                    actualizar_burst_estimado(pcb, tiempo_ejecutado, true);
                }
                pthread_mutex_unlock(&pcb->mutex_pcb);

                pthread_mutex_lock(&planificador->mutex_execute);
                list_remove_element(planificador->procesos_en_ejecucion, pcb);
                pthread_mutex_unlock(&planificador->mutex_execute);
                
                liberar_cpu(planificador, pcb->cpu_socket);
                mover_a_ready(planificador, pcb);
                break;
            }
            default:
                //log_error(logger, "Syscall desconocida: %d", header);
                break;
        }
        buffer_destroy(buffer);
    }
    pthread_mutex_lock(&g_mutex_sockets_activos);
    bool _es_el_socket(void* elemento) {
        return *(int*)elemento == socket_dispatch;
    }
    list_remove_by_condition(g_sockets_cpu_activos, _es_el_socket);
    pthread_mutex_unlock(&g_mutex_sockets_activos);
    
    log_debug(logger, "hilo atencion dispatch finalizado");
    return NULL;
}


// Hilo que atiende a una nueva conexión en el puerto INTERRUPT
void atender_conexion_interrupt(void* args){
    t_args_conexion_cpu* argumentos = (t_args_conexion_cpu*)args;
    int socket_interrupt = argumentos->socket_cliente;
    t_planificadores* planificador = argumentos->planificador;
    free(argumentos);
    // Handshake: Recibir el ID de la CPU
    uint8_t header;
    t_buffer* buffer = NULL;
    if (paquete_recibir(socket_interrupt, &header, &buffer) <= 0) {
        //log_error(logger, "Fallo al recibir handshake en puerto INTERRUPT.");
        close(socket_interrupt);
    } else {
        // 2. Verificamos y registramos el socket
        if (header == HEADER_HANDSHAKE_CPU) {
            char* id_cpu = malloc(buffer->size);
            buffer_read(buffer, id_cpu, buffer->size);
            log_debug(logger, "Recibido ID '%s' en conexión INTERRUPT.", id_cpu);
            registrar_socket_cpu(planificador, id_cpu, -1, socket_interrupt);
            free(id_cpu);
        } else {
            //log_warning(logger, "Paquete inesperado en handshake INTERRUPT. Header: %d", header);
            close(socket_interrupt);
            buffer_destroy(buffer);
            close(socket_interrupt);
            return;
        }
        buffer_destroy(buffer);
    }
    while(!g_shutdown_flag) {
        t_buffer* buffer_ping = NULL;
        uint8_t header_ping;
        if (paquete_recibir(socket_interrupt, &header_ping, &buffer_ping) <= 0) {
            break; 
        }
        // Si recibimos algo inesperado, lo ignoramos y seguimos esperando.
        buffer_destroy(buffer_ping);
    }
    log_debug(logger, "Hilo de atención de conexión INTERRUPT finalizado.");
    return;
}

//hilos servidores CPU
void servidor_dispatch(void* arg){
    t_args_servidores* argumentos = (t_args_servidores*)arg;
    t_planificadores* planificador = argumentos->planificador;
    t_io_manager* io_manager = argumentos->io_manager;
    socket_servidor_dispatch = iniciar_servidor(config_kernel->puerto_escucha_dispatch);
    log_debug(logger, "Kernel esperando conexiones de CPU en puerto DISPATCH..."); 
    while(!g_shutdown_flag){
        int socket_dispatch = esperar_atender_cliente(socket_servidor_dispatch, logger, "CPU");
        if (g_shutdown_flag) break;
        if (socket_dispatch != -1){
            t_args_conexion_cpu* args = malloc(sizeof(t_args_conexion_cpu));
            args->socket_cliente = socket_dispatch;
            args->planificador = planificador;
            args->io_manager = io_manager;

            pthread_t* hilo_atencion = malloc(sizeof(pthread_t));;
            pthread_create(hilo_atencion, NULL, atender_conexion_dispatch, (void*)args);
            
            pthread_mutex_lock(&g_mutex_lista_hilos);
            list_add(g_lista_hilos, hilo_atencion);
            pthread_mutex_unlock(&g_mutex_lista_hilos);
            log_debug(logger, "Creado hilo 'atencion dispatch' con ID Ptr: %p", hilo_atencion);
        }
    }
    log_debug(logger, "Hilo Servidor Dispatch finalizado.");
}

void servidor_interrupt(void* arg){
    t_args_servidores* argumentos = (t_args_servidores*)arg;
    t_planificadores* planificador = argumentos->planificador;
    socket_servidor_interrupt = iniciar_servidor(config_kernel->puerto_escucha_interrupt);
    log_debug(logger, "Kernel esperando conexiones de CPU en puerto INTERRUPT...");
    
    while(!g_shutdown_flag) {
        int socket_interrupt = esperar_atender_cliente(socket_servidor_interrupt, logger, "CPU");
        if (g_shutdown_flag) break;
        if (socket_interrupt != -1){
            t_args_conexion_cpu* args = malloc(sizeof(t_args_conexion_cpu));
            args->socket_cliente = socket_interrupt;
            args->planificador = planificador;

            pthread_t* hilo_atencion = malloc(sizeof(pthread_t));;
            pthread_create(hilo_atencion, NULL, (void*)atender_conexion_interrupt, (void*)args);
            pthread_mutex_lock(&g_mutex_lista_hilos);
            list_add(g_lista_hilos, hilo_atencion);
            pthread_mutex_unlock(&g_mutex_lista_hilos);
            log_debug(logger, "Creado hilo 'atencion interrupt' con ID Ptr: %p", hilo_atencion);
        }
    }
    log_debug(logger, "Hilo Servidor Interrupt finalizado.");
}

t_config_kernel* cargar_configuracion(char* path) {
    
    t_config* config_file = config_create(path);
    t_config_kernel* config = malloc(sizeof(t_config_kernel));
    
    // Cargar valores
    config->ip_kernel = strdup(config_get_string_value(config_file, "IP_KERNEL"));
    config->ip_memoria = strdup(config_get_string_value(config_file, "IP_MEMORIA"));
    config->puerto_memoria = strdup(config_get_string_value(config_file, "PUERTO_MEMORIA"));
    config->puerto_escucha_dispatch = strdup(config_get_string_value(config_file, "PUERTO_ESCUCHA_DISPATCH"));
    config->puerto_escucha_interrupt = strdup(config_get_string_value(config_file, "PUERTO_ESCUCHA_INTERRUPT"));
    config->puerto_escucha_io = strdup(config_get_string_value(config_file, "PUERTO_ESCUCHA_IO"));
    config->algoritmo_corto_plazo = strdup(config_get_string_value(config_file, "ALGORITMO_CORTO_PLAZO"));
    config->algoritmo_ingreso_a_ready = strdup(config_get_string_value(config_file, "ALGORITMO_INGRESO_A_READY"));
    config->estimacion_inicial = config_get_int_value(config_file, "ESTIMACION_INICIAL");
    config->alfa = config_get_double_value(config_file, "ALFA");
    config->tiempo_suspension = config_get_int_value(config_file, "TIEMPO_SUSPENSION");
    config->log_level = strdup(config_get_string_value(config_file, "LOG_LEVEL"));

    config_destroy(config_file);
    return config;
}

void liberar_configuracion(t_config_kernel* config) {
    free(config->ip_kernel);
    free(config->ip_memoria);
    free(config->puerto_memoria);
    free(config->puerto_escucha_dispatch);
    free(config->puerto_escucha_interrupt);
    free(config->puerto_escucha_io);
    free(config->algoritmo_corto_plazo);
    free(config->algoritmo_ingreso_a_ready);
    free(config->log_level);
    free(config);
}

t_log *iniciar_logger_kernel(t_config_kernel* config, char* nomArchivo, char* nomModulo){
    char *nivel= config->log_level;
  	t_log *nuevo_logger=log_create (nomArchivo, nomModulo, true, log_level_from_string(nivel));
    return nuevo_logger;
}
