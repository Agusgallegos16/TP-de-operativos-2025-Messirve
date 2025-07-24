#include "conexiones.h"


static bool enviar_instruccion_y_parametros (int socket_cliente, char* instruccion){

    // log_debug(logger_memoria, "Instruccion: %s", instruccion);

    if (instruccion == NULL){
        return false;
    }

    char** partes = string_split(instruccion, " ");
    char* nombre_instr = partes[0];

    t_buffer* buffer_instruccion = buffer_create();
    uint8_t header_respuesta;

    if (strcmp(nombre_instr, "NOOP") == 0) {
        header_respuesta = HEADER_instruccion_NOOP;
    }
    else if (strcmp(nombre_instr, "EXIT") == 0) {
        header_respuesta = HEADER_instruccion_EXIT;
    }
    else if (strcmp(nombre_instr, "DUMP_MEMORY") == 0) {
        header_respuesta = HEADER_instruccion_DUMP_MEMORY;
    }
    else if (strcmp(nombre_instr, "WRITE") == 0) {
        header_respuesta = HEADER_instruccion_WRITE;
        uint32_t direccion = atoi(partes[1]);
        char* valor = partes[2];
        buffer_add(buffer_instruccion, &direccion, sizeof(uint32_t));
        buffer_add_string(buffer_instruccion, valor);
    }
    else if (strcmp(nombre_instr, "READ") == 0) {
        header_respuesta = HEADER_instruccion_READ;
        uint32_t direccion = atoi(partes[1]);
        uint32_t size = atoi(partes[2]);
        buffer_add(buffer_instruccion, &direccion, sizeof(uint32_t));
        buffer_add(buffer_instruccion, &size, sizeof(uint32_t));
    }
    else if (strcmp(nombre_instr, "GOTO") == 0) {
        header_respuesta = HEADER_instruccion_GOTO;
        uint32_t direccion = atoi(partes[1]);
        buffer_add(buffer_instruccion, &direccion, sizeof(uint32_t));
    }
    else if (strcmp(nombre_instr, "IO") == 0) {
        header_respuesta = HEADER_instruccion_IO;
        char* dispositivo = partes[1];
        uint32_t tiempo = atoi(partes[2]);
        buffer_add_string(buffer_instruccion, dispositivo);
        buffer_add(buffer_instruccion, &tiempo, sizeof(uint32_t));
    }
    else if (strcmp(nombre_instr, "INIT_PROC") == 0) {
        header_respuesta = HEADER_instruccion_INIT_PROC;
        char* nombre_proceso = partes[1];
        uint32_t tamanio = atoi(partes[2]);
        buffer_add(buffer_instruccion, &tamanio, sizeof(uint32_t));
        buffer_add_string(buffer_instruccion, nombre_proceso);
    }
    else {
        // liberar memoria
        string_array_destroy(partes);
        buffer_destroy(buffer_instruccion);
        return false;
    }

    // Enviar paquete a CPU
    paquete_crear_y_enviar(socket_cliente, header_respuesta, buffer_instruccion);

    string_array_destroy(partes);
    buffer_destroy(buffer_instruccion);

    return true;
}

