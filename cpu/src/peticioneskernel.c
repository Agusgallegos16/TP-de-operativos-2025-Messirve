#include "peticioneskernel.h"
#include "cicloInstruccion.h"


void atender_peticiones_kernel(int socket_kernel, int socket_interrupt, int socket_memoria, t_log* logger){

    bool interrupcion = true;

    while(interrupcion){
            
        // FASE Fetch: recibo PID y PC de la intruccion
        t_pcb* pcb = recibir_instruccion_kernel (socket_kernel);

        //meter log en un if
        log_info(logger,"PID: <%u> - FETCH - Program Counter: <%u>", pcb->pid, pcb->programCounter);

        t_header* header;
        bool terminarEjecucion = false;
        while (!terminarEjecucion) {

            // FASE Check Interrupt: verifico si kernel envio interrupcion
            if (chequear_interrupcion(socket_interrupt, logger)) {

                // limpiar TLB y caché, devolver PCB a Kernel
                desalojar_proceso(pcb, socket_kernel, socket_memoria, logger);
                terminarEjecucion = true;
                continue;
            }

            // FASE Decode: pido a memoria la instruccion que corresponde al pcb
            header = buscar_proxima_instruccion(pcb, socket_memoria);

            // FASE Execute: instrucciones y syscalls, incremento el PC
            terminarEjecucion = ejecutar_siguiente_instruccion(header, pcb, socket_memoria, logger, socket_kernel);
        }

        free(header);

    }
}