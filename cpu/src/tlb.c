#include "tlb.h"


// ---- Inicialización/Destrucción ----

void tlb_inicializar(t_tlb* tlb, int capacidad) {
    tlb->entradas = (t_entrada_tlb*)malloc(sizeof(t_entrada_tlb) * capacidad);
    tlb->capacidad = capacidad;
    tlb->cantidad = 0;
    tlb->ultimo_acceso = temporal_create(); // Para FIFO
    
    for (int i = 0; i < capacidad; i++) {
        tlb->entradas[i].ultimo_acceso = temporal_create();
        temporal_stop(tlb->entradas[i].ultimo_acceso); // Inicialmente detenido
        tlb->entradas[i].ultimo_acceso = 0; // Inicializar para FIFO
    }
}

void tlb_destruir(t_tlb* tlb) {
    for (int i = 0; i < tlb->capacidad; i++) {
        if (tlb->entradas[i].ultimo_acceso != NULL) {
            temporal_destroy(tlb->entradas[i].ultimo_acceso);
        }
    }
    free(tlb->entradas);
    if (tlb->temporal_global != NULL) {
        temporal_destroy(tlb->temporal_global);
    }
}


// ---- Operaciones ----

t_entrada_tlb* tlb_obtener_entrada(t_tlb* tlb, int pid, int nro_pagina, t_log* logger) {
    for (int i = 0; i < tlb->cantidad; i++) {
        if (tlb->entradas[i].pid == pid && tlb->entradas[i].nro_pagina == nro_pagina) {
            // Actualizar último acceso para LRU
            temporal_stop(tlb->entradas[i].ultimo_acceso);
            temporal_resume(tlb->entradas[i].ultimo_acceso);
            log_info ("PID: %d - TLB HIT - Pagina: %d\n", pid, nro_pagina);
            return &tlb->entradas[i];
        }
    }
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
    t_entrada_tlb* victima = &tlb->entradas[0];
    // uint64_t tiempo_mas_antiguo = victima->timestamp_insercion;
    
    // for (int i = 1; i < tlb->cantidad; i++) {
    //     if (tlb->entradas[i].timestamp_insercion < tiempo_mas_antiguo) {
    //         victima = &tlb->entradas[i];
    //         tiempo_mas_antiguo = victima->timestamp_insercion;
    //     }
    // }
    // temporal_stop(victima->ultimo_acceso); // Detener cronómetro de la víctima
    return victima;
}

t_entrada_tlb* tlb_seleccionar_victima_lru(t_tlb* tlb) {
    t_entrada_tlb* victima = &tlb->entradas[0];
    int64_t tiempo_mas_antiguo = temporal_gettime(victima->ultimo_acceso);
    
    for (int i = 1; i < tlb->cantidad; i++) {
        int64_t tiempo_actual = temporal_gettime(tlb->entradas[i].ultimo_acceso);
        if (tiempo_actual < tiempo_mas_antiguo) {
            victima = &tlb->entradas[i];
            tiempo_mas_antiguo = tiempo_actual;
        }
    }
    temporal_stop(victima->ultimo_acceso);
    return victima;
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