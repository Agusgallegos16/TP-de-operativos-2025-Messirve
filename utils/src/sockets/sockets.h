#ifndef SOCKETS_H
#define SOCKETS_H

#include <utils/common-utils.h>
#include <protocols/protocolo.h>
#include <serializacion/paquete.h>
//#include <serializacion/paquete.h>


int iniciar_servidor(const char* puerto);

void esperar_atender_cliente(int socket_servidor, t_log* logger, const char* nombreModulo);

int conectar_a_servidor(const char* puerto, const char* ip, t_log* logger, const char* nombreServidor, const char* nombreCliente);

void esperar_atender_cliente_hilos(int socket_servidor, t_log* logger, const char* nombreServidor);

#endif