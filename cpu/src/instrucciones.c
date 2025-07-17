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

    args->nombre_proceso = buffer_read_string(buffer);
    buffer_read(buffer, &args->tamanio, sizeof(uint32_t));

    return args;
}

// ====== FUNCIONES DE EJECUCION DE INSTRUCCIONES ======

void ejecutar_noop(){
    // no hace nada??
}


void ejecutar_write(argsWRITE* args, t_log* logger, t_pcb* pcb) {

// (Dirección, Datos): Escribe los datos en la dirección física obtenida 
// a partir de la dirección lógica que se encuentra en el parámetro Dirección

    // acceder a cache, buscar la pagina, si la encuentro ESCRIBO. si no la encuentro 
    // voy a tlb. si encuentro el marco, voy a mp y traigo la pagina a cache. ESCRIBO.
    // si no la encuentro hago la traduccion. voy a mp y traigo la pagina a cache. 
    // ESCRIBO. y cuando se desaloje al proceso, la cache va a actualizar a mp

    int nro_pagina = args->direccion / paginacion.tam_pagina;
    int desplazamiento = args->direccion % paginacion.tam_pagina;
    int marco = -1;
    t_entrada_cache* entrada = NULL;

    if(cpu_config->entradas_cache > 0){
        entrada = cache_obtener_entrada(pcb->pid,nro_pagina);
    }

    if (entrada == NULL && tlb->entradas > 0){
        marco = tlb_obtener_entrada(pcb->pid,nro_pagina);
    }

    if (marco == -1){
        marco = mmu_calcular_direccion(args->direccion, pcb->pid, nro_pagina);
        if (cpu_config->entradas_tlb > 0){
            tlb_insertar_entrada(pcb->pid, nro_pagina, marco);    
        }
    }
    if(entrada == NULL && cpu_config->entradas_cache > 0){
        cache_traer_contenido(pcb->pid, nro_pagina, marco);
    }

    int direccion_fisica = marco + desplazamiento;
    
    if(cpu_config->entradas_cache > 0){
        cache_write(nro_pagina,desplazamiento,args->valor);
    }
    else {
        // directamente enviar escritura a memoria
        char* nuevaPagina = traer_pagina_de_memoria(direccion_fisica);
        if (nuevaPagina == NULL) {
            log_error(logger, "Error al traer la página de memoria para escritura");
            return;
        }
        insertar_string_en_posicion(&nuevaPagina, desplazamiento, args->valor);
        actualizar_memoria(nuevaPagina,direccion_fisica);
    }
    

    log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección física: %u - Valor: %s", 
        pcb->pid, direccion_fisica, args->valor);
}




void ejecutar_read(argsREAD* args, t_log* logger, t_pcb* pcb){

// (Dirección, Tamaño): Lee el valor de memoria correspondiente a la dirección física obtenida 
// a partir de la dirección lógica que se encuentra en el parámetro Dirección, de un tamaño
// determinado por el parámetro Tamaño y lo imprime por pantalla y en el Log correspondiente.

    int nro_pagina = args->direccion / paginacion.tam_pagina;
    int desplazamiento = args->direccion % paginacion.tam_pagina;
    int marco = -1;
    t_entrada_cache* entrada = NULL;
    
    if(cpu_config->entradas_cache > 0){
        entrada = cache_obtener_entrada(pcb->pid,nro_pagina);
    }

    if (entrada == NULL && tlb->entradas > 0){
        marco = tlb_obtener_entrada(pcb->pid,nro_pagina);
    }

    if (marco == -1){
        marco = mmu_calcular_direccion(args->direccion, pcb->pid, nro_pagina);
        if (cpu_config->entradas_tlb > 0){
            tlb_insertar_entrada(pcb->pid, nro_pagina, marco);    
        }
    }
    if(entrada == NULL && cpu_config->entradas_cache > 0){
        cache_traer_contenido(pcb->pid, nro_pagina, marco);
    }

    int direccion_fisica = marco + desplazamiento;

    char* cadena = malloc(args->size);
    
    if(cpu_config->entradas_cache > 0){
        cache_read(nro_pagina, desplazamiento, args->size, cadena);
    }
    else{
        // pedir pagina a memoria
        char* nuevaPagina = traer_pagina_de_memoria(direccion_fisica);
        copiar_subcadena_pagina(nuevaPagina, desplazamiento, args->size, cadena, args->size);
    }

    // Imprimir en pantalla
    printf("[READ] PID %d leyó de memoria: %s\n", pcb->pid, cadena);

    // Loggear
    log_info(logger, "PID: %d - Acción: LEER - Direccion Fisica: %u - Valor: %s", pcb->pid,
     entrada->direccion_fisica, cadena);

    // Limpiar
    free(cadena);
}


