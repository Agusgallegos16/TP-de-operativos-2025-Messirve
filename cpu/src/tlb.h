#ifndef TLB_H
#define TLB_H

#include <stdint.h>
#include <stdbool.h>
#include <sys/time.h>
#include <stdlib.h>
#include <string.h>
#include <commons/collections/list.h>
#include "main.h"

typedef struct {
    int pid;
    int nro_pagina;
    int marco;
    uint64_t ultimo_acceso;
} t_entrada_tlb;

typedef struct {
    t_list* entradas;
    int capacidad;
    int cantidad;
} t_tlb;


// ---- Inicialización/Destrucción ----

/**
 * @brief Inicializa una TLB con capacidad especificada
 * @param tlb Puntero a la TLB a inicializar
 * @param capacidad Máximo número de entradas permitidas
 */
void tlb_inicializar(t_tlb* tlb, int capacidad);

/**
 * @brief Destruye una TLB liberando todos sus recursos
 * @param tlb Puntero a la TLB a destruir
 */
void tlb_destruir(t_tlb* tlb);


// ---- Operaciones Básicas ----

/**
 * @brief Busca una traducción en la TLB
 * @param tlb Puntero a la TLB
 * @param pid ID del proceso solicitante
 * @param nro_pagina Número de página virtual buscada
 * @param logger Logger para registrar hits/misses
 * @return Número de marco físico o -1 si no se encuentra (TLB miss)
 */
int tlb_obtener_entrada(t_tlb* tlb, int pid, int nro_pagina, t_log* logger);

/**
 * @brief Inserta una nueva entrada en la TLB
 * @param tlb Puntero a la TLB
 * @param nuevoPid ID del proceso dueño de la página
 * @param nuevoNro_pagina Número de página virtual
 * @param nuevoMarco Marco físico asociado
 * @param logger Logger para registrar operaciones
 */
void tlb_insertar_entrada(t_tlb* tlb, int nuevoPid, int nuevoNro_pagina, int nuevoMarco);

/**
 * @brief Limpia todas las entradas de un proceso específico
 * @param tlb Puntero a la TLB
 */
void tlb_desalojar_proceso(t_tlb* tlb);

/**
 * @brief Actualiza el timestamp de acceso de una entrada
 * @param tlb Puntero a la TLB
 * @param nro_pagina Número de página a actualizar
 */
void tlb_actualizar_uso(t_tlb* tlb, int nro_pagina);


// ---- Algoritmos de Reemplazo ----

/**
 * @brief Elimina una entrada usando política FIFO
 * @param tlb Puntero a la TLB
 * @return Entrada eliminada o NULL si no hay entradas
 */
t_entrada_tlb* tlb_eliminar_victima_fifo(t_tlb* tlb);

/**
 * @brief Elimina la entrada menos recientemente usada (LRU)
 * @param tlb Puntero a la TLB
 * @return Entrada eliminada o NULL si no hay entradas
 */
t_entrada_tlb* tlb_eliminar_victima_lru(t_tlb* tlb);


// ---- Utilidades ----

/**
 * @brief Obtiene timestamp actual en milisegundos
 * @return Timestamp en milisegundos desde epoch
 */
uint64_t get_timestamp_ms();


#endif