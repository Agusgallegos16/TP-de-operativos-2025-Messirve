#include "syscalls.h"

//syscalls con cpu

void manejar_init_proc(char* archivo_pseudocodigo, uint32_t tamanio, t_planificadores* planificador){
    uint32_t nuevo_pid = obtener_siguiente_pid();
    t_pcb* pcb = crear_pcb(nuevo_pid, archivo_pseudocodigo, tamanio);
    mover_a_new(planificador, pcb);
}

void manejar_syscall_exit(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb){
    pthread_mutex_lock(&g_mutex_finalizacion_proceso);
    _finalizar_proceso(planificador, io_manager, pcb);
    pthread_mutex_unlock(&g_mutex_finalizacion_proceso);
} 

void _finalizar_proceso(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb){
    if(pcb == NULL || planificador == NULL || io_manager == NULL) {
        //log_error(logger, "Parámetros inválidos en EXIT");
        return;
    }
    if(pcb->estado == EXIT){
        return;
    }
    
    log_debug(logger, "## PID: %d - Iniciando Exit (Estado actual: %s)", pcb->pid, estado_a_string(pcb->estado));
    
    int estado_anterior = pcb->estado;
    int socket_cpu_a_liberar = pcb->cpu_socket;
    
    if (estado_anterior == EXECUTE) {
        pthread_mutex_lock(&planificador->mutex_execute);
        // Función para comparar PCBs, necesaria para list_remove_by_condition
        bool _es_el_mismo_pcb(void* elemento) {
            return (t_pcb*)elemento == pcb;
        }
        list_remove_by_condition(planificador->procesos_en_ejecucion, _es_el_mismo_pcb);

        pthread_mutex_unlock(&planificador->mutex_execute);
    }

    mover_a_exit(planificador, pcb);

    registrar_metricas_finales(pcb);
    
    bool memoria_liberada = manejar_espacio_memoria(pcb);
    if(!memoria_liberada){
        //log_warning(logger, "## PID: %d - Memoria no confirmo la liberacion", pcb->pid);
    }
    if(pcb->dispositivo_io != NULL){
        liberar_recursos_io(pcb, io_manager);
    }
    if (socket_cpu_a_liberar != -1){
        
        liberar_cpu(planificador, socket_cpu_a_liberar);
        log_info(logger, "## PID: %d - CPU liberada", pcb->pid);
    }

    pthread_mutex_lock(&planificador->mutex_new);
    bool hay_nuevos = !queue_is_empty(planificador->cola_new);
    pthread_mutex_unlock(&planificador->mutex_new);

    if(hay_nuevos){
        sem_post(&planificador->semaforo_new);
    }
    log_debug(logger, "## PID: %d  - Finaliza el proceso", pcb->pid);
}

