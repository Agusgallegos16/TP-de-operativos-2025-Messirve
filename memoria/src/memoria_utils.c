#include "memoria_utils.h"
#include <utils/common-utils.h>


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
    memoria_principal = malloc(config_memoria.tam_memoria);
    if (!memoria_principal) {
        perror("No se pudo reservar memoria principal");
        exit(EXIT_FAILURE);
    }
}


void liberar_memoria_principal() {
    if (memoria_principal) {
        free(memoria_principal);
        memoria_principal = NULL;
    }
}


//divide toda la memoria principal en frames de tam_pagina cada uno.
void inicializar_frames() {
    cantidad_frames = config_memoria.tam_memoria / config_memoria.tam_pagina;
    bitmap_frames = calloc(cantidad_frames, sizeof(bool));  // uso calloc para que se inicialice todo en 0, si bitmap_frames[numero_frame]==false ese frame esta libre
    
    if (!bitmap_frames) {
        perror("No se pudo reservar bitmap de frames");
        exit(EXIT_FAILURE);
    }
    
    printf("Se crearon %d frames de %d bytes cada uno\n", cantidad_frames, config_memoria.tam_pagina);
}


void liberar_frame(int i) {
    if (i >= 0 && i < cantidad_frames) {
        bitmap_frames[i] = false; // lo marca como libre para que pueda ser sobreescrito
    }
}

// devuelve el primer frame libre que encuentra
int obtener_frame_libre() {
    for (int i = 0; i < cantidad_frames; i++) {
        if (!bitmap_frames[i]) {
            bitmap_frames[i] = true;
            return i;
        }
    }
    return -1; // No hay marcos disponibles
}

// devuelve un puntero una tabla (t_tabla) que, si no es la ultima, a su vez tiene una  puntero a punteros t_tabla
t_tabla* crear_tabla (uint32_t nivel){
    t_tabla* tabla = malloc(sizeof(t_tabla));

    if (nivel < config_memoria.cantidad_niveles) {
        tabla->entradas = NULL; // no se usa si es primera tabla o intermedia
        tabla->subtablas = calloc(config_memoria.entradas_por_tabla, sizeof(tabla_t*));

        for (int i = 0; i < config_memoria.entradas_por_tabla; i++) {
            tabla->subtablas[i] = crear_tabla(nivel + 1);
        }
    } else {
        tabla->subtablas = NULL; // no se usa si es la ultima tabla
        tabla->entradas = calloc(config_memoria.entradas_por_tabla, sizeof(entrada_t));
    }

    return tabla;
}







