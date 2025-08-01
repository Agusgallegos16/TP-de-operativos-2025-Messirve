#include "utils_io.h"
#include <signal.h>

t_log* logger = NULL;
t_config* config = NULL;
sig_atomic_t g_shutdown_flag = 0;
pthread_mutex_t g_mutex_lista_hilos_io;
t_list* g_lista_hilos_io;

int conectarse_con_kernel(t_log* logger,t_config* config, char* nombre_dispositivo){
    char* puerto_kernel = config_get_string_value(config, "PUERTO_KERNEL");
    char* ip_kernel = config_get_string_value(config, "IP_KERNEL");

    int socket_kernel = conectar_a_servidor(puerto_kernel, ip_kernel, logger, "Kernel", "IO");
    if (socket_kernel == -1) {
        log_error(logger, "No se pudo conectar con Kernel. Abortando...");
        exit(EXIT_FAILURE);
    } else {
        log_info(logger, "Kernel Conectado - FD del socket: %d", socket_kernel);
    }
    //Hanshake donde se envia el nombre del dispositivo
    t_buffer* buffer_inicial = buffer_create();
    buffer_add_string(buffer_inicial, nombre_dispositivo);
    paquete_crear_y_enviar(socket_kernel, HEADER_dispositivo_io, buffer_inicial);
    buffer_destroy(buffer_inicial);

    log_info(logger, "Dispositivo IO registrado: %s", nombre_dispositivo);

    return socket_kernel;
}

void handle_shutdown_signal(int signum) {
    g_shutdown_flag = 1;
}

void atender_kernel_io(int socket_kernel){
    while (!g_shutdown_flag) {
        log_debug(logger, "Esperando mensaje de kernel");
        //recibe header y buffer
        uint8_t header;
        t_buffer* buffer = NULL;
        
        if (paquete_recibir(socket_kernel, &header, &buffer) <= 0){
            if (g_shutdown_flag) {
                log_debug(logger, "Señal de cierre recibida, terminando escucha.");
            } else {
                log_debug(logger, "Se perdió la conexión con el Kernel.");
            }
            break;
        }
        switch(header){
        case HEADER_tiempo_io:{
            //desempaquetar datos
            uint32_t pid;
            uint32_t tiempo_ms;
            buffer_read(buffer, &pid, sizeof(u_int32_t));
            buffer_read(buffer, &tiempo_ms, sizeof(u_int32_t));
            //log de inicio
            log_info(logger,"## PID: %d - Inicio de IO - Tiempo: %d ms", pid, tiempo_ms);
            //simular operacion (no bloqueante)
            pthread_t* hilo_io = malloc(sizeof(pthread_t));
            t_args_hilo_io* argumentos = malloc(sizeof(t_args_hilo_io));
            argumentos->socket_kernel = socket_kernel;
            argumentos->pid = pid;
            argumentos->tiempo_io = tiempo_ms;
            pthread_create(hilo_io, NULL, hilo_simular_io, (void*)argumentos);
            pthread_mutex_lock(&g_mutex_lista_hilos_io);
            list_add(g_lista_hilos_io, hilo_io);
            pthread_mutex_unlock(&g_mutex_lista_hilos_io);
            break;
        }
        case HEADER_interrupcion_io:{
            uint32_t pid_interrumpido;
            buffer_read(buffer, &pid_interrumpido, sizeof(uint32_t));
            log_info(logger, "## PID: %d - IO interrumpida por Kernel", pid_interrumpido);
            break;
        }
        default:
            //log_error(logger, "Header no reconocido: %d", header);

       }
        buffer_destroy(buffer);
    }
}

void* hilo_simular_io(void* argumentos){
    t_args_hilo_io* datos = (t_args_hilo_io*)argumentos;

    pthread_cleanup_push(limpiar_argumentos_io, datos);
    
    //simula tiempo de operacion
    usleep(datos->tiempo_io * 1000);

    //avisar a Kernel
    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &datos->pid, sizeof(uint32_t));
    paquete_crear_y_enviar(datos->socket_kernel, HEADER_fin_io, buffer);
    //log final
    log_info(logger, "##PID: %d - Fin de IO", datos->pid);

    buffer_destroy(buffer);

    pthread_cleanup_pop(1);

    return NULL;
}

void liberar_recursos(int socket_kernel){
    if (logger) log_destroy(logger);
    if(config) config_destroy(config);
    if (socket_kernel != -1) close(socket_kernel);
}

void limpiar_argumentos_io(void* arg) {
    free(arg);
}

t_log *iniciar_logger_io(t_config* config, char* nomArchivo, char* nomModulo, char* id_dispositivo){

    char nombre_archivo_log[100];
    char nombre_modulo_log[100];

    snprintf(nombre_archivo_log, sizeof(nombre_archivo_log), "%s-%s.log", nomModulo, id_dispositivo);
    snprintf(nombre_modulo_log, sizeof(nombre_modulo_log), "%s-%s", nomModulo, id_dispositivo);

    remove(nombre_archivo_log);

    char* log_level_str = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(log_level_str);

  	t_log* nuevo_logger = log_create(nombre_archivo_log, nombre_modulo_log, true, log_level);

    return nuevo_logger;
}