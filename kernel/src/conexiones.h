#ifndef CONEXIONES_H
#define CONEXIONES_H 
#include <commons/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <utils/protocols/protocolo.h>


int iniciar_servidor_kernel(const char* puerto);
void esperar_atender_memoria(int socket_servidor);

#endif

