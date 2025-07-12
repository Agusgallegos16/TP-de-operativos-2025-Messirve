#ifndef INTERRUPCIONES_H
#define INTERRUPCIONES_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include <cicloInstruccion.h>
#include <protocols/protocolo.h>
#include "mmu.h"
#include <serializacion/buffer.h>
#include <serializacion/paquete.h>
#include "estructuras.h"

bool chequear_interrupcion(int socket_interrupt, t_log* logger);

void desalojar_proceso(t_pcb* pcb, t_log* logger);

void enviar_pcb(t_pcb* pcb, t_log* logger);


#endif