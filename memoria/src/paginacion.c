#include "paginacion.h"

t_dictionary* pid_diccionario;
uint32_t cantidad_frames;
uint32_t frames_libres;
t_bitarray* bitmap_frames = NULL;
char* bitmap_memoria;


//divide toda la memoria principal en frames de tam_pagina cada uno.
void inicializar_frames() {
    cantidad_frames = config_memoria.tam_memoria / config_memoria.tam_pagina;
    frames_libres = cantidad_frames;
    pid_diccionario = dictionary_create();	

    size_t bytes_necesarios = (cantidad_frames + 7) / 8;
    
    bitmap_memoria = calloc(bytes_necesarios, sizeof(char));
    if (!bitmap_memoria) {
        log_error(logger_memoria, "## No se pudo reservar memoria para el bitmap de memoria");
        exit(EXIT_FAILURE);
    }
    
    bitmap_frames = bitarray_create_with_mode(bitmap_memoria, bytes_necesarios, LSB_FIRST);
    if (!bitmap_frames) {
        log_error(logger_memoria, "## No se pudo crear el bitmap de memoria");
        exit(EXIT_FAILURE);
    }

    log_info(logger_memoria, "## Memoria Principal dividida en %d frames de %d bytes cada uno", cantidad_frames, config_memoria.tam_pagina);
}

bool hay_frames_suficientes(uint32_t paginas_necesarias){

    return paginas_necesarias<=frames_libres;
}


void liberar_frame(int frame) {
    if (frame >= 0 && frame < cantidad_frames) {
        bitarray_clean_bit(bitmap_frames, frame); // lo marca como libre para que pueda ser sobreescrito, no libera su espacio en memoria
        frames_libres++;
    }
}

// devuelve el primer frame libre que encuentra, DISMINUYE frames_libres Y CAMBIA bitmap_frames, USAR CON MUTEX
int obtener_frame_libre(){
    for (int i = 0; i < cantidad_frames; i++) {
        if (bitarray_test_bit(bitmap_frames, i) ==  false) { 
            bitarray_set_bit(bitmap_frames, i);
            frames_libres--;
            return i;
        }
    }
    return -1; // No hay marcos disponibles
}

t_tabla* crear_tabla_vacia(){

    t_tabla* tabla = calloc(1, sizeof(t_tabla)); //entradas y subtablas = NULL
    return tabla;

}

// devuelve la tabla en la que se encuentra la pagina indicada viajando de tabla en tabla desde la raiz, de no existir las crea. Al crear la tabla necesaria, crea todos los punteros a las demas subtablas pero apuntan a NULL, ademas, crea los punteros a entradas en la ultima tabla
t_tabla* descubrir_tabla(t_proceso_memoria* proceso, t_tabla* raiz, uint32_t pagina){

    t_tabla* actual = raiz;
    proceso->metricas->accesos_tablas++;

    for(int nivel=1; nivel< config_memoria.cantidad_niveles; nivel++){

        uint32_t idx = (pagina / potencia(config_memoria.entradas_por_tabla, config_memoria.cantidad_niveles - nivel)) % config_memoria.entradas_por_tabla;

        if(actual->subtablas == NULL){
            actual->subtablas = calloc(config_memoria.entradas_por_tabla, sizeof(t_tabla*));
        }

        if(actual->subtablas[idx] == NULL){

            actual->subtablas[idx] = crear_tabla_vacia();
        }
        
        actual = actual->subtablas[idx];
        proceso->metricas->accesos_tablas++;
    }

    if(actual->entradas == NULL){

        actual->entradas = calloc(config_memoria.entradas_por_tabla, sizeof(t_entrada));
    }

    return actual;
}

// asigna el frame indicado a la pagina indicada, dando tambien la tabla en la que se encuentra, NO DISMINUYE FRAMES LIBRES NI CAMBIA bitmap_frames
static void asignar_frame_a_pagina_tabla(t_tabla* tabla, uint32_t pagina, int frame){  

    uint32_t entrada = pagina % config_memoria.entradas_por_tabla;
    log_debug(logger_memoria, "Entrada de la tabla de ultimo nivel: %d", entrada);
    tabla->entradas[entrada].frame = frame;
    log_debug(logger_memoria, "Se asigno el frame: %d", frame);
    tabla->entradas[entrada].validez = true;
    log_debug(logger_memoria, "Se cambio la validez a true");

}

void asignar_frame_a_pagina_pid(uint32_t pid, uint32_t pagina, int frame){

    t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
    t_tabla* tabla = descubrir_tabla(proceso, proceso->tabla_raiz, pagina);
    log_debug(logger_memoria, "PID: %d - Se descubrio la tabla del proceso", pid);
    asignar_frame_a_pagina_tabla(tabla, pagina, frame);
}

