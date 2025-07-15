#ifndef CONEXIONES_KERNEL_H
#define CONEXIONES_KERNEL_H
#include "estructuras.h"
#include "syscalls.h"

extern t_log* logger;
extern t_config_kernel* config_kernel;

/*
int conectar_a_memoria(t_config_kernel* config, t_log* logger);
int conectar_a_dispatch_cpu(t_config_kernel* config, t_log* logger);
int conectar_a_interrupt_cpu(t_config_kernel* config, t_log* logger);
int conectar_a_IO(t_config_kernel* config, t_log* logger);
*/

void lanzar_hilos_conexion(t_planificadores* planificador, t_io_manager* io_manager);

t_config_kernel* cargar_configuracion(char* path);
void liberar_configuracion(t_config_kernel* config);
t_log* iniciar_logger_kernel(t_config_kernel* config, char* nomArchivo, char* nomModulo);

void servidor_io(t_io_manager* io_manager);
void atender_conexion_io(void* args);

void servidor_dispatch(t_planificadores* planificador);
void servidor_interrupt(t_planificadores* planificador);
void atender_conexion_dispatch(void* args);
void atender_conexion_interrupt(void* args);


#endif