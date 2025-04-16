#include <utils/hello.c>


int main(int argc, char* argv[]) {

    t_log* logger = iniciar_logger("io.config","io.log","io");

    // Conexión de Kernel: 
    logg_info(logger,"Kernel Conectado - FD del socket: <FD_DEL_SOCKET>");

    // Creación de Proceso:
    logg_info(logger,"PID: <PID> - Proceso Creado - Tamaño: <TAMAÑO>");

    // Destrucción de Proceso:
    logg_info(logger,"PID: <PID> - Proceso Destruido - Métricas - Acc.T.Pag: <ATP>; Inst.Sol.: <Inst.Sol.>; SWAP: <SWAP>; Mem.Prin.: <Mem.Prin.>; Lec.Mem.: <Lec.Mem.>; Esc.Mem.: <Esc.Mem.>");

    // Obtener instrucción:
    logg_info(logger,"PID: <PID> - Obtener instrucción: <PC> - Instrucción: <INSTRUCCIÓN> <...ARGS>");

    // Escritura / lectura en espacio de usuario:
    logg_info(logger,"PID: <PID> - <Escritura/Lectura> - Dir. Física: <DIRECCIÓN_FÍSICA> - Tamaño: <TAMAÑO>");

    // Memory Dump:
    logg_info(logger,"PID: <PID> - Memory Dump solicitado");

    log_destroy(logger);

    saludar("io");
    return 0;
}
