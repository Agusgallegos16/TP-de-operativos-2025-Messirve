#ifndef COMMON_UTILS_H_
#define COMMON_UTILS_H_

#include <stdlib.h>
#include <stdio.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/queue.h>
#include <commons/bitarray.h>
#include <commons/temporal.h>
#include <commons/process.h>
#include <commons/memory.h>
#include <commons/error.h>
#include <commons/txt.h>
#include <commons/log.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <protocols/protocolo.h>
#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <sockets/sockets.h>

t_log* iniciar_logger(t_config* config, char* nomArchivo, char* nomModulo);

t_config* iniciar_config(char* file);

int iniciar_servidor(const char* puerto);

void saludar(char* quien);

#endif
