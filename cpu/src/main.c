#include "main.h"


int main(int argc, char* argv[]) {

// ======= Validacion de Argumentos =======

    // depende del nivel de multiprogramacion que use kernel
    if(argc < 2)
    {
        log_error(logger, "Se espera: ./bin/io <id_cpu>");
        exit(EXIT_FAILURE);
    }
    char* id_cpu = argv[1];
    //tengo que mandar a kernel para que me identifique


// ====== Inicializacion de Estructuras ======
    t_config* config_file = config_create("cpu.config");

    cpu_config = cargar_configuracion(config_file);
    logger = iniciar_logger(config_file,"cpu.log","cpu");

    cache_inicializar(cpu_config->entradas_cache);
    tlb_inicializar(cpu_config->entradas_tlb);


// ======= conexion CPU(cliente) - DISPATCH KERNEL(servidor) =========

    int socket_dispatch = conectar_a_servidor(cpu_config->puerto_kernel_dispatch, cpu_config->ip_kernel, logger, "Kernel", "CPU");


// ======= conexion CPU(cliente) - INTERRUPT KERNEL(servidor) =========

    int socket_interrupt = conectar_a_servidor(cpu_config->puerto_kernel_interrupt, cpu_config->ip_kernel, logger, "Kernel", "CPU");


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
