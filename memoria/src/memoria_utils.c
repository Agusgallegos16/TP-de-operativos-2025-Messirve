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
    liberar_bitmap_frames();
    if (memoria_principal) {
        free(memoria_principal);
        memoria_principal = NULL;
    }
}

// Inicializa los mutex: mutex_memoria
void inicializar_sincronizacion(void)
{
    pthread_mutex_init(&mutex_memoria, NULL);
}

// Destruye los mutex: mutex_memoria
void destruir_sincronizacion(void)
{
    pthread_mutex_destroy(&mutex_memoria);
}

uint8_t leer_memoria(t_proceso_memoria* proceso, uint32_t marco, uint32_t offset){


    return 0;
}

void escribir_memoria(t_proceso_memoria* proceso, uint32_t direccion_logica, uint8_t valor){



}



//la implemente porque pow devuelve double y no me gusta
unsigned long long potencia(unsigned base, unsigned exp) { 
    unsigned long long resultado = 1;
    for (unsigned i = 0; i < exp; i++) {
        resultado *= base;
    }
    return resultado;
}

