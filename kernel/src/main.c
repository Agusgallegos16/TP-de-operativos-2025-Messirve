#include "main.h"

void handle_shutdown_signal(int signum){
    g_shutdown_flag = 1;
    log_info(logger, "\nSeñal de finalización recibida. Terminando el Kernel de forma ordenada...");
}

int main(int argc, char* argv[]){
    
    //inicializaciones
    if (!inicializar_modulos_principales(argc, argv)){
        return EXIT_FAILURE;
    }

    signal(SIGINT, handle_shutdown_signal);

    t_planificadores* planificador = inicializar_planificadores();

    t_io_manager* io_manager = iniciar_io_manager(planificador);

    gestionar_proceso_inicial(argc, argv, planificador);

    //conexion a modulos e hilos
    
    lanzar_hilos_conexion(planificador, io_manager);

    lanzar_hilos_planificador(planificador, io_manager);
    
    while(!g_shutdown_flag){
        sleep(5);
    }

    
    log_info(logger, "Iniciando finalización del Kernel...");
    
    for (int i = 0; i < 100; i++){ 
        sem_post(&planificador->semaforo_ready);
        sem_post(&planificador->semaforo_cpu_disponible);
        sem_post(&planificador->semaforo_new);
    }

    if (socket_servidor_dispatch != -1) close(socket_servidor_dispatch);
    if (socket_servidor_interrupt != -1) close(socket_servidor_interrupt);
    if (socket_servidor_io != -1) close(socket_servidor_io);

    log_debug(logger, "Esperando a que los hilos finalicen...");

    while(atomic_load(&g_active_threads) > 0) {
        sleep(1);
    }
    
    liberar_io_manager(io_manager);

    liberar_planificadores(planificador);

 	log_destroy(logger);

    liberar_configuracion(config_kernel);

    printf("Kernel finalizado correctamente.\n");

    return 0;
}

