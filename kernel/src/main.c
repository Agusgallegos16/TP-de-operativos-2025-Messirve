#include "main.h"

t_log* logger;  //DEFINICION GLOBAL

int main(int argc, char* argv[]) {

    saludar("kernel");

    t_config* config = iniciar_config("kernel.config");

    logger = iniciar_logger(config, "kernel.log", "kernel");

    // hilos para esperar clientes 
    pthread_t hilo_dispatch_cpu, hilo_interrupt_cpu, hilo_io;



    // ======= conexion KERNEL(cliente) - MEMORIA(servidor) =========

    char* puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA");

    char* ip_memoria = config_get_string_value(config, "IP");

    int socket_memoria = conectar_a_servidor(puerto_memoria, ip_memoria, logger, "Memoria", "Kernel");

    if (socket_memoria == -1) {
        log_error(logger, "Kernel no pudo conectarse a Memoria. Abortando...");
        exit(EXIT_FAILURE);
    }

    log_info(logger, "Kernel conectado exitosamente a Memoria por socket %d", socket_memoria);




// ======= conexion DISPATCH KERNEL(servidor) - CPU(cliente) =========

    char* puerto_dispatch_cpu = config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH");
    
    int servidor_dispatch_cpu = iniciar_servidor(puerto_dispatch_cpu);
    pthread_create(&hilo_dispatch_cpu, NULL, (void*)esperar_atender_cliente, (void*)(intptr_t)servidor_dispatch_cpu);

    log_info(logger, "Kernel esperando conexion con CPU dispatch....");

    esperar_atender_cliente(servidor_dispatch_cpu, logger, "CPU");

    pthread_detach(hilo_dispatch_cpu);
    //cerramos el servidor
    close(servidor_dispatch_cpu);


// ======= conexion INTERRUPT KERNEL(servidor) - CPU(cliente) =========

    char* puerto_interrupt_cpu = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");
    
    int servidor_interrupt_cpu = iniciar_servidor(puerto_interrupt_cpu);

    pthread_create(&hilo_interrupt_cpu, NULL, (void*)esperar_atender_cliente, (void*)(intptr_t)servidor_interrupt_cpu);


    log_info(logger, "Kernel esperando conexion con CPU interrupt...");

    esperar_atender_cliente(servidor_interrupt_cpu, logger, "CPU");

    pthread_detach(hilo_interrupt_cpu);
    //cerramos el servidor
    close(servidor_interrupt_cpu);




// ======= conexion KERNEL(servidor) - IO(cliente) =========

    char* puerto_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");
    
    int servidor_io = iniciar_servidor(puerto_io);

    pthread_create(&hilo_io, NULL, (void*)esperar_atender_cliente, (void*)(intptr_t)servidor_io);

    log_info(logger, "Kernel esperando conexion con IO...");

    esperar_atender_cliente(servidor_io, logger, "IO");
    pthread_detach(hilo_io);
    //cerramos el servidor
    close(servidor_io);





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

 	log_destroy(logger);

    return 0;
}

