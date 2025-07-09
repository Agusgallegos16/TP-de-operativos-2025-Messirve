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

    tamanio_swap = 2 * config_memoria.tam_memoria;
    cantidad_paginas_swap = tamanio_swap / config_memoria.tam_pagina;
    paginas_libres_swap = cantidad_paginas_swap;

    paginas_en_swap = list_create();

    ftruncate(fd_swap, tamanio_swap);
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
    paginas_libres_swap += config_memoria.tam_memoria / config_memoria.tam_pagina;

    ftruncate(fd_swap, tamanio_swap);
    if (ftruncate(fd_swap, tamanio_swap) != 0) {
        log_error(logger_memoria, "ftruncate falló al intentar agrandar el swap");
        return false;
    
    }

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

// devuelve la primera pagina libre que encuentra, tiene condicion de carrera asi que usar con mutex, setea el bit en el bitarray
static int obtener_pagina_libre_swap(){
    for (int i = 0; i < cantidad_paginas_swap; i++) {
        if (bitarray_test_bit(bitmap_swap, i) ==  false) { 
            bitarray_set_bit(bitmap_swap, i);
            return i;
        }
    }
    return -1; // No hay paginas disponibles, truncar archivo
}

static void escribir_frame_en_swap(uint32_t frame, uint32_t posicion_swap){

    off_t offset_swap = (off_t)posicion_swap * config_memoria.tam_pagina;
    void* origen = memoria_principal + frame * config_memoria.tam_pagina;

    if (lseek(fd_swap, offset_swap, SEEK_SET) == -1) {
        log_error(logger_memoria, "## Error en lseek al escribir en swap");
        return;
    }

    ssize_t bytes_escritos = write(fd_swap, origen, config_memoria.tam_pagina);
    if (bytes_escritos != config_memoria.tam_pagina) {
        log_error(logger_memoria, "## Error al escribir en swap");
        return;
    }
}

static void bajar_a_swap(t_proceso_memoria* proceso, uint32_t pagina){ // tiene condicion de carrera, solo usar con mutex

    if(paginas_libres_swap<1){
        
        if (!truncar_swap()){
            log_error(logger_memoria, "## PID: %d - Se rechazó la bajada a swap, espacio insuficiente y error al agrandarlo", proceso->pid);

            return; // kernel debe gestionar?
        }
    }

    int frame = devolver_frame_de_pagina_y_sacar_validez(*proceso, pagina);
    if (frame == -1){
        log_error(logger_memoria, "## PID: %d - Se rechazo la bajada a swap de la pagina %d, no tiene un frame asignado en memoria", proceso->pid, pagina);
        return;
    }

    int pagina_libre = obtener_pagina_libre_swap();

    escribir_frame_en_swap(frame, pagina_libre);
    liberar_frame(frame);


    t_pagina_swap* nueva = malloc(sizeof(t_pagina_swap));
    nueva->pid = proceso->pid;
    nueva->pagina_proceso = pagina;
    nueva->pagina_swap = pagina_libre;

    list_add(paginas_en_swap, nueva);

    proceso->metricas->bajadas_a_swap++;    // aumento metrica bajada a swap
}

// por ahora asi pero mejor sincronizar solo secciones criticas
void bajar_a_swap_mutex(t_proceso_memoria* proceso, uint32_t pagina){

    pthread_mutex_lock(&mutex_memoria);
    bajar_a_swap(proceso, pagina);
    pthread_mutex_unlock(&mutex_memoria);

}

void subir_desde_swap(uint32_t pid, uint32_t pagina){



}

