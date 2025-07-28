#ifndef PCB_H
#define PCB_H
#include "estructuras.h"
#include "utils_kernel.h"

extern t_log* logger;
extern t_config_kernel* config_kernel;

t_pcb* crear_pcb(uint32_t pid, const char* nombre_archivo_pseudocodigo, uint32_t tamanio);

void destruir_pcb(void* pcb);

uint32_t obtener_siguiente_pid();

t_pcb* buscar_pcb_en_lista(t_list* lista, int pid);

t_pcb* buscar_pcb_en_cola(t_queue* cola, int pid);

t_pcb* buscar_pcb_global(t_planificadores* planificador, t_io_manager* io_manager, int pid);

void remover_pcb_de_cola(t_queue* cola, t_pcb* pcb_a_remover);

/**
 * @brief Convierte un t_estado a string.
 */
char* estado_a_string(t_estado estado);

/**
 * @brief Actualiza las métricas cuando un proceso cambia de estado.
 */
void actualizar_metricas_pcb(t_pcb* pcb, t_estado nuevo_estado);

void actualizar_metricas_pcb_unsafe(t_pcb* pcb, t_estado nuevo_estado);

#endif