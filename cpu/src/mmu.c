#include "mmu.h"

entrada_tlb* tlb = NULL;
int tlb_entradas = 4; // O el valor que corresponda según tu config

entrada_cache* cache = NULL;
int cache_entradas = 8; // Cantidad de entradas de la cache
int puntero_clock = 0;


uint32_t mmu_traducir(uint32_t pid, uint32_t direccion_logica, t_logger* logger){

    uint32_t direccion_fisica;
    uint32_t tamanio_pagina = 64; //tomado de config
    uint32_t numero_pagina = direccion_logica / tamanio_pagina;
    uint32_t desplazamiento = direccion_logica % tamanio_pagina;
    uint32_t marco;

    // 1. Intentar buscar en la caché de páginas
    void* contenido = buscar_en_cache(numero_pagina);

    if (contenido != NULL) {
        log_info(logger,"PID: <PID> - Cache Hit - Pagina: <NUMERO_PAGINA>");    

        // Si necesitás devolver contenido: return contenido; (en vez de dirección física)
        marco = obtener_marco_desde_contenido(contenido);  // si guardás el marco también

        return marco * tamanio_pagina + desplazamiento;
    }
    log_info(logger,"PID: <PID> - Cache Miss - Pagina: <NUMERO_PAGINA>");

    // 2. Intentar buscar en la TLB
    marco = buscar_en_TLB(numero_pagina);

    if (marco != -1) {
    log_info(logger,"PID: <PID> - TLB HIT - Pagina: <NUMERO_PAGINA>");
        
        
        return marco * tamanio_pagina + desplazamiento;
    }
    log_info(logger,"PID: <PID> - TLB MISS - Pagina: <NUMERO_PAGINA>");


    // 3. Consultar a Memoria (traducción multinivel)
    marco = consultar_memoria_para_marco(numero_pagina);

    log_info(logger,"PID: <PID> - OBTENER MARCO - Página: <NUMERO_PAGINA> - Marco: <NUMERO_MARCO>");

    // 4. Actualizar la TLB
    agregar_a_TLB(numero_pagina, marco);

    // 5. Si la caché está habilitada, también podríamos cargarla acá si accedemos a la página completa
    // agregar_a_cache(numero_pagina, contenido); <-- si hacemos read/write

    return marco * tamanio_pagina + desplazamiento;
}


uint32_t traducir_direccion(uint32_t direccion_logica, uint32_t pid, t_log* logger, t_config config) {
    
    // Obtener datos de configuración
    uint32_t tamanio_pagina = 64; // NO ESTA EN CONFIG config->TAMANIO_PAGINA;
    uint32_t entradas_por_tabla = 4; // config_get_string_value(config, ENTRADAS_TLB);
    uint32_t cantidad_niveles = 3; // config_get_string_value(config,ENTRADAS_TLB);

    // Calcular número de página y desplazamiento
    uint32_t numero_pagina = direccion_logica / tamanio_pagina;  // floor implícito
    uint32_t desplazamiento = direccion_logica % tamanio_pagina;

    // Calcular entradas de cada nivel usando las fórmulas
    uint32_t entradas[cantidad_niveles];
    for (uint32_t x = 1; x <= cantidad_niveles; x++) {
        uint32_t divisor = int_pow(entradas_por_tabla, cantidad_niveles - x);
        entradas[x - 1] = (numero_pagina / divisor) % entradas_por_tabla;
    }
    uint32_t marco;


    // 1) Intentar buscar en la caché de páginas
    void* contenido = buscar_en_cache(numero_pagina);

    if (contenido != NULL) {
        log_info(logger, "Cache Hit para página %d", numero_pagina);
        // Si necesitás devolver contenido: return contenido; (en vez de dirección física)
        marco = obtener_marco_desde_contenido(contenido);
        return marco * tamanio_pagina + desplazamiento;
    }
    log_info(logger, "Cache Miss para página %d", numero_pagina);


    // 2) Intentar buscar en la TLB
    marco = buscar_en_TLB(numero_pagina);

    if (marco != -1) {
        log_info(logger, "TLB Hit para página %d", numero_pagina);
        return marco * tamanio_pagina + desplazamiento;
    }
    log_info(logger, "TLB Miss para página %d", numero_pagina);


    // Consultar a Memoria (traducción multinivel)
    marco = consultar_memoria_para_marco(numero_pagina);
    log_info(logger, "Página %d mapeada al marco %d por memoria", numero_pagina, marco);

    
    // Actualizar la TLB
    agregar_a_TLB(numero_pagina, marco);

    // Actualiza la CACHE
    if (cache_habilitada()) {
        agregar_a_cache(pcb->pid, numero_pagina, marco);
    }

    // Dirección física
    return marco * tamanio_pagina + desplazamiento;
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
