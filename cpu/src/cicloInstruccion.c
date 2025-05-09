#include "cicloInstruccion.h"

//dependiendo del header que recibo, me fijo si uso una funcion para recibir pcb
t_pcb* recibir_instruccion_kernel(int socket){

//recibo el mensaje
    
//t_instruccion* instruccion;

//recibo el header
// uint8_t header = stream_recv_header(socket);
// instruccion->header = header;

//recibo el buffer
    t_buffer* buffer = buffer_create();
    stream_recv_buffer (socket, buffer);
    t_pcb* pcb = deserializar_pcb(buffer);

    buffer_destroy(buffer);

    return pcb;
}

t_instruccion* buscar_proxima_instruccion(t_pcb* pcb, int socket_memoria){

    t_instruccion* instruccion;

    // enviar solo el PC

    // enviar pcb a memoria
    // Serializamos el PCB
    t_buffer *buffer_serializado = serializar_pcb(pcb);


    // Usamos el header definido para este propósito 
    uint8_t header = HEADER_pcb_a_ejecutar;

    // Enviamos el paquete
    paquete_crear_y_enviar(socket_memoria, header, buffer_serializado);

    // Liberamos el buffer después de enviar
    free(buffer_serializado->stream);
    free(buffer_serializado);

    //recibo el char que contiene a la instruccion
    // Paso 1: recibo el header
    uint8_t header = stream_recv_header(socket_memoria);

    // Validación opcional del header
    //funcion que verifica el header, y dependiendo de la instruccion que llego, hace lo que le pideron.
    verificarInstruccion();

    if (header == HEADER_instruccion_NOOP) {
        // Representa la instrucción No Operation, es decir, va a consumir solamente el tiempo del 
        // ciclo de instrucción.
        stream_recv_empty_buffer(socket_memoria);
    }
    if (header == HEADER_instruccion_WRITE) {
        // (Dirección, Datos): Escribe los datos del parámetro datos en la dirección física obtenida
        // a partir de la dirección lógica que se encuentra en el parámetro Dirección, el campo
        // datos será siempre una cadena de caracteres sin espacios.
        t_buffer *buffer = malloc(sizeof(t_buffer));
        stream_recv_buffer(socket_memoria, buffer);
        //deserializar
    }
    if (header == HEADER_instruccion_READ) {
        // (Dirección, Tamaño): Lee el valor de memoria correspondiente a la dirección física obtenida 
        // a partir de la dirección lógica que se encuentra en el parámetro Dirección, de un tamaño
        // determinado por el parámetro Tamaño y lo imprime por pantalla y en el Log 
        // Obligatorio correspondiente.
        t_buffer *buffer = malloc(sizeof(t_buffer));
        stream_recv_buffer(socket_memoria, buffer);
    }
    if (header == HEADER_instruccion_GOTO) {
        // (Valor): Actualiza el PC o Program Counter del proceso al valor pasado por parámetro.
        t_buffer *buffer = malloc(sizeof(t_buffer));
        stream_recv_buffer(socket_memoria, buffer);
    }
    if (header == HEADER_instruccion_IO) {
        // (Dispositivo, Tiempo)
        t_buffer *buffer = malloc(sizeof(t_buffer));
        stream_recv_buffer(socket_memoria, buffer);
    }
    if (header == HEADER_instruccion_INIT_PROC) {
        // (Archivo de instrucciones, Tamaño)
        t_buffer *buffer = malloc(sizeof(t_buffer));
        stream_recv_buffer(socket_memoria, buffer);
    }
    if (header == HEADER_instruccion_DUMP_MEMORY) {
        stream_recv_empty_buffer(socket_memoria);
    }
    if (header == HEADER_instruccion_EXIT) {
        stream_recv_empty_buffer(socket_memoria); 
    }
    else{
    // logear un error de header incorrecto (no es una instruccion)
    }


// Estos pasos solo se hacen si recibo instrucciones y argumentos, sino con el header estoy.
// Se hacen una vez que identifique el header, dentro del if
// Hay que crear una estructura para cada instruccion con argumentos.
    
    // Paso 2: recibo el buffer con el string serializado
    t_buffer *buffer = malloc(sizeof(t_buffer));
    stream_recv_buffer(socket_memoria, buffer);

    // Paso 3: deserializo el string
    char *instruccion = malloc(buffer->size + 1); // +1 para '\0'
    memcpy(instruccion, buffer->stream, buffer->size);
    instruccion[buffer->size] = '\0'; // null-terminate

    // Liberar buffer
    free(buffer->stream);
    free(buffer);

    return instruccion;

}

bool cpu_ejecutar_siguiente_instruccion(t_pcb* instruccion){
    
    return false;
}

// instruccion_destroy(t_instruccion* instruccion){
    
//}


