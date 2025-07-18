
#ifndef CICLOINSTRUCCION_H
#define CICLOINSTRUCCION_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include "peticioneskernel.h"
#include "instrucciones.h"


t_pcb* recibir_instruccion_kernel();

uint8_t buscar_proxima_instruccion(t_pcb* pcb);

bool ejecutar_siguiente_instruccion(uint8_t header, t_pcb* pcb);


#endif