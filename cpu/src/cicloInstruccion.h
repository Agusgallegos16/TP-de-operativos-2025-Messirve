
#ifndef CICLOINSTRUCCION_H
#define CICLOINSTRUCCION_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include "peticioneskernel.h"
#include "instrucciones.h"
#include "argumentosIns.h"


t_pcb* recibir_instruccion_kernel(int socket);

t_header* buscar_proxima_instruccion(t_pcb* pcb, int socket_memoria);

bool ejecutar_siguiente_instruccion(t_header* header, t_pcb* pcb, int socket_memoria, t_log* logger, int socket_kernel);


#endif