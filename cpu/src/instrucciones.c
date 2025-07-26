#include "instrucciones.h"


// ====== Funciones para deserializar argumentos de instrucciones ====== 

argsWRITE* deserializar_write(t_buffer* buffer) {

    argsWRITE* args = malloc(sizeof(argsWRITE));

    buffer_read(buffer, &args->direccion, sizeof(uint32_t));
    args->valor = buffer_read_string(buffer);

    return args;
}

argsREAD* deserializar_read(t_buffer* buffer) {

    argsREAD* args = malloc(sizeof(argsREAD));

    buffer_read(buffer, &args->direccion, sizeof(uint32_t));
    buffer_read(buffer, &args->size, sizeof(uint32_t));

    return args;
}

argsGOTO* deserializar_goto(t_buffer* buffer) {
    
    argsGOTO* args = malloc(sizeof(argsGOTO));

    buffer_read(buffer, &args->direccion, sizeof(uint32_t));

    return args;
}

argsIO* deserializar_io(t_buffer* buffer) {
    
    argsIO* args = malloc(sizeof(argsIO));

    args->dispositivo = buffer_read_string(buffer);
    buffer_read(buffer, &args->tiempo, sizeof(uint32_t));

    return args;
}

argsINIT_PROC* deserializar_init_proc(t_buffer* buffer) {

    argsINIT_PROC* args = malloc(sizeof(argsINIT_PROC));

    buffer_read(buffer, &args->tamanio, sizeof(uint32_t));
    args->nombre_proceso = buffer_read_string(buffer);
    

    return args;
}

// ====== FUNCIONES DE EJECUCION DE INSTRUCCIONES ======

void ejecutar_noop(){
    log_debug(logger, "...");
}


void ejecutar_write(argsWRITE* args, t_log* logger, t_pcb* pcb) {

// (Dirección, Datos): Escribe los datos en la dirección física obtenida 
// a partir de la dirección lógica que se encuentra en el parámetro Dirección

    // acceder a cache, buscar la pagina, si la encuentro ESCRIBO. si no la encuentro 
    // voy a tlb. si encuentro el marco, voy a mp y traigo la pagina a cache. ESCRIBO.
    // si no la encuentro hago la traduccion. voy a mp y traigo la pagina a cache. 
    // ESCRIBO. y cuando se desaloje al proceso, la cache va a actualizar a mp

    log_trace(logger,"Ejecutando WRITE");

    int nro_pagina = args->direccion / paginacion.tam_pagina;
    int desplazamiento = args->direccion % paginacion.tam_pagina;
    
    if(desplazamiento>paginacion.tam_pagina){
        log_warning(logger,"El desplazamiento es mayor al tamanio de pagina");
        log_error(logger,"No se puede realizar la instruccion de escritura del proceso %u", pcb->pid);
    }
    int marco = -1;
    t_entrada_cache* entrada = NULL;

    if(cpu_config->entradas_cache > 0){
        simular_retardo();
        entrada = cache_obtener_entrada(pcb->pid,nro_pagina);
        if(entrada!= NULL){
            log_info(logger, "PID: %d - CACHE HIT - Pagina: %d", entrada->pid, entrada->nro_pagina);
        }
    }else{
        // log_debug(logger,"CACHE deshabilitada por archivo de config");
    }

    if (entrada == NULL && cpu_config->entradas_tlb > 0){
        marco = tlb_obtener_entrada(pcb->pid,nro_pagina);
    } else if (tlb->entradas == 0){
        // log_debug(logger,"TLB deshabilitada por archivo de config");
    }

    if (marco == -1){
        marco = mmu_calcular_direccion(args->direccion, pcb->pid, nro_pagina);

        if (cpu_config->entradas_tlb > 0 && marco >= 0){
            tlb_insertar_entrada(pcb->pid, nro_pagina, marco);    
        }
    }
    if(entrada == NULL && cpu_config->entradas_cache > 0 && marco >= 0){
        int exito = cache_traer_contenido(pcb->pid, nro_pagina, marco);
        if(exito < 0){
            return;
        }
    }

    uint32_t direccion_fisica = marco*paginacion.tam_pagina + desplazamiento;
    // log_debug(logger,"La direccion fisica es %u", direccion_fisica);
    
    if(cpu_config->entradas_cache > 0 && marco >= 0){
        cache_write(pcb->pid, nro_pagina,desplazamiento,args->valor);
    }
    else {
        int exito = memoria_write(direccion_fisica, strlen(args->valor), args->valor, pcb->pid);
        if(exito < 0){
            log_error(logger, "No se pudo realizar la operacion de escritura");
            return;
        }
    }
    
    log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección física: %u - Valor: %s", 
        pcb->pid, direccion_fisica, args->valor);
}




