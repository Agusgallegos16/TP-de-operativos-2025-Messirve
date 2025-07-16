#include "syscalls.h"

//syscalls con cpu

void manejar_init_proc(char* archivo_pseudocodigo, int tamanio, uint32_t pid, t_planificadores* planificador){
    t_pcb* pcb = crear_pcb(pid++, archivo_pseudocodigo, tamanio);
    mover_a_new(planificador, pcb);
}

void manejar_syscall_exit(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb){
    if(pcb == NULL || planificador == NULL || io_manager == NULL) {
        log_error(logger, "Parámetros inválidos en EXIT");
        return;
    }
    log_info(logger, "## (%d) - Iniciando Exit (Estado actual: %s)", pcb->pid, estado_a_string(pcb->estado));
    bool memoria_liberada = manejar_espacio_memoria(pcb);
    if(!memoria_liberada){
        log_warning(logger, "## (%d) - Memoria no confirmo la liberacion", pcb->pid);
    }
    if(pcb->dispositivo_io != NULL){
        liberar_recursos_io(pcb, io_manager);
    }
    registrar_metricas_finales(pcb);
    mover_a_exit(planificador, pcb);
    intentar_cargar_procesos_pendientes(planificador);
    log_info(logger, "## (%d) - EXIT completado", pcb->pid);
} 

void registrar_metricas_finales(t_pcb* pcb){
    uint32_t tiempo_new = dictionary_get_int(pcb->metricas_tiempo, "NEW");
    uint32_t tiempo_ready = dictionary_get_int(pcb->metricas_tiempo, "READY");
    uint32_t tiempo_exec = dictionary_get_int(pcb->metricas_tiempo, "EXECUTE");
    uint32_t tiempo_susp_ready = dictionary_get_int(pcb->metricas_tiempo, "SUSP_READY");
    uint32_t tiempo_susp_block = dictionary_get_int(pcb->metricas_tiempo, "SUSP_BLOCKED");
    uint32_t tiempo_block = dictionary_get_int(pcb->metricas_tiempo, "BLOCKED");
    uint32_t tiempo_exit = dictionary_get_int(pcb->metricas_tiempo, "EXIT");

    log_info(logger, "## (%d) - Métricas de estado:\n"
        " NEW:          %d (%u ms)\n"
        " READY:        %d (%u ms)\n"
        " EXEC:         %d (%u ms)\n"
        " BLOCKED:      %d (%u ms)\n"
        " SUSP_READY:   %d (%u ms)\n"
        " SUSP_BLOCKED: %d (%u ms)\n"
        " EXIT:         %d (%u ms)\n",
        pcb->pid, dictionary_get_int(pcb->metricas_estado, "NEW"), tiempo_new,
        dictionary_get_int(pcb->metricas_estado, "READY"), tiempo_ready,
        dictionary_get_int(pcb->metricas_estado, "EXEC"), tiempo_exec,
        dictionary_get_int(pcb->metricas_estado, "BLOCKED"), tiempo_block,
        dictionary_get_int(pcb->metricas_estado, "SUSP_READY"), tiempo_susp_ready,
        dictionary_get_int(pcb->metricas_estado, "SUSP_BLOCKED"), tiempo_susp_block,
        1, tiempo_exit);
}

uint32_t dictionary_get_int(t_dictionary* diccionario, const char* clave){
    if(!diccionario || !clave) return 0;
    void* valor = dictionary_get(diccionario, (char*)clave);
    return valor ? (uint32_t)(uintptr_t)valor : 0;
}

bool manejar_espacio_memoria(t_pcb* pcb){
    t_header header_peticion;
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
    
    buffer_destroy(buffer_peticion);

    if(buffer_respuesta == NULL) return false;

    bool exito = (header_respuesta == HEADER_manejo_exitoso);
    
    buffer_destroy(buffer_respuesta);
    return exito;

}

