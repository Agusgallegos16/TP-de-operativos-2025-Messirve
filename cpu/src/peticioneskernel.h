
#ifndef PETICIONESKERNEL_H
#define PETICIONESKERNEL_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include "interrupciones.h"

void atender_peticiones_kernel(int socket_kernel, int socket_interrupt, int socket_memoria, t_log* logger);

#endif