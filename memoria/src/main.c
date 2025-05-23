#include "main.h"
#include "memoria_utils.h"

t_log* logger;

int main(int argc, char* argv[]) {

    t_config* config = iniciar_config("memoria.config");
    cargar_configuracion(config);

    logger = iniciar_logger(config, "memoria.log", "memoria");

    reservar_memoria_principal();


// ======= conexion MEMORIA(servidor) - KERNEL(cliente) - CPU(cliente) =========
    
    int servidor_memoria = iniciar_servidor(config_memoria.puerto_escucha);

    if (servidor_memoria == -1) {
        log_error(logger, "Memoria no pudo iniciar el servidor. Abortando...");
    }
    else{
        log_info(logger, "Memoria esperando conexion...");
    }
    
    esperar_atender_cliente_hilos(servidor_memoria, logger, "Memoria");
    //falta manejo de paquetes segun header en atender_cliente (dentro de esperar_atender_cliente_hilos)

   


    //cerrar servidor
    close(servidor_memoria);

    // // Fetch Instrucción:
    // log_info(logger,"PID: <PID> - FETCH - Program Counter: <PROGRAM_COUNTER>");

    // // Interrupción Recibida: 
    // log_info(logger,"Llega interrupción al puerto Interrupt");

    // // Instrucción Ejecutada:
    // log_info(logger," PID: <PID> - Ejecutando: <INSTRUCCION> - <PARAMETROS>");

    // // Lectura/Escritura Memoria:
    // log_info(logger,"PID: <PID> - Acción: <LEER / ESCRIBIR> - Dirección Física: <DIRECCION_FISICA> - Valor: <VALOR LEIDO / ESCRITO>");

    // // Obtener Marco:
    // log_info(logger,"PID: <PID> - OBTENER MARCO - Página: <NUMERO_PAGINA> - Marco: <NUMERO_MARCO>");

    // // TLB Hit:
    // log_info(logger,"PID: <PID> - TLB HIT - Pagina: <NUMERO_PAGINA>");

    // // TLB Miss:
    // log_info(logger,"PID: <PID> - TLB MISS - Pagina: <NUMERO_PAGINA>");

    // // Página encontrada en Caché:
    // log_info(logger,"PID: <PID> - Cache Hit - Pagina: <NUMERO_PAGINA>");

    // // Página faltante en Caché:
    // log_info(logger,"PID: <PID> - Cache Miss - Pagina: <NUMERO_PAGINA>");

    // // Página ingresada en Caché:
    // log_info(logger, "PID: <PID> - Cache Add - Pagina: <NUMERO_PAGINA>");

    // // Página Actualizada de Caché a Memoria:
    // log_info(logger,"PID: <PID> - Memory Update - Página: <NUMERO_PAGINA> - Frame: <FRAME_EN_MEMORIA_PRINCIPAL>");
    config_destroy(config);
    liberar_memoria_principal();
    log_destroy(logger);
    
    return 0;
}



