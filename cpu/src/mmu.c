#include "mmu.h"

// contador GLOBAL para lru
int contador_lru = 0;


// hay que sacarlo de config
entrada_tlb* tlb = NULL;
int tlb_entradas = 4; // O el valor que corresponda según tu config

entrada_cache* cache = NULL;
int cache_entradas = 2;
int puntero_clock = 0;
uint32_t tamanio_pagina = 64;



uint32_t traducir_direccion(uint32_t direccion_logica, uint32_t pid, t_log* logger, int socket_memoria) {
    
    // revisar tema de configuracion, hay que pasar config 
    // uint32_t tamanio_pagina = config_get_int_value(config, "TAMANIO_PAGINA");
    // uint32_t entradas_por_tabla = config_get_int_value(config, "ENTRADAS_POR_TABLA");
    // uint32_t cantidad_niveles = config_get_int_value(config, "CANTIDAD_NIVELES");

    // uint32_t numero_pagina = direccion_logica / tamanio_pagina;
    // uint32_t desplazamiento = direccion_logica % tamanio_pagina;

    uint32_t tamanio_pagina;
    uint32_t entradas_por_tabla;
    uint32_t cantidad_niveles;

    uint32_t numero_pagina;
    uint32_t desplazamiento;


    // Obtener entradas de cada nivel
    uint32_t entradas[cantidad_niveles];
    for (uint32_t x = 1; x <= cantidad_niveles; x++) {
        int divisor = my_pow(entradas_por_tabla, cantidad_niveles - x);
        entradas[x - 1] = (numero_pagina / divisor) % entradas_por_tabla;
    }


    // ---------------------- Paso 1: Buscar en la caché ----------------------

    if (cache_habilitada()) {
        // void* contenido = buscar_en_cache(pid, numero_pagina);
        uint32_t marco = buscar_en_cache(pid, numero_pagina);
        if (marco != -1) {
            log_info(logger, "PID: %d - Cache Hit - Página: %d", pid, numero_pagina);
            return marco * tamanio_pagina + desplazamiento;
        }
        log_info(logger, "PID: %d - Cache Miss - Página: %d", pid, numero_pagina);
    }


    // ---------------------- Paso 2: Buscar en la TLB ----------------------

    int32_t marco = buscar_en_TLB(pid, numero_pagina);
    if (marco != -1) {
        log_info(logger, "PID: %d - TLB HIT - Página: %d", pid, numero_pagina);
        return marco * tamanio_pagina + desplazamiento;
    }
    log_info(logger, "PID: %d - TLB MISS - Página: %d", pid, numero_pagina);


    // ---------------------- Paso 3: Consultar a Memoria ----------------------

    int32_t id_tabla = obtener_tabla_primer_nivel(pid); // Esto depende de tu diseño
    for (int i = 0; i < cantidad_niveles - 1; i++) {
        id_tabla = obtener_tabla_nivel(pid, id_tabla, entradas[i]); // Memoria devuelve tabla del siguiente nivel
    }

    marco = obtener_marco(pid, id_tabla, entradas[cantidad_niveles - 1]); // Último nivel devuelve marco
    log_info(logger, "PID: %d - Marco obtenido de memoria - Página: %d - Marco: %d", pid, numero_pagina, marco);


    // ---------------------- Paso 4: Actualizar la TLB ----------------------

    agregar_a_TLB(pid, numero_pagina, marco);


    // ---------------------- Paso 5: Actualizar la Caché ----------------------

    if (cache_habilitada()) {
        agregar_en_cache(pid, numero_pagina, marco, socket_memoria);  // Internamente maneja reemplazo si hace falta
    }

    return marco * tamanio_pagina + desplazamiento;
}


void escribir_en_cache(int pid, uint32_t marco, uint32_t offset, char* datos, uint32_t size, t_log* logger) {
    for (int i = 0; i < cache_entradas; i++) {
        if (cache[i].pid == pid && cache[i].marco == marco) {
            memcpy(cache[i].contenido + offset, datos, size);
            cache[i].modificada = true;
            cache[i].uso = true;
            return;
        }
    }

    // Fallo de caché: podrías traer la página primero, o loguear un warning
    log_warning(logger, "PID: %d - Fallo de caché al escribir en marco %d", pid, marco);
}




// ======= FUNCIONES AUXILIARES PARA MMU ======

// Implementa uso del algoritmo CLOCK
int buscar_en_cache(uint32_t pid, uint32_t numero_pagina) {
    if (!cache_habilitada()) {
        return -1; // Caché deshabilitada, no se busca
    }

    for (int i = 0; i < cache_entradas; i++) {
        if (cache[i].pid == pid && cache[i].numero_pagina == numero_pagina) {
            cache[i].uso = true; // Para CLOCK, marcamos uso
            return cache[i].marco;
        }
    }

    return -1; // No se encontró en la caché
}


