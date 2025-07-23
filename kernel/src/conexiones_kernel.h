#ifndef CONEXIONES_KERNEL_H
#define CONEXIONES_KERNEL_H
#include "estructuras.h"
#include "syscalls.h"
#include <signal.h>
#include <stdatomic.h>

extern t_log* logger;
extern t_config_kernel* config_kernel;
extern uint32_t proximo_pid;
extern pthread_mutex_t mutex_pid;
extern sig_atomic_t g_shutdown_flag;
extern int socket_servidor_dispatch;
extern int socket_servidor_interrupt;
extern int socket_servidor_io;
extern pthread_mutex_t g_mutex_lista_hilos;
extern t_list* g_lista_hilos;
extern pthread_mutex_t g_mutex_sockets_activos;
extern t_list* g_sockets_cpu_activos;
extern t_list* g_sockets_io_activos;
extern pthread_mutex_t g_mutex_finalizacion_proceso;


t_args_servidores* lanzar_hilos_conexion(t_planificadores* planificador, t_io_manager* io_manager);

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