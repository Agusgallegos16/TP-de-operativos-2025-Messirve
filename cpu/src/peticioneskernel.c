#include "peticioneskernel.h"
#include "cicloInstruccion.h"


atender_peticiones_kernel(int socket_kernel, int socket_memoria, t_log* logger){

    bool interrupcion = true;

    while(interrupcion){
            
        // Recibo de kernel: - PID (Libro que nos dice KERNEL que leamos) 
        //                   - PC  (Desde donde nos quedamos, para seguir leyendolo. Si es nuevo, desde el inicio)
        // Deserializo
        // OK

        // FASE Fetch: buscar la proxima intruccion a ejecutar. Cada instruccion deberá ser pedida a Memoria usando el
        // Program Counter, que representaa el numero de instruccion a buscar relativo al hilo en efejucion
        
        t_pcb* pcb = recibir_instruccion_kernel (socket_kernel);

        log_info(logger,"PID: <%u> - FETCH - Program Counter: <%u>", pcb->pid, pcb->programCounter);


        // FASE Decode: 
        // Le pido a memoria la instruccion que corresponde al pcb

        t_header* header = buscar_proxima_instruccion(pcb, socket_memoria);


        bool terminarEjecucion = false;
        while (!terminarEjecucion) {
            // FASE Execute: 
            // Instrucciones a ejecutar: NOOP, WRITE, READ, GOTO
            // Instrucciones con syscall: IO, INIT_PROC, DUMP_MEMORY, EXIT
            // Incremento el PC (si no fue modificado en GOTO)
            
            terminarEjecucion = ejecutar_siguiente_instruccion(header, pcb, socket_memoria, logger, socket_kernel);
        }

        free(header);
            
        // FASE Check Interrupt: se debe chequear si Kernel nos envio una iterrupcion al PID que se esta
        // ejecutando, si es así se devuelve el PID y el PC actualizado a Kernel con motivo de la
        // interrupcion. Caso contrario se descarta la interrupcion
        // mientras no haya interrupciones, sigo haciendo fetch y execute
        // chequear si va aca o dentro de la funcion del while

    }
}