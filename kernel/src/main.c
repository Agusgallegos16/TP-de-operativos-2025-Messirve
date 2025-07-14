#include "main.h"

int main(int argc, char* argv[]){

    config_kernel = cargar_configuracion("kernel.config");

    logger = iniciar_logger_kernel(config_kernel, "kernel.log", "kernel");

    t_planificadores* planificador = inicializar_planificadores();

    t_io_manager* io_manager = iniciar_io_manager(planificador);

// ======= conexion MEMORIA(servidor) - KERNEL(cliente) =========
 
    conectar_a_memoria(config_kernel, logger);

// ======= conexion DISPATCH KERNEL(servidor) - CPU(cliente) =========

    int socket_dispatch = conectar_a_dispatch_cpu(config_kernel, logger);

// ======= conexion INTERRUPT KERNEL(servidor) - CPU(cliente) =========

    int socket_interrupt = conectar_a_interrupt_cpu(config_kernel, logger);

// ======= conexion KERNEL(servidor) - IO(cliente) =========

    int socket_io = conectar_a_IO(config_kernel, logger);

    sockets_inicializar(&sockets, socket_dispatch, socket_interrupt, socket_io);
// =====================================================================
    
    lanzar_hilos_planificador(planificador, io_manager);

    iniciar_hilo_atender_cpu(planificador, io_manager);
    
    inciar_hilo_recibir_respuestas_cpu(planificador);
    
    iniciar_hilo_recibir_respuestas_memoria(planificador, io_manager);
    

    while(1){
        sleep(5);
    }

    liberar_io_manager(io_manager);

    liberar_planificadores(planificador);

 	log_destroy(logger);

    liberar_configuracion(config_kernel);

    return 0;
}