void ejecutar_goto(argsGOTO* args, t_pcb* pcb){

// (Valor): Actualiza el PC o Program Counter del proceso al valor pasado por parámetro.
    pcb->pid= args->direccion;

}


void ejecutar_io(argsIO* args, t_pcb* pcb){

// (Dispositivo, Tiempo)
    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &pcb->pid, sizeof(uint32_t));
    buffer_add(buffer,&pcb->programCounter,sizeof(uint32_t));
    buffer_add_string(buffer, args->dispositivo);
    buffer_add(buffer,&args->tiempo,sizeof(uint32_t));
    paquete_crear_y_enviar(sockets.kernel_dispatch, HEADER_instruccion_IO, buffer);
    
}


void ejecutar_init_proc(argsINIT_PROC* args, t_pcb* pcb){

// (Archivo de instrucciones, Tamaño)

    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &pcb->pid, sizeof(uint32_t));
    buffer_add(buffer, &pcb->programCounter,sizeof(uint32_t));
    buffer_add_string(buffer, args->nombre_proceso);
    buffer_add(buffer,&(args->tamanio),sizeof(uint32_t));
    paquete_crear_y_enviar(sockets.kernel_dispatch, HEADER_instruccion_INIT_PROC, buffer);
}

void ejecutar_dump_memory(t_pcb* pcb){

    t_buffer* buffer = serializar_pcb(pcb);
    paquete_crear_y_enviar(sockets.kernel_dispatch, HEADER_instruccion_DUMP_MEMORY, buffer->stream);

}


void ejecutar_exit(t_pcb* pcb){

    t_buffer* buffer = serializar_pcb(pcb);
    paquete_crear_y_enviar(sockets.kernel_dispatch, HEADER_instruccion_EXIT, buffer->stream);

}



// ====== FUNCIONES AUXILIARES =======


char* solicitar_lectura_memoria(uint32_t direccion_fisica, uint32_t size) {
    // Crear el paquete para enviar a Memoria
    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &direccion_fisica, sizeof(uint32_t));
    buffer_add(buffer, &size, sizeof(uint32_t));
    
    paquete_crear_y_enviar(sockets.memoria, HEADER_solicitud_memoria_lectura, buffer);

    // Esperar la respuesta (payload con los datos)
    uint8_t header;
    stream_recv_header(sockets.memoria, &header);

    t_buffer *buffer_respuesta = buffer_create();
    stream_recv_buffer(sockets.memoria, buffer_respuesta);

    char* datos = buffer_read_string(buffer_respuesta);

    buffer_destroy(buffer);
    buffer_destroy(buffer_respuesta);

    return datos;
}



void copiar_subcadena_pagina(const char* pagina, size_t desplazamiento, size_t tamaño, 
                            char* buffer_salida, size_t buffer_size) {
    // Validaciones
    if (pagina == NULL || buffer_salida == NULL || buffer_size < tamaño + 1) {
        log_error(logger, "Error en la lectura, parametros de copar_subcadena no validos");
    }

    if (desplazamiento >= paginacion.tam_pagina) {
        log_error(logger, "Se quiere leer fuera de los limites de la pagina");
    }

    // Ajustar tamaño si excede la página
    if (desplazamiento + tamaño > paginacion.tam_pagina) {
        tamaño = paginacion.tam_pagina - desplazamiento;
        log_warning(logger, "El tamaño de bloque a leer excede el tamanio de pagina");
    }

    // Copiar y asegurar terminador nulo
    memcpy(buffer_salida, pagina + desplazamiento, tamaño);
    buffer_salida[tamaño] = '\0';

}