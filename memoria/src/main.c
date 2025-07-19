#include "main.h"

t_log* logger_memoria = NULL;
pthread_mutex_t mutex_frames;
pthread_mutex_t mutex_swap;
t_list* instrucciones;

int socket_servidor;

volatile sig_atomic_t g_shutdown_flag = 0;
void handle_shutdown_signal(int signum){
    g_shutdown_flag = 1;
    shutdown(socket_servidor, SHUT_RDWR);
    log_info(logger_memoria, "## Señal de finalización recibida. Terminando el Memoria de forma ordenada...");
}

int main(int argc, char* argv[]) {

    char* path_config;
    if (!obtener_path_config(argc, argv, &path_config)) {
        exit(EXIT_FAILURE);
    }

    char* path_log = generar_path_log(path_config);

    t_config* config = iniciar_config(path_config);
    cargar_configuracion(config);

    logger_memoria = iniciar_logger(config, path_log, "Memoria");
    remove(path_log);
    free(path_log);

    
    log_info(logger_memoria, "## Path Instrucciones: %s", config_memoria.path_instrucciones);

    instrucciones = cargar_instrucciones();

    reservar_memoria_principal();
    inicializar_frames();
    inicializar_sincronizacion();

// ======= conexion MEMORIA(servidor) - KERNEL(cliente) - CPU(cliente) =========
    
    signal(SIGINT, handle_shutdown_signal);

    socket_servidor = iniciar_servidor(config_memoria.puerto_escucha);

    if (socket_servidor == -1) {
        log_error(logger_memoria, "## Memoria no pudo iniciar el servidor. Abortando...");
        sleep(3);
        exit(EXIT_FAILURE);
    }
    else{
        log_info(logger_memoria, "## Memoria esperando conexion...");
    }
    
    pthread_t hilo_servidor;
    pthread_create(&hilo_servidor, NULL, atender_clientes_memoria, NULL);
    

// ======= Finalizar Memoria =========  

    while(!g_shutdown_flag){
        sleep(5);
    }

    log_info(logger_memoria, "## Cerrando servidor...");
    close(socket_servidor);
    log_info(logger_memoria, "## Finalizando memoria...");

    pthread_join(hilo_servidor, NULL);

    config_destroy(config);
    destruir_todos_los_procesos();
    liberar_memoria_principal_y_bitmap_frames(); //libera el malloc de memoria y el bitmap_frames
    liberar_swap();
    destruir_sincronizacion();
    list_destroy_and_destroy_elements(instrucciones, free);
    instrucciones = NULL;

    log_info(logger_memoria, "## Memoria finalizada correctamente");
    log_destroy(logger_memoria);
    
    return 0;
}



