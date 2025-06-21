#include "cache.h"

t_config_cpu* config_cpu = NULL;


void cache_inicializar(t_cache* cache, int capacidad) {
    cache->cabeza = NULL;
    cache->capacidad = capacidad;
    cache->cantidad = 0;
}

void cache_destruir(t_cache* cache) {
    if (cache->cabeza == NULL) return;
    
    t_entrada_cache* actual = cache->cabeza;
    do {
        t_entrada_cache* siguiente = actual->siguiente;
        free(actual->contenido); // Liberar el contenido de la página
        free(actual);
        actual = siguiente;
    } while (actual != cache->cabeza);
}

t_entrada_cache* cache_obtener_entrada(t_cache* cache, int pid, int nro_pagina) {
    if (cache->cabeza == NULL) return NULL; // Caché vacía

    t_entrada_cache* entrada = cache->cabeza;
    do {
        if (entrada->pid == pid && entrada->nro_pagina == nro_pagina) {
            // Actualizar bit de uso (para CLOCK/CLOCK-M)
            entrada->bit_uso = 1;
            return entrada; // Cache hit
        }
        entrada = entrada->siguiente;
    } while (entrada != cache->cabeza); // Recorre la lista circular

    return -1; // Cache miss
}

bool cache_guardar_contenido(t_cache* cache, int pid, int nro_pagina, void* datos, size_t tam) {
    bool success = cache_traer_contenido(cache, pid, nro_pagina, datos, tam);
    if (success) {
        t_entrada_cache* entrada = cache_obtener_entrada(cache, pid, nro_pagina);
        if (entrada) {
            entrada->bit_modificado = 1; // Marcar como modificada
        }
    }
    return success;
}

bool cache_traer_contenido(t_cache* cache, int pid, int nro_pagina, void* datos, size_t tam, t_log* logger) {
    t_entrada_cache* entrada;

    // REVISAR!!
    char algoritmo = cpu_config->algoritmo;

    // Buscar entrada existente o seleccionar víctima
    entrada = cache_obtener_entrada(cache, pid, nro_pagina);

    if (entrada == NULL) {
        if (cache->cantidad >= cache->capacidad) {
            entrada = cache_seleccionar_victima(cache, algoritmo);    
        } else {
            entrada = (t_entrada_cache*)malloc(sizeof(t_entrada_cache));
            entrada->siguiente = (cache->cabeza) ? cache->cabeza : entrada;
            cache->cabeza = entrada;
            cache->cantidad++;
        }
    }
    // Asignar memoria y copiar datos (sin marcar como modificada)
    if (entrada->contenido == NULL || entrada->tam_pagina != tam) {
        free(entrada->contenido);
        entrada->contenido = malloc(tam);
        entrada->tam_pagina = tam;
    }
    memcpy(entrada->contenido, datos, tam);

    // Actualizar solo el bit de uso (no el de modificado)
    entrada->pid = pid;
    entrada->nro_pagina = nro_pagina;
    entrada->bit_uso = 1;           // Página accedida
    entrada->bit_modificado = 0;    // No modificada (solo lectura)

    log_info("PID: %d - Cache Add - Pagina: %d\n", pid, nro_pagina);

    return true;
}

t_entrada_cache* cache_seleccionar_victima(t_cache* cache, const char* algoritmo) {
    if (cache->cantidad < cache->capacidad) return NULL;
    
    t_entrada_cache* entrada = cache->cabeza;
    do {
        if (strcmp(algoritmo, "CLOCK-M") == 0) {
            if (entrada->bit_uso == 0 && entrada->bit_modificado == 0) {
                return entrada;
            }
        } else {
            if (entrada->bit_uso == 0) return entrada;
            entrada->bit_uso = 0;
        }
        entrada = entrada->siguiente;
    } while (entrada != cache->cabeza);
    
    return cache->cabeza; // Fallback
}
