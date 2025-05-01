#include "main.h"

int main(int argc, char* argv[]) {
    
    saludar("io");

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
    char* puerto_kernel = config_get_string_value(config, "PUERTO_KERNEL");
    char* ip_kernel = config_get_string_value(config, "IP");

    int socket_kernel = conectar_a_servidor(puerto_kernel, ip_kernel, logger, "Kernel", "IO");
    if (socket_kernel == -1) {
        log_error(logger, "No se pudo conectar con Kernel. Abortando...");
        exit(EXIT_FAILURE);
    } else {
        log_info(logger, "Kernel Conectado - FD del socket: %d", socket_kernel);
    }

    // Registramos el dispositivo enviando su nombre al Kernel
    t_buffer* buffer_nombre = buffer_create();
    buffer_add_string(buffer_nombre, nombre_dispositivo);
    paquete_crear_y_enviar(socket_kernel, HEADER_dispositivo_io, buffer_nombre);
    buffer_destroy(buffer_nombre);

    log_info(logger, "Dispositivo IO registrado: %s", nombre_dispositivo);

    // Atender pedidos del Kernel
    while (1) {
        log_info(logger, "Esperando mensaje de kernel");

        uint8_t header = stream_recv_header(socket_kernel);
        t_buffer* buffer = buffer_create();
        stream_recv_buffer(socket_kernel, buffer);

        if (header == HEADER_tiempo_io) {
            t_pedido_io pedido;
            buffer_read(buffer, &pedido, sizeof(t_pedido_io));

            log_info(logger, "## PID: %d - Inicio de IO - Tiempo: %d", pedido.pid, pedido.tiempo_io);
            usleep(pedido.tiempo_io * 1000);
            log_info(logger, "## PID: %d - Fin de IO", pedido.pid);

            t_buffer* respuesta = buffer_create();
            buffer_add(respuesta, &pedido.pid, sizeof(int));
            paquete_crear_y_enviar(socket_kernel, HEADER_proceso_bloqueado, respuesta);
            buffer_destroy(respuesta);
        } else {
            log_error(logger, "Header no reconocido en IO: %d", header);
        }

        buffer_destroy(buffer);
    }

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
