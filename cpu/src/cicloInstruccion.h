
#ifndef CICLOINSTRUCCION_H
#define CICLOINSTRUCCION_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include "peticioneskernel.h"
#include "instrucciones.h"
#include "recv.h"


t_pcb* recibir_instruccion_kernel();

t_instruccion* buscar_proxima_instruccion(t_pcb* pcb);

bool ejecutar_siguiente_instruccion(t_instruccion instruccion, t_pcb* pcb);


#endif