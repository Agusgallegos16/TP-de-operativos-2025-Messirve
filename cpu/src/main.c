#include "main.h"

t_config_cpu* cpu_config = NULL;
t_cache* cache = NULL;
t_tlb* tlb = NULL;


int main(int argc, char* argv[]) {

// inicializarEstructuras();
    cpu_config = cargar_configuracion("cpu.config");
    t_log* logger = iniciar_logger(cpu_config,"cpu.log","cpu");

    cache_inicializar(cache, cpu_config->entradas_cache);
    tlb_inicializar(tlb,cpu_config->entradas_tlb);


// ======= Validar Argumentos =======
// validarArgumentos();

    // depende del nivel de multiprogramacion que use kernel
    if(argc < 2)
    {
        log_error(logger, "Se espera: ./bin/io <id_cpu>");
        exit(EXIT_FAILURE);
    }
    char* id_cpu = argv[1];
    //tengo que mandar a cpu para que me identifique


// ======= conexion CPU(cliente) - DISPATCH KERNEL(servidor) =========
// conectarCpuADispatch();

    char* puerto_dispatch_kernel= config_get_string_value(cpu_config, "PUERTO_KERNEL_DISPATCH");

    char* ip_dispatch_kernel= config_get_string_value(cpu_config, "IP");

    int socket_dispatch = conectar_a_servidor(puerto_dispatch_kernel, ip_dispatch_kernel, logger, "Kernel", "CPU");


// ======= conexion CPU(cliente) - INTERRUPT KERNEL(servidor) =========
// conectarCpuAInterrupt();

    char* puerto_interrupt_kernel= config_get_string_value(cpu_config, "PUERTO_KERNEL_INTERRUPT");

    char* ip_interrupt_kernel= config_get_string_value(cpu_config, "IP");

    int socket_interrupt = conectar_a_servidor(puerto_interrupt_kernel, ip_interrupt_kernel, logger, "Kernel", "CPU");


// ======= conexion CPU(cliente) - MEMORIA(servidor) =========
// conectarCpuAMemoria();

    char* puerto_memoria= config_get_string_value(cpu_config, "PUERTO_MEMORIA");

    char* ip_memoria= config_get_string_value(cpu_config, "IP");

    int socket_memoria = conectar_a_servidor(puerto_memoria, ip_memoria, logger, "Memoria", "CPU");


// ======== atender peticiones de Kernel ========

    atender_peticiones_kernel(socket_dispatch, socket_interrupt, socket_memoria, logger);


// liberarEstructuras();
    liberar_tlb();
    liberar_cache();
    config_destroy(config);
    log_destroy(logger);

    return 0;
}