void ejecutar_read(argsREAD* args, t_log* logger, t_pcb* pcb){

// (Dirección, Tamaño): Lee el valor de memoria correspondiente a la dirección física obtenida 
// a partir de la dirección lógica que se encuentra en el parámetro Dirección, de un tamaño
// determinado por el parámetro Tamaño y lo imprime por pantalla y en el Log correspondiente.

    // log_debug(logger,"Ejecutando READ de la direccion %u con size %u",args->direccion, args->size);
    log_trace(logger,"Ejecutando READ");

    int nro_pagina = args->direccion / paginacion.tam_pagina;
    int desplazamiento = args->direccion % paginacion.tam_pagina;
    int marco = -1;
    t_entrada_cache* entrada = NULL;
    
    if(cpu_config->entradas_cache > 0){
        simular_retardo();
        entrada = cache_obtener_entrada(pcb->pid,nro_pagina);
        if(entrada!= NULL){
            log_info(logger, "PID: %d - CACHE HIT - Pagina: %d", entrada->pid, entrada->nro_pagina);
        }
    }

    if (entrada == NULL && cpu_config->entradas_tlb > 0){
        marco = tlb_obtener_entrada(pcb->pid,nro_pagina);
    }

    if (marco == -1){
        marco = mmu_calcular_direccion(args->direccion, pcb->pid, nro_pagina);
        if (cpu_config->entradas_tlb > 0 && marco >= 0){
            tlb_insertar_entrada(pcb->pid, nro_pagina, marco);    
        }
    }
    if(entrada == NULL && cpu_config->entradas_cache > 0 && marco >= 0){
        cache_traer_contenido(pcb->pid, nro_pagina, marco);
    }

    uint32_t direccion_fisica = marco*paginacion.tam_pagina + desplazamiento;
    // log_debug(logger,"La direccion fisica es %u", direccion_fisica);

    char* cadena = NULL;
    
    if(cpu_config->entradas_cache > 0 && marco >= 0){
        cadena = cache_read(pcb->pid, nro_pagina, desplazamiento, args->size);
    }
    else{
        cadena = memoria_read(direccion_fisica, args->size, pcb->pid, marco);
        if (cadena == NULL){
            log_error(logger, "No se pudo realizar la operacion de lectura");
            return;
        }
    }

    // esto lo agregue porque lo que devuelve memoria es un array de bytes que no termina en \0 entonces despues el log aveces muestra una basurita al final
    char* buffer_log = malloc(args->size + 1);
    memcpy(buffer_log, cadena, args->size);
    buffer_log[args->size] = '\0';

    // printf("[READ] PID %d leyó de memoria: %s\n", pcb->pid, buffer_log);
    // for (int i = 0; i < args->size; i++){
    //     printf("%02X ", cadena[i]);
    // }
    // printf("\n");

    printf("[READ] PID %d leyó de memoria: %s\n", pcb->pid, buffer_log);

    log_info(logger, "PID: %d - Acción: LEER - Direccion Fisica: %u - Valor: %s", pcb->pid, direccion_fisica, buffer_log);

    free(cadena);
    free(buffer_log);
}


void ejecutar_goto(argsGOTO* args, t_pcb* pcb){

// (Valor): Actualiza el PC del proceso al valor pasado por parámetro.
    pcb->programCounter= args->direccion;
    log_debug(logger, "Instruccion GOTO actualizo pc a %u",args->direccion);

}


void ejecutar_io(argsIO* args, t_pcb* pcb){

// (Dispositivo, Tiempo)

    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &pcb->pid, sizeof(uint32_t));
    buffer_add(buffer,&pcb->programCounter,sizeof(uint32_t));
    buffer_add(buffer,&args->tiempo,sizeof(uint32_t));

    int64_t tiempo_actual = temporal_gettime(tiempoEjecucion);
    uint32_t tiempo_ejecutando = tiempo_actual - pcb->tiempo_inicio;
    buffer_add(buffer, &tiempo_ejecutando, sizeof(uint32_t));

    buffer_add_string(buffer, args->dispositivo);
    paquete_crear_y_enviar(sockets.kernel_dispatch, HEADER_instruccion_IO, buffer);

    log_debug(logger, "Instruccion IO envio Syscall de %s",args->dispositivo);
    
    buffer_destroy(buffer);
}


