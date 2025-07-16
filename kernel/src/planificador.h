#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H
#include "pcb.h"
#include "protocolo_kernel.h"

t_planificadores* inicializar_planificadores();
void lanzar_hilos_planificador(t_planificadores* planificador, t_io_manager* io_manager);
void liberar_planificadores(t_planificadores* planificador);

//planificador de corto plazo
void* hilo_planificador_corto_plazo (void* _);
void mover_a_ready(t_planificadores* planificador, t_pcb* pcb);
void mover_a_bloqued(t_planificadores* planificador, t_pcb* pcb, char* nombre_dispositivo);

 //algoritmo srt y sjf
void insertar_ordenado_srt_o_sfj(t_planificadores* planificador, t_pcb* pcb);
void actualizar_burst_estimado(t_pcb* pcb, uint32_t tiempo_real_ejecutado, bool fue_desalojado);
bool comparador_sjf(void* pcb1_void, void* pcb2_void);
void verificar_desalojo(t_planificadores* planificador);

//planificador de medio plazo
void* hilo_planificador_mediano_plazo(void* arg);
void verificar_procesos_blocked(t_io_manager* io_manager, t_planificadores* planificador);
void suspender_proceso(t_planificadores* planificador, t_pcb* pcb, t_dispositivo_io* disp);
void cargar_procesos_susp_ready(t_planificadores* planificador);

//planificador de largo plazo
void* hilo_planificador_largo_plazo(void* _);
void mover_a_new(t_planificadores* planificador, t_pcb* pcb);
void mover_a_exit(t_planificadores* planificador, t_pcb* pcb);

  // algoritmo PMCP
bool comparar_proceso_por_tamanio(void* a, void* b);
void ordenar_cola_new_PMCP(t_planificadores* planificador);

void* esperar_enter_largo_plazo(void* arg);
t_io_manager* iniciar_io_manager(t_planificadores* planificador);
void liberar_io_manager(t_io_manager* io_manager);

#endif