#include "main.h"

t_log* logger = NULL;
uint32_t cantidad_frames;
uint32_t frames_libres;
bool* bitmap_frames = NULL;

int main(int argc, char* argv[]) {

    t_config* config = iniciar_config("memoria.config");
    cargar_configuracion(config);

    logger = iniciar_logger(config, "memoria.log", "memoria");

    reservar_memoria_principal();
    inicializar_frames();


// ======= conexion MEMORIA(servidor) - KERNEL(cliente) - CPU(cliente) =========
    
    int servidor_memoria = iniciar_servidor(config_memoria.puerto_escucha);

    if (servidor_memoria == -1) {
        log_error(logger, "## Memoria no pudo iniciar el servidor. Abortando...");
    }
    else{
        log_info(logger, "## Memoria esperando conexion...");
    }
    
    esperar_atender_cliente_hilos(servidor_memoria, logger, "Memoria");
    //falta manejo de paquetes segun header en atender_cliente (dentro de esperar_atender_cliente_hilos)
    //falta sincronizacion


    //cerrar servidor
    close(servidor_memoria);

    config_destroy(config);
    //destruir procesos faltantes?
    free(bitmap_frames);
    liberar_memoria_principal(); 
    log_destroy(logger);
    
    return 0;
}



