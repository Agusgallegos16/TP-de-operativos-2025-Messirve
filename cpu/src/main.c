#include "main.h"


int main(int argc, char* argv[]) {

    saludar("cpu");

// inicializarEstructuras();
    t_config* config = iniciar_config("cpu.config");
    t_log* logger = iniciar_logger(config,"cpu.log","cpu");

    inicializar_tlb();
    inicializar_cache();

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

    char* puerto_dispatch_kernel= config_get_string_value(config, "PUERTO_KERNEL_DISPATCH");

    char* ip_dispatch_kernel= config_get_string_value(config, "IP");

    int socket_dispatch = conectar_a_servidor(puerto_dispatch_kernel, ip_dispatch_kernel, logger, "Kernel", "CPU");


// ======= conexion CPU(cliente) - INTERRUPT KERNEL(servidor) =========
// conectarCpuAInterrupt();

    char* puerto_interrupt_kernel= config_get_string_value(config, "PUERTO_KERNEL_INTERRUPT");

    char* ip_interrupt_kernel= config_get_string_value(config, "IP");

    int socket_interrupt = conectar_a_servidor(puerto_interrupt_kernel, ip_interrupt_kernel, logger, "Kernel", "CPU");


// ======= conexion CPU(cliente) - MEMORIA(servidor) =========
// conectarCpuAMemoria();

    char* puerto_memoria= config_get_string_value(config, "PUERTO_MEMORIA");

    char* ip_memoria= config_get_string_value(config, "IP");

    int socket_memoria = conectar_a_servidor(puerto_memoria, ip_memoria, logger, "Memoria", "CPU");


// ======== atender peticiones de Kernel ========

    atender_peticiones_kernel(socket_dispatch, socket_interrupt, socket_memoria, logger);

 
    // // Fetch Instrucción:
    // log_info(logger,"PID: <PID> - FETCH - Program Counter: <PROGRAM_COUNTER>");
    // LISTO

    // // Interrupción Recibida: 
    // log_info(logger,"Llega interrupción al puerto Interrupt");
    // LISTO

    // // Instrucción Ejecutada:
    // log_info(logger," PID: <PID> - Ejecutando: <INSTRUCCION> - <PARAMETROS>");
    // LISTO

    // // Lectura/Escritura Memoria:
    // log_info(logger,"PID: <PID> - Acción: <LEER / ESCRIBIR> - Dirección Física: <DIRECCION_FISICA> - Valor: <VALOR LEIDO / ESCRITO>");
    // LISTO READ

    // // Obtener Marco:
    // log_info(logger,"PID: <PID> - OBTENER MARCO - Página: <NUMERO_PAGINA> - Marco: <NUMERO_MARCO>");
    // LISTO READ

    // // TLB Hit:
    // log_info(logger,"PID: <PID> - TLB HIT - Pagina: <NUMERO_PAGINA>");
    // LISTO READ

    // // TLB Miss:
    // log_info(logger,"PID: <PID> - TLB MISS - Pagina: <NUMERO_PAGINA>");
    // LISTO READ

    // // Página encontrada en Caché:
    // log_info(logger,"PID: <PID> - Cache Hit - Pagina: <NUMERO_PAGINA>");
    // LISTO READ

    // // Página faltante en Caché:
    // log_info(logger,"PID: <PID> - Cache Miss - Pagina: <NUMERO_PAGINA>");
    // LISTO READ

    // // Página ingresada en Caché:
    // log_info(logger, "PID: <PID> - Cache Add - Pagina: <NUMERO_PAGINA>");
    // LISTO

    // // Página Actualizada de Caché a Memoria:
    // log_info(logger,"PID: <PID> - Memory Update - Página: <NUMERO_PAGINA> - Frame: <FRAME_EN_MEMORIA_PRINCIPAL>");
    // LISTO

// liberarEstructuras();
    liberar_tlb();
    liberar_cache();
    config_destroy(config);
    log_destroy(logger);

    return 0;
}
