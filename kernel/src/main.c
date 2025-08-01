#include "main.h"

void handle_shutdown_signal(int signum){
    g_shutdown_flag = 1;
}

int main(int argc, char* argv[]){
    
    if (!inicializar_modulos_principales(argc, argv)){
        return EXIT_FAILURE;
    }

    struct sigaction sa;
    sa.sa_handler = handle_shutdown_signal;
    sigemptyset(&sa.sa_mask); 
    sa.sa_flags = 0; 

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("Error al configurar sigaction para SIGINT");
        exit(EXIT_FAILURE);
    }
    
    t_planificadores* planificador = inicializar_planificadores();

    t_io_manager* io_manager = iniciar_io_manager(planificador);

    gestionar_proceso_inicial(argc, argv, planificador);
    
    t_args_servidores* args_servidores = lanzar_hilos_conexion(planificador, io_manager);

    lanzar_hilos_planificador(planificador, io_manager);
    
    while(!g_shutdown_flag){
        sleep(5);
    }
    
    log_debug(logger, "Iniciando finalización del Kernel...");

    cerrar_hilos_kernel(planificador, io_manager);

    // LIBERAR RECURSOS COMPARTIDOS 
    finalizar_procesos_activos(planificador, io_manager);
    
    liberar_io_manager(io_manager);

    liberar_planificadores(planificador);

    free(args_servidores);

    list_destroy_and_destroy_elements(g_sockets_cpu_activos, free);
    list_destroy_and_destroy_elements(g_sockets_io_activos, free);
    pthread_mutex_destroy(&g_mutex_sockets_activos);

    liberar_configuracion(config_kernel);

    log_info(logger, "Kernel finalizado exitosamente.");

 	log_destroy(logger);

    return 0;
}

