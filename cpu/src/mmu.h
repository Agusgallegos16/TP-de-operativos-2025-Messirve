#ifndef MMU_H
#define MMU_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include <cicloInstruccion.h>
#include "interrupciones.h"
#include "main.h"

typedef struct {
    uint32_t frame;
    bool validez;
} t_entrada;


// entradas y array de punteros a tablas de paginas, por cada entrada,
// si es valido y NO es el ultimo nivel, se puede poner subtablas[frame] 
// y lleva a esa tabla
typedef struct t_tabla{
    t_entrada* entradas;        
    struct t_tabla** subtablas; 
} t_tabla;

int mmu_calcular_direccion(int dir_logica, int pid, int nro_pagina);

unsigned long long potencia(unsigned base, unsigned exp);

#endif