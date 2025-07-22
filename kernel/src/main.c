#include "main.h"

void handle_shutdown_signal(int signum){
    g_shutdown_flag = 1;
    log_info(logger, "Señal de finalización recibida. Terminando el Kernel de forma ordenada...");
}

int main(int argc, char* argv[]){
    
    //inicializaciones
    if (!inicializar_modulos_principales(argc, argv)){
        return EXIT_FAILURE;
    }

    g_lista_hilos = list_create();
    pthread_mutex_init(&g_mutex_lista_hilos, NULL);

    signal(SIGINT, handle_shutdown_signal);

    t_planificadores* planificador = inicializar_planificadores();

    t_io_manager* io_manager = iniciar_io_manager(planificador);

    gestionar_proceso_inicial(argc, argv, planificador);

    //conexion a modulos e hilos
    
    t_args_servidores* args_servidores = lanzar_hilos_conexion(planificador, io_manager);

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
    close(socket_servidor_dispatch);
    close(socket_servidor_interrupt);
    close(socket_servidor_io);
    cerrar_conexiones_activas(planificador, io_manager);

    log_debug(logger, "Esperando a que los hilos finalicen...");
    
    pthread_mutex_lock(&g_mutex_lista_hilos);
    t_list* copia_hilos = list_duplicate(g_lista_hilos);
    pthread_mutex_unlock(&g_mutex_lista_hilos);

    for (int i = 0; i < list_size(copia_hilos); i++) {
        pthread_t* hilo = list_get(copia_hilos, i);
        pthread_join(*hilo, NULL); 
    }
    list_destroy(copia_hilos);

    // Liberar la memoria de la lista de hilos y los punteros pthread_t*
    list_destroy_and_destroy_elements(g_lista_hilos, free); 
    
    pthread_mutex_destroy(&g_mutex_lista_hilos);

    // LIBERAR RECURSOS COMPARTIDOS 

    log_debug(logger, "Todos los hilos han finalizado. Liberando recursos...");
    
    liberar_io_manager(io_manager);

    liberar_planificadores(planificador);

    free(args_servidores);

 	log_destroy(logger);

    liberar_configuracion(config_kernel);

    return 0;
}

