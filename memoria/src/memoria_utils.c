#include "memoria_utils.h"


t_memoria_config config_memoria;
void* memoria_principal = NULL;

void cargar_configuracion(t_config* config) {

    config_memoria.puerto_escucha     = strdup(config_get_string_value(config, "PUERTO_ESCUCHA"));
    config_memoria.tam_memoria        = config_get_int_value(config, "TAM_MEMORIA");
    config_memoria.tam_pagina         = config_get_int_value(config, "TAM_PAGINA");
    config_memoria.entradas_por_tabla = config_get_int_value(config, "ENTRADAS_POR_TABLA");
    config_memoria.cantidad_niveles   = config_get_int_value(config, "CANTIDAD_NIVELES");
    config_memoria.retardo_memoria    = config_get_int_value(config, "RETARDO_MEMORIA");
    config_memoria.retardo_swap       = config_get_int_value(config, "RETARDO_SWAP");
    config_memoria.path_swapfile      = strdup(config_get_string_value(config, "PATH_SWAPFILE"));
    config_memoria.dump_path          = strdup(config_get_string_value(config, "DUMP_PATH"));
    config_memoria.log_level          = strdup(config_get_string_value(config, "LOG_LEVEL"));
    config_memoria.path_instrucciones = strdup(config_get_string_value(config, "PATH_INSTRUCCIONES"));
}



//reserva la memoria principal
void reservar_memoria_principal() {
    uint32_t tamanio = config_memoria.tam_memoria;
    memoria_principal = malloc(tamanio);
    if (!memoria_principal) {
        perror("No se pudo reservar memoria principal");
        exit(EXIT_FAILURE);
    }
    log_info(logger_memoria, "## Memoria Principal reservada con éxito. Tamaño: %d bytes", tamanio);
}


void liberar_memoria_principal_y_bitmap_frames() {
    destruir_diccionario();
    liberar_bitmap_frames();
    if (memoria_principal) {
        free(memoria_principal);
        memoria_principal = NULL;
    }
}

// Inicializa los mutex: mutex_memoria, mutex_swap
void inicializar_sincronizacion(void)
{
    pthread_mutex_init(&mutex_frames, NULL);
    pthread_mutex_init(&mutex_swap, NULL);
}

// Destruye los mutex: mutex_memoria, mutex_swap
void destruir_sincronizacion(void)
{
    pthread_mutex_destroy(&mutex_frames);
    pthread_mutex_destroy(&mutex_swap);
}

uint8_t* leer_memoria(uint32_t pid, uint32_t direccion_fisica, uint32_t cantidad_de_bytes){ // Falta hacer free a lo que retorna, devuelve uint8_t* osea que se puede recorrer byte por byte por aritmetica de punteros
    if (direccion_fisica + cantidad_de_bytes > config_memoria.tam_memoria) {
        log_error(logger_memoria, "## Acceso fuera de los límites de memoria");

        return NULL;
    }

    void* buffer = malloc(cantidad_de_bytes);      
    memcpy(buffer, memoria_principal + direccion_fisica, cantidad_de_bytes);

    t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
    proceso->metricas->lecturas++;

    return buffer;
}

void escribir_memoria(uint32_t pid, uint32_t direccion_fisica, void* datos, uint32_t cantidad_de_bytes) {
    memcpy(memoria_principal + direccion_fisica, datos, cantidad_de_bytes);

    t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
    proceso->metricas->escrituras++;

    log_info(logger_memoria, "## Se escribieron %d bytes en memoria en la direccion %d", cantidad_de_bytes, direccion_fisica);
}


int memory_dump(uint32_t pid) {
    t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
    if (!proceso) {
        log_error(logger_memoria, "## PID: %d - Dump fallido: proceso no encontrado", pid);
        return -1;
    }

    // Armado del nombre de archivo con timestamp
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);

    char filename[256];
    snprintf(filename, sizeof(filename), "%s/%d-%04d%02d%02d%02d%02d%02d.dmp",
             config_memoria.dump_path, pid,
             tm_info->tm_year + 1900, tm_info->tm_mon + 1, tm_info->tm_mday,
             tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec);

    FILE* dump_file = fopen(filename, "wb");
    if (!dump_file) {
        log_error(logger_memoria, "## PID: %d - Error creando archivo dump", pid);
        return -1;
    }

    uint32_t paginas_necesarias = proceso->paginas_necesarias;
    uint32_t tam_pagina = config_memoria.tam_pagina;
    uint32_t tamanio_proceso = proceso->tamanio;
    uint32_t bytes_restantes = tamanio_proceso;

    for (uint32_t pagina = 0; pagina < paginas_necesarias; pagina++) {
        uint32_t bytes_a_escribir = bytes_restantes >= tam_pagina ? tam_pagina : bytes_restantes;
        int frame = obtener_frame_de_pagina(proceso, pagina);

        if (frame != -1) {
            uint32_t direccion_fisica = frame * tam_pagina;
            fwrite(memoria_principal + direccion_fisica, 1, bytes_a_escribir, dump_file);
        } else {
            
            uint8_t* zeros = calloc(1, bytes_a_escribir);
            fwrite(zeros, 1, bytes_a_escribir, dump_file);
            free(zeros);
        }

        bytes_restantes -= bytes_a_escribir;
    }

    fclose(dump_file);

    log_info(logger_memoria, "## PID: %d - Memory dump completado exitosamente en %s", pid, filename);

    return 0;
}



//la implemente porque pow devuelve double y no me gusta
uint32_t potencia(uint32_t base, uint32_t exp) { 
    uint32_t resultado = 1;
    for (uint32_t i = 0; i < exp; i++) {
        resultado *= base;
    }
    return resultado;
}

