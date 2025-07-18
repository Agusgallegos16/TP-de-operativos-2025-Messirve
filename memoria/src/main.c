#include "main.h"

t_log* logger_memoria = NULL;
pthread_mutex_t mutex_frames;
pthread_mutex_t mutex_swap;
t_list* instrucciones;

int main(int argc, char* argv[]) {

    char* path_config;
    if (!obtener_path_config(argc, argv, &path_config)) {
        exit(EXIT_FAILURE);
    }

    char* path_log = generar_path_log(path_config);

    t_config* config = iniciar_config(path_config);
    cargar_configuracion(config);

    logger_memoria = iniciar_logger(config, path_log, "Memoria");
    free(path_log);

    remove(path_log);
    log_info(logger_memoria, "## Path Instrucciones: %s", config_memoria.path_instrucciones);

    instrucciones = cargar_instrucciones();

    reservar_memoria_principal();
    inicializar_frames();
    inicializar_sincronizacion();

// ======= conexion MEMORIA(servidor) - KERNEL(cliente) - CPU(cliente) =========
    
    int servidor_memoria = iniciar_servidor(config_memoria.puerto_escucha);

    if (servidor_memoria == -1) {
        log_error(logger_memoria, "## Memoria no pudo iniciar el servidor. Abortando...");
        sleep(3);
        exit(EXIT_FAILURE);
    }
    else{
        log_info(logger_memoria, "## Memoria esperando conexion...");
    }
    
    atender_clientes_memoria(servidor_memoria);
    

// ======= Finalizar Memoria =========  

    log_info(logger_memoria, "## Cerrando servidor...");

    close(servidor_memoria);

    log_info(logger_memoria, "## Finalizando memoria...");

    config_destroy(config);
    destruir_todos_los_procesos();
    liberar_memoria_principal_y_bitmap_frames(); //libera el malloc de memoria y el bitmap_frames
    liberar_swap();
    destruir_sincronizacion();
    free(instrucciones);

    log_info(logger_memoria, "## Memoria finalizada correctamente");
    log_destroy(logger_memoria);
    
    return 0;
}