// destruye (libera memoria) la tabla del nivel indicado y todos sus niveles asociados asi como los datos en los frames asignados a sus paginas
static void destruir_tabla(t_proceso_memoria* proceso, t_tabla* tabla, uint32_t nivel){ 

    if (tabla == NULL) return;

    proceso->metricas->accesos_tablas++;

    if (nivel == config_memoria.cantidad_niveles){
        if (tabla->entradas != NULL){

            for (int i = 0; i<config_memoria.entradas_por_tabla; i++){

                if(tabla->entradas[i].validez == true){     // entradas[i].validez nunca va a ser null porque la inicializo siempre con calloc (0 (false)) 
                    
                    liberar_frame(tabla->entradas[i].frame);   

                }             

            }

            free(tabla->entradas);
        }
        
    }

    if (nivel < config_memoria.cantidad_niveles){
        
        if(tabla->subtablas != NULL){
            for (int i=0; i < config_memoria.entradas_por_tabla; i++){

                if (tabla->subtablas[i] != NULL){
                    proceso->metricas->accesos_tablas++;
                    destruir_tabla(proceso, tabla->subtablas[i], nivel + 1);
                }
            
            }

            free(tabla->subtablas);
        }

        
    }

    free(tabla);
}

// crea un t_proceso_memoria* donde segun el tamanio indicado, se le asigna un frame de memoria a cada pagina del proceso, el bitmap del frame cambia a 1, no sube datos a memoria, solo asigna frames a las paginas, devuelve NULL si no se pudo crear el proceso
static t_proceso_memoria* crear_proceso (uint32_t pid, uint32_t tamanio, char* archivo_pseudocodigo){ 

    int paginas_necesarias = (uint32_t) ceil((double)tamanio / config_memoria.tam_pagina);
    uint32_t cantidad_maxima_de_paginas = potencia(config_memoria.entradas_por_tabla, config_memoria.cantidad_niveles);

    if (paginas_necesarias > cantidad_maxima_de_paginas){
        log_error(logger_memoria, "PID: %d - Error: Creación de proceso rechazada, el proceso requiere %d páginas, pero el máximo permitido según el esquema de paginación es de %d páginas por proceso", 
        pid, paginas_necesarias, cantidad_maxima_de_paginas); // kernel debe gestionar?
        return NULL;
    }

    // mutex frames lock
    if (!hay_frames_suficientes(paginas_necesarias)){ 
        log_error(logger_memoria, "PID: %d - Creación de proceso rechazada, no hay suficiente espacio en memoria para la creación de este proceso", pid); // kernel debe gestionar?
        // mutex frames unlock
        return NULL;
    }

    t_proceso_memoria* proceso = malloc(sizeof(t_proceso_memoria));
    proceso->pid = pid;
    proceso->tamanio = tamanio;
    proceso->paginas_necesarias = paginas_necesarias;
    proceso->metricas = calloc(1, sizeof(t_metricas_memoria));      // inicializa todas las metricas en 0
    
    cargar_instrucciones(proceso, archivo_pseudocodigo);

    log_debug(logger_memoria, "PID %d: Tamanio: %d, Paginas Necesarias: %d", proceso->pid, proceso->tamanio, proceso->paginas_necesarias);

    t_tabla* raiz = crear_tabla_vacia();
    log_debug(logger_memoria, "se creo la tabla vacia para el proceso %d", pid);
    proceso->tabla_raiz = raiz;

    char* pid_key = string_itoa(pid);
    // proceso->instrucciones = instrucciones;
    if (dictionary_has_key(pid_diccionario, pid_key)) {
    // remueve y libera el viejo
        t_proceso_memoria* viejo = dictionary_remove(pid_diccionario, pid_key);
        // libera su tabla, métricas y swap igual que en destruir_proceso
        destruir_tabla(viejo, viejo->tabla_raiz, 1);
        eliminar_paginas_de_proceso_en_swap(pid);
        free(viejo->metricas);
        free(viejo);
    }   
    

    dictionary_put(pid_diccionario, pid_key, proceso);
    free(pid_key);

    for (int i = 0; i < proceso->paginas_necesarias; i++) {
        
        int frame_libre = obtener_frame_libre(); 
        log_debug(logger_memoria, "PID %d: intentando asignar pagina %d, frame_libre=%d", pid, i, frame_libre);

        if (frame_libre == -1){
            log_error(logger_memoria, "## PID: %d - No hay frame libre para cierta pagina del proceso", pid);
            free(proceso->metricas);
            list_destroy_and_destroy_elements(proceso->instrucciones, free);
            free(proceso);
            return NULL; // exit failure porque se verifica si hay frames suficientes antes de empezar a asignarlos, por lo que hay un error de sincronizacion
        }
        
        asignar_frame_a_pagina_pid(pid, i, frame_libre);
        log_debug(logger_memoria, "PID %d: asignada pagina %d al frame %d", pid, i, frame_libre);

    }
    log_debug(logger_memoria, "Se crearon las paginas necesarias para el proceso %d", pid);
    // mutex frames unlock
    

    log_info(logger_memoria, "## PID: %d - Proceso Creado - Tamaño: %d", pid, tamanio);

    return proceso;
}


// crear_proceso pero seguro de que no haya condicion de carrera
t_proceso_memoria* crear_proceso_mutex(uint32_t pid, uint32_t tamanio, char* archivo_pseudocodigo){

    pthread_mutex_lock(&mutex_frames);
    t_proceso_memoria* proceso = crear_proceso(pid, tamanio, archivo_pseudocodigo);
    pthread_mutex_unlock(&mutex_frames);

    return proceso;
}

