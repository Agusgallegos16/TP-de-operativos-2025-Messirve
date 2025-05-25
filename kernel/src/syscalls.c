#include <syscalls.h>

extern int proximo_pid;
extern t_log* logger;

//syscalls con cpu

void manejar_init_proc(char* archivo_pseudocodigo, int tamanio){
    t_planificadores* planificador = incializar_planificadores();
    t_pcb* pcb = crear_pcb(proximo_pid++, archivo_pseudocodigo, tamanio);
    mover_a_new(planificador, pcb);
}

void manejar_syscall_exit(); //para implementar es necesario tenes todo el planificador de procesos

//syscalls con memoria
/*
void manejar_dump_memory(t_pcb* pcb, int socket_memoria){
    t_planificadores* planificador;
    //verifica que el proceso este en EXECUTE
    if(pcb->estado != EXECUTE){
        log_error(logger, "## PID: %d - Error: DUMP_MEMORY solo se salla desde EXEC", pcb->pid);
        return;
    }
    //envia la solicitud a memoria
    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &(pcb->pid), sizeof(uint32_t));
    paquete_crear_y_enviar(socket_memoria, HEADER_dump_memoria, buffer); //esto hoy que adaptarlo a nuestro codigo
    
    //bloquea el proceso
    mover_a_bloqued(planificador, pcb, ); //todavia no implementada
    log_info(logger, "## PID: %d - BLOQUEADO (Esperando dump)", pcb->pid);

    //espera la respuesta de memoria, si no da error, pasa a ready sino a exit
    uint8_t resultado;
    recv(socket_memoria, &resultado, sizeof(uint8_t), 0);
    if (resultado == 0){
        log_info(logger, "## PID: %d - Dump completado con exito. Estado: READY", pcb->pid);
        mover_a_ready(planificador, pcb);
    }else{
        log_error(logger, "## PID: %d - Fallo en el dump - Esatdo: EXIT", pcb->pid);
        mover_a_exit(planificador, pcb);//hay que implementar
    }
};
*/

//syscalls con IO

void manejar_IO(t_planificadores* planificador, t_pcb* pcb, char* nombre_dispositivo, uint32_t tiempo_ms){
    t_io_manager* io_manager = iniciar_io_manager(planificador);
    t_dispositivo_io* dispositivo = buscar_dispositivo(io_manager, nombre_dispositivo);
    mover_a_bloqued(planificador, pcb, nombre_dispositivo); 
    //envia la solicitud a IO
    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &(pcb->pid), sizeof(int32_t));
    buffer_add(buffer, &tiempo_ms, sizeof(uint32_t));
    paquete_crear_y_enviar(dispositivo->socket, HEADER_tiempo_io, buffer);
    //verifica que haya podido ser enviado
    pthread_mutex_lock(&dispositivo->mutex);
    if(send(dispositivo->socket, buffer->stream, buffer->size, 0) <= 0) {
        log_error(logger, "## PID: %d - Error al enviar a IO %s", pcb->pid, nombre_dispositivo);
        // Recuperación: volver a READY
        mover_a_ready(planificador, pcb);
    }else{
        log_info(logger, "## PID: %d - Bloqueado por IO: %s", pcb->pid, nombre_dispositivo);
    }
    pthread_mutex_unlock(&dispositivo->mutex);
    buffer_destroy(buffer);
}

t_io_manager* iniciar_io_manager(t_planificadores* planificador){
    t_io_manager* io_manager = malloc(sizeof(t_io_manager));
    io_manager->dispositivos = list_create();
    pthread_mutex_init(&io_manager->mutex, NULL);
    io_manager->planificador = planificador;
    return io_manager;
}

void finalizar_io (t_io_manager* io_manager, int pid, char* nombre_dispositivo){
    pthread_mutex_lock(&io_manager->mutex);
     // Buscar dispositivo
    t_dispositivo_io* disp = buscar_dispositivo(io_manager, nombre_dispositivo);
    if(disp == NULL) {
        pthread_mutex_unlock(&io_manager->mutex);
        log_error(logger, "Dispositivo %s no encontrado al finalizar IO", nombre_dispositivo);
        return;
    }
    // Busca PCB en la cola de bloqueados
    t_pcb* pcb = NULL;
    for(int i = 0; i < list_size(disp->cola_bloqueados); i++) {
        t_pcb* p = list_get(disp->cola_bloqueados, i);
        if(p->pid == pid) {
            pcb = p;
            list_remove(disp->cola_bloqueados, i);
            break;
        }
    }
    if(pcb == NULL) {
        pthread_mutex_unlock(&io_manager->mutex);
        log_warning(logger, "PID %d no encontrado en dispositivo %s", pid, nombre_dispositivo);
        return;
    }
    //liberar dispositivo
    disp->disponible = true;
    pthread_mutex_unlock(&io_manager->mutex);

    mover_a_ready(io_manager->planificador, pcb);
}

t_dispositivo_io* buscar_dispositivo(t_io_manager* io_manager, char* nombre) {
    for(int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp = list_get(io_manager->dispositivos, i);
        if(strcmp(disp->nombre, nombre) == 0) {
            return disp;
        }
    }
    return NULL;
}