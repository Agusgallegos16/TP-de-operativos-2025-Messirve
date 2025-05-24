#include "cicloInstruccion.h"

t_pcb* recibir_instruccion_kernel(int socket){

    t_buffer* buffer = buffer_create();
    stream_recv_buffer (socket, buffer);
    t_pcb* pcb = deserializar_pcb(buffer);

    buffer_destroy(buffer);

    return pcb;
}

t_header* buscar_proxima_instruccion(t_pcb* pcb, int socket_memoria){

    // Envio PCB a Memoria
    t_buffer *buffer_serializado = serializar_pcb(pcb);
    paquete_crear_y_enviar(socket_memoria, HEADER_pcb_a_ejecutar, buffer_serializado);
    buffer_destroy(buffer_serializado);

    // Recibo el header indicando proxima instruccion
    uint8_t header = stream_recv_header(socket_memoria);


    return header;
}
    


bool ejecutar_siguiente_instruccion(t_header* header, t_pcb* pcb, int socket_memoria, t_log* logger, int socket_kernel){
    switch (header)
    {        

        case HEADER_instruccion_NOOP:

            stream_recv_empty_buffer(socket_memoria);

            log_info(logger," PID: <%u> - Ejecutando: NOOP", pcb->pid);
            ejecutar_noop();

            pcb->programCounter++;

            break;


        case HEADER_instruccion_WRITE:
 
            t_buffer *buffer = buffer_create();
            stream_recv_buffer(socket_memoria, buffer);
            ArgsWRITE* args = deserializar_write(buffer->stream);

            log_info(logger," PID: <%u> - Ejecutando: WRITE - <%s>", pcb->pid, args);
            ejecutar_write(args,logger,socket_memoria);

            free(args);
            buffer_destroy(*buffer);

            pcb->programCounter++;

            break;

        
        case HEADER_instruccion_READ:

            t_buffer *buffer = buffer_create();
            stream_recv_buffer(socket_memoria, buffer);
            ArgsREAD* args = deserializar_read(buffer->stream);

            log_info(logger," PID: <%u> - Ejecutando: READ - <%s>", pcb->pid, args);

            ejecutar_read(args,logger,socket_memoria);

            free(args);
            buffer_destroy(*buffer);            

            pcb->programCounter++;

            break;
        
        
        case HEADER_instruccion_GOTO:

            t_buffer *buffer = buffer_create();
            stream_recv_buffer(socket_memoria, buffer);
            ArgsGOTO* args = deserializar_goto(buffer->stream);

            log_info(logger," PID: <%u> - Ejecutando: GOTO - <%s>", pcb->pid ,args);

            ejecutar_goto(args,pcb);

            free(args);
            buffer_destroy(*buffer);            

            break;
    

        case HEADER_instruccion_IO:

            t_buffer *buffer = buffer_create();
            stream_recv_buffer(socket_memoria, buffer);
            ArgsIO* args = deserializar_io(buffer->stream);

            log_info(logger," PID: <%u> - Ejecutando: IO - <%s>", pcb->pid, args);

            ejecutar_io(args,socket_kernel);

            free(args);
            buffer_destroy(*buffer);   

            pcb->programCounter++;

            break;
    
    
        case HEADER_instruccion_INIT_PROC:

            t_buffer *buffer = buffer_create();
            stream_recv_buffer(socket_memoria, buffer);
            ArgsINIT_PROC* args = deserializar_init_proc(buffer->stream);

            log_info(logger," PID: <%u> - Ejecutando: INIT PROC - <%s>", pcb->pid, args);

            ejecutar_init_proc(args,socket_kernel);

            free(args);
            buffer_destroy(*buffer);            

            pcb->programCounter++;

            break;
    

        case HEADER_instruccion_DUMP_MEMORY:

            stream_recv_empty_buffer(socket_memoria);

            log_info(logger," PID: <%u> - Ejecutando: DUMP MEMORY - <%s>", pcb->pid, args);

            ejecutar_dump_memory(socket_kernel);

            pcb->programCounter++;

            break;
    

        case HEADER_instruccion_EXIT:

            stream_recv_empty_buffer(socket_memoria);

            log_info(logger," PID: <%u> - Ejecutando: EXIT - <%s>", pcb->pid, args);

            ejecutar_exit(socket_kernel);

            pcb->programCounter++;

            break;
    

        default:
            return NULL;

    // logear un error de header incorrecto (no es una instruccion)
    }
    return false;
    
}