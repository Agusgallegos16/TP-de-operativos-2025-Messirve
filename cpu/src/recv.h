#ifndef RECV_H
#define RECV_H

#include <sys/select.h>
#include <sys/socket.h>
#include "estructuras.h"
#include <stdint.h>
#include <sys/select.h>

// Función base para recibir datos con interrupción por señal
int recv_con_interrupcion(int socket, void *destBuffer, size_t size);

// Función para recibir paquetes (header + buffer)
int paquete_recibir_con_interrupcion(int socket, uint8_t* header_out, t_buffer** buffer_out);

// Función para recibir el header del stream
int stream_recv_header_con_interrupcion(int fromSocket, uint8_t* header);

// Función para recibir el buffer del stream
void stream_recv_buffer_con_interrupcion(int fromSocket, t_buffer *destBuffer);

#endif