void registrar_metricas_finales(t_pcb* pcb){
    if (pcb == NULL) return;
    pthread_mutex_lock(&pcb->mutex_pcb);

    uint32_t* p_new_count = dictionary_get(pcb->metricas_estado, "NEW");
    uint64_t* p_new_time  = dictionary_get(pcb->metricas_tiempo, "NEW");

    uint32_t* p_ready_count = dictionary_get(pcb->metricas_estado, "READY");
    uint64_t* p_ready_time  = dictionary_get(pcb->metricas_tiempo, "READY");

    uint32_t* p_exec_count = dictionary_get(pcb->metricas_estado, "EXECUTE");
    uint64_t* p_exec_time  = dictionary_get(pcb->metricas_tiempo, "EXECUTE");
    
    uint32_t* p_blocked_count = dictionary_get(pcb->metricas_estado, "BLOCKED");
    uint64_t* p_blocked_time  = dictionary_get(pcb->metricas_tiempo, "BLOCKED");

    uint32_t* p_susp_ready_count = dictionary_get(pcb->metricas_estado, "SUSP_READY");
    uint64_t* p_susp_ready_time  = dictionary_get(pcb->metricas_tiempo, "SUSP_READY");

    uint32_t* p_susp_blocked_count = dictionary_get(pcb->metricas_estado, "SUSP_BLOCKED");
    uint64_t* p_susp_blocked_time  = dictionary_get(pcb->metricas_tiempo, "SUSP_BLOCKED");

    uint32_t* p_exit_count = dictionary_get(pcb->metricas_estado, "EXIT");
    uint64_t* p_exit_time  = dictionary_get(pcb->metricas_tiempo, "EXIT");

    uint32_t new_count = p_new_count ? *p_new_count : 0;
    uint64_t new_time  = p_new_time  ? *p_new_time  : 0;

    uint32_t ready_count = p_ready_count ? *p_ready_count : 0;
    uint64_t ready_time  = p_ready_time  ? *p_ready_time  : 0;

    uint32_t exec_count = p_exec_count ? *p_exec_count : 0;
    uint64_t exec_time  = p_exec_time  ? *p_exec_time  : 0;

    uint32_t blocked_count = p_blocked_count ? *p_blocked_count : 0;
    uint64_t blocked_time  = p_blocked_time  ? *p_blocked_time  : 0;

    uint32_t susp_ready_count = p_susp_ready_count ? *p_susp_ready_count : 0;
    uint64_t susp_ready_time  = p_susp_ready_time  ? *p_susp_ready_time  : 0;
    
    uint32_t susp_blocked_count = p_susp_blocked_count ? *p_susp_blocked_count : 0;
    uint64_t susp_blocked_time  = p_susp_blocked_time  ? *p_susp_blocked_time  : 0;

    uint32_t exit_count = p_exit_count ? *p_exit_count : 0;
    uint64_t exit_time  = p_exit_time  ? *p_exit_time  : 0;
    
    float tiempo_promedio_ready = (float)(*p_ready_time) / (*p_ready_count);
    pthread_mutex_unlock(&pcb->mutex_pcb);
    
    log_info(logger, "## PID: %d  - Metricas finales:\n"
        "  NEW:          %u (%" PRIu64 " ms)\n"
        "  READY:        %u (%" PRIu64 " ms)\n"
        "  EXECUTE:      %u (%" PRIu64 " ms)\n"
        "  BLOCKED:      %u (%" PRIu64 " ms)\n"
        "  SUSP_READY:   %u (%" PRIu64 " ms)\n"
        "  SUSP_BLOCKED: %u (%" PRIu64 " ms)\n"
        "  EXIT:         %u (%" PRIu64 " ms)\n"
        "  Tiempo Promedio de Espera en READY: %.2f",
        pcb->pid, 
        new_count, new_time,
        ready_count, ready_time,
        exec_count, exec_time,
        blocked_count, blocked_time,
        susp_ready_count, susp_ready_time,
        susp_blocked_count, susp_blocked_time,
        exit_count, exit_time, tiempo_promedio_ready);
}

bool manejar_espacio_memoria(t_pcb* pcb){
    t_header header_peticion;
    if (g_shutdown_flag) {
        //log_warning(logger, "## PID: (%d) - Omitiendo liberación en Memoria, el Kernel está en modo shutdown.", pcb->pid);
        return false;
    }
    if(pcb->estado == SUSP_BLOCKED || pcb->estado == SUSP_READY){
        header_peticion = HEADER_swap_free; // liberar espacio en swap
    } else{
        header_peticion = HEADER_finalizar_proceso; // liberar la memoria principal
    }
    //envia peticion a memoria
    t_buffer* buffer_peticion = buffer_create();
    buffer_add(buffer_peticion, &(pcb->pid), sizeof(uint32_t));

    uint8_t header_respuesta;
    t_buffer* buffer_respuesta = realizar_transaccion_con_memoria(header_peticion, buffer_peticion, &header_respuesta);

    if(buffer_respuesta == NULL) return false;

    bool exito = (header_respuesta == HEADER_manejo_exitoso);
    log_debug(logger, "confirmacion exitosa, memoria liberada");
    buffer_destroy(buffer_respuesta);
    return exito;
}

