#include "main.h"


int main(int argc, char* argv[]) {

// ======= Validacion de Argumentos =======

    // Depende del nivel de multiprogramacion que use kernel
    // REVISAR
    if(argc < 2)
    {
        fprintf(stderr, "Error: Se espera: ./bin/cpu <id_cpu>\n");
        exit(EXIT_FAILURE);
    }
    char* id_cpu = argv[1]; // Identificador Numerico


// ====== Inicializacion de Estructuras ======

    t_config* config_file = config_create("cpu.config");

    cpu_config = cargar_configuracion(config_file);
    logger = iniciar_logger_cpu(config_file, id_cpu);

    cache_inicializar(cpu_config->entradas_cache);
    tlb_inicializar(cpu_config->entradas_tlb);


// ======= conexion CPU(cliente) - DISPATCH KERNEL(servidor) =========

    int socket_dispatch = conectar_a_kernel(cpu_config->puerto_kernel_dispatch, cpu_config->ip_kernel, logger, id_cpu, "Dispatch");


// ======= conexion CPU(cliente) - INTERRUPT KERNEL(servidor) =========

    int socket_interrupt = conectar_a_kernel(cpu_config->puerto_kernel_interrupt, cpu_config->ip_kernel, logger, id_cpu, "Interrupt");


// ======= conexion CPU(cliente) - MEMORIA(servidor) =========

    int socket_memoria = conectar_a_servidor(cpu_config->puerto_memoria, cpu_config->ip_memoria, logger, "Memoria", "CPU");


// ======== Atender Peticiones de Kernel ========
    
    sockets_inicializar(&sockets, socket_dispatch, socket_interrupt, socket_memoria);
    solicitar_informacion_memoria(&paginacion);

    atender_peticiones_kernel(socket_dispatch, socket_interrupt, socket_memoria, logger);


// ======= Liberar Estructuras ======
    tlb_destruir();
    cache_destruir();
    config_destruir();
    config_destroy(config_file);
    log_destroy(logger);

    return 0;
}
