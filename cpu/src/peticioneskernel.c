#include "peticioneskernel.h"
#include "cicloInstruccion.h"


void atender_peticiones_kernel(){

    tiempoEjecucion = temporal_create ();

    while(!g_shutdown_flag){

        log_debug(logger, "Esperando recibir un proceso desde kernel...");
        

        if(g_shutdown_flag)return;

        // FASE Fetch: recibo instruccion de memoria
        t_pcb* pcb = recibir_instruccion_kernel();

        if(g_shutdown_flag)return;

        if(pcb != NULL){
            log_info(logger,"## PID: %u - FETCH - Program Counter: %u", pcb->pid, pcb->programCounter);
        }

        if(pcb == NULL){
            log_warning(logger, "Se detuvo el ciclo de instruccion por pcb NULL");
            return;
        }

        t_instruccion* instruccion = NULL;
        bool terminarEjecucion = false;
        
        while (!terminarEjecucion && !g_shutdown_flag) {

            // FASE Decode: pido a memoria la instruccion que corresponde al pcb
            instruccion = buscar_proxima_instruccion(pcb);

            if(g_shutdown_flag){
                instruccion_destruir(instruccion);
                pcb_destruir(pcb);
                return;
            }

            // FASE Execute: instrucciones y syscalls, incremento el PC
            terminarEjecucion = ejecutar_siguiente_instruccion(*instruccion, pcb);

            instruccion_destruir(instruccion);
            
            if(g_shutdown_flag){
                pcb_destruir(pcb);
                return;
            }

            // FASE Check Interrupt: verifico si kernel envio interrupcion
            if (chequear_interrupcion()) {

                if(g_shutdown_flag){
                    pcb_destruir(pcb);
                    return;
                }
                
                log_debug(logger, "Llego una interrupcion, desalojando proceso...");
                // limpiar TLB y caché, devolver PCB a Kernel
                desalojar_proceso(pcb);
                terminarEjecucion = true;

            }
        }
        pcb_destruir(pcb);
    }
}