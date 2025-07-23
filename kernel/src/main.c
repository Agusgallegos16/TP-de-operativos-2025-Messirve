#include "main.h"

void handle_shutdown_signal(int signum){
    g_shutdown_flag = 1;
}

int main(int argc, char* argv[]){
    
    //inicializaciones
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

    //conexion a modulos e hilos
    
    t_args_servidores* args_servidores = lanzar_hilos_conexion(planificador, io_manager);

    lanzar_hilos_planificador(planificador, io_manager);
    
    while(!g_shutdown_flag){
        sleep(5);
    }
    
    log_info(logger, "Iniciando finalización del Kernel...");
    
    for (int i = 0; i < 10; i++){ 
        sem_post(&planificador->semaforo_ready);
        sem_post(&planificador->semaforo_cpu_disponible);
        sem_post(&planificador->semaforo_new);
        sem_post(&planificador->sem_largo_plazo);
    }
    if (socket_servidor_dispatch != -1) close(socket_servidor_dispatch);
    if (socket_servidor_interrupt != -1) close(socket_servidor_interrupt);
    if (socket_servidor_io != -1) close(socket_servidor_io);

    log_debug(logger, "Despertando hilos servidores...");
    despertar_servidor(config_kernel->ip_kernel, config_kernel->puerto_escucha_dispatch);
    despertar_servidor(config_kernel->ip_kernel, config_kernel->puerto_escucha_interrupt);
    despertar_servidor(config_kernel->ip_kernel, config_kernel->puerto_escucha_io);

    cerrar_conexiones_activas(planificador, io_manager);

    log_debug(logger, "Esperando a que los hilos finalicen...");
    
    pthread_mutex_lock(&g_mutex_lista_hilos);
    t_list* copia_hilos = list_duplicate(g_lista_hilos);
    pthread_mutex_unlock(&g_mutex_lista_hilos);
    
    for (int i = 0; i < list_size(copia_hilos); i++) {
        pthread_t* hilo = list_get(copia_hilos, i);
        log_debug(logger, "MAIN: Intentando hacer join con hilo ID Ptr: %p...", hilo);
        pthread_join(*hilo, NULL); 
        log_debug(logger, "[JOIN] Hilo %p finalizado.", hilo);
    }
    list_destroy(copia_hilos);

    // Liberar la memoria de la lista de hilos y los punteros pthread_t*
    list_destroy_and_destroy_elements(g_lista_hilos, free); 
    
    pthread_mutex_destroy(&g_mutex_lista_hilos);

    pthread_mutex_destroy(&g_mutex_finalizacion_proceso);

    // LIBERAR RECURSOS COMPARTIDOS 

    log_debug(logger, "Todos los hilos han finalizado. Liberando recursos...");
    
    liberar_io_manager(io_manager);

    liberar_planificadores(planificador);

    free(args_servidores);

 	log_destroy(logger);

    liberar_configuracion(config_kernel);

    return 0;
}

