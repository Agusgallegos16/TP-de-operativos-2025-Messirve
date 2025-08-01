#include "tlb.h"

// ---- Inicialización/Destrucción ----

void tlb_inicializar() {

    if(cpu_config->entradas_tlb == 0){
        return;
    }

    tlb = malloc(sizeof(t_tlb));
    if (tlb == NULL) {
        log_error(logger, "Fallo al asignar memoria para la caché");
        exit(EXIT_FAILURE);
    }

    tlb->entradas = list_create();
    tlb->capacidad = cpu_config->entradas_tlb;
    tlb->cantidad = 0;
    log_debug(logger,"TLB inicializada exitosamente con %u entradas", tlb->capacidad);

}

void tlb_destruir() {
    
    if(cpu_config->entradas_tlb ==0) return;
    if(tlb == NULL) return;
    if(tlb!= NULL){
        list_destroy_and_destroy_elements(tlb->entradas, free);
        free(tlb);
    }

    if(tlb == NULL){
        log_debug(logger, "TLB liberada");
    }
}


// ---- Operaciones ----

int tlb_obtener_entrada(uint32_t pid, uint32_t nro_pagina) {
    t_list_iterator* iterator = list_iterator_create(tlb->entradas);
    int marco = -1;

    while(list_iterator_has_next(iterator)) {
        t_entrada_tlb* entrada = list_iterator_next(iterator);
    
        if (entrada->pid == pid && entrada->nro_pagina == nro_pagina) {
            entrada->ultimo_acceso = get_timestamp_ms();  // Actualizar uso
            marco = entrada->marco;
            
            if (logger != NULL) {
                log_info(logger, "PID: %d - TLB HIT - Pagina: %d", pid, nro_pagina);
                break;
            }
        }
    }
    list_iterator_destroy(iterator);

    if (marco == -1 && logger != NULL) {
        log_info(logger, "PID: %d - TLB MISS - Pagina: %d", pid, nro_pagina);
    }
    // log_trace(logger,"TLB devolviendo el marco %d...", marco);
    return marco;
}

void tlb_insertar_entrada(uint32_t nuevoPid, uint32_t nuevoNro_pagina, uint32_t nuevoMarco) {
    // Si la TLB está llena, eliminar una entrada según el algoritmo configurado
    if (tlb->cantidad >= tlb->capacidad) {

        if (strcmp(cpu_config->reemplazo_tlb, "FIFO") == 0) {
            t_entrada_tlb* victima = tlb_eliminar_victima_fifo(tlb);
            if (victima != NULL) {
                log_debug(logger,"Se elimino victima de TLB - Pagina %u por FIFO", victima->nro_pagina);
                free(victima);
                tlb->cantidad--;
            }else{
                log_warning(logger,"No se elimino la victima");
            }
        } 
        else if (strcmp(cpu_config->reemplazo_tlb, "LRU") == 0) {
            t_entrada_tlb* victima = tlb_eliminar_victima_lru(tlb);
            if (victima != NULL) {
                log_debug(logger,"Se elimino victima de TLB - Pagina %u por LRU", victima->nro_pagina);
                free(victima);
                tlb->cantidad--;
            }else{
                log_warning(logger,"No se elimino la victima");
            }
        }
    }

    // Crear nueva entrada
    t_entrada_tlb* nueva_entrada = malloc(sizeof(t_entrada_tlb));
    nueva_entrada->pid = nuevoPid;
    nueva_entrada->nro_pagina = nuevoNro_pagina;
    nueva_entrada->marco = nuevoMarco;
    nueva_entrada->ultimo_acceso = get_timestamp_ms();

    // Agregar al final de la lista
    list_add(tlb->entradas, nueva_entrada);
    tlb->cantidad++;
    log_info(logger,"PID: %u - TLB Add - Pagina: %u", nuevoPid, nuevoNro_pagina);
}

void tlb_desalojar_proceso() {

    if(cpu_config->entradas_tlb == 0) return;

    if (tlb->entradas == NULL) return;

    if(tlb->cantidad == 0) return;

    if(tlb->cantidad > 0){
        list_clean_and_destroy_elements(tlb->entradas, free);
    }
    tlb->cantidad = 0;
    
    log_debug(logger,"Proceso desalojado de TLB exitosamente");
}

void tlb_actualizar_uso(uint32_t nro_pagina) {
    t_list_iterator* iter = list_iterator_create(tlb->entradas);
    
    while(list_iterator_has_next(iter)) {
        t_entrada_tlb* entrada = list_iterator_next(iter);
        
        if (entrada->nro_pagina == nro_pagina) {
            entrada->ultimo_acceso = get_timestamp_ms();
            break;
        }
    }
    list_iterator_destroy(iter);
}

// ---- Algoritmos de reemplazo ----

t_entrada_tlb* tlb_eliminar_victima_fifo() {
    if (list_is_empty(tlb->entradas)) {
        log_debug(logger,"La TLB esta vacia");
        return NULL;
    }
    
    // eliminar la más antigua (primera en la lista)
    t_entrada_tlb* victima = list_remove(tlb->entradas, 0);
    return victima;
}

t_entrada_tlb* tlb_eliminar_victima_lru() {
    if (list_is_empty(tlb->entradas)) {
        log_debug(logger,"La TLB esta vacia");
        return NULL;
    }

    t_entrada_tlb* victima = NULL;
    uint64_t tiempo_mas_antiguo = UINT64_MAX;
    
    t_list_iterator* iter = list_iterator_create(tlb->entradas);
    
    t_entrada_tlb* entrada = list_get(tlb->entradas, 0);
    while(list_iterator_has_next(iter)) {
        if (entrada->ultimo_acceso < tiempo_mas_antiguo) {
            victima = entrada;
            tiempo_mas_antiguo = entrada->ultimo_acceso;
        }
        entrada = list_iterator_next(iter);
    }
    list_iterator_destroy(iter);

    if (victima != NULL) {
        list_remove_element(tlb->entradas, victima);
    }else{
        log_warning(logger, "TLB no encontro victima por LRU");
    }
    return victima;
}

// ---- Tiempo para LRU ----

uint64_t get_timestamp_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)(tv.tv_sec) * 1000 + (tv.tv_usec / 1000);
}