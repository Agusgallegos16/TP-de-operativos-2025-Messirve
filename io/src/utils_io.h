#ifndef UTILS_IO_H
#define UTILS_IO_H

#include <utils/common-utils.h>
#include <signal.h>

extern t_log* logger;
extern t_config* config;
extern sig_atomic_t g_shutdown_flag;

// Estructura para recibir las peticiones del Kernel a traves de syscall IO
typedef struct {
    uint32_t pid;
    uint32_t tiempo_io; // en milisegundos
} t_pedido_io;

//Estructura que se crea al iniciar un hilo para simular E/S no bloqueante
typedef struct {
    int socket_kernel;
    uint32_t pid;
    uint32_t tiempo_io;
} t_args_hilo_io;

/**
 * @brief Establece la conexión del módulo IO con el Kernel y registra el dispositivo IO.
 */
int conectarse_con_kernel(t_log* logger,t_config* config, char* nombre_dispositivo);

/**
 * @brief Atiende solicitudes de IO provenientes del Kernel.
 *
 * @param socket_kernel File descriptor del socket conectado al Kernel.
 */
void atender_kernel_io(int socket_kernel);

/**
 * @brief Hilo que simula las operacion de IO
 */
void* hilo_simular_io(void* argumentos);

void liberar_recursos(int socket_kernel);

void handle_shutdown_signal(int signum);

void limpiar_argumentos_io(void* arg);

t_log *iniciar_logger_io(t_config* config, char* nomArchivo, char* nomModulo, char* id_dispositivo);
#endif