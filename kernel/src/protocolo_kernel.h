#ifndef PROTOCOLO_KERNEL_H
#define PROTOCOLO_KERNEL_H
#include "conexiones_kernel.h"

bool enviar_a_cpu(t_planificadores* planificador, t_pcb* pcb);

t_cpu_conectada* obtener_cpu_disponible(t_list* cpus_conectadas);

bool registrar_cpu(t_planificadores* planificador, int socket_dispatch, int socket_interrupt, char* id);

bool eliminar_cpu(t_planificadores* planificador, int socket_dispatch);

bool liberar_cpu(t_planificadores* planificador, int socket_dispatch);

bool enviar_interrupcion(t_planificadores* planificador, t_pcb* pcb);

t_buffer* serializar_datos_cpu(uint32_t pid, uint32_t pc);

bool solicitar_espacio_a_memoria(t_planificadores* planificador, t_pcb* pcb);

void liberar_espacio_memoria(t_planificadores* planificador, uint32_t pid);


#endif