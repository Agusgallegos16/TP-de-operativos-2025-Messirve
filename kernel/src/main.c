#include "main.h"

int main(int argc, char* argv[]){

    //inicializaciones

    config_kernel = cargar_configuracion("kernel.config");

    logger = iniciar_logger_kernel(config_kernel, "kernel.log", "kernel");

    t_planificadores* planificador = inicializar_planificadores();

    t_io_manager* io_manager = iniciar_io_manager(planificador);

    gestionar_proceso_inicial(argc, argv, planificador);

    //conexion a modulos e hilos
    
    lanzar_hilos_conexion(planificador, io_manager);

    lanzar_hilos_planificador(planificador, io_manager);
    
    while(1){
        sleep(5);
    }

    liberar_io_manager(io_manager);

    liberar_planificadores(planificador);

 	log_destroy(logger);

    liberar_configuracion(config_kernel);

    return 0;
}