void liberar_recursos_io(t_pcb* pcb, t_io_manager* io_manager){
    if (pcb == NULL || io_manager == NULL || pcb->dispositivo_io == NULL) 
        return;
    pthread_mutex_lock(&io_manager->mutex);
    t_queue* cola_del_dispositivo = dictionary_get(io_manager->colas_de_espera, pcb->dispositivo_io);
    if (cola_del_dispositivo) {
        remover_pcb_de_cola(cola_del_dispositivo, pcb);
        log_debug(logger, "## PID: %d  - Removido de la cola de espera de %s", pcb->pid, pcb->dispositivo_io);
    }

    //Buscar en todos los dispositivos
    t_dispositivo_io* dispositivo_a_liberar = NULL;
    for(int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp = list_get(io_manager->dispositivos, i);
        pthread_mutex_lock(&disp->mutex);
        //Verificar si es el proceso actual del dispositivo
        if(disp->pcb_actual == pcb) {
            disp->pcb_actual = NULL;
            disp->disponible = true;
            dispositivo_a_liberar = disp;
        }
        pthread_mutex_unlock(&disp->mutex);
        if (dispositivo_a_liberar != NULL) break;
    }
    pthread_mutex_unlock(&io_manager->mutex);

    if (dispositivo_a_liberar != NULL && !g_shutdown_flag) {
        log_debug(logger, "## PID: %d - Liberando IO activa en %s", pcb->pid, dispositivo_a_liberar->nombre);
        intentar_despachar_io(io_manager, dispositivo_a_liberar->nombre);
    }
    if (pcb->dispositivo_io) {
        free(pcb->dispositivo_io);
        pcb->dispositivo_io = NULL;
    }
}

//syscalls con memoria

void manejar_dump_memory(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb){
    //verifica que el proceso este en EXECUTE
    if(pcb->estado != EXECUTE){
        //log_error(logger, "## PID: %d - Error: DUMP_MEMORY solo se salla desde EXEC", pcb->pid);
        return;
    }
    //bloquea el proceso
    bloquear_proceso(pcb, planificador);
    log_info(logger, "## PID: %d - Bloqueado por dump", pcb->pid);
    //envia la solicitud a memoria
    t_buffer* buffer_peticion = buffer_create();
    buffer_add(buffer_peticion, &(pcb->pid), sizeof(uint32_t));
    uint8_t header_respuesta;
    t_buffer* buffer_respuesta = realizar_transaccion_con_memoria(HEADER_dump_memoria, buffer_peticion, &header_respuesta);
    
   //segun la respuesta de memoria
    if (buffer_respuesta == NULL) {
        //log_error(logger, "## PID: %d - Falló la comunicación con Memoria durante el DUMP. Pasando a EXIT.", pcb->pid);
        manejar_syscall_exit(planificador, io_manager, pcb); // El proceso pasa a EXIT
        return;
    }
    if (header_respuesta == HEADER_dump_exitoso) {
        log_info(logger, "## PID: %d - Dump de memoria completado con éxito.", pcb->pid);
        mover_a_ready(planificador, pcb);
        if (strcmp(config_kernel->algoritmo_corto_plazo, "SRT") == 0) {
            verificar_desalojo(io_manager->planificador);
        }
    } else { 
        //log_error(logger, "## PID: %d - Memoria reportó un error durante el DUMP. Pasando a EXIT.", pcb->pid);
        manejar_syscall_exit(planificador, io_manager, pcb); // El proceso pasa a EXIT
    }
    buffer_destroy(buffer_respuesta);
}


void bloquear_proceso(t_pcb* pcb, t_planificadores* planificador){
    if(pcb == NULL || planificador == NULL) {
        //log_error(logger, "Intento de bloquear proceso inválido");
        return;
    }
    int socket_cpu_a_liberar = pcb->cpu_socket;
    int estado_anterior = pcb->estado;
    
    pthread_mutex_lock(&pcb->mutex_pcb);
    actualizar_metricas_pcb_unsafe(pcb, BLOCKED);
    if (estado_anterior == EXECUTE) {
        pthread_mutex_lock(&planificador->mutex_execute);
        list_remove_element(planificador->procesos_en_ejecucion, pcb);
        pthread_mutex_unlock(&planificador->mutex_execute);
    }
    // Liberar CPU
    if (socket_cpu_a_liberar != -1){
        liberar_cpu(planificador, pcb->cpu_socket);
        pcb->cpu_socket = -1;
    }
    pthread_mutex_unlock(&pcb->mutex_pcb);
}

