#ifndef SOCKETS_H
#define SOCKETS_H

#include <utils/common-utils.h>
#include <protocols/protocolo.h>
#include <serializacion/paquete.h>
//#include <serializacion/paquete.h>

typedef struct {
    int socket_cliente;
    t_log* logger;
} t_args_cliente; // para poder pasarle el nombre y logger a los hilos

int iniciar_servidor(const char* puerto);

int esperar_atender_cliente(int socket_servidor, t_log* logger, const char* nombreModulo);

int conectar_a_servidor(const char* puerto, const char* ip, t_log* logger, const char* nombreServidor, const char* nombreCliente);

void esperar_atender_cliente_hilos(int socket_servidor, t_log* logger, const char* nombreServidor);

#endif