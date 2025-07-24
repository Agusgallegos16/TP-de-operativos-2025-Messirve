#ifndef UTILS_KERNEL_H
#define UTILS_KERNEL_H
#include "syscalls.h"
#include "conexiones_kernel.h"


char* generar_path_log(const char* path_config);
bool inicializar_modulos_principales(int argc, char* argv[]);
t_pcb* remover_pcb_de_cola_por_pid(t_queue* cola, int pid);
void liberar_dispositivo_por_pid(t_io_manager* io_manager, int pid);
void queue_destroy_with_pcbs(void* queue_void);
uint64_t get_timestamp_ms();
void cerrar_conexiones_activas(t_planificadores* planificador, t_io_manager* io_manager);
bool pid_esta_en_lista(t_list* lista_de_pids, int pid_buscado);
void despertar_servidor(const char* ip, const char* puerto);
void cerrar_hilos_kernel (t_planificadores* planificador, t_io_manager* io_manager);
void finalizar_procesos_activos(t_planificadores* planificador, t_io_manager* io_manager);
#endif