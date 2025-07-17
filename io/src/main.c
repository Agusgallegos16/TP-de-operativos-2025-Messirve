#include "main.h"

t_log* logger;
t_config* config;
int socket_kernel;

int main(int argc, char* argv[]) {

    config = iniciar_config("io.config");
    logger = iniciar_logger(config,"io.log","io");
    signal(SIGINT, handle_shutdown_signal);

    // ======= Validar Argumentos =======
    if(argc != 2){
        log_error(logger, "Se espera: ./bin/io <nombre_dispositivo>");
        exit(EXIT_FAILURE);
    }
    char* nombre_dispositivo = argv[1];

    // ======= conexión con Kernel (servidor) =========

    int socket_kernel = conectarse_con_kernel(logger, config, nombre_dispositivo);
    if (socket_kernel == -1){
        liberar_recursos(socket_kernel);
        return EXIT_FAILURE;
    }
    // ======= Atender pedidos del Kernel ========

    atender_kernel_io(socket_kernel);

    liberar_recursos(socket_kernel);

    log_info(logger, "Módulo I/O finalizado correctamente.");
    return 0;
   
}
