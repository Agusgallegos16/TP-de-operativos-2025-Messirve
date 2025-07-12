#ifndef SYSCALLS_H
#define SYSCALLS_H
#include "conexiones_kernel.h"
#include "planificador.h"
#include "atender_modulos.h"
#include <commons/log.h>

//syscalls cpu
/**
 * @brief Maneja la syscall INIT_PROC: crea un PCB y lo encola en NEW.
 * 
 * @param path_archivo_pseudocodigo Nombre del archivo de pseudocódigo a ejecutar por el proceso.
 * @param tamanio Tamaño en bytes que ocupará el proceso en memoria.
 */
void manejar_init_proc(char* archivo_pseudocodigo, int tamanio, uint32_t pid); 

void manejar_syscall_exit(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb);

void registrar_metricas_finales(t_pcb* pcb);

uint32_t dictionary_get_int(t_dictionary* diccionario, const char* clave);

bool manejar_espacio_memoria(t_planificadores* planificador, t_pcb* pcb);

void liberar_recursos_io(t_pcb* pcb, t_io_manager* io_manager);

void intentar_cargar_procesos_pendientes(t_planificadores* planificador);

//syscalls memoria
/**
 * @brief Maneja la syscall DUMP_MEMORY recibida desde la CPU.
 * @param pcb Proceso que solicitó el dump (no puede ser NULL).
 * @param socket_memoria Socket conectado a Memoria.
 */
void manejar_dump_memory(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb, int socket_memoria);

void bloquear_proceso(t_pcb* pcb, t_planificadores* planificador);

 //syscalls IO
void manejar_IO(t_planificadores* planificador, t_pcb* pcb, char* nombre_dispositivo, uint32_t tiempo_ms);

t_io_manager* iniciar_io_manager(t_planificadores* planificador);

void finalizar_io (t_io_manager* io_manager, int pid, char* nombre_dispositivo);

t_dispositivo_io* buscar_dispositivo(t_io_manager* io_manager, char* nombre);

t_pcb* obtener_pcb(t_planificadores* planificador, uint32_t pid);

#endif
