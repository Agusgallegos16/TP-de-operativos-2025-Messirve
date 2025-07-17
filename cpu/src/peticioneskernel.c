#include "peticioneskernel.h"
#include "cicloInstruccion.h"


void atender_peticiones_kernel(int socket_kernel, int socket_interrupt, int socket_memoria){

    bool interrupcion = true;
    tiempoEjecucion = temporal_create ();

    while(interrupcion){
            
        // FASE Fetch: recibo PID y PC de la intruccion
        t_pcb* pcb = recibir_instruccion_kernel (socket_kernel);

        if(pcb != NULL){
            log_info(logger,"PID: <%u> - FETCH - Program Counter: <%u>", pcb->pid, pcb->programCounter);
        }

        uint8_t header;
        bool terminarEjecucion = false;
        while (!terminarEjecucion) {

            // FASE Check Interrupt: verifico si kernel envio interrupcion
            if (chequear_interrupcion(socket_interrupt)) {

                // limpiar TLB y caché, devolver PCB a Kernel
                desalojar_proceso(pcb);
                terminarEjecucion = true;
            }

            // FASE Decode: pido a memoria la instruccion que corresponde al pcb
            header = buscar_proxima_instruccion(pcb, socket_memoria);

            // FASE Execute: instrucciones y syscalls, incremento el PC
            terminarEjecucion = ejecutar_siguiente_instruccion(header, pcb, socket_memoria, socket_kernel);
        }

    }
}