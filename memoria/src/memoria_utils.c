#include "memoria_utils.h"



t_memoria_config config_memoria;
void* memoria_principal = NULL;

void cargar_configuracion(t_config* config) {

    config_memoria.puerto_escucha     = strdup(config_get_string_value(config, "PUERTO_ESCUCHA"));
    config_memoria.tam_memoria        = config_get_int_value(config, "TAM_MEMORIA");
    config_memoria.tam_pagina         = config_get_int_value(config, "TAM_PAGINA");
    config_memoria.entradas_por_tabla = config_get_int_value(config, "ENTRADAS_POR_TABLA");
    config_memoria.cantidad_niveles   = config_get_int_value(config, "CANTIDAD_NIVELES");
    config_memoria.retardo_memoria    = config_get_int_value(config, "RETARDO_MEMORIA");
    config_memoria.retardo_swap       = config_get_int_value(config, "RETARDO_SWAP");
    config_memoria.path_swapfile      = strdup(config_get_string_value(config, "PATH_SWAPFILE"));
    config_memoria.dump_path          = strdup(config_get_string_value(config, "DUMP_PATH"));
    config_memoria.log_level          = strdup(config_get_string_value(config, "LOG_LEVEL"));
    config_memoria.path_instrucciones = strdup(config_get_string_value(config, "PATH_INSTRUCCIONES"));
}



//reserva la memoria principal
void reservar_memoria_principal() {
    int tamanio = config_memoria.tam_memoria;
    memoria_principal = malloc(tamanio);
    if (!memoria_principal) {
        perror("No se pudo reservar memoria principal");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "## Memoria Principal reservada con éxito. Tamaño: %d bytes", tamanio);
}


void liberar_memoria_principal() {
    if (memoria_principal) {
        free(memoria_principal);
        memoria_principal = NULL;
    }
}

t_proceso_memoria* crear_proceso (uint32_t pid, int tamanio){ //sincronizar desde esta funcion hasta guardar en memoria el proceso porque usa hay_frames_suficientes y luego lo carga en memoria

    t_proceso_memoria* proceso = malloc(sizeof(t_proceso_memoria));
    proceso->pid = pid;
    proceso->tamanio = tamanio;
    proceso->paginas_necesarias = (uint32_t) ceil((double)tamanio / config_memoria.tam_pagina);
    proceso->metricas = calloc(1, sizeof(t_metricas_memoria));

    t_tabla* tabla_raiz = crear_tabla(1);
    proceso->tabla_nivel_1 = tabla_raiz;

    if (!hay_frames_suficientes(proceso->paginas_necesarias)) { //SINCRONIZAR
            // MEMORIA INSUFICIENTE, RECHAZO LA PETICION
            log_error(logger, "PID: %d - Error: No hay suficiente espacio en memoria para la creacion de este proceso", pid); // kernel debe gestionar?
            return NULL;
    }

    for (int i = 0; i < proceso->paginas_necesarias; i++) {
        
        int frame_libre = obtener_frame_libre(); //SINCRONIZAR
        
        t_tabla* actual = tabla_raiz;
        int pagina = i;

        for (int nivel = 1; nivel < config_memoria.cantidad_niveles; nivel++) {
            int idx = (pagina / (int)pow(config_memoria.entradas_por_tabla, config_memoria.cantidad_niveles - nivel)) % config_memoria.entradas_por_tabla;
            actual = actual->subtablas[idx];
        }

        // Último nivel
        int entrada_final = pagina % config_memoria.entradas_por_tabla;
        actual->entradas[entrada_final].frame = frame_libre;
        actual->entradas[entrada_final].validez = true;
        frames_libres--; //SINCRONIZAR
    }

    log_info(logger, "## PID: %d - Proceso Creado - Tamaño: %d", pid, tamanio);

    return proceso;
}


// libera toda la memoria asignada a un proceso, incluyendo su tabla de paginas y sus frames fisicos en memoria
void destruir_proceso(t_proceso_memoria* proceso){

    if(!proceso) return;

    destruir_tabla(proceso->tabla_nivel_1, 1);
    uint32_t pid = proceso->pid;
    uint32_t accesos_tablas = proceso->metricas->accesos_tablas;
    uint32_t instrucciones_solicitadas = proceso->metricas->instrucciones_solicitadas;
    uint32_t bajadas_a_swap = proceso->metricas->bajadas_a_swap;
    uint32_t subidas_a_memoria = proceso->metricas->subidas_a_memoria;
    uint32_t lecturas = proceso->metricas->lecturas;
    uint32_t escrituras = proceso->metricas->escrituras;
    free(proceso->metricas);
    free(proceso);
    log_info(logger, 
    "## PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: %d; Inst.Sol.: %d; SWAP: %d; Mem.Prin.: %d; Lec.Mem.: %d; Esc.Mem.: %d",
    pid, accesos_tablas, instrucciones_solicitadas, bajadas_a_swap, subidas_a_memoria, lecturas, escrituras 
    );
    
}



