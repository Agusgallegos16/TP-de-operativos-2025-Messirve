#ifndef UTILS_IO.H
#define UTILS_IO.H
#include <utils/common-utils.h>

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
#endif