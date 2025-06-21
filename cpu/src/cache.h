#ifndef CACHE_H
#define CACHE_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "main.h"

typedef struct entrada_cache {
    int pid;
    int nro_pagina;
    uint8_t bit_uso;
    uint8_t bit_modificado;
    void* contenido;          // Ahora almacena el contenido de la página
    size_t tam_pagina;        // Nuevo campo: tamaño de la página
    struct t_entrada_cache* siguiente;
} t_entrada_cache;

typedef struct {
    t_entrada_cache* cabeza;
    int capacidad;
    int cantidad;
} t_cache;

// Inicialización/Destrucción
void cache_inicializar(t_cache* cache, int capacidad);
void cache_destruir(t_cache* cache);

// Operaciones
t_entrada_cache* cache_obtener_entrada(t_cache* cache, int pid, int nro_pagina);
t_entrada_cache* cache_seleccionar_victima(t_cache* cache, const char* algoritmo); // "CLOCK" o "CLOCK-M"

// Para llevar contenido cuando quiero escribir a cache (bit_modificado = 1)
bool cache_guardar_contenido(t_cache* cache, int pid, int nro_pagina, void* datos, size_t tam);

// Para traer contenido cuando quiero leer/escribir a cache (bit_modifcado = 0)
bool cache_traer_contenido(t_cache* cache, int pid, int nro_pagina, void* datos, size_t tam,  t_log* logger);

#endif