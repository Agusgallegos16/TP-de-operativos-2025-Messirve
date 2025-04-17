#ifdef CONEXIONES_H
#define CONEXIONES_H 
#include <string.h> 
#include <commons/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <utils//protocols/protocolo.h>



int crear_conexion();
#endif

