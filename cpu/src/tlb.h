#ifndef TLB_H
#define TLB_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <commons/temporal.h>
#include "main.h"

typedef struct {
    int pid;
    int nro_pagina;
    int marco;
    uint64_t ultimo_acceso;
} t_entrada_tlb;

typedef struct {
    t_queue* entradas;
    int capacidad;
    int cantidad;
} t_tlb;

// Inicialización/Destrucción
void tlb_inicializar(t_tlb* tlb, int capacidad);
void tlb_destruir_tabla(t_tlb* tlb);
void tlb_destruir_entrada(t_tlb* tlb, t_entrada_tlb* entrada);

// Operaciones
t_entrada_tlb* tlb_obtener_entrada(t_tlb* tlb, int pid, int nro_pagina, t_log* logger);
void tlb_actualizar_entrada(t_tlb* tlb, int pid, int nro_pagina, int marco, bool es_nueva);
void tlb_eliminar_entradas_por_pid(t_tlb* tlb, int pid);
void tlb_actualizar_uso(t_tlb* tlb, int marco);

// Algoritmos de reemplazo
t_entrada_tlb* tlb_seleccionar_victima_lru(t_tlb* tlb);
t_entrada_tlb* tlb_seleccionar_victima_fifo(t_tlb* tlb);

#endif