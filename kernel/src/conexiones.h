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


//#include <utils//protocols/protocolo.h>

/* 
TRAJIMOS EL PROTOCOLO A CONEXIONES .H
Tiene que estar en protocolo, pero no lo reconoce
*/

enum handshake{
    HANDSHAKE_MEMORIA_KERNEL = 100,            //Lo manda Memoria al conextarse
    HANDSHAKE_OK_CONTINUE = 200                 //Lo responde el kernel si todo esta bien 
};

typedef enum handshake t_handshake;



int iniciar_servidor_kernel(const char* puerto);
void esperar_atender_memoria(int socket_servidor);

#endif

