#include "interrupciones.h"

bool chequear_interrupcion() {
    uint8_t header;
    // no uso funciones de buffer para usar el flag msg_dontwait
    int resultado = recv(sockets.kernel_interrupt, &header, sizeof(header), MSG_DONTWAIT);

    if (resultado < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            log_debug(logger, "No se recibio ninguna interrupcion\n");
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

    if (resultado > 0){
        stream_recv_header(sockets.kernel_interrupt, &header);
        if (header == HEADER_interrupcion) {
            log_info(logger,"## Llega interrupción al puerto Interrupt");
            return true;
        }else{
            log_error(logger, "Llego un header incorrecto a Check Interrupt");
        }
    }
    
    return false;
}


void desalojar_proceso(t_pcb* pcb) {
    
    log_info(logger, "Desalojando proceso PID %d", pcb->pid);

    // 1. Limpiar TLB del proceso
    tlb_desalojar_proceso();

    // 2. Escribir en memoria las páginas modificadas de la cache y limpiarlas
    // cache_desalojar_proceso(pcb->pid);

    // 3. Enviar PCB actualizada al Kernel
    enviar_pcb(pcb);
}


// ====== Funciones Auxiliares ======

void enviar_pcb(t_pcb* pcb){
    
    t_buffer* buffer = serializar_pcb(pcb);
    paquete_crear_y_enviar(sockets.kernel_dispatch, HEADER_interrupcion_desalojar, buffer->stream);
    buffer_destroy(buffer);
}
