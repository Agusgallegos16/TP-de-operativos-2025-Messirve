#ifndef CONEXIONES_H
#define CONEXIONES_H
#include <utils/common-utils.h>
#include <protocols/protocolo.h>
#include <serializacion/paquete.h>
#include "estructuras.h"

int conectar_a_kernel(const char* puerto, const char* ip, t_log* logger, char* id_cpu, const char* servidor);

#endif