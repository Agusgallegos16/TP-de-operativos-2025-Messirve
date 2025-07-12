#include "mmu.h"

int mmu_calcular_direccion(int dir_logica, int pid, int nro_pagina){

    t_buffer* pedido = buffer_create();
    buffer_add(pedido,&pid,sizeof(int));
    paquete_crear_y_enviar(sockets.memoria, HEADER_solicitud_tabla_raiz, pedido);

    // Recibir la respuesta
    uint8_t headerRespuesta;
    stream_recv_header(sockets.memoria, &headerRespuesta);
    t_buffer *respuesta = buffer_create();
    stream_recv_buffer(sockets.memoria, respuesta);
    
    // Guardar la Tabla Raiz para empezar la traduccion
    t_tabla* tablaRaiz = malloc (respuesta->size);
    buffer_read(respuesta, tablaRaiz, respuesta->size);


    t_tabla* actual = tablaRaiz;
    for(int nivel=1; nivel< paginacion.cant_niveles; nivel++){

        int entrada_nivel_x  = (nro_pagina / potencia(paginacion.cant_entradas, paginacion.cant_niveles - nivel)) % paginacion.cant_entradas;
        actual = actual->subtablas[entrada_nivel_x];

        t_buffer* pedido = buffer_create();
        buffer_add(pedido,actual,sizeof(t_tabla*));
        paquete_crear_y_enviar(sockets.memoria, HEADER_solicitud_tabla, pedido);

        // Esperar la respuesta
        uint8_t headerPedido;
        stream_recv_header(sockets.memoria, &headerPedido);
        
        if(headerPedido == HEADER_OK ){
            t_buffer *respuesta = buffer_create();
            stream_recv_buffer(sockets.memoria, respuesta);
            buffer_read(respuesta, actual, respuesta->size);
        }
    }

    return actual->entradas->frame;
}



// ====== AUXILIARES ======

unsigned long long potencia(unsigned base, unsigned exp) { 
    unsigned long long resultado = 1;
    for (unsigned i = 0; i < exp; i++) {
        resultado *= base;
    }
    return resultado;
}
