#ifndef CONEXIONES_KERNEL_H
#define CONEXIONES_KERNEL_H
#include "estructuras.h"
#include "syscalls.h"
extern t_sockets sockets;
extern t_log* logger;
extern t_config_kernel* config_kernel;

int conectar_a_memoria(t_config_kernel* config, t_log* logger);
int conectar_a_dispatch_cpu(t_config_kernel* config, t_log* logger);
int conectar_a_interrupt_cpu(t_config_kernel* config, t_log* logger);
int conectar_a_IO(t_config_kernel* config, t_log* logger);
t_config_kernel* cargar_configuracion(char* path);
void liberar_configuracion(t_config_kernel* config);
t_log* iniciar_logger_kernel(t_config_kernel* config, char* nomArchivo, char* nomModulo);
void sockets_inicializar(t_sockets *socks, int socket_dispatch, int socket_interrupt, int socket_io);
#endif