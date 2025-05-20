#include "main.h"

int main(int argc, char* argv[]) {

    saludar("cpu");

    t_config* config = iniciar_config("cpu.config");
    t_log* logger = iniciar_logger(config,"cpu.log","cpu");


// ======= Validar Argumentos =======
    if(argc < 2)
    {
        log_error(logger, "Se espera: ./bin/io <id_cpu>");
        exit(EXIT_FAILURE);
    }
    char* id_cpu = argv[1];


// ======= conexion CPU(cliente) - DISPATCH KERNEL(servidor) =========

    char* puerto_dispatch_kernel= config_get_string_value(config, "PUERTO_KERNEL_DISPATCH");

    char* ip_dispatch_kernel= config_get_string_value(config, "IP");

    conectar_a_servidor(puerto_dispatch_kernel, ip_dispatch_kernel, logger, "Kernel", "CPU");


// ======= conexion CPU(cliente) - INTERRUPT KERNEL(servidor) =========

    char* puerto_interrupt_kernel= config_get_string_value(config, "PUERTO_KERNEL_INTERRUPT");

    char* ip_interrupt_kernel= config_get_string_value(config, "IP");

    int socket_kernel = conectar_a_servidor(puerto_interrupt_kernel, ip_interrupt_kernel, logger, "Kernel", "CPU");


// ======= conexion CPU(cliente) - MEMORIA(servidor) =========

    char* puerto_memoria= config_get_string_value(config, "PUERTO_MEMORIA");

    char* ip_memoria= config_get_string_value(config, "IP");

    int socket_memoria = conectar_a_servidor(puerto_memoria, ip_memoria, logger, "Memoria", "CPU");


// ======== atender peticiones de Kernel ========

    atender_peticiones_kernel(socket_kernel, socket_memoria);

    // // Conexión de Kernel: 
    // logg_info(logger,"Kernel Conectado - FD del socket: <FD_DEL_SOCKET>");

    // // Creación de Proceso:
    // logg_info(logger,"PID: <PID> - Proceso Creado - Tamaño: <TAMAÑO>");

    // // Destrucción de Proceso:
    // logg_info(logger,"PID: <PID> - Proceso Destruido - Métricas - Acc.T.Pag: <ATP>; Inst.Sol.: <Inst.Sol.>; SWAP: <SWAP>; Mem.Prin.: <Mem.Prin.>; Lec.Mem.: <Lec.Mem.>; Esc.Mem.: <Esc.Mem.>");

    // // Obtener instrucción:
    // logg_info(logger,"PID: <PID> - Obtener instrucción: <PC> - Instrucción: <INSTRUCCIÓN> <...ARGS>");

    // // Escritura / lectura en espacio de usuario:
    // logg_info(logger,"PID: <PID> - <Escritura/Lectura> - Dir. Física: <DIRECCIÓN_FÍSICA> - Tamaño: <TAMAÑO>");

    // // Memory Dump:
    // logg_info(logger,"PID: <PID> - Memory Dump solicitado");



    // Inicio de IO:
    //log_info("PID: <PID> - Inicio de IO - Tiempo: <TIEMPO_IO>");

    // Finalización de IO:
    //log_info("PID: <PID> - Fin de IO");

    log_destroy(logger);

    return 0;
}
