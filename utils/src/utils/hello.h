#ifndef UTILS_HELLO_H_
#define UTILS_HELLO_H_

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
#include <utils/protocols/protocolo.h>
#include <utils/serializacion/paquete.h>

t_log* iniciar_logger(t_config* config, char* nomArchivo, char* nomModulo);

t_config* iniciar_config(char* file);

int iniciar_servidor(const char* puerto);

// void esperar_atender_cliente(int socket_servidor, t_log* logger);

// int conectar_cliente(const char* puerto, const char* ip, t_log* logger);



/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/
void saludar(char* quien);

#endif
