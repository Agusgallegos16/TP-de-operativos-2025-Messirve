#include "mmu.h"

int mmu_calcular_direccion(uint32_t dir_logica, uint32_t pid, uint32_t nro_pagina){

    t_buffer* pedido = buffer_create();
    buffer_add(pedido,&pid,sizeof(uint32_t));
    buffer_add(pedido,&nro_pagina, sizeof(uint32_t));
    paquete_crear_y_enviar(sockets.memoria, HEADER_solicitud_marco, pedido);

    // Recibir el marco
    uint8_t headerRespuesta;
    stream_recv_header(sockets.memoria, &headerRespuesta);
    t_buffer *respuesta = buffer_create();
    
    if(headerRespuesta != HEADER_OK){
        // log_error(logger,"Fallo en MMU al traducir una direccion");
        return -1;
    }
    
    stream_recv_buffer(sockets.memoria, respuesta);
    int marco;
    buffer_read(respuesta,&marco,sizeof(int));
    log_info(logger,"PID: %u - OBTENER MARCO - Página: %u - Marco: %u", pid, nro_pagina, marco);

    buffer_destroy(pedido);
    buffer_destroy(respuesta);
    return marco;
}
