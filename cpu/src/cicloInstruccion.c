#include "cicloInstruccion.h"

t_pcb* recibir_instruccion_kernel(){

    t_buffer* buffer = NULL;
    uint8_t header;
    
    if(g_shutdown_flag)return NULL;

    int exito = paquete_recibir_con_interrupcion(sockets.kernel_dispatch, &header, &buffer);

    if (exito < 0){

        log_info(logger, "Kernel se desconecto");
        return NULL;
    }
    
    if(header == HEADER_pcb){
        log_debug(logger,"Llego el PCB para ejecutar");
    }else{
        log_info(logger, "Se detuvo el Ciclo de Instruccion");
        return NULL;
    }

    t_pcb* pcb = deserializar_pcb(buffer);

    buffer_destroy(buffer);

    return pcb;
}

t_instruccion* buscar_proxima_instruccion(t_pcb* pcb){

    // Envio PCB a Memoria
    t_buffer* buffer_serializado = buffer_create();
    buffer_add(buffer_serializado,&pcb->pid, sizeof(uint32_t));
    buffer_add(buffer_serializado,&pcb->programCounter, sizeof(uint32_t));

    log_debug(logger, "Enviando a memoria el pid: %u con pc: %u", pcb->pid, pcb->programCounter);
    paquete_crear_y_enviar(sockets.memoria, HEADER_pcb_a_ejecutar, buffer_serializado);
    buffer_destroy(buffer_serializado);

    // Recibo el header indicando proxima instruccion
    uint8_t header;
    t_buffer* buffer = NULL;
    if (paquete_recibir(sockets.memoria, &header, &buffer) == 0){
        log_info(logger, "Memoria se desconecto");
        return NULL;
    } else if (header < 0){
        // log_error(logger, "Header de instruccion no valido");
    } else{
        // log_debug(logger, "Se recibio una instruccion de memoria");
    }

    t_instruccion* instruccion = malloc(sizeof(t_instruccion));
    instruccion->header = header;
    instruccion->buffer = buffer;
    
    return instruccion;
}
    

bool ejecutar_siguiente_instruccion(t_instruccion instruccion, t_pcb* pcb){
    
    if (g_shutdown_flag){
        log_debug(logger, "Llego una señal de shutdown");
        instruccion_destruir(&instruccion);
        close(sockets.kernel_dispatch);
        close(sockets.kernel_interrupt);
        close(sockets.memoria);
        return false;
    }

    uint8_t header = instruccion.header;
    t_buffer* buffer = instruccion.buffer;
    switch (header)
    {        

        case HEADER_instruccion_NOOP:

            log_info(logger,"## PID: %u - Ejecutando: NOOP", pcb->pid);
            ejecutar_noop();

            pcb->programCounter++;

            break;


        case HEADER_instruccion_WRITE:
 
            argsWRITE* argsw = deserializar_write(buffer);

            log_info(logger,"## PID: %u - Ejecutando: WRITE - Direccion: %u Valor: %s", pcb->pid, argsw->direccion, argsw->valor);
            ejecutar_write(argsw,logger,pcb);

            free(argsw->valor);
            free(argsw);

            pcb->programCounter++;

            break;

        
        case HEADER_instruccion_READ:

            argsREAD* argsr = deserializar_read(buffer);

            log_info(logger,"## PID: %u - Ejecutando: READ - Direccion: %u Size: %u" , pcb->pid, argsr->direccion, argsr->size);
            ejecutar_read(argsr,logger,pcb);

            free(argsr);           

            pcb->programCounter++;

            break;
        
        
        case HEADER_instruccion_GOTO:

            argsGOTO* argsg = deserializar_goto(buffer);

            log_info(logger,"## PID: %u - Ejecutando: GOTO - Direccion: %u", pcb->pid ,argsg->direccion);

            ejecutar_goto(argsg,pcb);

            free(argsg);           

            break;
    

        case HEADER_instruccion_IO:

            argsIO* argsi = deserializar_io(buffer);

            log_info(logger,"## PID: %u - Ejecutando: IO - Dispositivo: %s Tiempo: %u", pcb->pid, argsi->dispositivo, argsi->tiempo);

            pcb->programCounter++;

            ejecutar_io(argsi,pcb);

            tlb_desalojar_proceso();
            cache_desalojar_proceso(pcb->pid);

            free(argsi->dispositivo);
            free(argsi);  

            return true;
    
    
        case HEADER_instruccion_INIT_PROC:

            argsINIT_PROC* argsp = deserializar_init_proc(buffer);

            log_info(logger,"## PID: %u - Ejecutando: INIT PROC - Proceso: %s Tamanio: %u", pcb->pid, argsp->nombre_proceso, argsp->tamanio);

            ejecutar_init_proc(argsp,pcb);

            free(argsp->nombre_proceso);
            free(argsp);            

            pcb->programCounter++;

            break;
    

        case HEADER_instruccion_DUMP_MEMORY:

            log_info(logger,"## PID: %u - Ejecutando: DUMP MEMORY", pcb->pid);

            pcb->programCounter++;
            
            ejecutar_dump_memory(pcb);

            tlb_desalojar_proceso();
            cache_desalojar_proceso(pcb->pid);

            return true;
    

        case HEADER_instruccion_EXIT:

            log_info(logger,"## PID: %u - Ejecutando: EXIT", pcb->pid);

            ejecutar_exit(pcb);
            
            tlb_desalojar_proceso();
            cache_desalojar_proceso(pcb->pid);

            return true;
    

        default:

            log_info(logger, "Llego una instruccion desconocida");
            
            return true;

    }
    
    return false;
}