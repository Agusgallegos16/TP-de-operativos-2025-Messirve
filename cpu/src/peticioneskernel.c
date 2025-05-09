#include "peticioneskernel.h"

// typedef struct {
//     int header;
//     int pid;
//     int pc;
// } t_instruccion;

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

char* buscar_proxima_instruccion(t_pcb* pcb){
    char* instruccion;

    //enviar pcb a memoria
    // Serializamos el PCB
    t_buffer *buffer_serializado = serializar_pcb(pcb);

    // Usamos el header definido para este propósito (ajustalo según tu protocolo)
    uint8_t header = ENVIAR_PCB; // Por ejemplo, un enum del protocolo

    // Enviamos el paquete
    paquete_crear_y_enviar(socket_memoria, header, buffer_serializado);

    // Liberamos el buffer después de enviar
    free(buffer_serializado->stream);
    free(buffer_serializado);

    //recibo el char que contiene a la instruccion
    // Paso 1: recibo el header
    uint8_t header = stream_recv_header(socket_memoria);

    // Validación opcional del header
    if (header != ENVIAR_INSTRUCCION) {
        fprintf(stderr, "Error: se esperaba ENVIAR_INSTRUCCION y se recibió otro header.\n");
        return NULL;
    }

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


atender_peticiones_kernel(){

    bool interrupcion = true;

    while(interrupcion){
            
        // Recibo de kernel: - PID (Libro que nos dice KERNEL que leamos) 
        //                   - PC  (Desde donde nos quedamos, para seguir leyendolo. Si es nuevo, desde el inicio)
        // Deserializo
        // OK

        // FASE Fetch: buscar la proxima intruccion a ejecutar. Cada instruccion deberá ser pedida a Memoria usando el
        // Program Counter, que representaa el numero de instruccion a buscar relativo al hilo en efejucion
        int socket;
        t_pcb* pcb = recibir_instruccion_kernel (socket);
        
        // Envia el PC a memoria y recibe la instruccion
        char* instruccion = buscar_proxima_instruccion(pcb);

        // FASE Decode: interpretar que instruccion va a ejecutarse y si la misma requiere de una traduccion de
        // direccion logica a direccion fisica
        // Instrucciones: NOOP, WRITE, READ, GOTO, IO, INIT_PROC, DUMP_MEMORY, EXIT
    
        bool terminarEjecucion = false;
        while (!terminarEjecucion) {
            // FASE Execute: dependiendo de si es una instruccion o una interrupcion
            // Instrucciones: NOOP, WRITE, READ, GOTO
            // Si recibo una Syscall, depende de la accion de kernel
            // Interrupciones: IO, INIT_PROC, DUMP_MEMORY, EXIT
            // Incremento el PC (si no fue modificado en GOTO)

            
            terminarEjecucion = cpu_ejecutar_siguiente_instruccion(instruccion);
        }

        instruccion_destroy(instruccion);
            
        // FASE Check Interrupt: se debe chequear si Kernel nos envio una iterrupcion al PID que se esta
        // ejecutando, si es así se devuelve el PID y el PC actualizado a Kernel con motivo de la
        // interrupcion. Caso contrario se descarta la interrupcion
        //mientras no haya interrupciones, sigo haciendo fetch y execute
        //chequear si va aca o dentro de la funcion del while



    }
}