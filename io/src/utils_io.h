#ifndef UTILS_IO.H
#define UTILS_IO.H
#include <utils/common-utils.h>

// Estructura para recibir las peticiones del Kernel a traves de syscall IO
typedef struct {
    int pid;
    int tiempo_io; // en milisegundos
} t_pedido_io;

//Estructura que se crea al iniciar un hilo para simular E/S no bloqueante
typedef struct {
    int socket_kernel;
    uint32_t pid;
    uint32_t tiempo_io;
} t_args_hilo_io;

//Estructura 
typedef struct{
    char* nombre_dispositivo;
    uint32_t pid_proceso_actual;
    u_int32_t tiempo_restante;
    t_list cola_espera;
}t_dispositivo;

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

void liberar_recursos();

#endif