//syscalls con IO

void manejar_IO(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb, char* nombre_dispositivo, uint32_t tiempo_ms) {
    
    log_debug(logger, "manejando io...");

    // Tomamos el mutex, preparamos el PCB y lo encolamos.
    pthread_mutex_lock(&io_manager->mutex);
    t_queue* cola_espera = dictionary_get(io_manager->colas_de_espera, nombre_dispositivo);
    if (cola_espera == NULL) {
        pthread_mutex_unlock(&io_manager->mutex);
        log_debug(logger, "El dispositivo IO '%s' no existe. PID %d pasa a EXIT.", nombre_dispositivo, pcb->pid);
        manejar_syscall_exit(planificador, io_manager, pcb);
        return;
    }
    pthread_mutex_lock(&pcb->mutex_pcb);
    if(pcb->dispositivo_io) free(pcb->dispositivo_io);
    pcb->dispositivo_io = strdup(nombre_dispositivo);
    pcb->tiempo_bloqueo_io = tiempo_ms;
    pthread_mutex_unlock(&pcb->mutex_pcb);
    
    queue_push(cola_espera, pcb);
    log_info(logger, "## PID: %d - Bloqueado por IO: '%s'", pcb->pid, nombre_dispositivo);
    
    mover_a_bloqued(planificador, pcb);

    _intentar_despachar_io(io_manager, nombre_dispositivo);
    
    pthread_mutex_unlock(&io_manager->mutex);
}


void finalizar_io (t_io_manager* io_manager, int pid, char* nombre_dispositivo){
    if(io_manager == NULL || nombre_dispositivo == NULL) {
        //log_error(logger, "Error: Parámetros inválidos en finalizar_io");
        return;
    }
    t_pcb* pcb_que_termino = NULL;
    pthread_mutex_lock(&io_manager->mutex);

    t_dispositivo_io* dispositivo_finalizado = NULL;
    for (int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp = list_get(io_manager->dispositivos, i);
        pthread_mutex_lock(&disp->mutex);
        if (disp->pcb_actual != NULL && disp->pcb_actual->pid == pid) {
            dispositivo_finalizado = disp;
            
            pcb_que_termino = dispositivo_finalizado->pcb_actual;
            dispositivo_finalizado->pcb_actual = NULL;
            dispositivo_finalizado->disponible = true;
        }
        pthread_mutex_unlock(&disp->mutex);
        if (dispositivo_finalizado) break;
    }
    pthread_mutex_unlock(&io_manager->mutex);

    if (pcb_que_termino == NULL) {
        //log_warning(logger, "FIN_IO para PID %d recibido, pero el PCB no fue encontrado en el sistema.", pid);
        return; 
    }
    log_info(logger, "## PID: %d - Finalizó IO en %s.", pid, nombre_dispositivo);
    if (pcb_que_termino->estado == BLOCKED) {
        mover_a_ready(io_manager->planificador, pcb_que_termino);
        if (strcmp(config_kernel->algoritmo_corto_plazo, "SRT") == 0) {
            verificar_desalojo(io_manager->planificador);
        }
    }else if(pcb_que_termino->estado == SUSP_BLOCKED){
        pthread_mutex_lock(&io_manager->planificador->mutex_susp);
        remover_pcb_de_cola(io_manager->planificador->cola_susp_blocked, pcb_que_termino);
        queue_push(io_manager->planificador->cola_susp_ready, pcb_que_termino);
        pthread_mutex_unlock(&io_manager->planificador->mutex_susp);
        actualizar_metricas_pcb(pcb_que_termino, SUSP_READY);
    }
    
    intentar_despachar_io(io_manager, nombre_dispositivo);
}