uint32_t obtener_pagina_de_tabla_de_ultimo_nivel(uint32_t pagina){

    uint32_t idx = (pagina % config_memoria.entradas_por_tabla);
    return idx;

}

// devuelve el t_proceso_memoria* con ese pid
t_proceso_memoria* obtener_proceso_por_pid(uint32_t pid){

    char* pid_key = string_itoa(pid);
    t_proceso_memoria* proceso = dictionary_get(pid_diccionario, pid_key);
    free(pid_key);
    return proceso;
}

// devuelve el frame asignado a esa pagina, -1 si no tiene frame asignado
int obtener_frame_de_pagina(t_proceso_memoria* proceso, uint32_t pagina){

    t_tabla* tabla = descubrir_tabla(proceso, proceso->tabla_raiz, pagina);
    if (tabla->entradas[pagina % config_memoria.entradas_por_tabla].validez){

        return (int)(tabla->entradas[pagina % config_memoria.entradas_por_tabla].frame);

    }else{
        return -1;
    }
}

int obtener_frame_de_pagina_pid(uint32_t pid, uint32_t pagina){

    t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
    return obtener_frame_de_pagina(proceso, pagina);
}

// sobrecarga que permite cambiar el valor de validez
int obtener_frame_de_pagina_y_sacar_validez(t_proceso_memoria* proceso, uint32_t pagina){

    t_tabla* tabla = descubrir_tabla(proceso, proceso->tabla_raiz, pagina);
    if (tabla->entradas[pagina % config_memoria.entradas_por_tabla].validez){
        tabla->entradas[pagina % config_memoria.entradas_por_tabla].validez = false;
        return (int)(tabla->entradas[pagina % config_memoria.entradas_por_tabla].frame);

    }else{
        return -1;
    }

}

// dado un pid devuelve un puntero a su tabla raiz
t_tabla* obtener_tabla_raiz (uint32_t pid){

    t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
    return proceso->tabla_raiz;
}

// static void destruir_instrucciones(t_instrucciones_proceso* instrucciones) {
//     list_destroy_and_destroy_elements(instrucciones->instrucciones, free);
//     free(instrucciones);
// }

// libera toda la memoria asignada a un proceso, incluyendo su tabla de paginas y sus frames fisicos en memoria
static void destruir_proceso(uint32_t pid){

    char* pid_str = string_itoa(pid);
    t_proceso_memoria* proceso = dictionary_remove(pid_diccionario, pid_str);
    free(pid_str);

    if(!proceso) return;

    destruir_tabla(proceso, proceso->tabla_raiz, 1);

    uint32_t accesos_tablas = proceso->metricas->accesos_tablas;
    uint32_t instrucciones_solicitadas = proceso->metricas->instrucciones_solicitadas;
    uint32_t bajadas_a_swap = proceso->metricas->bajadas_a_swap;
    uint32_t subidas_a_memoria = proceso->metricas->subidas_a_memoria;
    uint32_t lecturas = proceso->metricas->lecturas;
    uint32_t escrituras = proceso->metricas->escrituras;

    free(proceso->metricas);
    if (proceso->instrucciones) {
        list_destroy_and_destroy_elements(proceso->instrucciones, free);
        proceso->instrucciones = NULL;
    }
    free(proceso);

    eliminar_paginas_de_proceso_en_swap(pid); // libero el proceso del swap

    log_info(logger_memoria, 
    "## PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: %d; Inst.Sol.: %d; SWAP: %d; Mem.Prin.: %d; Lec.Mem.: %d; Esc.Mem.: %d",
    pid, accesos_tablas, instrucciones_solicitadas, bajadas_a_swap, subidas_a_memoria, lecturas, escrituras 
    );
}

void destruir_proceso_mutex(uint32_t pid){

    pthread_mutex_lock(&mutex_frames);
    destruir_proceso(pid);
    pthread_mutex_unlock(&mutex_frames);

}

void escribir_frame(uint32_t pid, int frame, void* datos){

    uint32_t direccion_fisica = frame * config_memoria.tam_pagina;
    escribir_memoria(pid, direccion_fisica, datos, config_memoria.tam_pagina);
}

void destruir_todos_los_procesos() {

    t_list* pids = dictionary_keys(pid_diccionario);

    for (int i = 0; i < list_size(pids); i++) {
        char* pid_str = list_get(pids, i);
        uint32_t pid = atoi(pid_str);
 
        destruir_proceso(pid);

        // free(pid_str);  
    }
    list_destroy(pids);

    destruir_diccionario();

    log_info(logger_memoria, "## Todos los procesos fueron eliminados");
}

void liberar_bitmap_frames(){
    bitarray_destroy(bitmap_frames);
    free(bitmap_memoria);
}

void destruir_diccionario(){
    dictionary_destroy(pid_diccionario);
}

// void restar_frames_libres(uint32_t cantidad){
//     frames_libres = frames_libres - cantidad;
// }