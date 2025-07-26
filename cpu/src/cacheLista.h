// #ifndef CACHE_H
// #define CACHE_H

// #include <stdint.h>
// #include <stdbool.h>
// #include <stdlib.h>
// #include <string.h>
// #include "estructuras.h"
// #include <commons/collections/list.h>


// // ----- Inicialización/Destrucción -----
// void cache_inicializar(uint32_t capacidad);
// void cache_destruir();
// void entrada_cache_destruir(t_entrada_cache* entrada);

// // ----- Operaciones Básicas -----
// t_entrada_cache* cache_obtener_entrada(uint32_t pid, uint32_t nro_pagina);
// int cache_traer_contenido(uint32_t pid, uint32_t nro_pagina, uint32_t direccion_fisica);
// void insertar_string_en_posicion(char* contenido, size_t posicion, char* nuevo_byte);

// // ----- Algoritmos de Reemplazo -----
// t_entrada_cache* cache_eliminar_victima_clock();
// t_entrada_cache* cache_eliminar_victima_clock_m();

// t_entrada_cache* primeraVueltaClockM();
// t_entrada_cache* terceraVueltaClockM();
// t_entrada_cache* primeraVueltaClock();
// t_entrada_cache* segundaVueltaClock();

// bool fue_modificada(t_entrada_cache* victima);

// // ----- Operaciones de Memoria -----
// void actualizar_memoria(uint32_t pid, char* pagina, uint32_t marco);
// char* traer_pagina_de_memoria(uint32_t direccion_fisica, uint32_t pid);

// // ----- Gestión de Procesos -----
// void cache_desalojar_proceso(uint32_t pid);

// // ----- Operaciones de Lectura/Escritura -----
// char* cache_read(uint32_t nro_pagina, uint32_t desplazamiento, uint32_t size);
// void cache_write(uint32_t nro_pagina, uint32_t desplazamiento, char* datos);
// void cache_agregar_entrada(uint32_t nro_pagina, char* datos, uint32_t pid, uint32_t dirFisica);

// #endif