void ejecutar_init_proc(argsINIT_PROC* args, t_pcb* pcb){

// (Archivo de instrucciones, Tamaño)

    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &pcb->pid, sizeof(uint32_t));
    buffer_add(buffer,&(args->tamanio),sizeof(uint32_t));
    buffer_add_string(buffer, args->nombre_proceso);

    paquete_crear_y_enviar(sockets.kernel_dispatch, HEADER_instruccion_INIT_PROC, buffer);

    log_debug(logger, "Instruccion INIT_PROC envio Syscall con archivo de instrucciones");
    
    buffer_destroy(buffer);
}


void ejecutar_dump_memory(t_pcb* pcb){


    t_buffer* buffer = buffer_create();
    buffer_add(buffer,&pcb->pid, sizeof(uint32_t));
    buffer_add(buffer,&pcb->programCounter, sizeof(uint32_t));
    paquete_crear_y_enviar(sockets.kernel_dispatch, HEADER_instruccion_DUMP_MEMORY, buffer);

    log_debug(logger, "Instruccion DUMP_MEMORY envio Syscall");

    buffer_destroy(buffer);
}


void ejecutar_exit(t_pcb* pcb){


    t_buffer* buffer = buffer_create();
    buffer_add(buffer,&pcb->pid, sizeof(uint32_t));
    buffer_add(buffer,&pcb->programCounter, sizeof(uint32_t));
    paquete_crear_y_enviar(sockets.kernel_dispatch, HEADER_instruccion_EXIT, buffer);

    log_debug(logger, "Instruccion EXIT envio Syscall");

    buffer_destroy(buffer);
}



// ====== FUNCIONES AUXILIARES =======


char* memoria_read (uint32_t direccion_fisica, uint32_t size, uint32_t pid, uint32_t marco) {

    if((marco + size) > paginacion.tam_pagina){
        log_error(logger, "El tamanio de datos a escribir es mayor al tamanio de pagina");
        return NULL;
    }
    
    // Crear solicitud a memoria, enviando direccion fisica y tamanio a leer
    t_buffer* buffer_solicitud= buffer_create();
    buffer_add (buffer_solicitud, &pid, sizeof(uint32_t));
    buffer_add (buffer_solicitud, &direccion_fisica, sizeof(uint32_t));
    buffer_add (buffer_solicitud, &size, sizeof(uint32_t));
    
    paquete_crear_y_enviar(sockets.memoria, HEADER_solicitud_memoria_lectura, buffer_solicitud);

    // Esperar la respuesta
    t_buffer* buffer_respuesta;
    uint8_t header;
    paquete_recibir(sockets.memoria, &header, &buffer_respuesta);
    
    if(header != HEADER_OK){
        log_error(logger,"Memoria no pudo responder la solicitud de lectura");
        return NULL;
    }
    
    char* datos = buffer_read_string(buffer_respuesta);

    if (datos == NULL) {
        log_error(logger, "Error al leer string de memoria");
        buffer_destroy(buffer_solicitud);
        buffer_destroy(buffer_respuesta);
        return NULL;
    }
    buffer_destroy(buffer_solicitud);
    buffer_destroy(buffer_respuesta);

    return datos;
}

int memoria_write (uint32_t direccion_fisica, uint32_t size, char* valor, uint32_t pid) {

    if(paginacion.tam_pagina < size){
        log_error(logger, "El tamanio de datos a escribir es mayor al tamanio de pagina");
        return -1;
    }else{
        log_debug(logger,"Enviando solicitud de escritura a memoria...");
    }

    // Crear solicitud a memoria, enviando direccion fisica y tamanio a leer
    t_buffer* buffer_solicitud = buffer_create();
    buffer_add (buffer_solicitud, &pid, sizeof(uint32_t));
    buffer_add (buffer_solicitud, &direccion_fisica, sizeof(uint32_t));
    buffer_add (buffer_solicitud, &size, sizeof(uint32_t));
    buffer_add_string (buffer_solicitud, valor);
    
    paquete_crear_y_enviar(sockets.memoria, HEADER_solicitud_memoria_escritura, buffer_solicitud);

    buffer_destroy(buffer_solicitud);

    // Esperar la respuesta para ver que todo anduvo bien
    uint8_t header;
    stream_recv_header(sockets.memoria,&header);
    stream_recv_empty_buffer(sockets.memoria);
   
    
    if(header != HEADER_OK){
        log_error(logger,"Memoria no pudo realizar la solicitud de escritura");
        log_debug(logger, "Header recibido: %u", header);
        return -1;
    }
        
    return 1;
}

