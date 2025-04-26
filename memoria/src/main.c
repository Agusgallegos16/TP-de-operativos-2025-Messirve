#include "main.h"

t_log* logger;

int main(int argc, char* argv[]) {


    t_config* config = iniciar_config("memoria.config");

    logger = iniciar_logger(config, "memoria.log", "memoria");

    void* memoria_principal; // malloc(tam_memoria)

// ======= conexion MEMORIA(servidor) - KERNEL(cliente) =========

    char* puerto_kernel= config_get_string_value(config, "PUERTO_ESCUCHA_KERNEL");
    
    int servidor_kernel = iniciar_servidor(puerto_kernel);

    log_info(logger, "Memoria esperando conexion con Kernel....");

    esperar_atender_cliente(servidor_kernel, logger, "Kernel");
    
    //cerrar servidores (es una buena practica)
    close(servidor_kernel);


// ======= conexion MEMORIA(servidor) - CPU(cliente) =========

    char* puerto_cpu= config_get_string_value(config, "PUERTO_ESCUCHA_CPU");
    
    int servidor_cpu = iniciar_servidor(puerto_cpu);

    log_info(logger, "Memoria esperando conexion con CPU....");

    esperar_atender_cliente(servidor_cpu, logger, "CPU");

    //cerrar servidor cpu
    close(servidor_cpu);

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

    log_destroy(logger);
    
    return 0;
}



