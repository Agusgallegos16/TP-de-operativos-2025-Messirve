#include "estructuras.h"

t_config_cpu* cpu_config = NULL;
t_cache* cache = NULL;
t_tlb* tlb = NULL;
t_log* logger = NULL;
t_temporal* tiempoEjecucion = NULL;
volatile sig_atomic_t g_shutdown_flag = 0;

t_paginacion paginacion = {
    .tam_pagina = -1,
    .cant_niveles = -1,
    .cant_entradas = -1
};

t_sockets sockets = {
    .kernel_dispatch = -1,
    .kernel_interrupt = -1,
    .memoria = -1
};

void handle_shutdown_signal(int signum){
    g_shutdown_flag = 1;
    log_info(logger, "\nSeñal de finalización recibida. Terminando la CPU de forma ordenada...");

}


t_config_cpu* config_cargar(t_config* config_file) {
    
    t_config_cpu* config = malloc(sizeof(t_config_cpu));
    if (config == NULL){
        log_error(logger, "config global es null");
    }
    
    
    config->ip_memoria = strdup(config_get_string_value(config_file, "IP_MEMORIA"));
    config->puerto_memoria = strdup(config_get_string_value(config_file, "PUERTO_MEMORIA"));
    config->ip_kernel = strdup(config_get_string_value(config_file, "IP_KERNEL"));

    config->puerto_kernel_dispatch = strdup(config_get_string_value(config_file, "PUERTO_KERNEL_DISPATCH"));
    config->puerto_kernel_interrupt = strdup(config_get_string_value(config_file, "PUERTO_KERNEL_INTERRUPT"));

    config->entradas_tlb = config_get_int_value(config_file, "ENTRADAS_TLB");
    config->reemplazo_tlb = strdup(config_get_string_value(config_file, "REEMPLAZO_TLB"));

    config->entradas_cache = config_get_int_value(config_file, "ENTRADAS_CACHE");
    config->reemplazo_cache = strdup(config_get_string_value(config_file, "REEMPLAZO_CACHE"));

    config->retardo_cache = config_get_int_value(config_file, "RETARDO_CACHE");
    config->log_level = strdup(config_get_string_value(config_file, "LOG_LEVEL"));
    

    return config;
}

void config_destruir() {
    if (cpu_config == NULL) return;

    // Liberar todos los strings dinámicos
    if (cpu_config->ip_memoria != NULL) free(cpu_config->ip_memoria);
    if (cpu_config->puerto_memoria != NULL) free(cpu_config->puerto_memoria);
    if (cpu_config->ip_kernel != NULL) free(cpu_config->ip_kernel);
    if (cpu_config->puerto_kernel_dispatch != NULL) free(cpu_config->puerto_kernel_dispatch);
    if (cpu_config->puerto_kernel_interrupt != NULL) free(cpu_config->puerto_kernel_interrupt);
    if (cpu_config->reemplazo_tlb != NULL) free(cpu_config->reemplazo_tlb);
    if (cpu_config->reemplazo_cache != NULL) free(cpu_config->reemplazo_cache);
    if (cpu_config->log_level != NULL) free(cpu_config->log_level);

    // Liberar la estructura principal
    free(cpu_config);
    if(cpu_config == NULL){
        log_debug(logger, "CPU_CONFIG destruida");
    }
}

void sockets_inicializar(t_sockets *socks, int dispatch, int interrupt, int memoria) {
    socks->kernel_dispatch = dispatch;
    socks->kernel_interrupt = interrupt;
    socks->memoria = memoria;

    if(socks != NULL){
        log_debug(logger,"Estructura con sockets inicializada");
    }
}

void solicitar_informacion_memoria(t_paginacion* paginacion){

    paquete_crear_y_enviar_vacio(sockets.memoria, HEADER_solicitud_info_paginacion);

    if (sockets.memoria <= 0) {
        log_error(logger, "Socket de memoria no inicializado");
    }

    uint32_t tamanio_pagina;
    uint32_t cantidad_entradas;
    uint32_t cantidad_niveles;


    uint8_t headerRespuesta;
    int header = stream_recv_header(sockets.memoria, &headerRespuesta);
    if(header < 0){
        log_debug(logger,"Se recibio un header en la solicitud de informacion a memoria INVALIDO");
        return;
    }
    t_buffer *respuesta = buffer_create();
    stream_recv_buffer(sockets.memoria,respuesta);


    if(headerRespuesta == HEADER_OK){
        log_debug(logger,"Informacion de memoria recibida");
    }else{
        log_debug(logger,"Informacion de memoria NO recibia");
    }
    
    buffer_read(respuesta, &tamanio_pagina, sizeof(uint32_t));
    buffer_read(respuesta, &cantidad_entradas, sizeof(uint32_t));
    buffer_read(respuesta, &cantidad_niveles, sizeof(uint32_t));

    paginacion->cant_entradas = cantidad_entradas;
    paginacion->cant_niveles = cantidad_niveles;
    paginacion->tam_pagina = tamanio_pagina;

    buffer_destroy(respuesta);
}

