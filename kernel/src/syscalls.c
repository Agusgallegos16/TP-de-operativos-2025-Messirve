/*
#include <syscalls.h>

extern int proximo_pid;
extern t_log* logger;

//syscalls con cpu
void manejar_init_proc(char* archivo_pseudocodigo, int tamanio){
    t_pcb* pcb = crear_pcb(proximo_pid++);
    pcb->tamanio = tamanio;
    pcb->path_pseudocodigo = strdup(archivo_pseudocodigo); //no se si es necesario para mas adelante tener el path, por las dudas lo guardo
    mover_a_new(pcb);
    
}

void manejar_syscall_exit(); //para implementar es necesario tenes todo el planificador de procesos

//syscalls con memoria

void manejar_dump_memory(t_pcb* pcb, int socket_memoria){
    //verifica que el proceso este en EXECUTE
    if(pcb->estado != EXECUTE){
        log_error(logger, "## PID: %d - Error: DUMP_MEMORY solo se salla desde EXEC", pcb->pid);
        return;
    }

    //envia la solicitud a memoria
    t_buffer* buffer = buffer_create();
    buffer_pack(buffer, &(pcb->pid), sizeof(uint32_t));
    enviar_mensaje(socket_memoria, OP_DUMP_MEMORY, buffer); //esto hoy que adaptarlo a nuestro codigo
    
    //bloquea el proceso
    mover_a_bloqued(pcb); //todavia no implementada
    log_info(logger, "## PID: %d - BLOQUEADO (Esperando dump)", pcb->pid);

    //espera la respuesta de memoria, si no da error, pasa a ready sino a exit
    uint8_t resultado;
    recv(socket_memoria, &resultado, sizeof(uint8_t), 0);
    if (resultado == 0){
        log_info(logger, "## PID: %d - Dump completado con exito. Estado: READY", pcb->pid);
        mover_a_ready(pcb);
    }else{
        log_error(logger, "## PID: %d - Fallo en el dump - Esatdo: EXIT", pcb->pid);
        mover_a_exit(pcb);//hay que implementar
    }
};

//syscalls con IO

void manejar_IO(2 parametros);
*/

