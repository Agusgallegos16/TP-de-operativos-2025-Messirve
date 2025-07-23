#ifndef SYSCALLS_H
#define SYSCALLS_H
#include "planificador.h"
#include <commons/log.h>
#include "utils_kernel.h"

//syscalls cpu
/**
 * @brief Maneja la syscall INIT_PROC: crea un PCB y lo encola en NEW.
 * 
 * @param path_archivo_pseudocodigo Nombre del archivo de pseudocódigo a ejecutar por el proceso.
 * @param tamanio Tamaño en bytes que ocupará el proceso en memoria.
 */
//char* archivo_pseudocodigo,
void manejar_init_proc(char* archivo_pseudocodigo, uint32_t tamanio, t_planificadores* planificador); 

void manejar_syscall_exit(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb);

void _finalizar_proceso(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb);

void registrar_metricas_finales(t_pcb* pcb);

bool manejar_espacio_memoria(t_pcb* pcb);

void liberar_recursos_io(t_pcb* pcb, t_io_manager* io_manager);

//syscalls memoria
/**
 * @brief Maneja la syscall DUMP_MEMORY recibida desde la CPU.
 * @param pcb Proceso que solicitó el dump (no puede ser NULL).
 * @param socket_memoria Socket conectado a Memoria.
 */
void manejar_dump_memory(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb);

void bloquear_proceso(t_pcb* pcb, t_planificadores* planificador);

 //syscalls IO

void* hilo_escuchar_dispositivo_io(void* arg);

void manejar_IO(t_planificadores* planificador, t_io_manager* io_manager, t_pcb* pcb, char* nombre_dispositivo, uint32_t tiempo_ms);

void finalizar_io (t_io_manager* io_manager, int pid, char* nombre_dispositivo);

void manejar_desconexion_io(t_io_manager* io_manager, t_dispositivo_io* dispositivo_desconectado);

t_dispositivo_io* buscar_dispositivo(t_io_manager* io_manager, char* nombre);

void registrar_dispositivo_io(t_io_manager* io_manager, char* nombre_dispositivo, int socket_dispositivo);
void destruir_dispositivo_io(void* elemento);

void intentar_despachar_io(t_io_manager* io_manager, char* nombre_dispositivo);
void _intentar_despachar_io(t_io_manager* io_manager, char* nombre_dispositivo);

#endif
