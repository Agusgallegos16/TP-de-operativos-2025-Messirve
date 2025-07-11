#include "swap.h"

int fd_swap;
uint32_t tamanio_swap; 
uint32_t paginas_libres_swap;
uint32_t cantidad_paginas_swap;
t_bitarray* bitmap_swap = NULL;
char* bitmap_buffer;
t_list* paginas_en_swap; 


void inicializar_swap() {
    
    // abre el archivo binario en modo escritura, lo crea si no existe, lo truca a vacio si existe
    fd_swap = open(config_memoria.path_swapfile, O_RDWR | O_CREAT | O_TRUNC, 0644);

    if (fd_swap < 0) {
        log_error(logger_memoria, "## No se pudo abrir/crear el archivo de swap");
        exit(EXIT_FAILURE);
    }

    tamanio_swap = 2 * config_memoria.tam_memoria;
    cantidad_paginas_swap = tamanio_swap / config_memoria.tam_pagina;
    paginas_libres_swap = cantidad_paginas_swap;

    paginas_en_swap = list_create();

    if (ftruncate(fd_swap, tamanio_swap) != 0) {
        log_error(logger_memoria, "ftruncate falló al intentar agrandar el swap");
        exit(EXIT_FAILURE);
    
    }

    log_info(logger_memoria, "## Swap creado con exito. Tamaño: %d bytes", tamanio_swap);

    size_t bytes_necesarios = (cantidad_paginas_swap + 7) / 8;
    bitmap_buffer = calloc(bytes_necesarios, sizeof(char));
    if (!bitmap_buffer) {
        log_error(logger_memoria, "## No se pudo reservar memoria para el bitmap del swap");
        exit(EXIT_FAILURE);
    }

    // Crear bitarray con modo LSB_FIRST (por convención en el TP)
    bitmap_swap = bitarray_create_with_mode(bitmap_buffer, bytes_necesarios, LSB_FIRST);

    if (!bitmap_swap) {
        log_error(logger_memoria, "## No se pudo crear el bitmap del swap");
        exit(EXIT_FAILURE);
    }

    log_info(logger_memoria, "## Swap dividido en %d paginas", cantidad_paginas_swap);

}

static bool truncar_swap(){
    size_t bytes_viejos = (cantidad_paginas_swap + 7) / 8;

    tamanio_swap = tamanio_swap + config_memoria.tam_memoria;
    cantidad_paginas_swap = tamanio_swap / config_memoria.tam_pagina;

    if (ftruncate(fd_swap, tamanio_swap) != 0) {
        log_error(logger_memoria, "ftruncate falló al intentar agrandar el swap");
        return false;
    
    }

    // mutex bitmap_swap lock
    paginas_libres_swap += config_memoria.tam_memoria / config_memoria.tam_pagina;
    // mutex bitmap_swap unlock

    size_t bytes_necesarios = (cantidad_paginas_swap + 7) / 8;
    char* nuevo_bitmap_buffer = calloc(bytes_necesarios, sizeof(char));
    if (!nuevo_bitmap_buffer) {
        log_error(logger_memoria, "## No se pudo reservar memoria para el nuevo bitmap del swap");

        return false;
    }

    // copio el bitmap viejo
    memcpy(nuevo_bitmap_buffer, bitmap_swap->bitarray, bytes_viejos);

    t_bitarray* nuevo_bitmap_swap = bitarray_create_with_mode(nuevo_bitmap_buffer, bytes_necesarios, LSB_FIRST);
    if (!nuevo_bitmap_swap) {
        log_error(logger_memoria, "## No se crear el nuevo bitmap del swap");
        free(nuevo_bitmap_buffer);

        return false;
    }

    bitarray_destroy(bitmap_swap);
    bitmap_swap = nuevo_bitmap_swap;


    log_info(logger_memoria, "## Swap crecido dinámicamente. Tamaño: %d bytes, Paginas: %d", tamanio_swap, cantidad_paginas_swap);

    return true;
}

// devuelve la primera pagina libre que encuentra, setea el bit en el bitarray y resta paginas_libres_swap, tiene condicion de carrera asi que usar con mutex
static int obtener_pagina_libre_swap(){
    // mutex bitmap_swap lock
    for (int i = 0; i < cantidad_paginas_swap; i++) {
        if (bitarray_test_bit(bitmap_swap, i) ==  false) { 
            bitarray_set_bit(bitmap_swap, i);
            paginas_libres_swap--;
            // mutex bitmap_swap unlock
            return i;
        }
    }
    // mutex bitmap_swap unlock
    return -1; 
}

static void escribir_frame_en_swap(uint32_t frame, uint32_t posicion_swap){

    off_t offset_swap = (off_t)posicion_swap * config_memoria.tam_pagina;
    void* origen = memoria_principal + frame * config_memoria.tam_pagina;

    // mutex leer_o_escribir_swap lock
    if (lseek(fd_swap, offset_swap, SEEK_SET) == -1) {
        log_error(logger_memoria, "## Error en lseek al escribir en swap");
        return;
    }

    ssize_t bytes_escritos = write(fd_swap, origen, config_memoria.tam_pagina);
    if (bytes_escritos != config_memoria.tam_pagina) {
        log_error(logger_memoria, "## Error al escribir en swap");
        return;
    }
    // mutex leer_o_escribir_swap unlock
}

