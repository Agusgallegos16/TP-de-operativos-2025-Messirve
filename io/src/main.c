#include "main.h"

int main(int argc, char* argv[]) {

    t_config* config = iniciar_config("io.config");
    t_log* logger = iniciar_logger(config,"io.log","io");

    // ======= Validar Argumentos =======
    if(argc < 2)
    {
        log_error(logger, "Uso correcto: ./bin/io [nombre_dispositivo]");
        exit(EXIT_FAILURE);
    }
    char* nombre_dispositivo = argv[1];

    // ======= conexión con Kernel (servidor) =========

    int socket_kernel = conectarse_con_kernel(logger, config, nombre_dispositivo);

    // ======= Atender pedidos del Kernel ========
    
    void atender_kernel_io(socket_kernel);

    close(socket_kernel);
    log_destroy(logger);
    return 0;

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

    return 0;
}
