#include "main.h"

t_log* logger_memoria = NULL;
pthread_mutex_t mutex_memoria;
pthread_mutex_t mutex_swap;

int main(int argc, char* argv[]) {

    t_config* config = iniciar_config("memoria.config");
    cargar_configuracion(config);

    logger_memoria = iniciar_logger(config, "memoria.log", "memoria");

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
    
    esperar_atender_cliente_hilos(servidor_memoria, logger_memoria, "Memoria");
    //falta manejo de paquetes segun header en atender_cliente (dentro de esperar_atender_cliente_hilos)
    //falta sincronizacion


    //cerrar servidor
    close(servidor_memoria);

    config_destroy(config);
    //destruir procesos faltantes?
    liberar_memoria_principal_y_bitmap_frames(); //libera el malloc de memoria y el bitmap_frames
    destruir_sincronizacion();
    log_destroy(logger_memoria);
    
    return 0;
}



