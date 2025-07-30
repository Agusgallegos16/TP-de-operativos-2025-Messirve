#include "utils_kernel.h"
#include <libgen.h> 
#include "syscalls.h"  
#include <sys/time.h> 

char* generar_path_log(const char* path_config) {
    // Copiamos el path para no modificar el original
    char* config_path_copy = strdup(path_config);

    // Obtenemos solo el nombre del archivo (ej: "kernel_fifo.config")
    char* base_name = basename(config_path_copy);

    // Buscamos la extensión para quitarla
    char* dot = strrchr(base_name, '.');
    if (dot != NULL) {
        *dot = '\0'; // Cortamos el string en el punto
    }

    // Creamos el nuevo path para el log
    // Asumimos que los logs se guardan en el directorio actual.
    char* path_log = malloc(strlen(base_name) + 5); // +5 por ".log" y '\0'
    sprintf(path_log, "%s.log", base_name);

    free(config_path_copy); // Liberamos la copia que creamos

    return path_log; // Devolvemos el nuevo path, que deberá ser liberado después
}

bool inicializar_modulos_principales(int argc, char* argv[]) {
    if (argc < 3) {
        printf("Error: Faltan argumentos. Uso: %s [RUTA_CONFIG] [...\n", argv[0]);
        return false;
    }
    char* path_config = argv[1];
    config_kernel = cargar_configuracion(path_config);
    if (config_kernel == NULL) {
        printf("Error al cargar la configuración desde %s\n", path_config);
        return false;
    }
    char* path_log = generar_path_log(path_config);
    remove(path_log);
    logger = iniciar_logger_kernel(config_kernel, path_log, "kernel");
    if (logger == NULL) {
        printf("Error al iniciar el logger en %s\n", path_log);
        free(path_log);
        return false;
    }

    g_lista_hilos = list_create();
    pthread_mutex_init(&g_mutex_lista_hilos, NULL);
    pthread_mutex_init(&g_mutex_sockets_activos, NULL);
    pthread_mutex_init(&g_mutex_finalizacion_proceso, NULL);
    g_sockets_cpu_activos = list_create();
    g_sockets_io_activos = list_create();

    free(path_log);
    return true;
}

t_pcb* remover_pcb_de_cola_por_pid(t_queue* cola, int pid) {
    // Esta función busca un PCB por su PID en la lista interna de la cola y lo remueve.
    bool _es_el_pcb(void* elemento) {
        return ((t_pcb*)elemento)->pid == pid;
    }
    return list_remove_by_condition(cola->elements, _es_el_pcb);
}

void queue_destroy_with_pcbs(void* queue_void) {
    t_queue* cola = (t_queue*)queue_void;
    queue_destroy_and_destroy_elements(cola, (void*)destruir_pcb);
}

uint64_t get_timestamp_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)(tv.tv_sec) * 1000 + (tv.tv_usec / 1000);
}

void cerrar_conexiones_activas(t_planificadores* planificador, t_io_manager* io_manager) {
    log_debug(logger, "Cerrando conexiones activas de CPUs e I/O...");

    // --- FASE 1: Recolectar Sockets de CPU ---
    t_list* sockets_cpu = list_create();
    
    pthread_mutex_lock(&planificador->mutex_cpu);
    for (int i = 0; i < list_size(planificador->cpus_conectadas); i++) {
        t_cpu_conectada* cpu = list_get(planificador->cpus_conectadas, i);
        list_add(sockets_cpu, (void*)(intptr_t)cpu->socket_dispatch);
        list_add(sockets_cpu, (void*)(intptr_t)cpu->socket_interrupt);
    }
    pthread_mutex_unlock(&planificador->mutex_cpu);

    // --- FASE 2: Recolectar Sockets de I/O ---
    t_list* sockets_io = list_create();
    pthread_mutex_lock(&io_manager->mutex);
    for (int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp = list_get(io_manager->dispositivos, i);
        list_add(sockets_io, (void*)(intptr_t)disp->socket);
    }
    pthread_mutex_unlock(&io_manager->mutex);

    
    // Ya no tenemos ningún lock tomado, así que no hay riesgo de deadlock.
    
    log_debug(logger, "Cerrando %d sockets de CPU...", list_size(sockets_cpu));
    for (int i = 0; i < list_size(sockets_cpu); i++) {
        void* socket_ptr = list_get(sockets_cpu, i);
        int socket_fd = (int)(intptr_t)socket_ptr;
        if (socket_fd != -1) {
            close(socket_fd);
        }
    }

    log_debug(logger, "Cerrando %d sockets de I/O...", list_size(sockets_io));
    for (int i = 0; i < list_size(sockets_io); i++) {
        void* socket_ptr = list_get(sockets_io, i);
        int socket_fd = (int)(intptr_t)socket_ptr;
        if (socket_fd != -1) {
            close(socket_fd);
        }
    }

    // --- FASE 4: Limpieza ---
    list_destroy(sockets_cpu);
    list_destroy(sockets_io);
}

