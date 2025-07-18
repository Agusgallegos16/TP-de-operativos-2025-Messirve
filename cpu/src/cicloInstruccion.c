#include "cicloInstruccion.h"

t_pcb* recibir_instruccion_kernel(){

    t_buffer* buffer = buffer_create();
    uint8_t header;
    stream_recv_header(sockets.kernel_dispatch, &header);
    stream_recv_buffer(sockets.kernel_dispatch, buffer);
    
    if(header == HEADER_pcb){
        log_debug(logger,"Llego el PCB para ejecutar");
    }else{
        log_error(logger, "No llego el PCB para ejecutar");
        return NULL;
    }

    t_pcb* pcb = deserializar_pcb(buffer);

    buffer_destroy(buffer);

    return pcb;
}

uint8_t buscar_proxima_instruccion(t_pcb* pcb){

    // Envio PCB a Memoria
    t_buffer* buffer_serializado = buffer_create();
    buffer_add(buffer_serializado,&pcb->pid, sizeof(uint32_t));
    buffer_add(buffer_serializado,&pcb->programCounter, sizeof(uint32_t));
    paquete_crear_y_enviar(sockets.memoria, HEADER_pcb_a_ejecutar, buffer_serializado);
    buffer_destroy(buffer_serializado);

    // Recibo el header indicando proxima instruccion
    uint8_t header;
    stream_recv_header(sockets.memoria, &header);
    if (header < 0){
        log_error(logger, "Header de instruccion no valido");
    }
    
    return header;
}
    


bool ejecutar_siguiente_instruccion(uint8_t header, t_pcb* pcb){
    
    t_buffer *buffer = NULL;
    switch (header)
    {        

        case HEADER_instruccion_NOOP:

            stream_recv_empty_buffer(sockets.memoria);

            log_info(logger," PID: %u - Ejecutando: NOOP", pcb->pid);
            ejecutar_noop();

            pcb->programCounter++;

            break;


        case HEADER_instruccion_WRITE:
 
            buffer = buffer_create();
            stream_recv_buffer(sockets.memoria, buffer);
            argsWRITE* argsw = deserializar_write(buffer->stream);

            log_info(logger," PID: %u - Ejecutando: WRITE - Direccion: %u Valor: %s", pcb->pid, argsw->direccion, argsw->valor);
            ejecutar_write(argsw,logger,pcb);

            free(argsw);
            buffer_destroy(buffer);

            pcb->programCounter++;

            break;

        
        case HEADER_instruccion_READ:

            buffer = buffer_create();
            stream_recv_buffer(sockets.memoria, buffer);
            argsREAD* argsr = deserializar_read(buffer->stream);

            log_info(logger," PID: %u - Ejecutando: READ - Direccion: %u Size: %u" , pcb->pid, argsr->direccion, argsr->size);

            ejecutar_read(argsr,logger,pcb);

            free(argsr);
            buffer_destroy(buffer);            

            pcb->programCounter++;

            break;
        
        
        case HEADER_instruccion_GOTO:

            buffer = buffer_create();
            stream_recv_buffer(sockets.memoria, buffer);
            argsGOTO* argsg = deserializar_goto(buffer->stream);

            log_info(logger," PID: %u - Ejecutando: GOTO - Direccion: %u", pcb->pid ,argsg->direccion);

            ejecutar_goto(argsg,pcb);

            free(argsg);
            buffer_destroy(buffer);            

            break;
    

        case HEADER_instruccion_IO:

            buffer = buffer_create();
            stream_recv_buffer(sockets.memoria, buffer);
            argsIO* argsi = deserializar_io(buffer->stream);

            log_info(logger," PID: %u - Ejecutando: IO - Dispositivo: %s Tiempo: %u", pcb->pid, argsi->dispositivo, argsi->tiempo);

            ejecutar_io(argsi,pcb);

            free(argsi);
            buffer_destroy(buffer);   

            pcb->programCounter++;

            break;
    
    
        case HEADER_instruccion_INIT_PROC:

            buffer = buffer_create();
            stream_recv_buffer(sockets.memoria, buffer);
            argsINIT_PROC* args = deserializar_init_proc(buffer->stream);

            log_info(logger," PID: %u - Ejecutando: INIT PROC - Proceso: %s Tamanio: %u", pcb->pid, args->nombre_proceso, args->tamanio);

            ejecutar_init_proc(args,pcb);

            free(args);
            buffer_destroy(buffer);            

            pcb->programCounter++;

            break;
    

        case HEADER_instruccion_DUMP_MEMORY:

            stream_recv_empty_buffer(sockets.memoria);

            log_info(logger," PID: %u - Ejecutando: DUMP MEMORY", pcb->pid);

            ejecutar_dump_memory(pcb);

            pcb->programCounter++;

            break;
    

        case HEADER_instruccion_EXIT:

            stream_recv_empty_buffer(sockets.memoria);

            log_info(logger," PID: %u - Ejecutando: EXIT", pcb->pid);

            ejecutar_exit(pcb);

            pcb->programCounter++;

            break;
    

        default:

            log_error(logger, "Llego una instruccion desconocida");
            
            return true;

    }
    return false;
    
}