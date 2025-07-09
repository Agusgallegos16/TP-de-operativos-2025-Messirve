#include "swap.h"

int fd_swap;
uint32_t tamanio_swap; 
uint32_t paginas_libres_swap;
uint32_t cantidad_paginas_swap;
t_bitarray* bitmap_swap = NULL;
char* bitmap_buffer;
// t_list* paginas_en_swap; 

void inicializar_swap() {
    
    // abre el archivo binario en modo escritura, lo crea si no existe, lo truca a vacio si existe
    fd_swap = open(config_memoria.path_swapfile, O_RDWR | O_CREAT | O_TRUNC, 0644);

    tamanio_swap = 2 * config_memoria.tam_memoria;
    cantidad_paginas_swap = tamanio_swap / config_memoria.tam_pagina;
    paginas_libres_swap = cantidad_paginas_swap;

    ftruncate(fd_swap, tamanio_swap);

    log_info(logger_memoria, "## Swap creado con exito. Tamaño: %d bytes", tamanio_swap);

    size_t bytes_necesarios = (cantidad_paginas_swap + 7) / 8;
    bitmap_buffer = calloc(bytes_necesarios, sizeof(char));
    if (!bitmap_buffer) {
        log_error(logger_memoria, "## ERROR: No se pudo reservar memoria para el bitmap del swap");
        exit(EXIT_FAILURE);
    }

    // Crear bitarray con modo LSB_FIRST (por convención en el TP)
    bitmap_swap = bitarray_create_with_mode(bitmap_buffer, bytes_necesarios, LSB_FIRST);

    if (!bitmap_swap) {
        log_error(logger_memoria, "## ERROR: No se pudo crear el bitmap del swap");
        exit(EXIT_FAILURE);
    }

    log_info(logger_memoria, "## Swap dividido en %d paginas", cantidad_paginas_swap);

}

// devuelve la primera pagina libre que encuentra, tiene condicion de carrera asi que usar con mutex, no setea el bit en el bitarray
static uint32_t obtener_pagina_libre_swap(){
    for (int i = 0; i < cantidad_paginas_swap; i++) {
        if (bitarray_test_bit(bitmap_swap, i) ==  false) { 
            
            return i;
        }
    }
    return -1; // No hay paginas disponibles, truncar archivo
}

static void bajar_a_swap(t_proceso_memoria proceso, uint32_t pagina){ // tiene condicion de carrera, solo usar con mutex

    if(paginas_libres_swap<1){

    }



}

void bajar_a_swap_mutex(t_proceso_memoria proceso, uint32_t pagina){

}

void subir_desde_swap(int fd_swap){


}