t_dispositivo_io* buscar_dispositivo(t_io_manager* io_manager, char* nombre){
    for(int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp = list_get(io_manager->dispositivos, i);
        if(strcmp(disp->nombre, nombre) == 0) {
            return disp;
        }
    }
    return NULL;
}

void registrar_dispositivo_io(t_io_manager* io_manager, char* nombre_dispositivo, int socket_dispositivo){
    pthread_mutex_lock(&io_manager->mutex);
    
    t_dispositivo_io* disp = malloc(sizeof(t_dispositivo_io));
    disp->nombre = strdup(nombre_dispositivo);
    disp->socket = socket_dispositivo;
    disp->disponible = true;
    disp->pcb_actual = NULL;
    disp->io_manager = io_manager;
    pthread_mutex_init(&disp->mutex, NULL);

    list_add(io_manager->dispositivos, disp);
    log_debug(logger, "Dispositivo I/O '%s' registrado con éxito en socket %d.", nombre_dispositivo, socket_dispositivo);
    
    if(!dictionary_has_key(io_manager->colas_de_espera, nombre_dispositivo)) {
        t_queue* nueva_cola = queue_create();
        dictionary_put(io_manager->colas_de_espera, nombre_dispositivo, nueva_cola);
        log_debug(logger, "Creada nueva cola de espera para dispositivos tipo '%s'", nombre_dispositivo);
    }
    int* socket_en_heap = malloc(sizeof(int));
    *socket_en_heap = disp->socket;

    pthread_mutex_lock(&g_mutex_sockets_activos);
    list_add(g_sockets_io_activos, socket_en_heap);
    pthread_mutex_unlock(&g_mutex_sockets_activos);

    pthread_t* hilo_oyente = malloc(sizeof(pthread_t)); 
    pthread_create(hilo_oyente, NULL, (void*)hilo_escuchar_dispositivo_io, (void*)disp);
    
    pthread_mutex_lock(&g_mutex_lista_hilos);
    list_add(g_lista_hilos, hilo_oyente);
    pthread_mutex_unlock(&g_mutex_lista_hilos);
    log_debug(logger, "Creado hilo 'oyente disp io' con ID Ptr: %p", hilo_oyente);
    
    pthread_mutex_unlock(&io_manager->mutex);
}

//con mutex
void intentar_despachar_io(t_io_manager* io_manager, char* nombre_dispositivo) {
    pthread_mutex_lock(&io_manager->mutex);
    log_debug(logger,"iniciando despachar io %s...", nombre_dispositivo);
    t_queue* cola_espera = dictionary_get(io_manager->colas_de_espera, nombre_dispositivo);
    if (queue_is_empty(cola_espera)) {
        pthread_mutex_unlock(&io_manager->mutex);
        log_debug(logger,"no hay nadie en cola io %s...", nombre_dispositivo);
        return;
    }
    log_debug(logger,"buscando dispositivo io %s...", nombre_dispositivo);
    t_dispositivo_io* dispositivo_libre = NULL;
    for (int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp_iter = list_get(io_manager->dispositivos, i);
        if (strcmp(disp_iter->nombre, nombre_dispositivo) == 0 && disp_iter->disponible) {
            dispositivo_libre = disp_iter;
            break; 
        }
    }

    // Si encontramos un par (PCB en cola y CPU libre), despachamos.
    if (dispositivo_libre){
            log_debug(logger,"despachando en io %s...", dispositivo_libre->nombre);
            t_pcb* pcb_a_despachar = queue_pop(cola_espera);
            
            // 3. Ocupamos el dispositivo y le enviamos la petición
            pthread_mutex_lock(&dispositivo_libre->mutex);
            
            dispositivo_libre->disponible = false;
            dispositivo_libre->pcb_actual = pcb_a_despachar;

            t_buffer* buffer = buffer_create();
            buffer_add(buffer, &pcb_a_despachar->pid, sizeof(uint32_t));
            buffer_add(buffer, &pcb_a_despachar->tiempo_bloqueo_io, sizeof(uint32_t));
            
            paquete_crear_y_enviar(dispositivo_libre->socket, HEADER_tiempo_io, buffer);
            buffer_destroy(buffer);
            
            pthread_mutex_unlock(&dispositivo_libre->mutex);
            log_debug(logger, "## PID: %d despachado a la instancia de IO '%s' (socket %d)", pcb_a_despachar->pid, dispositivo_libre->nombre, dispositivo_libre->socket); 
        }
        
        pthread_mutex_unlock(&io_manager->mutex);
}

