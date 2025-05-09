// Bibliotecas usada para enviar buffers y mensajes entre modulos
#ifndef SERIALIZAR_H
#define SERIALIZAR_H

// Bibliotecas estandar
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
// Bibliotecas internas
#include "buffer.h"
#include <protocols/protocolo.h>

typedef struct {
    uint32_t pid;
    uint32_t programCounter;
} t_pcb;

typedef struct pcb{
    uint32_t pid;
    uint32_t programCounter;
    t_list* metricas_estado;
    t_list* metricas_tiempo;
};
typedef struct pcb t_pcb2;

t_pcb* deserializar_pcb(t_buffer* buffer);

void serializar_pcb(t_buffer *buffer, t_pcb *pcb, uint32_t *size);

// t_pcb* serializar_pcb(t_buffer* buffer);

#endif