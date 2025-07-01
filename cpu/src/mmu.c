#include "mmu.h"

bool escribir_en_cache(int direccion_logica, const char* dato, int pid, t_log* logger, int cr3) {
    int tam_solicitado = strlen(dato);  // Tamaño del dato a escribir
    int tam_pagina = cpu_config->tam_pagina;
    int nro_pagina = direccion_logica / tam_pagina;
    int desplazamiento = direccion_logica % tam_pagina;

    // 1. Verificar límites de la página
    if (desplazamiento + tam_solicitado > tam_pagina) {
        log_error(logger, 
            "PID: %d - Error: Escritura fuera de límites (Página %d, Desplazamiento %d, Tamaño %d > %d)", 
            pid, nro_pagina, desplazamiento, tam_solicitado, tam_pagina
        );
        return false;
    }

    // 2. Buscar en caché
    void* pagina_cache = buscar_en_cache(cache, pid, nro_pagina, desplazamiento, tam_solicitado);
    if (pagina_cache != NULL) {
        // Cache Hit: Escribir directamente en caché

        memcpy(pagina_cache + desplazamiento, dato, tam_solicitado);
        return true;
    }

    // 3. Cache Miss: Buscar en TLB
    int direccion_fisica = buscar_en_tlb(tlb, pid, nro_pagina, logger);
    if (direccion_fisica == -1) {
        // 4. TLB Miss: Traducir dirección usando CR3
        direccion_fisica = traducir_direccion(direccion_logica, cr3, pid, logger);
        
        // Actualizar TLB
        tlb_actualizar_entrada(tlb, pid, nro_pagina, direccion_fisica, logger);
    }

    // 5. Traer página completa desde MP a caché 
    void* pagina_mp = buscar_en_memoria(direccion_fisica, tam_pagina, logger);
    if (pagina_mp == NULL) {
        log_error(logger, "PID: %d - Error al leer memoria física %d", pid, direccion_fisica);
        return false;
    }

    // 6. Actualizar caché con la página completa
    cache_traer_contenido(cache, pid, nro_pagina, pagina_mp, tam_pagina, logger);

    // 7. Escribir el dato en la posición correcta de la caché
    void* destino_cache = buscar_en_cache(cache, pid, nro_pagina, desplazamiento, tam_solicitado);
    if (destino_cache == NULL) {
        log_error(logger, "PID: %d - Error al escribir en caché (Página %d)", pid, nro_pagina);
        return false;
    }
    memcpy(destino_cache + desplazamiento, dato, tam_solicitado);

    return true;
}


char* obtener_dato(int direccion_logica, int tam_solicitado, int pid, t_log* logger, int cr3) {

    int tam_pagina = cpu_config->tam_pagina;
    int nro_pagina = direccion_logica / tam_pagina;
    int desplazamiento = direccion_logica % tam_pagina;

    // 2. Verificar límites de la página
    if (desplazamiento + tam_solicitado > tam_pagina) {
        log_error(logger, 
            "PID: %d - Error: Lectura fuera de límites (Página %d, Desplazamiento %d, Tamaño %d > %d)", 
            pid, nro_pagina, desplazamiento, tam_solicitado, tam_pagina
        );
        return NULL;
    }

    // 3. Buscar en caché
    void* pagina_cache = buscar_en_cache(cache, pid, nro_pagina, desplazamiento, tam_solicitado);
    if (pagina_cache == NULL) {
        
        // 4. Cache Miss: Buscar en TLB
        int direccion_fisica = buscar_en_tlb(tlb, pid, nro_pagina, logger);

        if (direccion_fisica == -1) {
            // 5. TLB Miss: Traducir dirección usando CR3
            direccion_fisica = traducir_direccion(direccion_logica, cr3, pid, logger);
        
            // Actualizar TLB
            tlb_actualizar_entrada(tlb, pid, nro_pagina, direccion_fisica, logger);
        }

        // 6. Buscar en memoria principal (dirección física + desplazamiento)
        void* pagina_mp = buscar_en_memoria(direccion_fisica + desplazamiento, tam_solicitado, logger);
    
        if (pagina_mp == NULL) {
            log_error(logger, "PID: %d - Error al leer memoria física %d", pid, direccion_fisica);
            return NULL;
        }
    
        else{
            // 7. Actualizar caché con la página completa
            cache_traer_contenido(cache, pid, nro_pagina, pagina_mp, tam_pagina, logger);

            // 8. Retornar copia de los datos solicitados
            char* resultado_final = malloc(tam_solicitado + 1);
            memcpy(resultado_final, pagina_mp, tam_solicitado);
            resultado_final[tam_solicitado] = '\0';
            return resultado_final;
        }        
    }
    // 4. Retornar copia de los datos solicitados
    char* resultado_final = malloc(tam_solicitado + 1);
    memcpy(resultado_final, resultado_final, tam_solicitado);
    resultado_final[tam_solicitado] = '\0';
    return resultado_final;
}


void* buscar_en_cache(t_cache* cache, int pid, int nro_pagina, size_t desplazamiento, size_t tam_solicitado, int tam_pagina) {
    
    // Caso 1: Caché deshabilitada o parámetros inválidos
    if (cache == NULL || tam_solicitado == 0 || desplazamiento >= tam_pagina) {
        return NULL;
    }

    // Caso 2: Buscar en caché
    t_entrada_cache* actual = cache->cabeza;
    while (actual != NULL) {
        if (actual->pid == pid && actual->nro_pagina == nro_pagina) {
            
            // Verificar que los datos estén dentro de la página
            if (desplazamiento + tam_solicitado <= actual->tam_pagina) {
                
                actual->bit_uso = 1;
                log_info("PID: %d - Cache Hit - Pagina: %d\n", pid, nro_pagina);
                return (char*)actual->contenido + desplazamiento;

            } else {
                log_info("PID: %d - Cache Miss - Pagina: %d\n", pid, nro_pagina);
                return NULL;
            }
        }
        actual = actual->siguiente;
    }

    // Cache Miss: Página no encontrada
    log_info("PID: %d - Cache Miss - Página: %d\n", pid, nro_pagina);
    return NULL;
}

int obtener_dato (tlb_t* tlb, int pid, int nro_pagina, t_log* logger){
    int marco = tlb_obtener_entrada (tlb, pid,  nro_pagina, logger);
    
    if(marco < 0){
        // traducir direccion

    }
    
    //hago el pedido a memoria

    return direccion;
}