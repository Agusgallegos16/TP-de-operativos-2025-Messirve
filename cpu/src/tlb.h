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
void tlb_inicializar(int capacidad);
void tlb_destruir();


// ---- Operaciones Básicas ----
int tlb_obtener_entrada(int pid, int nro_pagina, t_log* logger);
void tlb_insertar_entrada(int nuevoPid, int nuevoNro_pagina, int nuevoMarco);
void tlb_desalojar_proceso();
void tlb_actualizar_uso(int nro_pagina);


// ---- Algoritmos de Reemplazo ----
t_entrada_tlb* tlb_eliminar_victima_fifo();
t_entrada_tlb* tlb_eliminar_victima_lru();


// ---- Utilidades ----
uint64_t get_timestamp_ms();


#endif