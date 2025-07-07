#ifndef MEMORIA_UTILS_H
#define MEMORIA_UTILS_H

#include <commons/config.h>
#include <math.h>
#include <stdlib.h>
#include "estructuras.h"

typedef struct {
    char* puerto_escucha;
    int tam_memoria;
    int tam_pagina;
    int entradas_por_tabla;
    int cantidad_niveles;
    int retardo_memoria;
    int retardo_swap;
    char* path_swapfile;
    char* dump_path;
    char* log_level;
    char* path_instrucciones;
} t_memoria_config;

extern void* memoria_principal;
extern t_memoria_config config_memoria;

void cargar_configuracion(t_config* config);
void reservar_memoria_principal();
void liberar_memoria_principal();
void inicializar_frames();
void liberar_frame(int i);
int obtener_frame_libre();
t_tabla* crear_tabla(uint32_t nivel);

#endif