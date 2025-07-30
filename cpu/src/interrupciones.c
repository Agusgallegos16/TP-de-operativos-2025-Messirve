#include "interrupciones.h"

bool chequear_interrupcion(bool terminarEjecucion) {

    if(terminarEjecucion){

        log_trace(logger,"Se desalojo el proceso en Syscall");
        return false;
    }

    uint8_t header_recibido;

    ssize_t bytes_recibidos = recv(sockets.kernel_interrupt, &header_recibido, sizeof(uint8_t), MSG_DONTWAIT);

    if (bytes_recibidos == sizeof(uint8_t)) {
        // --- CASO 1: Se leyó 1 byte ---
        if (header_recibido == HEADER_interrupcion) {
            // ¡Interrupción válida!
            log_info(logger, "## Llega interrupción del Kernel.");
            return true;
        } else {
            // ¡Se encontró un byte fantasma/incorrecto!
            // log_warning(logger, "Se recibió un byte de interrupción con header incorrecto: %d. Drenando el socket.", header_recibido);

            // <-- INICIO DE LA CORRECCIÓN: LÓGICA DE DRENAJE -->
            // Limpiamos CUALQUIER otro dato residual que pueda haber en el socket.
            uint8_t buffer_descarte[64];
            while (recv(sockets.kernel_interrupt, buffer_descarte, sizeof(buffer_descarte), MSG_DONTWAIT) > 0) {
                // Este bucle se ejecuta mientras recv siga leyendo datos con éxito.
            }
            // Al salir, el socket está garantizado de estar vacío y listo para la próxima vez.
            // <-- FIN DE LA CORRECCIÓN -->

            return false;
        }
    }

    if (bytes_recibidos < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
        // --- CASO 2: Error de socket real ---
        log_error(logger, "Error en recv() de interrupción: %s", strerror(errno));
    }
    
    // Si bytes_recibidos es 0 (desconexión) o -1 con EAGAIN, no hay interrupción.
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
