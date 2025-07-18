#include "mmu.h"

int mmu_calcular_direccion(int dir_logica, int pid, int nro_pagina){

    t_buffer* pedido = buffer_create();
    buffer_add(pedido,&pid,sizeof(int));
    buffer_add(pedido,&nro_pagina, sizeof(int));
    paquete_crear_y_enviar(sockets.memoria, HEADER_solicitud_marco, pedido);

    // Recibir el marco
    uint8_t headerRespuesta;
    stream_recv_header(sockets.memoria, &headerRespuesta);
    t_buffer *respuesta = buffer_create();
    
    if(headerRespuesta != HEADER_OK){
        log_error(logger,"Fallo en MMU al traducir una direccion");
    }
    stream_recv_buffer(sockets.memoria, respuesta);
    int marco;
    buffer_read(respuesta,&marco,sizeof(int));
    
    return marco;
}
