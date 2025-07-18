#include "conexiones.h"

void* atender_cpu_memoria(void* socket_cliente_ptr){


    int socket_cliente = *(int*)socket_cliente_ptr;
    free(socket_cliente_ptr);

    while(1){

        uint8_t header = 0;
        t_buffer* buffer;
        int paquete = paquete_recibir(socket_cliente, &header, &buffer);
        if (paquete == 0) {
            log_info(logger_memoria, "el cliente se desconecto");
            break; 
        } 
        if (header == HEADER_solicitud_pagina) { 
            


        }
        else if (header == 2) {
            // manejar_pedir_instruccion(paquete, socket_cliente);
        }
        else {
            log_warning(logger_memoria, "Operación desconocida.");
        }

        buffer_destroy(buffer);

    }

    return NULL;
}

void* atender_kernel_memoria(void* socket_cliente_ptr){

    int socket_cliente = *(int*)socket_cliente_ptr;
    free(socket_cliente_ptr);

    uint8_t header = 0;
    t_buffer* buffer;
    int paquete = paquete_recibir(socket_cliente, &header, &buffer);
    if (paquete == 0) {
        log_debug(logger_memoria, "Kernel se desconectó antes");
        return NULL; 
    } 

    if (header == HEADER_solicitar_espacio) { 
        uint32_t pid;
        uint32_t tamanio;
        buffer_read(buffer, &pid, sizeof(uint32_t));
        buffer_read(buffer, &tamanio, sizeof(uint32_t));
                    
        t_proceso_memoria* proceso = crear_proceso_mutex(pid, tamanio);
        if (proceso != NULL){
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_confirmacion_exitosa);
        }
        else{
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_confirmacion_fallida);
        }
    }
    else if (header == HEADER_dump_memoria) {
                    
        uint32_t pid;
        buffer_read(buffer, &pid, sizeof(uint32_t));

        int r = memory_dump(pid);

        if (r >= 0){
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_dump_exitoso);
        }
        else{
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_dump_error);
        }
    }
    else if (header == HEADER_swap_in) {
                    
        uint32_t pid;
        buffer_read(buffer, &pid, sizeof(uint32_t));

        int r = suspender_proceso_mutex(pid);

        if (r >= 0){
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_swap_in_exitoso);
        }
        else{
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_swap_in_fallido);
        }
    }
    else if (header == HEADER_swap_out) {
                    
        uint32_t pid;
        buffer_read(buffer, &pid, sizeof(uint32_t));

        int r = subir_proceso_desde_swap_mutex(pid);

        if (r >= 0){
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_swap_out_exitoso);
        }
        else{
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_swap_out_fallido);
        }
    }
    else if (header == HEADER_finalizar_proceso) {
                    
        uint32_t pid;
        buffer_read(buffer, &pid, sizeof(uint32_t));

        destruir_proceso_mutex(pid);

        paquete_crear_y_enviar_vacio(socket_cliente, HEADER_manejo_exitoso);
    }
    else {
        log_warning(logger_memoria, "Operación desconocida.");
    }

    buffer_destroy(buffer);
    return NULL;
}

void atender_clientes_memoria(int socket_servidor){
    
    struct sockaddr_in direccion_cliente;
    socklen_t tamanio_direccion = sizeof(direccion_cliente);

    //escuchar clientes siempre
    while(1)
    {
        //aceptar conexiones entrante de memoria 
        int socket_cliente = accept(socket_servidor, (struct sockaddr*)&direccion_cliente, &tamanio_direccion);
        if(socket_cliente!=-1)
        {
            //recibir y validar handshake
            t_handshake handshake_recibido;
            if (recv(socket_cliente, &handshake_recibido, sizeof(t_handshake), MSG_WAITALL) <= 0) {
                log_error(logger_memoria, "## Error en handshake o cliente desconectado prematuramente");
                close(socket_cliente);
                return;
            }


            t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
            send(socket_cliente, &respuesta, sizeof(t_handshake), 0);

            
            if (handshake_recibido == HANDSHAKE_kernel) {
                
                log_info(logger_memoria, "## Kernel Conectado - FD del socket: %d", socket_cliente);

                pthread_t hilo;

                int* socket_cliente_ptr = malloc(sizeof(int));
                *socket_cliente_ptr = socket_cliente;

                pthread_create(&hilo, NULL, (void*) atender_kernel_memoria, (void*) socket_cliente_ptr);
                pthread_detach(hilo);

                return;
                
            }

            if (handshake_recibido == HANDSHAKE_cpu) {
                
                log_info(logger_memoria, "## CPU Conectado - FD del socket: %d", socket_cliente);

                pthread_t hilo;

                int* socket_cliente_ptr = malloc(sizeof(int));
                *socket_cliente_ptr = socket_cliente;

                pthread_create(&hilo, NULL, (void*) atender_cpu_memoria, (void*) socket_cliente_ptr);
                pthread_detach(hilo);

                return;
            }

            close(socket_cliente); 
            return;            
        }
    }
}