char* generar_path_log(const char* path_config) {
    // Copiamos el path para no modificar el original
    char* config_path_copy = strdup(path_config);

    // Obtenemos solo el nombre del archivo (ej: "kernel_fifo.config")
    char* base_name = basename(config_path_copy);

    // Buscamos la extensión para quitarla
    char* dot = strrchr(base_name, '.');
    if (dot != NULL) {
        *dot = '\0'; // Cortamos el string en el punto
    }

    // Creamos el nuevo path para el log
    // Asumimos que los logs se guardan en el directorio actual.
    char* path_log = malloc(strlen(base_name) + 5); // +5 por ".log" y '\0'
    sprintf(path_log, "%s.log", base_name);

    free(config_path_copy); // Liberamos la copia que creamos

    return path_log; // Devolvemos el nuevo path, que deberá ser liberado después
}

bool inicializar_configuracion_logger(int argc, char* argv[]){
    if (argc < 3) {
        printf("Error: Faltan argumentos. Uso: %s [RUTA_CONFIG] [ID_CPU]\n", argv[0]);
        return false;
    }

    char* path_config = argv[1];
    char* id_cpu = argv[2];

    t_config* config_file = config_create(path_config);
    if (config_file == NULL) {
        perror("Error al cargar archivo de configuración");
        printf("Ruta intentada: %s\n", path_config);
        return false;
    }

    // Usamos tu función `config_cargar` que ya tenías
    cpu_config = config_cargar(config_file);

    // Generamos y borramos el log anterior
    char* path_log = generar_path_log(path_config);
    remove(path_log);
    
    char identificador[32];  // Asegúrate de que tenga suficiente espacio

    sprintf(identificador, "CPU-%s", id_cpu);    
    char* nivel = config_get_string_value(config_file, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(nivel);


    logger = log_create(path_log, identificador, true, log_level);
    
    free(path_log);
    config_destroy(config_file);
    
    return true;
}

t_log* iniciar_logger_cpu(t_config* config, const char* id_cpu) {
    
    if (config == NULL || id_cpu == NULL) {
        fprintf(stderr, "Error: Config o ID_CPU no pueden ser NULL\n");
        return NULL;
    }

    // Construcción de nombres con identificador
    char nomArchivo[256];
    char nomModulo[100];
    
    // Podemos hacer esto??
    snprintf(nomArchivo, sizeof(nomArchivo), "%s.log", id_cpu);
    
    char* nivel = config_get_string_value(config, "LOG_LEVEL");
    t_log_level log_level = log_level_from_string(nivel);
    
    t_log* nuevo_logger = log_create(nomArchivo, nomModulo, true, log_level);

    if(nuevo_logger == NULL){
        log_error(logger, "El nuevo logger es NULL");
    }
    
    
    return nuevo_logger;
}

t_pcb *deserializar_pcb(t_buffer *buffer) {
    
    t_pcb *pcb = malloc(sizeof(t_pcb));

    buffer_read(buffer, &(pcb->pid), sizeof(uint32_t));
    buffer_read(buffer, &(pcb->programCounter), sizeof(uint32_t));
    pcb->tiempo_inicio = temporal_gettime(tiempoEjecucion);

    return pcb;
}

t_buffer* serializar_pcb(t_pcb *pcb) {

    t_buffer* buffer = buffer_create();

    buffer_add(buffer, &(pcb->pid), sizeof(uint32_t));
    buffer_add(buffer, &(pcb->programCounter), sizeof(uint32_t));

    uint32_t tiempoActual = temporal_gettime(tiempoEjecucion);
    uint32_t tiempoEnEjecucion = tiempoActual - pcb->tiempo_inicio;

    buffer_add(buffer, &tiempoEnEjecucion, sizeof(uint32_t));

    return buffer;
}

void pcb_destruir(t_pcb* pcb){
    if(pcb!= NULL){
        free(pcb);
    }
}

void instruccion_destruir (t_instruccion* instruccion){
    if(instruccion!= NULL){
        buffer_destroy(instruccion->buffer);
        if(instruccion->buffer != NULL){
            free(instruccion->buffer);
        }
    }
    
}
