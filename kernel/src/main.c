#include "main.h"

int main(int argc, char* argv[]){

    t_config_kernel* config = cargar_configuracion("kernel.config");

    t_log* logger = iniciar_logger_kernel(config, "kernel.log", "kernel");

    t_planificadores* planificador = inicializar_planificadores();

    t_io_manager* io_manager = iniciar_io_manager(planificador);

// ======= conexion MEMORIA(servidor) - KERNEL(cliente) =========

    conectar_a_memoria(config, logger);

// ======= conexion DISPATCH KERNEL(servidor) - CPU(cliente) =========

    int socket_dispatch = conectar_a_dispatch_cpu(config, logger);

// ======= conexion INTERRUPT KERNEL(servidor) - CPU(cliente) =========

    int socket_interrupt = conectar_a_interrupt_cpu(config, logger);

// ======= conexion KERNEL(servidor) - IO(cliente) =========

    int socket_io = conectar_a_IO(config, logger);

    sockets_inicializar(&sockets, socket_dispatch, socket_interrupt, socket_io);
// =====================================================================

    iniciar_hilo_atender_cpu(planificador, io_manager);
    inciar_hilo_recibir_respuestas_cpu(planificador);
    iniciar_hilo_recibir_respuestas_memoria(planificador, io_manager);
    
    while(1){
        sleep(5);
    }

 	log_destroy(logger);

    liberar_configuracion(config);

    return 0;
}

