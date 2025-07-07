#include "paginacion.h"


//divide toda la memoria principal en frames de tam_pagina cada uno.
void inicializar_frames() {
    cantidad_frames = config_memoria.tam_memoria / config_memoria.tam_pagina;
    bitmap_frames = calloc(cantidad_frames, sizeof(bool));  // uso calloc para que se inicialice todo en 0, FALTA FREE
    frames_libres = cantidad_frames;
    
    if (!bitmap_frames) {
        perror("No se pudo reservar bitmap de frames");
        exit(EXIT_FAILURE);
    }
    
    log_info(logger, "## Memoria Principal dividida en %d frames de %d bytes cada uno", cantidad_frames, config_memoria.tam_pagina);
}

bool hay_frames_suficientes(uint32_t paginas_necesarias){

    return paginas_necesarias<=frames_libres;
}


void liberar_frame(int i) {
    if (i >= 0 && i < cantidad_frames) {
        bitmap_frames[i] = false; // lo marca como libre para que pueda ser sobreescrito
        frames_libres++;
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
t_tabla* crear_tabla(uint32_t nivel){
    t_tabla* tabla = malloc(sizeof(t_tabla));   // FALTA FREE

    if (nivel < config_memoria.cantidad_niveles) {
        tabla->entradas = NULL; // no se usa si es primera tabla o intermedia
        tabla->subtablas = calloc(config_memoria.entradas_por_tabla, sizeof(t_tabla*)); // FALTA FREE

        for (int i = 0; i < config_memoria.entradas_por_tabla; i++) {
            tabla->subtablas[i] = crear_tabla(nivel + 1);
        }
    } else {
        tabla->subtablas = NULL; // no se usa si es la ultima tabla
        tabla->entradas = calloc(config_memoria.entradas_por_tabla, sizeof(t_entrada)); // FALTA FREE
    }

    return tabla;
}

// destruye (libera memoria) la tabla del nivel indicado y todos sus niveles asociados
void destruir_tabla(t_tabla* tabla, uint32_t nivel){ 

    if (nivel == config_memoria.cantidad_niveles){
        for (int i = 0; i<config_memoria.entradas_por_tabla; i++){

            if(tabla->entradas[i].validez == true){
                liberar_frame(tabla->entradas[i].frame);                   // Falta liberar SWAP?
            }
            
        }

        free(tabla->entradas);
    }

    if (nivel < config_memoria.cantidad_niveles){

        for (int i=0; i < config_memoria.entradas_por_tabla; i++){

            if (tabla->subtablas[i] != NULL){
                destruir_tabla(tabla->subtablas[i], nivel + 1);
            }
        }

        free(tabla->subtablas);
    }

    free(tabla);
}