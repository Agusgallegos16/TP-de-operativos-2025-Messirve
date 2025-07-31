#ifndef CACHE_H
#define CACHE_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <commons/collections/list.h>
#include "estructuras.h"

// Funciones básicas de cache
void cache_inicializar();
void cache_destruir();
void cache_desalojar_proceso();
void simular_retardo();

// Manejo de entradas
t_entrada_cache* crear_entrada(char* nuevaPagina, uint32_t direccion_fisica, uint32_t pid, uint32_t nro_pagina);
int insertar_entrada(t_entrada_cache* nueva_entrada);
bool eliminar_entrada(uint32_t pid, uint32_t nro_pagina);
t_entrada_cache* cache_obtener_entrada(uint32_t pid, uint32_t nro_pagina);

// Algoritmos de reemplazo
int clock_reemplazo();
int clock_m_reemplazo();
void avanzar_mano();

// Operaciones con memoria
int cache_traer_contenido(uint32_t pid, uint32_t nro_pagina, uint32_t marco);
char* traer_pagina_de_memoria(uint32_t direccion_fisica, uint32_t pid);
void actualizar_memoria(uint32_t pid, char* contenido, uint32_t direccion_fisica);
void enviar_a_memoria (uint32_t pid, char* contenido, uint32_t direccion_fisica);

// Operaciones de lectura/escritura
char* cache_read(uint32_t pid, uint32_t nro_pagina, uint32_t desplazamiento, uint32_t size);
void cache_write(uint32_t pid, uint32_t nro_pagina, uint32_t desplazamiento, char* datos);

// Funciones auxiliares
bool fue_modificada(t_entrada_cache* victima);
void insertar_string_en_posicion(char* pagina, size_t posicion, char* contenido);


int recorrer_cache_primera_y_segunda_vuelta();
int recorrer_cache_tercera_vuelta();
int nuevo_clock_m();

#endif
