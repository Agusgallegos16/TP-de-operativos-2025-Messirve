#include "utils_io.h"
extern t_log* logger;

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

t_list* dispositivos;

t_dispositivo* crear_dispositivo(const char* nombre){

}

int conectarse_con_kernel(t_log* logger,t_config* config, char* nombre_dispositivo){
    char* puerto_kernel = config_get_string_value(config, "PUERTO_KERNEL");
    char* ip_kernel = config_get_string_value(config, "IP");

    int socket_kernel = conectar_a_servidor(puerto_kernel, ip_kernel, logger, "Kernel", "IO");
    if (socket_kernel == -1) {
        log_error(logger, "No se pudo conectar con Kernel. Abortando...");
        exit(EXIT_FAILURE);
    } else {
        log_info(logger, "Kernel Conectado - FD del socket: %d", socket_kernel);
    }
    t_buffer* buffer_nombre = buffer_create();
    buffer_add_string(buffer_nombre, nombre_dispositivo);
    paquete_crear_y_enviar(socket_kernel, HEADER_dispositivo_io, buffer_nombre);
    buffer_destroy(buffer_nombre);

    log_info(logger, "Dispositivo IO registrado: %s", nombre_dispositivo);

    return socket_kernel;
}


void atender_kernel_io(int socket_kernel){
    while (1) {
        log_info(logger, "Esperando mensaje de kernel");
        //recibe header y buffer
        uint8_t header = stream_recv_header(socket_kernel);
        t_buffer* buffer = buffer_create();
        stream_recv_buffer(socket_kernel, buffer);

       switch(header){
        case HEADER_tiempo_io:{
            //desempaquetar datos
            t_pedido_io pedido;
            buffer_read(buffer, &pedido, sizeof(t_pedido_io));
            //log de inicio
            log_info(logger,"## PID: %d - Inicio de IO - Tiempo: %d ms", pedido.pid, pedido.tiempo_io);
            //simular operacion (no bloqueante)
            pthread_t hilo_io;
            t_args_hilo_io* argumentos = malloc(sizeof(t_args_hilo_io));
            argumentos->socket_kernel = socket_kernel;
            argumentos->pid = pedido.pid;
            argumentos->tiempo_io = pedido.tiempo_io;
            pthread_create(&hilo_io, NULL, hilo_simular_io, (void*)argumentos);
            pthread_detach(hilo_io);
            break;
        }
        case HEADER_interrupcion_io:{
            uint32_t pid_interrumpido;
            buffer_read(buffer, &pid_interrumpido, sizeof(uint32_t));
            log_warning(logger, "## PID: %d - IO interrumpida por Kernel", pid_interrumpido);
            break;
        }
        default:
            log_error(logger, "Header no reconocido: %d", header);
       }
        buffer_destroy(buffer);
    }
}

void* hilo_simular_io(void* argumentos){
    t_args_hilo_io* datos = (t_args_hilo_io*)argumentos;

    //simula tiempo de operacion
    usleep(datos->tiempo_io * 1000);
    //avisar a Kernel
    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &datos->pid, sizeof(uint32_t));
    paquete_crear_y_enviar(datos->socket_kernel, HEADER_fin_io, buffer);
    //log final
    log_info(logger, "##PID: %d - Fin de IO", datos->pid);

    buffer_destroy(buffer);
    free(datos);
    return NULL;
}
