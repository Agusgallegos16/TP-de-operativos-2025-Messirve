#include "interrupciones.h"

bool chequear_interrupcion() {
    t_msg_interrupt msg; // Variable para recibir el mensaje completo.

    // Intentamos leer el mensaje completo (5 bytes) de forma NO BLOQUEANTE.
    ssize_t bytes_recibidos = recv(sockets.kernel_interrupt, &msg, sizeof(t_msg_interrupt), MSG_DONTWAIT);

    if (bytes_recibidos == sizeof(t_msg_interrupt)) {
        // --- CASO IDEAL: Se leyeron exactamente los 5 bytes del mensaje. ---
        if (msg.header == HEADER_interrupcion) {
            // Ahora SÍ podemos confiar en el contenido de msg.pid.
            log_debug(logger, "## Llega interrupción del Kernel para desalojar PID: %u", msg.pid);
            return true; // Hay una interrupción válida.
        } else {
            log_error(logger, "Se recibió un mensaje con header incorrecto: %d. Descartando.", msg.header);
            return false;
        }
    }

    if (bytes_recibidos > 0) {
        // --- CASO DE ERROR: Lectura parcial ---
        // Se leyeron algunos bytes, pero no el mensaje completo. El stream está desincronizado.
        log_error(logger, "Se recibió un mensaje de interrupción incompleto (%zd bytes). Descartando.", bytes_recibidos);
        // No podemos confiar en el contenido de 'msg'.
        return false;
    }

    // --- CASO NORMAL (bytes_recibidos <= 0) ---
    if (bytes_recibidos < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
        // Error real en el socket.
        log_error(logger, "Error en recv() de interrupción: %s", strerror(errno));
        // Considerar finalizar la CPU aquí.
    }
    // Si errno es EAGAIN/EWOULDBLOCK, o si bytes_recibidos es 0 (desconexión),
    // simplemente no hay interrupción que procesar ahora.
    return false;
}


void desalojar_proceso(t_pcb* pcb) {
    
    log_info(logger, "Desalojando proceso PID %d", pcb->pid);

    // 1. Limpiar TLB del proceso
    tlb_desalojar_proceso();
    log_trace(logger,"Desalojado de TLB");

    // 2. Escribir en memoria las páginas modificadas de la cache y limpiarlas
    cache_desalojar_proceso();
    log_trace(logger,"Desalojado de CACHE");

    // 3. Enviar PCB actualizada al Kernel
    enviar_pcb(pcb);
    log_trace(logger,"PCB enviado a kernel");
}


// ====== Funciones Auxiliares ======

void enviar_pcb(t_pcb* pcb){
    
    if(pcb == NULL){
        log_trace(logger,"LLego pcb null");
        return;
    }
    t_buffer* buffer = serializar_pcb(pcb);
    paquete_crear_y_enviar(sockets.kernel_dispatch, HEADER_interrupcion_desalojar, buffer);
    buffer_destroy(buffer);
}
