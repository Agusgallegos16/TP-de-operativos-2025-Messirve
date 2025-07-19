#ifndef CONEXIONES_KERNEL_H
#define CONEXIONES_KERNEL_H
#include "estructuras.h"
#include "syscalls.h"

extern t_log* logger;
extern t_config_kernel* config_kernel;
extern uint32_t proximo_pid = 1;
extern pthread_mutex_t mutex_pid;


void lanzar_hilos_conexion(t_planificadores* planificador, t_io_manager* io_manager);

t_config_kernel* cargar_configuracion(char* path);
void liberar_configuracion(t_config_kernel* config);
t_log* iniciar_logger_kernel(t_config_kernel* config, char* nomArchivo, char* nomModulo);

void servidor_io(void* arg);
void atender_conexion_io(void* args);

void servidor_dispatch(void* arg);
void servidor_interrupt(void* arg);

void* atender_conexion_dispatch(void* args);
void atender_conexion_interrupt(void* args);


#endif