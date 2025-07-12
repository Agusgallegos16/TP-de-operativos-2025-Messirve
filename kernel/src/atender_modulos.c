#include "atender_modulos.h"

//atender cpu

void iniciar_hilo_atender_cpu(t_planificadores* planificador, t_io_manager* io_manager){
    t_contexto_syscall* contexto = malloc(sizeof(t_contexto_syscall));
    contexto->planificadores = planificador;
    contexto->io_manager = io_manager;
    pthread_t hilo_atencion_cpu;
    pthread_create(&hilo_atencion_cpu, NULL, atender_conexion_cpu, contexto);
    pthread_detach(hilo_atencion_cpu);
}

void inciar_hilo_recibir_respuestas_cpu(t_planificadores* planificador){
    pthread_t hilo_recibir_respuesta_cpu;
    pthread_create(&hilo_recibir_respuesta_cpu, NULL, recibir_respuestas_cpu, planificador);
    pthread_detach(hilo_recibir_respuesta_cpu);
}

void* atender_conexion_cpu(void* arg){
    t_contexto_syscall* contexto = (t_contexto_syscall*) arg;
    t_planificadores* planificador = contexto->planificadores;
    t_io_manager* io_manager = contexto->io_manager;
    uint32_t pid;

    while(1){
        uint8_t header;
        t_buffer* buffer = buffer_create();
        paquete_recibir(sockets.cpu_dispatch, &header, &buffer);

        switch(header){
            case HEADER_instruccion_INIT_PROC:{
                t_syscall_init_proc datos;
                buffer_read(buffer, &datos, sizeof(t_syscall_init_proc));
                t_pcb* pcb = buscar_pcb_por_pid(planificador, datos.pid);
                pcb->programCounter = datos.pc;
                manejar_init_proc(datos.path, datos.tamanio, pcb->pid);
                break;
            }
            case HEADER_instruccion_EXIT: {
                t_syscall_exit datos;
                buffer_read(buffer, &pid, sizeof(t_syscall_exit));
                t_pcb* pcb = buscar_pcb_por_pid(planificador, datos.pid);
                pcb->programCounter = datos.pc;
                manejar_syscall_exit(planificador, io_manager, pcb);
                break;
            }
            case HEADER_instruccion_IO: {
                t_syscall_io datos;
                buffer_read(buffer, &datos, sizeof(t_syscall_io));
                t_pcb* pcb = buscar_pcb_por_pid(planificador, datos.pid);
                pcb->programCounter = datos.pc;
                manejar_IO(planificador, pcb, datos.nombre_dispositivo, datos.tiempo_bloqueo);
                break;
            }
            case HEADER_instruccion_DUMP_MEMORY: {
                t_syscall_exit datos;
                buffer_read(buffer, &datos, sizeof(t_syscall_exit));
                t_pcb* pcb = buscar_pcb_por_pid(planificador, datos.pid);
                pcb->programCounter = datos.pc;
                int socket_memoria = conectar_a_memoria(config_kernel, logger);
                manejar_dump_memory(planificador, io_manager, pcb, socket_memoria);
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

void* recibir_respuestas_cpu(void* arg) {
    t_planificadores* planificador = (t_planificadores*) arg;
    while (1) {
        uint8_t header = stream_recv_header(sockets.cpu_interrupt, &header);
        t_buffer* buffer = buffer_create();
        stream_recv_buffer(sockets.cpu_interrupt, buffer);
        switch (header) {
            case HEADER_interrupcion_desalojar: {
                uint32_t pid;
                buffer_read(buffer, &pid, sizeof(uint32_t));
                t_pcb* pcb = buscar_pcb_por_pid(planificador, pid);
                mover_a_ready(planificador, pcb);
                break;
            }
            default:
                log_warning(logger, "Header desconocido desde CPU: %d", header);
                break;
        }
        buffer_destroy(buffer);
    }
    return NULL;
}