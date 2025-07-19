#include "peticioneskernel.h"
#include "cicloInstruccion.h"


void atender_peticiones_kernel(){

    bool interrupcion = true;
    tiempoEjecucion = temporal_create ();

    while(interrupcion){

        log_debug(logger, "Esperando recibir un proceso desde kernel...");
            
        t_pcb* pcb = recibir_instruccion_kernel();

        if(pcb != NULL){
            log_info(logger,"PID: <%u> - FETCH - Program Counter: <%u>", pcb->pid, pcb->programCounter);
        }

        if(pcb == NULL){
            log_warning(logger, "Finalizando por pcb NULL");
            break;
        }

        t_instruccion* instruccion;
        bool terminarEjecucion = false;
        while (!terminarEjecucion) {

            // FASE Fetch: recibo instruccion de memoria
            // FASE Decode: pido a memoria la instruccion que corresponde al pcb
            instruccion = buscar_proxima_instruccion(pcb);

            
            // FASE Execute: instrucciones y syscalls, incremento el PC
            terminarEjecucion = ejecutar_siguiente_instruccion(*instruccion, pcb);

            free(instruccion);

            log_debug(logger, "Chequeando interrupciones...");

            // FASE Check Interrupt: verifico si kernel envio interrupcion
            if (chequear_interrupcion()) {

                log_debug(logger, "Llego una interrupcion, desalojando proceso...");
                // limpiar TLB y caché, devolver PCB a Kernel
                desalojar_proceso(pcb);
                terminarEjecucion = true;
            }
        }

    }
}