void liberar_recursos_io(t_pcb* pcb, t_io_manager* io_manager){
    if(pcb->dispositivo_io == NULL) 
    return;
    pthread_mutex_lock(&io_manager->mutex);
    //Buscar en todos los dispositivos
    for(int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp = list_get(io_manager->dispositivos, i);
        pthread_mutex_lock(&disp->mutex);
        //Verificar si es el proceso actual del dispositivo
        if(disp->pid_proceso_actual == pcb->pid) {
            disp->pid_proceso_actual = -1;
            disp->disponible = true;
            log_info(logger, "## (%d) - Liberando IO activa en %s", pcb->pid, disp->nombre);
        }
        // Buscar en la cola de bloqueados
        int encontrado = list_remove_element(disp->cola_bloqueados, pcb);
        pthread_mutex_unlock(&disp->mutex);
        if(encontrado == 1) {
            log_info(logger, "## (%d) - Removido de cola de %s", pcb->pid, disp->nombre);
        } 
    }
    //Liberar memoria del nombre del dispositivo
    free(pcb->dispositivo_io);
    pcb->dispositivo_io = NULL;
    pthread_mutex_unlock(&io_manager->mutex);
}

void intentar_cargar_procesos_pendientes(t_planificadores* planificador){
    //verificar Susp_ready
    pthread_mutex_lock(&planificador->mutex_susp);
    while(!queue_is_empty(planificador->cola_susp_ready)){
        t_pcb* pcb_susp = queue_peek(planificador->cola_susp_ready);
    
    if(solicitar_espacio_a_memoria(pcb_susp)){
        pcb_susp = queue_pop(planificador->cola_susp_ready);
        mover_a_ready(planificador, pcb_susp);
        log_info(logger,"##(%d) - Cargado desde SUSP_READY", pcb_susp->pid);
    }else{
        log_warning(logger, "## No hay memoria para más SUSP_READY");
        break;
        }
    }
    pthread_mutex_unlock(&planificador->mutex_susp);
    //Si no verifica en new
    pthread_mutex_lock(&planificador->mutex_new);
    if(queue_is_empty(planificador->cola_susp_ready) && !queue_is_empty(planificador->cola_new)){
        t_pcb* pcb_new = queue_peek(planificador->cola_new);
        if(solicitar_espacio_a_memoria(pcb_new)){
            pcb_new = queue_pop(planificador->cola_new);
            mover_a_ready(planificador, pcb_new);
            log_info(logger, "##(%d) - Cargado desde NEW", pcb_new->pid);
        }
    }
    pthread_mutex_unlock(&planificador->mutex_new);
}

//syscalls con memoria

void manejar_dump_memory(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb){
    //verifica que el proceso este en EXECUTE
    if(pcb->estado != EXECUTE){
        log_error(logger, "## PID: %d - Error: DUMP_MEMORY solo se salla desde EXEC", pcb->pid);
        return;
    }
    log_info(logger, "## (%d) - Solicitó syscall: DUMP_MEMORY", pcb->pid);
    //bloquea el proceso
    bloquear_proceso(pcb, planificador);
    log_info(logger, "## PID: %d - BLOQUEADO (Esperando dump)", pcb->pid);
    //envia la solicitud a memoria
    t_buffer* buffer_peticion = buffer_create();
    buffer_add(buffer_peticion, &(pcb->pid), sizeof(uint32_t));
    uint8_t header_respuesta;
    t_buffer* buffer_respuesta = realizar_transaccion_con_memoria(HEADER_dump_memoria, buffer_peticion, &header_respuesta);
    buffer_destroy(buffer_peticion);
   //segun la respuesta de memoria
    if (buffer_respuesta == NULL) {
        log_error(logger, "## PID: %d - Falló la comunicación con Memoria durante el DUMP. Pasando a EXIT.", pcb->pid);
        manejar_syscall_exit(planificador, io_manager, pcb); // El proceso pasa a EXIT
        return;
    }
    if (header_respuesta == HEADER_dump_exitoso) {
        log_info(logger, "## PID: %d - Dump de memoria completado con éxito. Pasando a READY.", pcb->pid);
        mover_a_ready(planificador, pcb); // El proceso vuelve a la cola de listos
    } else { 
        log_error(logger, "## PID: %d - Memoria reportó un error durante el DUMP. Pasando a EXIT.", pcb->pid);
        manejar_syscall_exit(planificador, io_manager, pcb); // El proceso pasa a EXIT
    }
    buffer_destroy(buffer_respuesta);
}


