#ifndef CACHE_H
#define CACHE_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "estructuras.h"
#include <commons/collections/list.h>


// ----- Inicialización/Destrucción -----
void cache_inicializar(int capacidad);
void cache_destruir();
void entrada_cache_destruir(t_entrada_cache* entrada);

// ----- Operaciones Básicas -----
t_entrada_cache* cache_obtener_entrada(int pid, int nro_pagina, t_log* logger);
void* cache_traer_contenido(int pid, int nro_pagina, int direccion_fisica, t_log* logger);
void insertar_string_en_posicion(void** contenido, size_t posicion, char* nuevo_byte);

// ----- Algoritmos de Reemplazo -----
t_entrada_cache* cache_eliminar_victima_clock();
t_entrada_cache* cache_eliminar_victima_clock_m();

t_entrada_cache* primeraVueltaClockM();
t_entrada_cache* terceraVueltaClockM();
t_entrada_cache* primeraVueltaClock();
t_entrada_cache* segundaVueltaClock();

bool fue_modificada(t_entrada_cache* victima);

// ----- Operaciones de Memoria -----
void actualizar_memoria(char* pagina, int direccion_fisica);
char* traer_pagina_de_memoria(int direccion_fisica);

// ----- Gestión de Procesos -----
void cache_desalojar_proceso(int pid);

// ----- Operaciones de Lectura/Escritura -----
void cache_read(int nro_pagina, int desplazamiento, int size, char* cadena);
void cache_write(int nro_pagina, int desplazamiento, char* datos);
void cache_agregar_entrada(int nro_pagina, char* datos, int pid, int dirFisica);

#endif