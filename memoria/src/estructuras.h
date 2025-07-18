#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H


typedef struct {
    uint32_t frame;
    bool validez;
} t_entrada;


// entradas y array de punteros a tablas de paginas, por cada entrada, si es valido y NO es el ultimo nivel, se puede poner subtablas[frame] y lleva a esa tabla
typedef struct t_tabla{
    t_entrada* entradas;        
    struct t_tabla** subtablas; 
} t_tabla;

typedef struct {
    uint32_t accesos_tablas;
    uint32_t instrucciones_solicitadas;
    uint32_t bajadas_a_swap;
    uint32_t subidas_a_memoria;
    uint32_t lecturas;
    uint32_t escrituras;
} t_metricas_memoria;
//los accesos a tablas se suman en descubrir_tabla (1 por nivel) y destruir_tabla (1 por nivel)

// typedef struct {
//     t_list* instrucciones; 
//     int puntero_instruccion_actual;
// } t_instrucciones_proceso;
typedef struct {
    uint32_t pid;
    uint32_t tamanio;
    uint32_t paginas_necesarias;
    t_tabla* tabla_raiz;
    t_metricas_memoria* metricas;
    // t_instrucciones_proceso* instrucciones;
} t_proceso_memoria;

typedef struct{
    uint32_t pid;
    uint32_t pagina_proceso;
    uint32_t posicion_swap;
}t_pagina_swap;



#endif