#include "cicloInstruccion.h"
#include "peticioneskernel.h"

//dependiendo del header que recibo, me fijo si uso una funcion para recibir pcb
t_pcb* recibir_instruccion_kernel(int socket){

    // recibo el buffer
    t_buffer* buffer = buffer_create();
    stream_recv_buffer (socket, buffer);
    t_pcb* pcb = deserializar_pcb(buffer);

    buffer_destroy(buffer);

    return pcb;
}

t_instruccion* buscar_proxima_instruccion(t_pcb* pcb, int socket_memoria){

    // para enviar pcb a memoria
    // Serializamos el PCB
    t_buffer *buffer_serializado = serializar_pcb(pcb);

    // Usamos el header definido para este propósito 
    uint8_t header = HEADER_pcb_a_ejecutar;

    // Enviamos el paquete
    paquete_crear_y_enviar(socket_memoria, header, buffer_serializado);

    // Liberamos el buffer después de enviar
    free(buffer_serializado->stream);
    free(buffer_serializado);

    // recibo el char que contiene a la instruccion
    // Paso 1: recibo el header
    uint8_t header = stream_recv_header(socket_memoria);

    // acá se van a deserializar la instruccion y sus argumentos
    t_instruccion* instr = malloc(sizeof(t_instruccion));

    // funcion que verifica el header, y dependiendo de la instruccion que llego, hace lo que le pideron.
    // verificarInstruccion(header); ----> falta implementar, es para meter todo lo que viene ahora, ahi

    switch (header)
    {
        // los return son para cuando arme la funcion

        case HEADER_instruccion_NOOP:
            // Representa la instrucción No Operation, es decir, va a consumir solamente el tiempo del 
            // ciclo de instrucción.
            stream_recv_empty_buffer(socket_memoria);
            
            instr->nombre = header;
            instr->argumentos = NULL;
            
            sleep(250);  // asi estaba en config
            log_info(logger," PID: <PID> - Ejecutando: NOOP");

            break;


        case HEADER_instruccion_WRITE:
        // (Dirección, Datos): Escribe los datos del parámetro datos en la dirección física obtenida
        // a partir de la dirección lógica que se encuentra en el parámetro Dirección, el campo
        // datos será siempre una cadena de caracteres sin espacios.
            t_buffer *buffer = malloc(sizeof(t_buffer));
            stream_recv_buffer(socket_memoria, buffer);

            ArgsWRITE* args = deserializar_write(buffer->stream);

            log_info(logger," PID: <PID> - Ejecutando: WRITE - <%u> - <%s>", instruccion->argumentos, instruccion->nombre);

            ejecutar_write(args);
            free(args);
            free(buffer);

            break;

        
        case HEADER_instruccion_READ:
        // (Dirección, Tamaño): Lee el valor de memoria correspondiente a la dirección física obtenida 
        // a partir de la dirección lógica que se encuentra en el parámetro Dirección, de un tamaño
        // determinado por el parámetro Tamaño y lo imprime por pantalla y en el Log 
        // Obligatorio correspondiente.
            t_buffer *buffer = malloc(sizeof(t_buffer));
            stream_recv_buffer(socket_memoria, buffer);
        
            ArgsREAD* args = deserializar_read(buffer->stream);

            log_info(logger," PID: <PID> - Ejecutando: WRITE - <%u> - <%s>", instruccion->argumentos, instruccion->nombre);

            ejecutar_write(args);
            free(args);
            eliminar_buffer(buffer);            
            break;
        
        
        case HEADER_instruccion_GOTO:
        // (Valor): Actualiza el PC o Program Counter del proceso al valor pasado por parámetro.
            t_buffer *buffer = malloc(sizeof(t_buffer));
            stream_recv_buffer(socket_memoria, buffer);

            ArgsREAD* args = deserializar_goto(buffer->stream);

            log_info(logger," PID: <PID> - Ejecutando: GOTO - <%u> - <%s>", instruccion->argumentos, instruccion->nombre);

            ejecutar_goto(args);
            free(args);
            eliminar_buffer(buffer);

            break;
    

        case HEADER_instruccion_IO:
        // (Dispositivo, Tiempo)
            t_buffer *buffer = malloc(sizeof(t_buffer));
            stream_recv_buffer(socket_memoria, buffer);

            ArgsIO* args = deserializar_io(buffer->stream);

            log_info(logger," PID: <PID> - Ejecutando: IO - <%u> - <%s>", instruccion->argumentos, instruccion->nombre);

            ejecutar_io(args);
            free(args);
            eliminar_buffer(buffer);
            break;
    
    
        case HEADER_instruccion_INIT_PROC:
        // (Archivo de instrucciones, Tamaño)
            t_buffer *buffer = malloc(sizeof(t_buffer));
            stream_recv_buffer(socket_memoria, buffer);

            ArgsINIT_PROC* args = deserializar_init_proc(buffer->stream);

            log_info(logger," PID: <PID> - Ejecutando: INIT PROC - <%u> - <%s>", instruccion->argumentos, instruccion->nombre);

            ejecutar_init_proc(args);
            free(args);
            eliminar_buffer(buffer);
            break;
    

        case HEADER_instruccion_DUMP_MEMORY:
            stream_recv_empty_buffer(socket_memoria);

            instr->nombre = header;
            instr->argumentos = NULL;

            ejecutar_dump_memory();

            break;
    

        case HEADER_instruccion_EXIT:
            stream_recv_empty_buffer(socket_memoria); 
    
            instr->nombre = header;
            instr->argumentos = NULL;
    
            ejecutar_exit();

            break;
    

        default:
            free(instr);
            return NULL;

    // logear un error de header incorrecto (no es una instruccion)
    }

    // Liberar buffer
    free(buffer->stream);
    free(buffer);

    return instr;

}
    


// instruccion_destroy(t_instruccion* instruccion){
    
//}


// t_instruccion* deserializar_instruccion(t_buffer* buffer, t_header header) {
//     t_instruccion* instruccion = malloc(sizeof(t_instruccion));
//     instruccion->nombre = opcode;

//     switch(header) {
//         case HEADER_instruccion_WRITE:
//             instruccion->argumentos = deserializar_write(buffer);
//             break;
//         case HEADER_instruccion_READ:
//             instruccion->argumentos = deserializar_read(buffer);
//             break;
//         case HEADER_instruccion_GOTO:
//             instruccion->argumentos = deserializar_goto(buffer);
//             break;
//         case HEADER_instruccion_IO:
//             instruccion->argumentos = deserializar_io(buffer);
//             break;
//         case HEADER_instruccion_INIT_PROC:
//             instruccion->argumentos = deserializar_init_proc(buffer);
//             break;
//         default:
//             //fprintf(stderr, "Instrucción desconocida\n");-------> agregar un log
//             free(instruccion);
//             return NULL;
//     }

//     return instruccion;
// }