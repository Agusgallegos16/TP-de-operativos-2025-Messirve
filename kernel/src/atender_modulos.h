
#ifndef ATENDER_MODULOS_H
#define ATENDER_MODULOS_H
#include "estructuras.h"
#include "syscalls.h"

void iniciar_hilo_atender_cpu(t_planificadores* planificador, t_io_manager* io_manager);
void* atender_conexion_cpu(void* arg);

void inciar_hilo_recibir_respuestas_cpu(t_planificadores* planificador, t_io_manager* io_manager);
void* recibir_respuestas_cpu(void* arg);


#endif