#include "tlb.h"


// ---- Inicialización/Destrucción ----

void tlb_inicializar(t_tlb* tlb, int capacidad) {
    tlb->entradas = list_create();
    tlb->capacidad = capacidad;
    tlb->cantidad = 0;
}

void tlb_destruir(t_tlb* tlb) {
    //usar queue destoy... de la commons
    //liberar punteros de entradas
    list_destroy_and_destroy_elements(tlb->entradas,void(*element_destroyer)(void*));
    free(tlb);

}


// ---- Operaciones ----

t_entrada_tlb* tlb_obtener_entrada(t_tlb* tlb, int pid, int nro_pagina, t_log* logger) {
    t_list_iterator* iterator = list_iterator_create(tlb->entradas);

    while(list_iterator_has_next(tlb->entradas)){
        t_entrada_tlb* entrada = list_iterator_next(iterator);
    
        if (entrada->pid == pid && entrada.nro_pagina == nro_pagina) {
            tlb_actualizar_uso(tlb, nro_pagina);

            log_info ("PID: %d - TLB HIT - Pagina: %d\n", pid, nro_pagina);
            return entrada; // TLB Hit
        }
    }
    list_iterator_destroy(iterator);

    log_info ("PID: %d - TLB MISS - Pagina: %d\n", pid, nro_pagina);
    return NULL; // TLB miss

}


void tlb_actualizar_entrada(t_tlb* tlb, int pid, int nro_pagina, int marco, bool es_nueva) {
    // entrada_tlb_t* entrada = tlb_obtener_entrada(tlb, pid, nro_pagina);
    
    // // REVISAR!!
    // char algoritmo = cpu_config->algoritmo;
    
    // if (entrada == NULL) {
    //     // Seleccionar víctima si no hay espacio
    //     if (tlb->cantidad >= tlb->capacidad) {
    //         if (strcmp(algoritmo, "FIFO") == 0){
    //             entrada = tlb_seleccionar_victima_fifo(tlb);    
    //         }
    //         else{
    //             entrada = tlb_seleccionar_victima_lru(tlb);
    //         }
            
            
    //     } else {
    //         entrada = &tlb->entradas[tlb->cantidad++];
    //     }

    //     entrada->pid = pid;
    //     entrada->nro_pagina = nro_pagina;
    //     entrada->timestamp_insercion = temporal_gettime(tlb->temporal_global); // FIFO
    //     temporal_resume(entrada->ultimo_acceso); // LRU
    // }
    // entrada->marco = marco;
}


// ---- Algoritmos de reemplazo ----

t_entrada_tlb* tlb_seleccionar_victima_fifo(t_tlb* tlb) {
    t_list_iterator* iterator = list_iterator_create(tlb->entradas);

    while(list_iterator_has_next(tlb->entradas)){
        t_entrada_tlb* victima = list_iterator_next(iterator);
        list_iterator_destroy(iterator);    
        return victima;
    }

    return NULL;
}

t_entrada_tlb* tlb_seleccionar_victima_lru(t_tlb* tlb) {
    t_entrada_tlb* victima = NULL;
    int64_t tiempo_mas_antiguo = victima->ultimo_acceso;

    t_list_iterator* iterator = list_iterator_create(tlb->entradas);

    while(list_iterator_has_next(tlb->entradas)){
        t_entrada_tlb* entrada = list_iterator_next(iterator);

        int64_t tiempo_actual = entrada->ultimo_acceso;

        if (tiempo_actual < tiempo_mas_antiguo) {
            victima = entrada;
            tiempo_mas_antiguo = tiempo_actual;
        }
    }
    list_iterator_destroy(iterator);    
    return victima;
}

// Para cuando encuentro la trauduccion en la tlb, o cuando tengo que agregar una entrada
void tlb_actualizar_uso(t_tlb* tlb, int nro_pagina){
    t_list_iterator* iterator = list_iterator_create(tlb->entradas);

    while(list_iterator_has_next(tlb->entradas)){
        t_entrada_tlb* entrada = list_iterator_next(iterator);
    
        if (entrada.nro_pagina == nro_pagina) {
            tlb_actualizar_uso(tlb, nro_pagina);
            entrada->ultimo_acceso = get_timestamp_ms();
        }
    }
    list_iterator_destroy(iterator);
}


// ---- Auxiliares ----

void tlb_eliminar_entradas_por_pid(t_tlb* tlb, int pid) {
    for (int i = 0; i < tlb->cantidad; i++) {
        if (tlb->entradas[i].pid == pid) {
            temporal_stop(tlb->entradas[i].ultimo_acceso);
            tlb->entradas[i] = tlb->entradas[tlb->cantidad - 1]; // Swap con la última
            tlb->cantidad--;
            i--; // Revisar la nueva entrada en esta posición
        }
    }
}


uint64_t get_timestamp_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)(tv.tv_sec) * 1000 + (tv.tv_usec / 1000);
}
