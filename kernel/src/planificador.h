#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H
#include "pcb.h"
#include "protocolo_kernel.h"

t_planificadores* inicializar_planificadores();

//planificador de corto plazo
void* hilo_planificador_corto_plazo (void* _);
void mover_a_ready(t_planificadores* planificador, t_pcb* pcb);
/*
void insertar_ordenado_srt_o_sfj(t_queue* cola, t_pcb* pcb);
void actualizar_burst_estimado(t_pcb* pcb, uint32_t tiempo_real, bool fue_desalojado);
void verificar_desalojo(t_pcb* nuevo);
*/
void mover_a_bloqued(t_planificadores* planificador, t_pcb* pcb, char* nombre_dispositivo);

//planificador de largo plazo
void* hilo_planificador_largo_plazo(void* _);
void mover_a_new(t_planificadores* planificador, t_pcb* pcb);
void mover_a_exit(t_planificadores* planificador, t_pcb* pcb);
void manejar_procesos_exit(t_planificadores* planificador);

#endif