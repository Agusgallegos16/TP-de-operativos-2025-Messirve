//#include "utils.c"
//#include <utils/hello.c>
#include <utils/hello.h>
#include <utils/protocolo.h>
#include "conexiones.h"
//#include "conexiones.c"



int main(int argc, char* argv[]) {

    saludar("kernel");

    t_config* config = iniciar_config("kernel.config");

    t_log* logger = iniciar_logger(config,"kernel.log","kernel");
    
    int servidor = iniciar_servidor_kernel("8002"); //si no "8002"

    log_info(logger, "Kernel esperando conexion de Memoria....");

    esperar_atender_memoria(servidor);



// // Syscall recibida:
// //"## (<PID>) - Solicitó syscall: <NOMBRE_SYSCALL>"
// //chequear sysconf, dice chat que Recibe constantes predefinidas como:
// //_SC_PAGESIZE o _SC_PAGE_SIZE → tamaño de página de memoria
//     log_info(logger,"## (%d) - Solicitó syscall: %s", process_getpid, sysconf(process_getpid));

// // Creación de Proceso: 
//     log_info(logger,"## (<PID>) Se crea el proceso - Estado: NEW");

// // Motivo de Bloqueo: 
//     log_info(logger,"## (<PID>) - Bloqueado por IO: <DISPOSITIVO_IO>");

// // Fin de IO: 
//     log_info(logger,"## (<PID>) finalizó IO y pasa a READY");

// // Desalojo de SJF: 
//     log_info(logger,"## (<PID>) - Desalojado por fin de SJF");

// // Fin de Proceso: 
//     log_info(logger,"## (<PID>) - Finaliza el proceso");
    
// // Métricas de Estado: 
//     log_info(logger,"## (<PID>) - Métricas de estado: NEW (NEW_COUNT) (NEW_TIME), READY (READY_COUNT) (READY_TIME), …");

// 	log_destroy(logger);

    return 0;
}

