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
    int tamanio = config_memoria.tam_memoria;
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
    pthread_mutex_init(&mutex_memoria, NULL);
    pthread_mutex_init(&mutex_swap, NULL);
}

// Destruye los mutex: mutex_memoria, mutex_swap
void destruir_sincronizacion(void)
{
    pthread_mutex_destroy(&mutex_memoria);
    pthread_mutex_destroy(&mutex_swap);
}

uint8_t* leer_memoria(uint32_t direccion_fisica, int cantidad_bytes) { // Falta hacer free a lo que retorna, devuelve uint8_t* osea que se puede recorrer byte por byte por aritmetica de punteros
    if (direccion_fisica + cantidad_bytes > config_memoria.tam_memoria) {
        log_error(logger_memoria, "## Acceso fuera de los límites de memoria");
        return NULL;
    }

    void* buffer = malloc(cantidad_bytes);      
    memcpy(buffer, memoria_principal + direccion_fisica, cantidad_bytes);
    return buffer;
}

void escribir_memoria(uint32_t direccion_fisica, void* datos, int cantidad_bytes) {
    if (direccion_fisica + cantidad_bytes > config_memoria.tam_memoria) {
        log_error(logger_memoria, "## Acceso solicitado fuera de los límites de memoria, se rechaza la solicitud de escritura");
        return;
    }

    memcpy(memoria_principal + direccion_fisica, datos, cantidad_bytes);
    log_info(logger_memoria, "## Se escribieron %d bytes en memoria en la direccion %d", cantidad_bytes, direccion_fisica);
}


//falta memory dump



//la implemente porque pow devuelve double y no me gusta
unsigned long long potencia(unsigned base, unsigned exp) { 
    unsigned long long resultado = 1;
    for (unsigned i = 0; i < exp; i++) {
        resultado *= base;
    }
    return resultado;
}