void* atender_cpu_memoria(void* socket_cliente_ptr){


    int socket_cliente = *(int*)socket_cliente_ptr;
    free(socket_cliente_ptr);

    while(!g_shutdown_flag){

        uint8_t header = 0;
        t_buffer* buffer = NULL;
        int paquete = paquete_recibir(socket_cliente, &header, &buffer);
        if (paquete == 0) {
            log_error(logger_memoria, "## Se perdió la conexión con una CPU");
            break; 
        } 
        
        if(header == HEADER_solicitud_info_paginacion){

            t_buffer* buffer_respuesta = buffer_create();
            uint32_t tam_pagina = config_memoria.tam_pagina;
            uint32_t entradas_por_tabla = config_memoria.entradas_por_tabla;
            uint32_t cantidad_niveles = config_memoria.cantidad_niveles;
            buffer_add(buffer_respuesta, &tam_pagina, sizeof(uint32_t));
            buffer_add(buffer_respuesta, &entradas_por_tabla, sizeof(uint32_t));
            buffer_add(buffer_respuesta, &cantidad_niveles, sizeof(uint32_t));
            paquete_crear_y_enviar(socket_cliente, HEADER_OK, buffer_respuesta);
            buffer_destroy(buffer_respuesta);
        }
        else if (header == HEADER_solicitud_marco) {
            uint32_t pid;
            uint32_t pagina;
            buffer_read(buffer, &pid, sizeof(uint32_t));
            buffer_read(buffer, &pagina, sizeof(uint32_t));

            usleep(config_memoria.retardo_memoria * 1000); // retardo memoria
            int frame = obtener_frame_de_pagina_pid(pid, pagina);

            t_buffer* buffer_respuesta = buffer_create();
            buffer_add(buffer_respuesta, &frame, sizeof(int));
            paquete_crear_y_enviar(socket_cliente, HEADER_OK, buffer_respuesta);
            buffer_destroy(buffer_respuesta);
        }
        else if (header == HEADER_pcb_a_ejecutar){
            
            uint32_t pid;
            uint32_t pc;
            buffer_read(buffer, &pid, sizeof(uint32_t));
            buffer_read(buffer, &pc, sizeof(uint32_t));

            usleep(config_memoria.retardo_memoria * 1000); // retardo memoria
            char* instruccion = obtener_instruccion_pedida(pid, pc);


            if (enviar_instruccion_y_parametros (socket_cliente, instruccion)){
                log_info(logger_memoria, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, instruccion);
            }
            else{
                log_error(logger_memoria, "Instrucción inválida recibida: %s", instruccion);
                buffer_destroy(buffer);
                continue;
            }
            
        }
        else if(header ==  HEADER_solicitud_memoria_lectura){

            uint32_t pid;
            uint32_t direccion_fisica;
            uint32_t cantidad_de_bytes;
            buffer_read(buffer, &pid, sizeof(uint32_t));
            buffer_read(buffer, &direccion_fisica, sizeof(uint32_t));
            buffer_read(buffer, &cantidad_de_bytes, sizeof(uint32_t));

            usleep(config_memoria.retardo_memoria * 1000); // retardo memoria
            char* bytes_leidos = leer_memoria(pid, direccion_fisica, cantidad_de_bytes);

            t_buffer* buffer_respuesta = buffer_create();
            buffer_add_string(buffer_respuesta, bytes_leidos);
            paquete_crear_y_enviar(socket_cliente, HEADER_OK, buffer_respuesta);

            log_debug(logger_memoria, "## Se leyo en memoria los datos: %s", bytes_leidos);
            free(bytes_leidos);
            buffer_destroy(buffer_respuesta);
        }
        else if (header == HEADER_solicitud_memoria_escritura){

            uint32_t pid;
            uint32_t direccion_fisica;
            uint32_t cantidad_de_bytes;
            buffer_read(buffer, &pid, sizeof(uint32_t));
            buffer_read(buffer, &direccion_fisica, sizeof(uint32_t));
            buffer_read(buffer, &cantidad_de_bytes, sizeof(uint32_t));
            char* datos = malloc(cantidad_de_bytes);
            datos = buffer_read_string(buffer);

            usleep(config_memoria.retardo_memoria * 1000); // retardo memoria
            escribir_memoria(pid, direccion_fisica, datos, cantidad_de_bytes);

            free(datos);

            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_OK);
            // log_debug(logger_memoria, "## Se escribio en memoria");
        }
        else if (header == HEADER_leer_pagina_completa){

            uint32_t pid;
            uint32_t direccion_fisica;
            buffer_read(buffer, &pid, sizeof(uint32_t));
            buffer_read(buffer, &direccion_fisica, sizeof(uint32_t));

            usleep(config_memoria.retardo_memoria * 1000); // retardo memoria
            char* bytes_leidos = leer_memoria(pid, direccion_fisica, config_memoria.tam_pagina);

            if(bytes_leidos == NULL){
                paquete_crear_y_enviar_vacio(socket_cliente,HEADER_pagina_vacia);
            }
            else{
                t_buffer* buffer_respuesta = buffer_create();
                buffer_add_string(buffer_respuesta, bytes_leidos);
                paquete_crear_y_enviar(socket_cliente, HEADER_OK, buffer_respuesta);
                
                char* buffer_log = malloc(config_memoria.tam_pagina + 1);
                memcpy(buffer_log, bytes_leidos, config_memoria.tam_pagina);
                buffer_log[config_memoria.tam_pagina] = '\0';
                
                log_debug(logger_memoria, "## Se leyo pagina completa con los datos: %s", bytes_leidos);
                free(bytes_leidos);
                free(buffer_log);
                buffer_destroy(buffer_respuesta);
            }
            
        }
        else if (header == HEADER_actualizar_pagina_completa){

            uint32_t pid;
            uint32_t direccion_fisica;
            char* datos = malloc(config_memoria.tam_pagina);
            buffer_read(buffer, &pid, sizeof(uint32_t));
            buffer_read(buffer, &direccion_fisica, sizeof(uint32_t));
            datos = buffer_read_string(buffer);

            usleep(config_memoria.retardo_memoria * 1000); // retardo memoria
            escribir_memoria(pid, direccion_fisica, datos, config_memoria.tam_pagina);

            free(datos);

            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_OK);
            // log_debug(logger_memoria, "## Se actualizo pagina completa");
        }
        else{
            log_debug(logger_memoria, "## Operación desconocida.");
        }

        buffer_destroy(buffer);
    }

    close(socket_cliente);
    return NULL;
}


