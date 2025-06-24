#include "atender_modulos.h"

//atender cpu

void iniciar_hilo_atender_cpu(t_planificadores* planificador, t_io_manager* io_manager){
t_contexto_syscall* contexto = malloc(sizeof(t_contexto_syscall));
contexto->planificadores = planificador;
contexto->io_manager = io_manager;
pthread_t hilo_atencion_cpu;
pthread_create(&hilo_atencion_cpu, NULL, atender_conexion_cpu, NULL);
pthread_detach(hilo_atencion_cpu);
}

void* atender_conexion_cpu(void* arg){
    t_contexto_syscall* contexto = (t_contexto_syscall*) arg;
    t_planificadores* planificador = contexto->planificadores;
    t_io_manager* io_manager = contexto->io_manager;
    t_pcb* pcb = contexto->pcb;

    while(1){
        uint8_t header;
        t_buffer* buffer = buffer_create();
        paquete_recibir(socket_dispatch, header, &buffer); // me falta esto, preguntarle a mica

        switch(header){
            case HEADER_instruccion_INIT_PROC: {
                t_syscall_init_proc datos;
                buffer_read(buffer, &datos, sizeof(t_syscall_init_proc));
                manejar_init_proc(datos->path, datos->tamanio, pcb->pid);
                break;
            }
            case HEADER_instruccion_EXIT: {
                manejar_syscall_exit(planificador, io_manager, pcb)
            }
            case HEADER_instruccion_IO: {
                t_syscall_io datos;
                buffer_read(buffer, &datos, sizeof(t_syscall_io));
                manejar_IO(planificador, pcb, datos->nombre_dispositivo, datos->tiempo_bloqueo);
                break;
            }
            default:
                log_error(logger, "Syscall desconocida: %d", header);
                break;
        }
        buffer_destroy(buffer);
    }
    free(contexto);
    return NULL;
}
