#include "peticioneskernel.h"
#include "cicloInstruccion.h"

// typedef struct {
//     int header;
//     int pid;
//     int pc;
// } t_instruccion;

// //dependiendo del header que recibo, me fijo si uso una funcion para recibir pcb
// t_pcb* recibir_instruccion_kernel(int socket){

// //recibo el mensaje
    
// //t_instruccion* instruccion;

// //recibo el header
// // uint8_t header = stream_recv_header(socket);
// // instruccion->header = header;

// //recibo el buffer
//     t_buffer* buffer = buffer_create();
//     stream_recv_buffer (socket, buffer);
//     t_pcb* pcb = deserializar_pcb(buffer);

//     buffer_destroy(buffer);

//     return pcb;
// }

// char* buscar_proxima_instruccion(t_pcb* pcb, int socket_memoria){
//     char* instruccion;

//     //enviar pcb a memoria
//     // Serializamos el PCB
//     t_buffer *buffer_serializado = serializar_pcb(pcb);

//     // Usamos el header definido para este propósito (ajustalo según tu protocolo)
//     uint8_t header = HEADER_pcb_a_ejecutar;

//     // Enviamos el paquete
//     paquete_crear_y_enviar(socket_memoria, header, buffer_serializado);

//     // Liberamos el buffer después de enviar
//     free(buffer_serializado->stream);
//     free(buffer_serializado);

//     //recibo el char que contiene a la instruccion
//     // Paso 1: recibo el header
//     uint8_t header = stream_recv_header(socket_memoria);

//     // Validación opcional del header
//     //funcion que verifica el header, y dependiendo de la instruccion que llego, hace lo que le pideron.
//     verificarInstruccion();

//     if (header == HEADER_instruccion_NOOP) {
//         // Representa la instrucción No Operation, es decir, va a consumir solamente el tiempo del 
//         // ciclo de instrucción.
//     }
//     if (header == HEADER_instruccion_WRITE) {
//         // (Dirección, Datos): Escribe los datos del parámetro datos en la dirección física obtenida
//         // a partir de la dirección lógica que se encuentra en el parámetro Dirección, el campo
//         // datos será siempre una cadena de caracteres sin espacios.
//     }
//     if (header == HEADER_instruccion_READ) {
//         // (Dirección, Tamaño): Lee el valor de memoria correspondiente a la dirección física obtenida 
//         // a partir de la dirección lógica que se encuentra en el parámetro Dirección, de un tamaño
//         // determinado por el parámetro Tamaño y lo imprime por pantalla y en el Log 
//         // Obligatorio correspondiente.
//     }
//     if (header == HEADER_instruccion_GOTO) {
//         //  (Valor): Actualiza el PC o Program Counter del proceso al valor pasado por parámetro.
//     }
//     if (header == HEADER_instruccion_IO) {
//         // (Dispositivo, Tiempo)
//     }
//     if (header == HEADER_instruccion_INIT_PROC) {
//         // (Archivo de instrucciones, Tamaño)
//     }
//     if (header == HEADER_instruccion_DUMP_MEMORY) {
//         //
//     }
//     if (header == HEADER_instruccion_EXIT) {
//         // 
//     }
//     else{
//     // logear un error de header incorrecto (no es una instruccion)
//     }


// // Estos pasos solo se hacen si recibo instrucciones y argumentos, sino con el header estoy.
// // Se hacen una vez que identifique el header, dentro del if
// // Hay que crear una estructura para cada instruccion con argumentos.
    
//     // Paso 2: recibo el buffer con el string serializado
//     t_buffer *buffer = malloc(sizeof(t_buffer));
//     stream_recv_buffer(socket_memoria, buffer);

//     // Paso 3: deserializo el string
//     char *instruccion = malloc(buffer->size + 1); // +1 para '\0'
//     memcpy(instruccion, buffer->stream, buffer->size);
//     instruccion[buffer->size] = '\0'; // null-terminate

//     // Liberar buffer
//     free(buffer->stream);
//     free(buffer);

//     return instruccion;

// }

// bool cpu_ejecutar_siguiente_instruccion(t_pcb* instruccion){
    
//     return false;
// }

// // instruccion_destroy(t_instruccion* instruccion){
    
// //}

typedef struct {
    uint8_t header;
    void* argumentos;
} t_instruccion;

atender_peticiones_kernel(int socket_kernel, int socket_memoria){

    bool interrupcion = true;

    while(interrupcion){
            
        // Recibo de kernel: - PID (Libro que nos dice KERNEL que leamos) 
        //                   - PC  (Desde donde nos quedamos, para seguir leyendolo. Si es nuevo, desde el inicio)
        // Deserializo
        // OK

        // FASE Fetch: buscar la proxima intruccion a ejecutar. Cada instruccion deberá ser pedida a Memoria usando el
        // Program Counter, que representaa el numero de instruccion a buscar relativo al hilo en efejucion
        t_pcb* pcb = recibir_instruccion_kernel (socket_kernel);
        
        // Envia el PC a memoria y recibe la instruccion
        t_instruccion* instruccion = buscar_proxima_instruccion(pcb, socket_memoria);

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
        // mientras no haya interrupciones, sigo haciendo fetch y execute
        // chequear si va aca o dentro de la funcion del while

    }
}