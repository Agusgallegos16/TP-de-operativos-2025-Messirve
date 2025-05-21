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
            
            terminarEjecucion = ejecutar_siguiente_instruccion(header, pcb, socket_memoria, logger, socket_kernel);
        }

        instruccion_destroy(instruccion);
            
        // FASE Check Interrupt: se debe chequear si Kernel nos envio una iterrupcion al PID que se esta
        // ejecutando, si es así se devuelve el PID y el PC actualizado a Kernel con motivo de la
        // interrupcion. Caso contrario se descarta la interrupcion
        // mientras no haya interrupciones, sigo haciendo fetch y execute
        // chequear si va aca o dentro de la funcion del while

    }
}