#include "main.h"


int main(int argc, char* argv[]) {

// ======= Validacion de Argumentos =======

    // Depende del nivel de multiprogramacion que use kernel

    if(!inicializar_configuracion_logger(argc, argv)){
        exit(EXIT_FAILURE);
    }

    char* id_cpu = argv[2]; // Identificador Numerico

// ====== Inicializacion de Estructuras ======

    cache_inicializar(cpu_config->entradas_cache);
    tlb_inicializar(cpu_config->entradas_tlb);
    signal(SIGINT, handle_shutdown_signal);


// ======= conexion CPU(cliente) - DISPATCH KERNEL(servidor) =========

    int socket_dispatch = conectar_a_kernel(cpu_config->puerto_kernel_dispatch, cpu_config->ip_kernel, id_cpu, "Dispatch");
    log_debug(logger,"Socket Dispatch: %d", socket_dispatch);


// ======= conexion CPU(cliente) - INTERRUPT KERNEL(servidor) =========

    int socket_interrupt = conectar_a_kernel(cpu_config->puerto_kernel_interrupt, cpu_config->ip_kernel, id_cpu, "Interrupt");
    log_debug(logger,"Socket Interrupt: %d", socket_interrupt);

// ======= conexion CPU(cliente) - MEMORIA(servidor) =========

    int socket_memoria = conectar_a_servidor(cpu_config->puerto_memoria, cpu_config->ip_memoria, logger, "Memoria", "CPU");


// ======== Atender Peticiones de Kernel ========
    
    sockets_inicializar(&sockets, socket_dispatch, socket_interrupt, socket_memoria);
    solicitar_informacion_memoria(&paginacion);

    atender_peticiones_kernel();


// ======= Liberar Estructuras ======

    while(!g_shutdown_flag){
        sleep(5);
    }

    log_info(logger, "Iniciando finalización de CPU-%s...", id_cpu);
    
    tlb_destruir();
    cache_destruir();
    config_destruir();
    temporal_destroy(tiempoEjecucion);
    log_info(logger, "CPU Finalizada exitosamente, destruyendo logger...");
    log_destroy(logger);

    return 0;
}
