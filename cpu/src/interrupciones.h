#ifndef INTERRUPCIONES_H
#define INTERRUPCIONES_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include <cicloInstruccion.h>
#include <argumentosIns.h>
#include <protocols/protocolo.h>
#include "mmu.h"
#include <serializacion/buffer.h>
#include <serializacion/paquete.h>

bool chequear_interrupcion(int socket_interrupt, t_log* logger);

void desalojar_proceso(t_pcb* pcb, int socket_kernel, int socket_memoria, t_log* logger);

#endif