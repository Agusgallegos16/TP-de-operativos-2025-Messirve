#ifndef MEMORIA_UTILS_H
#define MEMORIA_UTILS_H

#include <commons/config.h>
#include <utils/common-utils.h>
#include <math.h>
#include <stdlib.h>
#include "main.h"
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
void liberar_memoria_principal_y_bitmap_frames();
void inicializar_sincronizacion(void);
void destruir_sincronizacion(void);
uint8_t leer_memoria(t_proceso_memoria* proceso, uint32_t marco, uint32_t offset);
void escribir_memoria(t_proceso_memoria* proceso, uint32_t direccion_logica, uint8_t valor);
unsigned long long potencia(unsigned base, unsigned exp);

#endif