void despertar_servidor(const char* ip, const char* puerto) {
    struct addrinfo hints;
    struct addrinfo *server_info;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(ip, puerto, &hints, &server_info) != 0) {
        return; // No se pudo resolver la dirección, no podemos hacer nada
    }

    int socket_despertador = socket(server_info->ai_family,
                                    server_info->ai_socktype,
                                    server_info->ai_protocol);

    if (socket_despertador != -1) {
        // Nos conectamos y cerramos inmediatamente. Solo queremos que accept() se despierte.
        connect(socket_despertador, server_info->ai_addr, server_info->ai_addrlen);
        close(socket_despertador);
    }

    freeaddrinfo(server_info);
}

void cerrar_hilos_kernel (t_planificadores* planificador, t_io_manager* io_manager){
    
    for (int i = 0; i < 10; i++){ 
        sem_post(&planificador->semaforo_ready);
        sem_post(&planificador->semaforo_cpu_disponible);
        sem_post(&planificador->semaforo_new);
        sem_post(&planificador->sem_largo_plazo);
    }
    if (socket_servidor_dispatch != -1) close(socket_servidor_dispatch);
    if (socket_servidor_interrupt != -1) close(socket_servidor_interrupt);
    if (socket_servidor_io != -1) close(socket_servidor_io);

    despertar_servidor(config_kernel->ip_kernel, config_kernel->puerto_escucha_dispatch);
    despertar_servidor(config_kernel->ip_kernel, config_kernel->puerto_escucha_interrupt);
    despertar_servidor(config_kernel->ip_kernel, config_kernel->puerto_escucha_io);

    cerrar_conexiones_activas(planificador, io_manager);

    log_debug(logger, "Esperando a que los hilos finalicen...");
    
    pthread_mutex_lock(&g_mutex_lista_hilos);
    t_list* copia_hilos = list_duplicate(g_lista_hilos);
    pthread_mutex_unlock(&g_mutex_lista_hilos);
    
    for (int i = 0; i < list_size(copia_hilos); i++) {
        pthread_t* hilo = list_get(copia_hilos, i);
        //log_debug(logger, "MAIN: Intentando hacer join con hilo ID Ptr: %p...", hilo);
        pthread_join(*hilo, NULL); 
       // log_debug(logger, "[JOIN] Hilo %p finalizado.", hilo);
    }
    list_destroy(copia_hilos);

    // Liberar la memoria de la lista de hilos y los punteros pthread_t*
    list_destroy_and_destroy_elements(g_lista_hilos, free); 
    
    pthread_mutex_destroy(&g_mutex_lista_hilos);

    pthread_mutex_destroy(&g_mutex_finalizacion_proceso);

    log_debug(logger, "Todos los hilos han finalizado. Liberando recursos...");
}


bool lista_contiene_pcb(t_list* lista, t_pcb* pcb_a_verificar) {
    bool _pcb_mismo_pid(void* elemento) {
        return ((t_pcb*)elemento)->pid == pcb_a_verificar->pid;
    }
    return list_any_satisfy(lista, _pcb_mismo_pid);
}


void agregar_lista_sin_duplicados(t_list* lista_destino, t_list* lista_fuente) {
    // Recorremos la lista fuente con un bucle for estándar.
    for (int i = 0; i < list_size(lista_fuente); i++) {
        // Obtenemos el elemento en la posición i.
        t_pcb* pcb_candidato = (t_pcb*)list_get(lista_fuente, i);
        
        // Si el PCB candidato no está ya en nuestra lista final, lo agregamos.
        if (!lista_contiene_pcb(lista_destino, pcb_candidato)) {
            list_add(lista_destino, pcb_candidato);
        }
    }
}


void finalizar_procesos_activos(t_planificadores* planificador, t_io_manager* io_manager) {
    log_debug(logger, "Finalizando todos los procesos activos del sistema...");

    t_list* pcb_a_finalizar = list_create();

    // Usamos nuestra función corregida para garantizar unicidad.
    agregar_lista_sin_duplicados(pcb_a_finalizar, planificador->cola_new->elements);
    agregar_lista_sin_duplicados(pcb_a_finalizar, planificador->cola_ready->elements);
    agregar_lista_sin_duplicados(pcb_a_finalizar, planificador->procesos_en_ejecucion);
    agregar_lista_sin_duplicados(pcb_a_finalizar, planificador->cola_susp_blocked->elements);
    agregar_lista_sin_duplicados(pcb_a_finalizar, planificador->cola_susp_ready->elements);

    // Hacemos lo mismo para las colas de I/O.
    t_list* colas_io = dictionary_elements(io_manager->colas_de_espera);
    for (int i = 0; i < list_size(colas_io); i++) {
        t_queue* cola = list_get(colas_io, i);
        agregar_lista_sin_duplicados(pcb_a_finalizar, cola->elements);
    }
    list_destroy(colas_io);
    
    log_debug(logger, "Se finalizarán %d procesos únicos.", list_size(pcb_a_finalizar));

    // El resto de la función sigue igual.
    for (int i = 0; i < list_size(pcb_a_finalizar); i++) {
        t_pcb* pcb = list_get(pcb_a_finalizar, i);
        manejar_syscall_exit(planificador, io_manager, pcb);
    }
    
    list_destroy(pcb_a_finalizar);
}