void bloquear_proceso(t_pcb* pcb, t_planificadores* planificador){
    if(pcb == NULL || planificador == NULL) {
        log_error(logger, "Intento de bloquear proceso inválido");
        return;
    }
    int estado_anterior = pcb->estado;
    actualizar_metricas_pcb(pcb, BLOCKED);
    if (estado_anterior == EXECUTE) {
        pthread_mutex_lock(&planificador->mutex_execute);
        list_remove_element(planificador->procesos_en_ejecucion, pcb);
        pthread_mutex_unlock(&planificador->mutex_execute);
    }
    // Liberar CPU
        if(pcb->cpu_socket != -1) {
            liberar_cpu(planificador, pcb->cpu_socket);
            pcb->cpu_socket = -1;
        }
}

//syscalls con IO

void manejar_IO(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb, char* nombre_dispositivo, uint32_t tiempo_ms){
    pthread_mutex_lock(&io_manager->mutex);
    t_dispositivo_io* dispositivo = buscar_dispositivo(io_manager, nombre_dispositivo);
    if(dispositivo == NULL){
        pthread_mutex_unlock(&io_manager->mutex);
        log_error(logger, "IO no encontrada: %s. PID %d pasa a EXIT", nombre_dispositivo, pcb->pid);
        manejar_syscall_exit(planificador, io_manager, pcb);
        return;
    }
    pthread_mutex_lock(&dispositivo->mutex);
    if(pcb->dispositivo_io){
        free(pcb->dispositivo_io);
        pcb->dispositivo_io = strdup(nombre_dispositivo);
    }
    mover_a_bloqued(planificador, pcb, nombre_dispositivo); 
    list_add(dispositivo->cola_bloqueados, pcb);
    log_info(logger,"## PID: (%d) agregado a cola de IO '%s'", pcb->pid, nombre_dispositivo);
    
    //envia la solicitud a IO
    if(dispositivo->disponible && dispositivo->pid_proceso_actual == -1){
        t_pcb* siguiente = list_remove(dispositivo->cola_bloqueados, 0);
        dispositivo->pid_proceso_actual = siguiente->pid;
        dispositivo->disponible = false;
        t_buffer* buffer = buffer_create();
        buffer_add(buffer, &siguiente->pid, sizeof(int32_t));
        buffer_add(buffer, &tiempo_ms, sizeof(uint32_t));
        paquete_crear_y_enviar(dispositivo->socket, HEADER_tiempo_io, buffer);
        buffer_destroy(buffer);
        log_info(logger, "## PID %d enviado a IO '%s'", siguiente->pid, nombre_dispositivo);
    }
    
    //verifica que haya podido ser enviado
    pthread_mutex_unlock(&dispositivo->mutex);
    pthread_mutex_unlock(&io_manager->mutex);
    
}


