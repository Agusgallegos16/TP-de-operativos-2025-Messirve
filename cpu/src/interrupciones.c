#include "interrupciones.h"

bool chequear_interrupcion(int socket_interrupt, t_log* logger) {
    uint8_t header;
    // no uso funciones de buffer para usar el flag msg_dontwait
    int resultado = recv(socket_interrupt, &header, sizeof(header), MSG_DONTWAIT);

    if (resultado < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // No hay interrupción
            return false;
        } else {
            log_error(logger, "Error al chequear interrupciones: %s", strerror(errno));
            return false;
        }
    }

    if (resultado == 0) {
        log_warning(logger, "El socket de interrupciones fue cerrado");
        return false;
    }

    if (header == HEADER_interrupcion) {
        log_info(logger,"Llega interrupción al puerto Interrupt");
        return true;
    }

    return false;
}


void desalojar_proceso(t_pcb* pcb, t_log* logger) {
    
    log_info(logger, "Desalojando proceso PID %d", pcb->pid);

    // 1. Limpiar TLB del proceso
    tlb_desalojar_proceso();

    // 2. Escribir en memoria las páginas modificadas de la cache y limpiarlas
    cache_desalojar_proceso(pcb->pid);

    // 3. Enviar PCB actualizada al Kernel (tambien deberia contener motivo de la interrupcion)
    enviar_pcb(pcb,logger);
}

// ====== Funciones Auxiliares ======

void enviar_pcb(t_pcb* pcb, t_log* logger){
    
    t_buffer* buffer = serializar_pcb(pcb);
    paquete_crear_y_enviar(sockets.kernel_interrupt, HEADER_interrupcion_desalojar, buffer->stream);
    buffer_destroy(buffer);
}
