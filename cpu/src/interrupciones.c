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


void desalojar_proceso(t_pcb* pcb, int socket_kernel, int socket_memoria,t_log* logger) {
    log_info(logger, "Desalojando proceso PID %d", pcb->pid);

    // 1. Limpiar TLB del proceso
    limpiar_tlb_de_proceso(pcb->pid, logger);

    // 2. Escribir en memoria las páginas modificadas de la cache y limpiarlas
    escribir_y_liberar_cache_de_proceso(pcb->pid, socket_memoria, logger);

    // 3. Enviar PCB actualizada al Kernel (tambien deberia contener motivo de la interrupcion)
    enviar_pcb(pcb, socket_kernel, logger);
}


// ====== Funciones Auxiliares ======


void limpiar_tlb_de_proceso(int pid,t_log* logger) {
    // for (int i = 0; i < tlb_entradas; i++) {
    //     if (tlb[i].pid == pid) {
    //         tlb[i].pid = -1;
    //         tlb[i].numero_pagina = -1;
    //         tlb[i].marco = -1;
    //         tlb[i].timestamp = 0;
    //     }
    // }
    // log_info(logger, "Se eliminaron las entradas de la TLB del proceso %d", pid);
}

void escribir_y_liberar_cache_de_proceso(int pid, int socket_memoria, t_log* logger) {
    // for (int i = 0; i < cache_entradas; i++) {

    //     if (cache[i].pid == pid && cache[i].modificada) {
        
    //         // Armar dirección física
    //         uint32_t marco = cache[i].marco;
    //         uint32_t desplazamiento = 0;    // tiene que ser 0?
    //         uint32_t pagina = cache[i].numero_pagina;
    //         void* info = cache[i].contenido;

    //         // Enviar contenido actualizado a Memoria
    //         enviar_escritura_a_memoria(socket_memoria, marco, desplazamiento, info, tamanio_pagina);

    //         log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", pid, pagina, marco);
    //     }

    //     if (cache[i].pid == pid) {
    //         // Limpiar la entrada de caché
    //         cache[i].pid = -1;
    //         cache[i].numero_pagina = -1;
    //         cache[i].marco = -1;
    //         cache[i].modificada = false;
    //         cache[i].uso = false;

    //         // Liberar memoria si hay contenido
    //         if (cache[i].contenido != NULL) {
    //             free(cache[i].contenido);
    //             cache[i].contenido = NULL;
    //         }
    //     }
    // }

    // log_info(logger, "Se eliminaron las entradas de la caché del proceso %d", pid);
}


void enviar_escritura_a_memoria(int socket, uint32_t marco, uint32_t offset, void* contenido, uint32_t size) {
    // // Arma un buffer con la dirección física y el contenido
    // t_buffer* buffer = crear_buffer();
    // buffer_add(buffer, &marco, sizeof(uint32_t));
    // buffer_add(buffer, &offset, sizeof(uint32_t));
    // buffer_add(buffer, contenido, size);

    // // Envía el paquete con HEADER_WRITE
    // paquete_crear_y_enviar(socket, HEADER_escribir_cache, buffer);

    // eliminar_buffer(buffer);
}


void enviar_pcb(t_pcb* pcb, int socket_kernel, t_log* logger){
    
    t_buffer* buffer = serializar_pcb(pcb);

    paquete_crear_y_enviar(socket_kernel, HEADER_pcb, buffer->stream);
}