void finalizar_io (t_io_manager* io_manager, int pid, char* nombre_dispositivo){
    if(io_manager == NULL || nombre_dispositivo == NULL) {
        log_error(logger, "Error: Parámetros inválidos en finalizar_io");
        return;
    }
    pthread_mutex_lock(&io_manager->mutex);
     // Buscar dispositivo
    t_dispositivo_io* disp = buscar_dispositivo(io_manager, nombre_dispositivo);
    if(disp == NULL) {
        pthread_mutex_unlock(&io_manager->mutex);
        log_error(logger, "Dispositivo %s no encontrado al finalizar IO", nombre_dispositivo);
        return;
    }
    pthread_mutex_lock(&disp->mutex);
    // Busca PCB en la cola de bloqueados
    t_pcb* pcb = NULL;
    bool proceso_en_ejecucion = (disp->pid_proceso_actual == pid);
    if(proceso_en_ejecucion){
        // si el proceso estaba ejecutando IO
        pcb = buscar_pcb_global(io_manager->planificador, io_manager,  pid);
        disp->pid_proceso_actual = -1;
        disp->disponible = true;
        log_info(logger, "## (%d) - Finalizó IO activa en %s", pid, nombre_dispositivo);
    }else{
        // si el proceso estaba en cola de espera
        for(int i = 0; i < list_size(disp->cola_bloqueados); i++) {
            t_pcb* p = list_get(disp->cola_bloqueados, i);
            if(p->pid == pid) {
                pcb = p;
                list_remove(disp->cola_bloqueados, i);
                log_info(logger, "## (%d) - Liberado de cola de %s", pid, nombre_dispositivo);
                break;
            }
        }
    }
    if(pcb == NULL){
        pthread_mutex_unlock(&io_manager->mutex);
        pthread_mutex_unlock(&disp->mutex);
        log_warning(logger, "PID %d no encontrado en dispositivo %s", pid, nombre_dispositivo);
        return;
    }
    //liberar dispositivo
    disp->disponible = true;
    pthread_mutex_unlock(&io_manager->mutex);
    pthread_mutex_unlock(&disp->mutex);
    //trancision de estado del proceso
    if(pcb->estado == SUSP_BLOCKED){ //si esta suspendido -> SUSP_READY
        actualizar_metricas_pcb(pcb, SUSP_READY);
        pthread_mutex_lock(&io_manager->planificador->mutex_susp);
        queue_push(io_manager->planificador->cola_susp_ready, pcb);
        pthread_mutex_unlock(&io_manager->planificador->mutex_susp);
    }else{
        mover_a_ready(io_manager->planificador, pcb);
    }
}


t_dispositivo_io* buscar_dispositivo(t_io_manager* io_manager, char* nombre, int socket_dispositivo){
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
    // Verificá que no exista ya
    if (buscar_dispositivo(io_manager, nombre_dispositivo, socket_dispositivo) != NULL) {
        log_warning(logger, "El dispositivo IO '%s' ya estaba registrado.", nombre_dispositivo);
        pthread_mutex_unlock(&io_manager->mutex);
        close(socket_dispositivo); 
        return;
    }
    t_dispositivo_io* disp = malloc(sizeof(t_dispositivo_io));
    disp->nombre = strdup(nombre_dispositivo);
    disp->socket = socket_dispositivo;
    disp->disponible = true;
    disp->pid_proceso_actual = -1;
    disp->cola_bloqueados = list_create();
    disp->io_manager = io_manager;
    pthread_mutex_init(&disp->mutex, NULL);

    list_add(io_manager->dispositivos, disp);
    log_info(logger, "Dispositivo I/O '%s' registrado con éxito en socket %d.", nombre_dispositivo, socket_dispositivo);
    
    pthread_t hilo_oyente;
    pthread_create(&hilo_oyente, NULL, hilo_escuchar_dispositivo_io, (void*)disp);
    pthread_detach(hilo_oyente);
    
    pthread_mutex_unlock(&io_manager->mutex);
}

void* hilo_escuchar_dispositivo_io(void* arg){
    t_dispositivo_io* dispositivo = (t_dispositivo_io*)arg;
    t_io_manager* io_manager = dispositivo->io_manager; 

    while (1) {
        uint8_t header;
        t_buffer* buffer_respuesta;
        paquete_recibir(dispositivo->socket, &header, &buffer_respuesta);
        if (header == HEADER_fin_io) {
            uint32_t pid_finalizado;
            buffer_read(buffer_respuesta, &pid_finalizado, sizeof(uint32_t));
            
            log_info(logger, "##PID %d. Recibio FIN_IO del dispositivo '%s'", pid_finalizado, dispositivo->nombre);
            
            finalizar_io(io_manager, pid_finalizado, dispositivo->nombre);
        } else {
            log_warning(logger, "Dispositivo '%s' envió un header inesperado: %d", dispositivo->nombre, header);
        }
        buffer_destroy(buffer_respuesta);
    }
    return NULL;
}