//sin mutex
void _intentar_despachar_io(t_io_manager* io_manager, char* nombre_dispositivo) {
    log_debug(logger,"iniciando despachar io %s...", nombre_dispositivo);
    t_queue* cola_espera = dictionary_get(io_manager->colas_de_espera, nombre_dispositivo);
    if (queue_is_empty(cola_espera)) {
        log_debug(logger,"no hay nadie en cola io %s...", nombre_dispositivo);
        return;
    }
    log_debug(logger,"buscando dispositivo io %s...", nombre_dispositivo);
    t_dispositivo_io* dispositivo_libre = NULL;
    for (int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp_iter = list_get(io_manager->dispositivos, i);
        if (strcmp(disp_iter->nombre, nombre_dispositivo) == 0 && disp_iter->disponible) {
            dispositivo_libre = disp_iter;
            break; 
        }
    }

    // Si encontramos un par (PCB en cola y CPU libre), despachamos.
    if (dispositivo_libre){
            log_debug(logger,"despachando en io %s...", dispositivo_libre->nombre);
            t_pcb* pcb_a_despachar = queue_pop(cola_espera);
            
            // 3. Ocupamos el dispositivo y le enviamos la petición
            pthread_mutex_lock(&dispositivo_libre->mutex);
            
            dispositivo_libre->disponible = false;
            dispositivo_libre->pcb_actual = pcb_a_despachar;

            t_buffer* buffer = buffer_create();
            buffer_add(buffer, &pcb_a_despachar->pid, sizeof(uint32_t));
            buffer_add(buffer, &pcb_a_despachar->tiempo_bloqueo_io, sizeof(uint32_t));
            
            paquete_crear_y_enviar(dispositivo_libre->socket, HEADER_tiempo_io, buffer);
            buffer_destroy(buffer);
            
            pthread_mutex_unlock(&dispositivo_libre->mutex);
            log_debug(logger, "## PID: %d despachado a la instancia de IO '%s' (socket %d)", pcb_a_despachar->pid, dispositivo_libre->nombre, dispositivo_libre->socket); 
            
        }
}


void* hilo_escuchar_dispositivo_io(void* arg){
    t_dispositivo_io* dispositivo = (t_dispositivo_io*)arg;
    t_io_manager* io_manager = dispositivo->io_manager; 

    while (!g_shutdown_flag) {
        uint8_t header;
        t_buffer* buffer_respuesta = NULL;
        //en caso de desconexion
        if(paquete_recibir(dispositivo->socket, &header, &buffer_respuesta) <= 0) {
            log_info(logger, "Se perdió la conexión con el dispositivo '%s'. Finalizando procesos asociados.", dispositivo->nombre);
            int socket_desconectado = dispositivo->socket;
            manejar_desconexion_io(dispositivo->io_manager, dispositivo);
            log_debug(logger, "Hilo de escucha para el socket %d finalizado por desconexión.", socket_desconectado);
            return NULL;
        }
        if(header == HEADER_fin_io){
            uint32_t pid_finalizado;
            buffer_read(buffer_respuesta, &pid_finalizado, sizeof(uint32_t));
            
            log_info(logger, "##PID: %d - Recibio FIN_IO del dispositivo '%s'", pid_finalizado, dispositivo->nombre);
            finalizar_io(io_manager, pid_finalizado, dispositivo->nombre);
        } else {
            //log_warning(logger, "Dispositivo '%s' envió un header inesperado: %d", dispositivo->nombre, header);
        }
        buffer_destroy(buffer_respuesta);
    }
    log_debug(logger, "Hilo de escucha para el socket %d finalizado por shutdown del kernel.", dispositivo->socket);
    return NULL;
}

