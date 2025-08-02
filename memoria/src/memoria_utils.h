#ifndef MEMORIA_UTILS_H
#define MEMORIA_UTILS_H

#include <commons/config.h>
#include <utils/common-utils.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>
#include "main.h"
#include "estructuras.h"
#include "swap.h"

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

extern t_memoria_config config_memoria;
extern void* memoria_principal;

bool obtener_path_config(int argc, char* argv[], char** path_config);

void cargar_configuracion(t_config* config);
void destruir_configuracion(t_config* config);
char* generar_path_log(const char* path_config);
void reservar_memoria_principal();

void liberar_memoria_principal_y_bitmap_frames();

void inicializar_sincronizacion(void);
void destruir_sincronizacion(void);


void cargar_instrucciones(t_proceso_memoria* proceso, const char* nombre_archivo);
char* obtener_instruccion_pedida(uint32_t pid, uint32_t pc);

char* leer_memoria(uint32_t pid, uint32_t direccion_fisica, uint32_t cantidad_de_bytes);
void escribir_memoria(uint32_t pid, uint32_t direccion_fisica, char* datos, uint32_t cantidad_de_bytes);
int memory_dump(uint32_t pid);

uint32_t potencia(uint32_t base, uint32_t exp);

#endif