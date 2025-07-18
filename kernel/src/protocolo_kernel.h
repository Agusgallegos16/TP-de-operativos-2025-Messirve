#ifndef PROTOCOLO_KERNEL_H
#define PROTOCOLO_KERNEL_H
#include "conexiones_kernel.h"


//PROTOCOLO CON CPU
bool enviar_a_cpu(t_planificadores* planificador, t_cpu_conectada* cpu, t_pcb* pcb);

t_cpu_conectada* obtener_cpu_disponible(t_planificadores* planificador);

void registrar_socket_cpu(t_planificadores* planificador, char* id_cpu, int socket_dispatch, int socket_interrupt);

bool eliminar_cpu(t_planificadores* planificador, int socket_dispatch);

bool liberar_cpu(t_planificadores* planificador, int socket_dispatch);

bool enviar_interrupcion(t_planificadores* planificador, t_pcb* pcb);

void destruir_cpu_conectada(void* cpu_void);


//PROTOCOLO CON MEMORIA
bool solicitar_espacio_a_memoria(t_pcb* pcb);

t_buffer* realizar_transaccion_con_memoria(t_header header_peticion, t_buffer* buffer_peticion, uint8_t* header_respuesta);

void gestionar_proceso_inicial(int argc, char* argv[], t_planificadores* planificador);

#endif