void* atender_kernel_memoria(void* socket_cliente_ptr){

    int socket_cliente = *(int*)socket_cliente_ptr;
    free(socket_cliente_ptr);

    uint8_t header = 0;
    t_buffer* buffer = NULL;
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
        char* archivo_pseudocodigo = buffer_read_string(buffer);

        // retardo ?     no
        t_proceso_memoria* proceso = crear_proceso_mutex(pid, tamanio, archivo_pseudocodigo);
        if (proceso != NULL){
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_confirmacion_exitosa);
        }
        else{
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_confirmacion_fallida);
        }
        free(archivo_pseudocodigo);
    }
    else if (header == HEADER_dump_memoria) {
                    
        uint32_t pid;
        buffer_read(buffer, &pid, sizeof(uint32_t));

        // retardo ?
        int r = memory_dump(pid);

        if (r >= 0){
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_dump_exitoso);
        }
        else{
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_dump_error);
        }
    }
    else if (header == HEADER_swap_out) {
     
        uint32_t pid;
        buffer_read(buffer, &pid, sizeof(uint32_t));

        usleep(config_memoria.retardo_swap * 1000); // retardo swap
        int r = suspender_proceso_mutex(pid);

        if (r >= 0){
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_swap_out_exitoso);
        }
        else{
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_swap_out_fallido);
        }
    }
    else if (header == HEADER_swap_in) {
                    
        uint32_t pid;
        buffer_read(buffer, &pid, sizeof(uint32_t));

        usleep(config_memoria.retardo_swap * 1000); // retardo swap
        int r = subir_proceso_desde_swap_mutex(pid);

        if (r >= 0){
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_swap_in_exitoso);
        }
        else{
            paquete_crear_y_enviar_vacio(socket_cliente, HEADER_swap_in_fallido);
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
    close(socket_cliente);
    return NULL;
}

void* atender_clientes_memoria(){

    struct sockaddr_in direccion_cliente;
    socklen_t tamanio_direccion = sizeof(direccion_cliente);

    //escuchar clientes siempre
    while(!g_shutdown_flag)
    {
        //aceptar conexiones entrante de memoria 
        int socket_cliente = accept(socket_servidor, (struct sockaddr*)&direccion_cliente, &tamanio_direccion);
        if (socket_cliente == -1){
            if (g_shutdown_flag){
                log_info(logger_memoria, "## Finalizando hilo de clientes...");
                break;
            }
            log_error(logger_memoria, "## Error aceptando conexión");
            continue;
        }
        if(socket_cliente!=-1)
        {   
            
            //recibir y validar handshake
            t_handshake handshake_recibido;
            if (recv(socket_cliente, &handshake_recibido, sizeof(t_handshake), MSG_WAITALL) <= 0) {
                log_error(logger_memoria, "## Error en handshake o cliente desconectado prematuramente");
                close(socket_cliente);
                continue;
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
                
            }

            if (handshake_recibido == HANDSHAKE_cpu) {
                
                log_info(logger_memoria, "## CPU Conectado - FD del socket: %d", socket_cliente);

                pthread_t hilo;

                int* socket_cliente_ptr = malloc(sizeof(int));
                *socket_cliente_ptr = socket_cliente;

                pthread_create(&hilo, NULL, (void*) atender_cpu_memoria, (void*) socket_cliente_ptr);
                pthread_detach(hilo);

            }           
        }
        
    }
    return NULL;
}