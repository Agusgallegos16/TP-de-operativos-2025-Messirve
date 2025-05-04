#include "peticiones-kernel.h"
typedef struct {
    int header;
    int pid;
    int pc;
} t_instruccion;


atender_peticiones_kernel(){

    bool interrupcion = true;

    while(interrupcion){
            
        // Recibo de kernel: - PID (Libro que nos dice KERNEL que leamos) 
        //                   - PC  (Desde donde nos quedamos, para seguir leyendolo. Si es nuevo, desde el inicio)
        // Deserializo

        // FASE Fetch: buscar la proxima intruccion a ejecutar. Cada instruccion deberá ser pedida a Memoria usando el
        // Program Counter, que representaa el numero de instruccion a buscar relativo al hilo en efejucion

        t_instruccion* instruccion = recibir_instruccion_kernel ();

        // Entonces debería mandar a Memoria un mensaje con el PI que está en instruccion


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

            // FASE Check Interrupt: se debe chequear si Kernel nos envio una iterrupcion al PID que se esta
            // ejecutando, si es así se devuelve el PID y el PC actualizado a Kernel con motivo de la
            // interrupcion. Caso contrario se descarta la interrupcion
            terminarEjecucion = cpu_ejecutar_siguiente_instruccion(instruccion);
        }

        instruccion_destroy(instruccion);
            

        //mientras no haya interrupciones, sigo haciendo fetch y execute



    }
}