void agregar_en_cache(int pid, int numero_pagina, int marco, int socket_memoria, t_log* logger) {
    // Buscar una entrada libre
    for (int i = 0; i < cache_entradas; i++) {
        if (cache[i].pid == -1) {
            cache[i].pid = pid;
            cache[i].numero_pagina = numero_pagina;
            cache[i].marco = marco;
            cache[i].uso = true;
            cache[i].modificada = false; // Se asume que entra no modificada
            return;
        }
    }

    // Algoritmo Clock Mejorado (Clock-M)
    while (true) {
        if (!cache[puntero_clock].uso && !cache[puntero_clock].modificada) {
            // Reemplazar sin escribir
            break;
        }

        if (!cache[puntero_clock].uso && cache[puntero_clock].modificada) {
            // Escribir en memoria antes de reemplazar
            escribir_entrada_cache_si_modificada(puntero_clock, socket_memoria, logger);
            break;
        }

        // Segunda oportunidad: solo limpiar el bit de uso
        cache[puntero_clock].uso = false;
        puntero_clock = (puntero_clock + 1) % cache_entradas;
    }

    // Reemplazo
    cache[puntero_clock].pid = pid;
    cache[puntero_clock].numero_pagina = numero_pagina;
    cache[puntero_clock].marco = marco;
    cache[puntero_clock].uso = true;
    cache[puntero_clock].modificada = false; // Se marca como nueva (no modificada)

    puntero_clock = (puntero_clock + 1) % cache_entradas;
}

void escribir_entrada_cache_si_modificada(int i, int socket_memoria, t_log* logger) {
    if (cache[i].modificada) {
        enviar_escritura_a_memoria(socket_memoria, cache[i].marco, 0, cache[i].contenido, tamanio_pagina);
        log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", 
            cache[i].pid, cache[i].numero_pagina, cache[i].marco);
    }
}



// Implementa uso del algoritmo LRU
int buscar_en_TLB(int pid, int numero_pagina) {
    for (int i = 0; i < tlb_entradas; i++) {
        if (tlb[i].pid == pid && tlb[i].numero_pagina == numero_pagina) {
            // Acceso exitoso, actualizar timestamp
            tlb[i].timestamp = contador_lru++;
            return tlb[i].marco;
        }
    }
    return -1;
}

void agregar_en_TLB(int pid, int numero_pagina, int marco) {
    // Verificamos si hay una entrada libre (pid == -1)
    for (int i = 0; i < tlb_entradas; i++) {
        if (tlb[i].pid == -1) {
            tlb[i].pid = pid;
            tlb[i].numero_pagina = numero_pagina;
            tlb[i].marco = marco;
            
            // variable GLOBAL
            tlb[i].timestamp = contador_lru++;
            return;
        }
    }

    // Si no hay lugar, aplicar reemplazo LRU
    int indice_lru = 0;
    int timestamp_min = tlb[0].timestamp;

    for (int i = 1; i < tlb_entradas; i++) {
        if (tlb[i].timestamp < timestamp_min) {
            timestamp_min = tlb[i].timestamp;
            indice_lru = i;
        }
    }

    // Reemplazo LRU
    tlb[indice_lru].pid = pid;
    tlb[indice_lru].numero_pagina = numero_pagina;
    tlb[indice_lru].marco = marco;
    tlb[indice_lru].timestamp = contador_lru++;
}




// Función auxiliar: potencia entera
int my_pow(uint32_t base, uint32_t exp) {
    int result = 1;
    for (uint32_t i = 0; i < exp; i++) {
        result *= base;
    }
    return result;
}


void inicializar_tlb() {
    tlb = malloc(sizeof(entrada_tlb) * tlb_entradas);
    for (int i = 0; i < tlb_entradas; i++) {
        tlb[i].pid = -1;
        tlb[i].numero_pagina = -1;
        tlb[i].marco = -1;
        tlb[i].timestamp = 0;
    }
}

void liberar_tlb() {
    free(tlb);
}

void inicializar_cache() {
    cache = malloc(sizeof(entrada_cache) * cache_entradas);
    for (int i = 0; i < cache_entradas; i++) {
        cache[i].pid = -1;
        cache[i].numero_pagina = -1;
        cache[i].marco = -1;
        cache[i].uso = false;
    }
    puntero_clock = 0;
}

void liberar_cache() {
    free(cache);
}
