#ifndef INTERRUPCIONES_H
#define INTERRUPCIONES_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include "cicloInstruccion.h"
#include <protocols/protocolo.h>
#include "mmu.h"
#include "estructuras.h"

bool chequear_interrupcion(int socket_interrupt);

void desalojar_proceso(t_pcb* pcb);

void enviar_pcb(t_pcb* pcb);


#endif