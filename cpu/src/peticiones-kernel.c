#include "peticiones-kernel.h"

    atender_peticiones_kernel(){
        bool interrupcion = true;
        while(interrupcion){
            

            // recibo de kernel PID(Libro que nos dice KERNEL que leamos) 
            //                  PC (Desde donde nos quedamos, para seguir leyendolo. Si es nuevo, desde el inicio)
            // Deserializo

            t_cpu_pcb *pcbAEjecutar = recibir_instruccion_kernel ();
            bool terminarEjecucion = false;
            while (!terminarEjecucion) {
            terminarEjecucion = cpu_ejecutar_siguiente_instruccion(pcbAEjecutar);
        }

        cpu_pcb_destroy(pcbAEjecutar);
            

            //mientras no haya interrupciones, sigo haciendo fetch y execute



        }
    }