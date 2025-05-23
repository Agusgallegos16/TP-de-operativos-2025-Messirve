#include "mmu.h"

// contador GLOBAL
int contador_lru = 0;

entrada_tlb* tlb = NULL;
int tlb_entradas = 4; // O el valor que corresponda según tu config

entrada_cache* cache = NULL;
int cache_entradas = 8; // Cantidad de entradas de la cache
int puntero_clock = 0;


uint32_t traducir_direccion(uint32_t direccion_logica, uint32_t pid, t_log* logger, t_config config) {

    // Obtener datos de configuración
    uint32_t tamanio_pagina = 64; // (de memo)
    uint32_t entradas_tlb = 4; // config_get_string_value(config, ENTRADAS_POR_TABLA) 
    uint32_t cantidad_niveles = 3; // config_get_string_value(config, CANTIDAD_NIVELES) (de memo)
    uint32_t entradas_cache = 2;  // config_get_string_value(config, ENTRADAS_CACHE)

    // Calcular número de página y desplazamiento
    uint32_t numero_pagina = direccion_logica / tamanio_pagina;
    uint32_t desplazamiento = direccion_logica % tamanio_pagina;

    // Calcular entradas de cada nivel
    uint32_t entradas[cantidad_niveles];
    for (uint32_t x = 1; x <= cantidad_niveles; x++) {
        uint32_t divisor = int_pow(entradas_tlb, cantidad_niveles - x);
        entradas[x - 1] = (numero_pagina / divisor) % entradas_tlb;
    }

    uint32_t marco;

    
    // 1) Buscar en CACHE de páginas (si está habilitada)
    if (cache_habilitada()) {
    
        void* contenido = buscar_en_cache(pid, numero_pagina);

        if (contenido != NULL) {
        log_info(logger,"PID: <PID> - Cache Hit - Pagina: <NUMERO_PAGINA>");    
            marco = obtener_marco_desde_contenido(contenido);
            return marco * tamanio_pagina + desplazamiento;
    }
        log_info(logger,"PID: <PID> - Cache Miss - Pagina: <NUMERO_PAGINA>");
    }


    // 2) Buscar en la TLB
    marco = buscar_en_TLB(pid, numero_pagina);

    if (marco != -1) {
    log_info(logger,"PID: <PID> - TLB HIT - Pagina: <NUMERO_PAGINA>");
        return marco * tamanio_pagina + desplazamiento;
    }
    log_info(logger,"PID: <PID> - TLB MISS - Pagina: <NUMERO_PAGINA>");


    // 3) Consultar a Memoria
    marco = consultar_memoria_para_marco(numero_pagina);  // Suponiendo que pid no se necesita aquí

    log_info(logger,"PID: <PID> - OBTENER MARCO - Página: <NUMERO_PAGINA> - Marco: <NUMERO_MARCO>");


    // 4) Actualizar la TLB
    agregar_a_TLB(pid, numero_pagina, marco);


    // 5) Actualizar la CACHE (si está habilitada)
    if (cache_habilitada()) {
        agregar_a_cache(pid, numero_pagina, marco);
    }

    // Dirección física
    return marco * tamanio_pagina + desplazamiento;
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



// Función auxiliar: potencia entera (sin usar math.h)
uint32_t int_pow(uint32_t base, uint32_t exp) {
    uint32_t result = 1;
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
