#include "conexiones_kernel.h"
t_log* logger = NULL;
t_config_kernel* config_kernel = NULL;
t_sockets sockets;

int conectar_a_memoria(t_config_kernel* config, t_log* logger){
char* puerto_memoria = config->puerto_memoria;
    char* ip_memoria = config->ip_memoria;
    int socket_memoria = conectar_a_servidor(puerto_memoria, ip_memoria, logger, "Memoria", "Kernel");
    return socket_memoria;
    }

int conectar_a_dispatch_cpu(t_config_kernel* config, t_log* logger){
    char* puerto_dispatch_cpu = config->puerto_escucha_dispatch;
    int servidor_dispatch_cpu = iniciar_servidor(puerto_dispatch_cpu);
    log_info(logger, "Kernel esperando conexion con CPU dispatch....");
    int socket_dispatch = esperar_atender_cliente(servidor_dispatch_cpu, logger, "CPU");
    return socket_dispatch;
}

int conectar_a_interrupt_cpu(t_config_kernel* config, t_log* logger){
    char* puerto_interrupt_cpu = config->puerto_escucha_interrupt;
    int servidor_interrupt_cpu = iniciar_servidor(puerto_interrupt_cpu);
    log_info(logger, "Kernel esperando conexion con CPU interrupt...");
    int socket_interrupt = esperar_atender_cliente(servidor_interrupt_cpu, logger, "CPU");
    return socket_interrupt;
}

int conectar_a_IO(t_config_kernel* config, t_log* logger){
    char* puerto_io = config->puerto_escucha_io;
    int servidor_io = iniciar_servidor(puerto_io);
    log_info(logger, "Kernel esperando conexion con IO...");
    int socket_io = esperar_atender_cliente(servidor_io, logger, "IO");
    return socket_io;
}

t_config_kernel* cargar_configuracion(char* path) {
    
    t_config* config_file = config_create(path);
    t_config_kernel* config = malloc(sizeof(t_config_kernel));
    
    // Cargar valores
    config->ip_memoria = strdup(config_get_string_value(config_file, "IP_MEMORIA"));
    config->puerto_memoria = strdup(config_get_string_value(config_file, "PUERTO_MEMORIA"));
    config->puerto_escucha_dispatch = strdup(config_get_string_value(config_file, "PUERTO_ESCUCHA_DISPATCH"));
    config->puerto_escucha_interrupt = strdup(config_get_string_value(config_file, "PUERTO_ESCUCHA_INTERRUPT"));
    config->puerto_escucha_io = strdup(config_get_string_value(config_file, "PUERTO_ESCUCHA_IO"));
    config->algoritmo_corto_plazo = strdup(config_get_string_value(config_file, "ALGORITMO_CORTO_PLAZO"));
    config->algoritmo_ingreso_a_ready = strdup(config_get_string_value(config_file, "ALGORITMO_INGRESO_A_READY"));
    config->estimacion_inicial = config_get_int_value(config_file, "ESTIMACION_INICIAL");
    config->alfa = config_get_double_value(config_file, "ALFA");
    config->tiempo_suspension = config_get_int_value(config_file, "TIEMPO_SUSPENSION");
    config->log_level = strdup(config_get_string_value(config_file, "LOG_LEVEL"));

    config_destroy(config_file);
    return config;
}

void liberar_configuracion(t_config_kernel* config) {
    free(config->ip_memoria);
    free(config->puerto_memoria);
    free(config->puerto_escucha_dispatch);
    free(config->puerto_escucha_interrupt);
    free(config->puerto_escucha_io);
    free(config->algoritmo_corto_plazo);
    free(config->algoritmo_ingreso_a_ready);
    free(config->log_level);
    free(config);
}

t_log *iniciar_logger_kernel(t_config_kernel* config, char* nomArchivo, char* nomModulo){
    char *nivel= config->log_level;
  	t_log *nuevo_logger=log_create (nomArchivo, nomModulo, true, log_level_from_string(nivel));
    return nuevo_logger;
}

void sockets_inicializar(t_sockets *socks, int dispatch, int interrupt, int io){
    socks->cpu_dispatch = dispatch;
    socks->cpu_interrupt = interrupt;
    socks->socket_io = io;
}