void manejar_desconexion_io(t_io_manager* io_manager, t_dispositivo_io* dispositivo_desconectado) {
    
    char* nombre_dispositivo = strdup(dispositivo_desconectado->nombre);
    log_debug(logger, "Manejando desconexión de IO '%s' (socket %d)...", nombre_dispositivo, dispositivo_desconectado->socket);

    t_list* pcbs_a_finalizar = list_create();
    t_pcb* pcb_en_ejecucion_afectado = NULL;

    // --- Inicia la sección crítica ---
    pthread_mutex_lock(&io_manager->mutex);

    // 1. Identificar y desvincular el proceso que estaba en ejecución.
    if (dispositivo_desconectado->pcb_actual != NULL) {
        pcb_en_ejecucion_afectado = dispositivo_desconectado->pcb_actual;
        dispositivo_desconectado->pcb_actual = NULL;
    }

    // 2. Remover la instancia desconectada de la lista de dispositivos.
    bool _es_el_dispositivo(void* elem) { return (t_dispositivo_io*)elem == dispositivo_desconectado; }
    list_remove_and_destroy_by_condition(io_manager->dispositivos, _es_el_dispositivo, (void*)destruir_dispositivo_io);

    // 3. Verificar si quedan otras instancias del mismo tipo.
    bool quedan_otras_instancias = false;
    for (int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp = list_get(io_manager->dispositivos, i);
        if (strcmp(disp->nombre, nombre_dispositivo) == 0) {
            quedan_otras_instancias = true;
            break;
        }
    }

    // 4. Si NO quedan más instancias, recolectamos los procesos de la cola para finalizarlos.
    if (!quedan_otras_instancias) {
        log_debug(logger, "Era la última instancia de '%s'. Finalizando todos los procesos en la cola de espera.", nombre_dispositivo);
        t_queue* cola_a_vaciar = dictionary_get(io_manager->colas_de_espera, nombre_dispositivo);
        if (cola_a_vaciar != NULL) {
            while (!queue_is_empty(cola_a_vaciar)) {
                list_add(pcbs_a_finalizar, queue_pop(cola_a_vaciar));
            }
            // La cola ya está vacía, la removemos y destruimos.
            dictionary_remove(io_manager->colas_de_espera, nombre_dispositivo);
            queue_destroy(cola_a_vaciar);
        } else {
        log_info(logger, "Quedan otras instancias de '%s'. Los procesos en cola de espera no serán finalizados.", nombre_dispositivo);
        // Como una instancia se liberó (aunque sea por desconexión), intentamos despachar.
        _intentar_despachar_io(io_manager, nombre_dispositivo);
        }
    } 
    // --- Fin de la sección crítica ---
    pthread_mutex_unlock(&io_manager->mutex);
    
    // 5. Finalizar el proceso que estaba en ejecución (siempre).
    if (pcb_en_ejecucion_afectado != NULL) {
        log_debug(logger, "## PID %d estaba ejecutando en la instancia de IO desconectada. Se finalizará.", pcb_en_ejecucion_afectado->pid);
        manejar_syscall_exit(io_manager->planificador, io_manager, pcb_en_ejecucion_afectado);
    }

    // 6. Finalizar los procesos de la cola (solo si no quedaban más instancias).
    if (list_size(pcbs_a_finalizar) > 0) {
        log_debug(logger, "## Finalizando %d procesos que estaban en la cola de espera de la última instancia de '%s'.", list_size(pcbs_a_finalizar), nombre_dispositivo);
        for(int i = 0; i < list_size(pcbs_a_finalizar); i++) {
            t_pcb* pcb = list_get(pcbs_a_finalizar, i);
            manejar_syscall_exit(io_manager->planificador, io_manager, pcb);
        }
    }

    list_destroy(pcbs_a_finalizar);
    free(nombre_dispositivo);
}

void destruir_dispositivo_io(void* elemento){
    t_dispositivo_io* dispositivo = (t_dispositivo_io*)elemento;
    if (dispositivo == NULL) return;
    close(dispositivo->socket);
    free(dispositivo->nombre);
    pthread_mutex_destroy(&dispositivo->mutex);
    free(dispositivo);
}

