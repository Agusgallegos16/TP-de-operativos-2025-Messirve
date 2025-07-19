#include "syscalls.h"

//syscalls con cpu
<<<<<<< HEAD
// borre char* archivo_pseudocodigo,
void manejar_init_proc(int tamanio, uint32_t pid, t_planificadores* planificador){
    t_pcb* pcb = crear_pcb(pid++, tamanio);
=======

void manejar_init_proc(char* archivo_pseudocodigo, int tamanio, t_planificadores* planificador){
    uint32_t nuevo_pid = obtener_siguiente_pid();
    t_pcb* pcb = crear_pcb(nuevo_pid, archivo_pseudocodigo, tamanio);
>>>>>>> e9c9325fdbef6db8fc72212951bcd055ec614c62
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
    log_info(logger, "## (%d) - EXIT completado", pcb->pid);
} 

void registrar_metricas_finales(t_pcb* pcb){
    pthread_mutex_lock(&pcb->mutex_pcb);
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
    pthread_mutex_unlock(&pcb->mutex_pcb);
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
    if (pcb == NULL || io_manager == NULL || pcb->dispositivo_io == NULL) 
        return;
    pthread_mutex_lock(&io_manager->mutex);
    t_queue* cola_del_dispositivo = dictionary_get(io_manager->colas_de_espera, pcb->dispositivo_io);
    if (cola_del_dispositivo) {
        remover_pcb_de_cola(cola_del_dispositivo, pcb);
        log_info(logger, "## (%d) - Removido de la cola de espera de %s", pcb->pid, pcb->dispositivo_io);
    }
    //Buscar en todos los dispositivos
    for(int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp = list_get(io_manager->dispositivos, i);
        pthread_mutex_lock(&disp->mutex);
        //Verificar si es el proceso actual del dispositivo
        if(disp->pid_proceso_actual == pcb->pid) {
            disp->pid_proceso_actual = -1;
            disp->disponible = true;
            log_info(logger, "## (%d) - Liberando IO activa en %s", pcb->pid, disp->nombre);
            intentar_despachar_io(io_manager, disp->nombre);
        }
        pthread_mutex_unlock(&disp->mutex);
    }
    //Liberar memoria del nombre del dispositivo
    free(pcb->dispositivo_io);
    pcb->dispositivo_io = NULL;
    pthread_mutex_unlock(&io_manager->mutex);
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
    if (!dictionary_has_key(io_manager->colas_de_espera, nombre_dispositivo)){
        pthread_mutex_unlock(&io_manager->mutex);
        log_error(logger, "IO no encontrada: %s. PID %d pasa a EXIT", nombre_dispositivo, pcb->pid);
        manejar_syscall_exit(planificador, io_manager, pcb);
        return;
    }

    t_queue* cola_espera = dictionary_get(io_manager->colas_de_espera, nombre_dispositivo);
    queue_push(cola_espera, pcb);
    log_info(logger, "## PID: (%d) encolado en la cola de espera de '%s'", pcb->pid, nombre_dispositivo);
    
    intentar_despachar_io(io_manager, nombre_dispositivo);
    
    pthread_mutex_unlock(&io_manager->mutex);
}


void finalizar_io (t_io_manager* io_manager, int pid, char* nombre_dispositivo){
    if(io_manager == NULL || nombre_dispositivo == NULL) {
        log_error(logger, "Error: Parámetros inválidos en finalizar_io");
        return;
    }
    // Buscar PCB que terminó su I/O
    t_pcb* pcb_que_termino = buscar_pcb_global(io_manager->planificador, io_manager, pid);
    if(pcb_que_termino == NULL) {
        log_warning(logger, "No se encontró el PCB con PID %d al finalizar IO en %s", pid, nombre_dispositivo);
        return;
    }
    // Buscar dispositivo
    pthread_mutex_lock(&io_manager->mutex);
    t_dispositivo_io* disp = buscar_dispositivo(io_manager, nombre_dispositivo);
    if(disp == NULL){
        pthread_mutex_unlock(&io_manager->mutex);
        log_error(logger, "Dispositivo %s no encontrado al finalizar IO", nombre_dispositivo);
        return;
    }
    pthread_mutex_lock(&disp->mutex);
    //liberar dispositivo
    disp->disponible = true;
    disp->pid_proceso_actual = -1;
    log_info(logger, "## (%d) - Finalizó IO en %s. Dispositivo liberado.", pid, nombre_dispositivo);
    //reubicar proceso que termino
    if(pcb_que_termino->estado == SUSP_BLOCKED){ //si esta suspendido -> SUSP_READY
        actualizar_metricas_pcb(pcb_que_termino, SUSP_READY);
        pthread_mutex_lock(&io_manager->planificador->mutex_susp);
        queue_push(io_manager->planificador->cola_susp_ready, pcb_que_termino);
        pthread_mutex_unlock(&io_manager->planificador->mutex_susp);
    }else{
        mover_a_ready(io_manager->planificador, pcb_que_termino);
    }
    //Verificar si hay más procesos esperando por este dispositivo
    intentar_despachar_io(io_manager, nombre_dispositivo);

    pthread_mutex_unlock(&disp->mutex);
    pthread_mutex_unlock(&io_manager->mutex);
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
    disp->pid_proceso_actual = -1;
    disp->io_manager = io_manager;
    pthread_mutex_init(&disp->mutex, NULL);

    list_add(io_manager->dispositivos, disp);
    log_info(logger, "Dispositivo I/O '%s' registrado con éxito en socket %d.", nombre_dispositivo, socket_dispositivo);
    
    if(!dictionary_has_key(io_manager->colas_de_espera, nombre_dispositivo)) {
        t_queue* nueva_cola = queue_create();
        dictionary_put(io_manager->colas_de_espera, nombre_dispositivo, nueva_cola);
        log_info(logger, "Creada nueva cola de espera para dispositivos tipo '%s'", nombre_dispositivo);
    }

    pthread_t hilo_oyente;
    pthread_create(&hilo_oyente, NULL, hilo_escuchar_dispositivo_io, (void*)disp);
    pthread_detach(hilo_oyente);
    
    log_info(logger, "Verificando si hay procesos en espera para el nuevo dispositivo '%s'", nombre_dispositivo);
    intentar_despachar_io(io_manager, nombre_dispositivo);

    pthread_mutex_unlock(&io_manager->mutex);
}

void intentar_despachar_io(t_io_manager* io_manager, char* nombre_dispositivo) {
    // Esta función asume que el mutex de io_manager ya fue tomado por la función que la llama.
    // 1. Buscar una instancia de dispositivo que esté LIBRE y tenga el nombre correcto.
    t_dispositivo_io* dispositivo_libre = NULL;
    for (int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp_iter = list_get(io_manager->dispositivos, i);
        pthread_mutex_lock(&disp_iter->mutex);
        if (strcmp(disp_iter->nombre, nombre_dispositivo) == 0 && disp_iter->disponible) {
            dispositivo_libre = disp_iter;
            break; 
        }
        pthread_mutex_unlock(&disp_iter->mutex); // Si no es el que buscamos, lo liberamos.
    }
    // 2. Si encontramos un dispositivo libre, vemos si hay procesos esperando.
    if (dispositivo_libre != NULL) {
        // Obtenemos la cola de espera para este TIPO de dispositivo
        t_queue* cola_espera = dictionary_get(io_manager->colas_de_espera, nombre_dispositivo);

        if (!queue_is_empty(cola_espera)) {
            t_pcb* pcb_a_despachar = queue_pop(cola_espera);
            // 3. Ocupamos el dispositivo y le enviamos la petición
            dispositivo_libre->disponible = false;
            dispositivo_libre->pid_proceso_actual = pcb_a_despachar->pid;

            t_buffer* buffer = buffer_create();
            buffer_add(buffer, &pcb_a_despachar->pid, sizeof(uint32_t));
            buffer_add(buffer, &pcb_a_despachar->tiempo_bloqueo_io, sizeof(uint32_t));
            
            paquete_crear_y_enviar(dispositivo_libre->socket, HEADER_tiempo_io, buffer);
            buffer_destroy(buffer);

            log_info(logger, "## PID %d despachado a la instancia de IO '%s' (socket %d)", pcb_a_despachar->pid, dispositivo_libre->nombre, dispositivo_libre->socket);
        }
        
        pthread_mutex_unlock(&dispositivo_libre->mutex);
    }
}

void* hilo_escuchar_dispositivo_io(void* arg){
    t_dispositivo_io* dispositivo = (t_dispositivo_io*)arg;
    t_io_manager* io_manager = dispositivo->io_manager; 

    while (1) {
        uint8_t header;
        t_buffer* buffer_respuesta;
        //en caso de desconexion
        if(paquete_recibir(dispositivo->socket, &header, &buffer_respuesta) <= 0) {
            log_error(logger, "Se perdió la conexión con el dispositivo '%s'. Finalizando procesos asociados.", dispositivo->nombre);
            manejar_desconexion_io(dispositivo->io_manager, dispositivo);
            break;
        }
        if(header == HEADER_fin_io){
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

void manejar_desconexion_io(t_io_manager* io_manager, t_dispositivo_io* dispositivo_desconectado){
    pthread_mutex_lock(&io_manager->mutex);
    pthread_mutex_lock(&dispositivo_desconectado->mutex);
    // Finalizar el proceso que estaba en ejecución
    if (dispositivo_desconectado->pid_proceso_actual != -1) {
        t_pcb* pcb_ejecutando = buscar_pcb_global(io_manager->planificador, io_manager, dispositivo_desconectado->pid_proceso_actual);
        if(pcb_ejecutando){
            log_warning(logger, "## Desconexión de IO '%s'. PID %d pasa a EXIT.", dispositivo_desconectado->nombre, pcb_ejecutando->pid);
            manejar_syscall_exit(io_manager->planificador, io_manager, pcb_ejecutando);
        }
    }
    // Finalizar todos los procesos en la cola de espera de ese dispositivo
    t_queue* cola_afectada = dictionary_get(io_manager->colas_de_espera, dispositivo_desconectado->nombre);
    while (!queue_is_empty(cola_afectada)){
        t_pcb* pcb_esperando = queue_pop(cola_afectada);
        log_warning(logger, "## Desconexión de IO '%s'. PID %d (en espera) pasa a EXIT.", dispositivo_desconectado->nombre, pcb_esperando->pid);
        manejar_syscall_exit(io_manager->planificador, io_manager, pcb_esperando);
    } 
    // Quitar el dispositivo de la lista de dispositivos del Kernel
    int indice_a_remover = -1;
    for(int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp_en_lista = list_get(io_manager->dispositivos, i);
        if (disp_en_lista == dispositivo_desconectado){
            indice_a_remover = i;
            break;
        }
    }
    if(indice_a_remover != -1){
        t_dispositivo_io* disp_removido = list_remove(io_manager->dispositivos, indice_a_remover);
        log_info(logger, "Dispositivo '%s' eliminado del sistema.", disp_removido->nombre);
        destruir_dispositivo_io(disp_removido);
    }
    pthread_mutex_unlock(&io_manager->mutex);
}

void destruir_dispositivo_io(void* elemento){
    t_dispositivo_io* dispositivo = (t_dispositivo_io*)elemento;
    if (dispositivo == NULL) return;
    close(dispositivo->socket);
    free(dispositivo->nombre);
    pthread_mutex_destroy(&dispositivo->mutex);
    free(dispositivo);
}