#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H
#include "memoria_utils.h"


typedef struct {
    uint32_t pid;
    uint32_t tamanio;
    uint32_t paginas_necesarias;
    t_list* tablas_nivel_1;
    t_metricas_memoria* metricas;
} t_proceso_memoria;

typedef struct {
    uint32_t accesos_tablas;
    uint32_t instrucciones_solicitadas;
    uint32_t bajadas_a_swap;
    uint32_t subidas_a_memoria;
    uint32_t lecturas;
    uint32_t escrituras;
} t_metricas_memoria;

#endif