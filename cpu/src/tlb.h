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
    t_temporal* ultimo_acceso; // Reemplaza uint64_t timestamp_ultimo_uso
} t_entrada_tlb;

typedef struct {
    t_entrada_tlb* entradas;
    int capacidad;
    int cantidad;
    t_temporal* temporal_global; // Para FIFO (opcional)
} t_tlb;

// Inicialización/Destrucción
void tlb_inicializar(t_tlb* tlb, int capacidad);
void tlb_destruir(t_tlb* tlb);

// Operaciones
t_entrada_tlb* tlb_obtener_entrada(t_tlb* tlb, int pid, int nro_pagina, t_log* logger);
void tlb_actualizar_entrada(t_tlb* tlb, int pid, int nro_pagina, int marco, bool es_nueva);
void tlb_eliminar_entradas_por_pid(t_tlb* tlb, int pid);

// Algoritmos de reemplazo
t_entrada_tlb* tlb_seleccionar_victima_lru(t_tlb* tlb);
t_entrada_tlb* tlb_seleccionar_victima_fifo(t_tlb* tlb);

#endif