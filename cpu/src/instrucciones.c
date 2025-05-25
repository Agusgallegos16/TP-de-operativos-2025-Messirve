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

void ejecutar_noop(void){

    sleep(250);  // asi estaba en config
}


void ejecutar_write(argsWRITE* args, t_log* logger, int socket_memoria, t_pcb* pcb) {

// // (Dirección, Datos): Escribe los datos en la dirección física obtenida 
// // a partir de la dirección lógica que se encuentra en el parámetro Dirección

//     // Traducir la dirección lógica a física (simulación de MMU)
//     uint32_t direccion_fisica = traducir_direccion(args->direccion, pcb->pid, logger, socket_memoria);

//     // Obtener marco y offset
//     uint32_t marco = direccion_fisica / tamanio_pagina;
//     uint32_t offset = direccion_fisica % tamanio_pagina;

//     // Tamaño de los datos a escribir
//     uint32_t size = strlen(args->valor);

//     // Escribir en la caché
//     escribir_en_cache(pcb->pid, marco, offset, args->valor, size, logger);

//     log_info(logger, "PID: %d - Acción: ESCRIBIR - Dirección física: %u - Valor: %s", 
//         pcb->pid, direccion_fisica, args->valor);
 }




void ejecutar_read(argsREAD* args, t_log* logger, int socket_memoria, t_pcb* pcb){

// // (Dirección, Tamaño): Lee el valor de memoria correspondiente a la dirección física obtenida 
// // a partir de la dirección lógica que se encuentra en el parámetro Dirección, de un tamaño
// // determinado por el parámetro Tamaño y lo imprime por pantalla y en el Log 
// // Obligatorio correspondiente.
        
// //acá tengo q simular la MMU para traducir direccion

//     // Traducir la dirección lógica a física (simulación de MMU)
//     uint32_t direccion_fisica = traducir_direccion(args->direccion, pcb->pid, logger, socket_memoria);

//     // Pedir a Memoria el contenido en esa dirección física
//     char* datos = solicitar_lectura_memoria(socket_memoria, direccion_fisica, args->size);

//     // Imprimir en pantalla
//     char* texto = malloc(args->size + 1);
//     memcpy(texto, datos, args->size);
//     texto[args->size] = '\0';
//     printf("[READ] PID %d leyó de memoria: %s\n", pcb->pid, texto);

//     // Loggear
//     log_info(logger, "PID: %d - Acción: LEER - Direccion Fisica: %u - Valor: %s", pcb->pid,
//      direccion_fisica, texto);

//     // Limpiar
//     free(texto);
//     free(datos);


}

void ejecutar_goto(argsGOTO* args, t_pcb* pcb){

// (Valor): Actualiza el PC o Program Counter del proceso al valor pasado por parámetro.
    pcb->pid= args->direccion;

}


void ejecutar_io(argsIO* args, int socket_kernel){

// (Dispositivo, Tiempo)
    t_buffer* buffer = buffer_create();
    
    buffer_add_string(buffer, args->dispositivo);
    buffer_add(buffer, args->tiempo, sizeof(uint32_t));
    paquete_crear_y_enviar(socket_kernel, HEADER_instruccion_IO, buffer); //ver si es el mismo que en kernel
    
}


void ejecutar_init_proc(argsINIT_PROC* args, int socket_kernel){

// (Archivo de instrucciones, Tamaño)

    t_buffer* buffer = buffer_create();
    
    buffer_add_string(buffer, args->nombre_proceso);
    buffer_add(buffer,args->tamanio,sizeof(uint32_t));
    paquete_crear_y_enviar(socket_kernel, HEADER_instruccion_INIT_PROC, buffer); //ver si es el mismo que en kernel
    
}


void ejecutar_dump_memory(int socket_kernel){

    paquete_crear_y_enviar_vacio(socket_kernel,HEADER_instruccion_DUMP_MEMORY);
}


void ejecutar_exit(int socket_kernel){

    paquete_crear_y_enviar_vacio(socket_kernel,HEADER_instruccion_EXIT);
}



// ====== FUNCIONES AUXILIARES =======


char* solicitar_lectura_memoria(int socket_memoria, uint32_t direccion_fisica, uint32_t size) {
    // Crear el paquete para enviar a Memoria
    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &direccion_fisica, sizeof(uint32_t));
    buffer_add(buffer, &size, sizeof(uint32_t));
    
    paquete_crear_y_enviar(socket_memoria, HEADER_solicitud_memoria_lectura, buffer);

    // Esperar la respuesta (payload con los datos)
    uint8_t header;
    stream_recv_header(socket_memoria, header);

    t_buffer *buffer_respuesta = buffer_create();
    stream_recv_buffer(socket_memoria, buffer_respuesta);

    char* datos = buffer_read_string(buffer_respuesta);

    buffer_destroy(buffer);
    buffer_destroy(buffer_respuesta);

    return datos;
}
