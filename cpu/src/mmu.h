#ifndef MMU_H
#define MMU_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include <cicloInstruccion.h>
#include "interrupciones.h"
#include "main.h"

void* obtener_dato(int direccion_logica, int pid, t_log* logger, int cr3);


#endif