void bajar_a_swap(t_proceso_memoria* proceso, uint32_t pagina){ // tiene condicion de carrera, solo usar con mutex

    //mutex bitmap_swap lock
    if(paginas_libres_swap<1){
        
        if (!truncar_swap()){
            log_error(logger_memoria, "## PID: %d - Se rechazó la bajada a swap, espacio insuficiente y error al agrandarlo", proceso->pid);
            //mutex bitmap_swap unlock
            return; // kernel debe gestionar?
        }
    }
    //mutex bitmap_swap unlock

    int frame = obtener_frame_de_pagina_y_sacar_validez(*proceso, pagina);
    if (frame == -1){
        log_error(logger_memoria, "## PID: %d - Se rechazo la bajada a swap de la pagina %d, no tiene un frame asignado en memoria", proceso->pid, pagina);
        return;
    }

    //mutex paginas_en_swap lock
    int pagina_libre = obtener_pagina_libre_swap();

    escribir_frame_en_swap(frame, pagina_libre);
    
    // mutex frames lock
    liberar_frame(frame);
    // mutex frames unlock


    t_pagina_swap* nueva = malloc(sizeof(t_pagina_swap));
    nueva->pid = proceso->pid;
    nueva->pagina_proceso = pagina;
    nueva->posicion_swap = pagina_libre;

    
    list_add(paginas_en_swap, nueva);
    // mutex paginas_en_swap unlock

    // mutex metricas lock ??
    proceso->metricas->bajadas_a_swap++;    // aumento metrica bajada a swap
    // mutex metricas unlock ??
}


static bool coincide_con_pid_y_pagina(void* elem) {
    t_pagina_swap* entrada = (t_pagina_swap*) elem;
    return entrada->pid == pid_buscado && entrada->pagina_proceso == pagina_buscada;
}

// usar con mutex
static t_pagina_swap* buscar_pagina_en_swap(uint32_t pid, uint32_t pagina) {
    
    for (int i = 0; i < list_size(paginas_en_swap); i++) {
        t_pagina_swap* entrada = list_get(paginas_en_swap, i);
        if (entrada->pid == pid && entrada->pagina_proceso == pagina)
            
            return entrada;
    }
    return NULL;
    

}


void subir_desde_swap(uint32_t pid, uint32_t pagina){
    // mutex frames lock
    if (!hay_frames_suficientes(1)){
        log_error(logger_memoria, "## PID: %d, Pagina %d - Se rechazo la subida de swap a memoria, no hay frame disponible", pid, pagina);
        // mutex frames unlock
        return;
    }
    int frame = obtener_frame_libre();
    
    if(frame == -1){
        log_error(logger_memoria, "## PID:%d, Pagina %d - Se rechazo la subida de swap a memoria, no se pudo obtener el frame libre", pid, pagina);
        // mutex frames unlock
        return;
    }
    // mutex frames unlock

    asignar_frame_a_pagina_pid(pid, pagina, frame);
    
    // mutex paginas_en_swap lock
    t_pagina_swap* pagina_swap = buscar_pagina_en_swap(pid, pagina);
    
    if (!pagina_swap) {
        log_error(logger_memoria, "## PID: %d, Pagina: %d - No se encontró la pagina en swap o fue eliminada", pid, pagina); // kernel debe gestionar?
        // mutex paginas_en_swap unlock
        return;
    }

    uint32_t posicion = pagina_swap->posicion_swap;
    off_t offset_swap = posicion * config_memoria.tam_pagina;

    // mutex leer_o_escribir_swap lock
     if (lseek(fd_swap, offset_swap, SEEK_SET) == -1) {
        log_error(logger_memoria, "## Error en lseek al leer en swap");
        // mutex paginas_en_swap unlock
        // mutex leer_o_escribir_swap unlock
        return;
    }

    void* buffer = malloc(config_memoria.tam_pagina);
    if (buffer == NULL){
        log_error(logger_memoria, "## Error al alocar memoria para buffer de lectura en swap")
        // mutex paginas_en_swap unlock
        // mutex leer_o_escribir_swap unlock
        return;
    }


    ssize_t bytes_leidos = read(fd_swap, buffer, config_memoria.tam_pagina);
    if (bytes_leidos != config_memoria.tam_pagina) {
        log_error(logger_memoria, "## Error al leer en swap");
        // mutex paginas_en_swap unlock
        // mutex leer_o_escribir_swap unlock
        return;
    }
    // mutex leer_o_escribir_swap unlock

    // mutex bitmap_swap lock
    bitarray_clean_bit(bitmap_swap, posicion);
    paginas_libres_swap++;
    list_remove_element(paginas_en_swap, pagina_swap);
    free(pagina_swap);
    // mutex bitmap_swap + paginas_en_swap unlock

    escribir_frame(frame, buffer);

    free(buffer);
}

void eliminar_paginas_de_proceso_en_swap(uint32_t pid) {
    // mutex bitmap_swap + paginas_en_swap lock

    for (int i = 0; i < list_size(paginas_en_swap);) {
        t_pagina_swap* entrada = list_get(paginas_en_swap, i);

        if (entrada->pid == pid) {
            bitarray_clean_bit(bitmap_swap, entrada->posicion_swap);
            paginas_libres_swap++;

            list_remove_and_destroy_element(paginas_en_swap, i, free);
            
        } else {
            i++; // solo avanzo si no elimine
        }
    }

    log_info(logger_memoria, "## PID: %d - Se eliminaron todas sus páginas del swap", pid);

    // mutex bitmap_swap + paginas_en_swap unlock
}

void liberar_swap(){

    bitarray_destroy(bitmap_swap);
    list_destroy_and_destroy_elements(paginas_en_swap, free);
    free(bitmap_buffer);
    close(fd_swap);

}