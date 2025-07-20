#ifndef TLB_H
#define TLB_H

#include <stdint.h>
#include <stdbool.h>
#include <sys/time.h>
#include <stdlib.h>
#include <string.h>
#include "estructuras.h"
#include <commons/collections/list.h>

// ---- Inicialización/Destrucción ----
void tlb_inicializar(uint32_t capacidad);
void tlb_destruir();


// ---- Operaciones Básicas ----
int tlb_obtener_entrada(uint32_t pid, uint32_t nro_pagina);
void tlb_insertar_entrada(uint32_t nuevoPid, uint32_t nuevoNro_pagina, uint32_t nuevoMarco);
void tlb_desalojar_proceso();
void tlb_actualizar_uso(uint32_t nro_pagina);


// ---- Algoritmos de Reemplazo ----
t_entrada_tlb* tlb_eliminar_victima_fifo();
t_entrada_tlb* tlb_eliminar_victima_lru();


// ---- Utilidades ----
uint64_t get_timestamp_ms();


#endif