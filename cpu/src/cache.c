#include "cache.h"

// Crear una nueva cache circular
void cache_inicializar() {
    if(cpu_config->entradas_cache==0)return;

    cache = malloc(sizeof(t_cache));
    cache->cabeza = NULL;
    cache->mano = NULL;
    cache->capacidad = cpu_config->entradas_cache;
    cache->cantidad = 0;

    log_debug(logger,"CACHE inicializada exitosamente con %u entradas", cpu_config->entradas_cache);
}

// void cache_destruir() {
//     if (cache == NULL) return;

//     // Liberar todos los nodos y sus entradas
//     if (cache->cabeza != NULL) {
//         t_nodo_cache* actual = cache->cabeza;
//         t_nodo_cache* siguiente = NULL;
        
//         do {
//             siguiente = actual->siguiente;
            
//             // Verificar si la entrada fue modificada
//             if (actual->entrada != NULL) {
//                 if (fue_modificada(actual->entrada)) {
//                     actualizar_memoria(actual->entrada->pid,actual->entrada->contenido,actual->entrada->direccion_fisica);
//                     log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", actual->entrada->pid, actual->entrada->nro_pagina, actual->entrada->direccion_fisica);
//                 }
                
//                 // Liberar contenido de la entrada
//                 if (actual->entrada->contenido != NULL) {
//                     free(actual->entrada->contenido);
//                 }
//                 free(actual->entrada);
//             }
//             free(actual);
//             actual = siguiente;
//         } while (actual != cache->cabeza);
//     }
//     free(cache);
//     log_debug(logger,"CACHE liberada exitosamente");
//     cache = NULL;
// }

t_entrada_cache* crear_entrada(char* nuevaPagina, uint32_t direccion_fisica, uint32_t pid, uint32_t nro_pagina){
    t_entrada_cache* nuevaEntrada = malloc(sizeof(t_entrada_cache));
    nuevaEntrada->direccion_fisica = direccion_fisica;
    nuevaEntrada->nro_pagina = nro_pagina;
    nuevaEntrada->pid = pid;
    nuevaEntrada->tam_pagina = paginacion.tam_pagina;
    nuevaEntrada->bit_modificado = 0;
    nuevaEntrada->bit_uso = 1;
    nuevaEntrada->contenido = malloc(paginacion.tam_pagina + 1);
    memcpy(nuevaEntrada->contenido, nuevaPagina, paginacion.tam_pagina);
    nuevaEntrada->contenido[paginacion.tam_pagina] = '\0';
    
    log_debug(logger, "Nueva entrada creada para PID %d, página %d", pid, nro_pagina);
    return nuevaEntrada;
}

int insertar_entrada(t_entrada_cache* nueva_entrada) {
    if (nueva_entrada == NULL || cache == NULL) {
        log_error(logger, "Intento de insertar entrada NULL o cache no inicializada");
        return -1;
    }

    // Caso 1: Hay espacio disponible
    if (cache->cantidad < cache->capacidad) {
        t_nodo_cache* nuevo_nodo = malloc(sizeof(t_nodo_cache));
        if (nuevo_nodo == NULL) {
            log_error(logger, "Fallo al asignar memoria para nuevo nodo");
            return -1;
        }

        nuevo_nodo->entrada = nueva_entrada;

        if (cache->mano == NULL) {
            // Primer elemento en cache vacía
            nuevo_nodo->siguiente = nuevo_nodo;
            cache->cabeza = nuevo_nodo;
        } else {
            // Insertar después del nodo actual de la mano
            nuevo_nodo->siguiente = cache->mano->siguiente;
            cache->mano->siguiente = nuevo_nodo;
        }

        cache->mano = nuevo_nodo;
        cache->cantidad++;

        log_info(logger, "PID: %u - CACHE ADD - Pagina: %u", 
                 nueva_entrada->pid, nueva_entrada->nro_pagina);
        return 1;
    }

    // Caso 2: Cache llena - Reemplazar
    int pagina_victima = -1;
    
    if (strcmp(cpu_config->reemplazo_cache, "CLOCK") == 0) {
        pagina_victima = clock_reemplazo();
    } 
    else if (strcmp(cpu_config->reemplazo_cache, "CLOCK-M") == 0) {
        pagina_victima = clock_m_reemplazo();
    }

    if (pagina_victima == -1) {
        log_error(logger, "No se pudo encontrar víctima para reemplazo");
        return -1;
    }

    // Procesar la víctima
    t_entrada_cache* entrada_victima = cache->mano->entrada;
    
    if (fue_modificada(entrada_victima)) {
        actualizar_memoria(entrada_victima->pid, 
                          entrada_victima->contenido,
                          entrada_victima->direccion_fisica);
    }

    // Liberar recursos de la víctima
    free(entrada_victima->contenido);
    free(entrada_victima);

    // Reemplazar con la nueva entrada
    cache->mano->entrada = nueva_entrada;
    cache->mano->entrada->bit_uso = 1;  // Marcar como usado

    log_info(logger,"PID: %u - Cache Add - Pagina: %u", nueva_entrada->pid, nueva_entrada->nro_pagina);


    avanzar_mano();
    return 1;
}

// Implementación CLOCK que deja la mano en la víctima
int clock_reemplazo() {
    if (cache->mano == NULL || cache->cantidad == 0){
        log_error(logger,"CACHE no incializada o vacia");
        return -1;   
    }

    t_nodo_cache* inicio = cache->mano;
    int pagina_victima = -1;
    
    do {
        if (cache->mano->entrada->bit_uso == 0) { // Encontramos víctima
            pagina_victima = cache->mano->entrada->nro_pagina;
            break;
        } else { // Dar segunda oportunidad
            cache->mano->entrada->bit_uso = 0;
        }
        avanzar_mano(cache);
    } while (cache->mano != inicio);

    // Si todos tenían bit_uso=1, se selecciona la actual (que ahora tiene bit_uso=0)
    if (pagina_victima == -1) {
        pagina_victima = cache->mano->entrada->nro_pagina;
    }

    log_info(logger,"Se elimino victima CACHE - Pagina %u por CLOCK", cache->mano->entrada->nro_pagina);
    return pagina_victima;
}

// Implementación CLOCK-M que deja la mano en la víctima
int clock_m_reemplazo() {
    if (cache->mano == NULL || cache->cantidad == 0) return -1;

    t_nodo_cache* inicio = cache->mano;
    int pagina_victima = -1;
    
    // Buscar en orden de preferencia: (0,0), (0,1), (1,0), (1,1)
    for (int intento = 0; intento < 2; intento++) {
        cache->mano = inicio;  // Volver al inicio para cada pasada
        
        do {
            if (cache->mano->entrada->bit_uso == 0) {
                uint8_t bit_mod = cache->mano->entrada->bit_modificado;
                
                // Primera pasada busca (0,0)
                if (intento == 0 && bit_mod == 0) {
                    pagina_victima = cache->mano->entrada->nro_pagina;
                    break;
                }
                // Segunda pasada busca (0,1)
                else if (intento == 1) {
                    pagina_victima = cache->mano->entrada->nro_pagina;
                    break;
                }
            }
            
            // En la primera pasada, dar segunda oportunidad
            if (intento == 0) {
                cache->mano->entrada->bit_uso = 0;
            }
            
            avanzar_mano(cache);
        } while (cache->mano != inicio);
        
        if (pagina_victima != -1) break;
    }
    log_info(logger,"Se elimino victima CACHE - Pagina %u por CLOCK-M", cache->mano->entrada->nro_pagina);
    return pagina_victima;
}

// Función para avanzar la mano
void avanzar_mano() {
    if (cache->mano != NULL) {
        cache->mano = cache->mano->siguiente;
    }
}

// Buscar una entrada por PID y número de página
t_entrada_cache* cache_obtener_entrada(uint32_t pid, uint32_t nro_pagina) {
    if (cache->cabeza == NULL){
        log_trace(logger,"La CACHE esta vacia");
        log_info(logger, "PID: %d - CACHE MISS - Pagina: %d", pid, nro_pagina);

        return NULL;
    }

    t_nodo_cache* actual = cache->cabeza;
    do {
        if (actual->entrada->pid == pid && actual->entrada->nro_pagina == nro_pagina) {
            return actual->entrada;
        }
        actual = actual->siguiente;
    } while (actual != cache->cabeza);

    log_info(logger, "PID: %d - CACHE MISS - Pagina: %d", pid, nro_pagina);
    return NULL;
}

// Eliminar una entrada específica
bool eliminar_entrada(uint32_t pid, uint32_t nro_pagina) {
    if (cache->cabeza == NULL) return false;

    t_nodo_cache* actual = cache->cabeza;
    t_nodo_cache* anterior = NULL;
    t_nodo_cache* a_eliminar = NULL;

    // Buscar el nodo a eliminar
    do {
        if (actual->entrada->pid == pid && 
            actual->entrada->nro_pagina == nro_pagina) {
            a_eliminar = actual;
            break;
        }
        anterior = actual;
        actual = actual->siguiente;
    } while (actual != cache->cabeza);

    if (a_eliminar == NULL) return false; // No encontrado

    // Caso 1: Único nodo en la cache
    if (a_eliminar->siguiente == a_eliminar) {
        cache->cabeza = NULL;
        cache->mano = NULL;
    } 
    // Caso 2: Eliminar cabeza de la cache
    else if (a_eliminar == cache->cabeza) {
        anterior = cache->cabeza;
        while (anterior->siguiente != cache->cabeza) {
            anterior = anterior->siguiente;
        }
        cache->cabeza = cache->cabeza->siguiente;
        anterior->siguiente = cache->cabeza;
    } 
    // Caso 3: Eliminar nodo intermedio
    else {
        anterior->siguiente = a_eliminar->siguiente;
    }

    // Actualizar puntero "mano" si estaba apuntando al nodo eliminado
    if (cache->mano == a_eliminar) {
        cache->mano = a_eliminar->siguiente;
    }

    free(a_eliminar->entrada->contenido);
    free(a_eliminar->entrada);
    free(a_eliminar);
    cache->cantidad--;

    return true;
}


int cache_traer_contenido(uint32_t pid, uint32_t nro_pagina, uint32_t marco){
    
    uint32_t direccion_fisica = marco*paginacion.tam_pagina;
    char* nuevaPagina = traer_pagina_de_memoria(direccion_fisica, pid);
    t_entrada_cache* nuevaEntrada = crear_entrada(nuevaPagina,direccion_fisica,pid,nro_pagina);

    int exito = insertar_entrada(nuevaEntrada);
    if(exito>0){
        return 1;
    }
    return -1;
}


char* traer_pagina_de_memoria (uint32_t direccion_fisica, uint32_t pid){

    // Mandar el pedido de pagina
    t_buffer *buffer_serializado = buffer_create();
    buffer_add(buffer_serializado, &pid, sizeof(uint32_t));
    buffer_add(buffer_serializado, &direccion_fisica, sizeof(uint32_t));
    paquete_crear_y_enviar(sockets.memoria, HEADER_leer_pagina_completa, buffer_serializado);
    buffer_destroy(buffer_serializado);
    log_trace(logger,"Pedido de pagina completa para CACHE enviado a memoria");

    // Esperar la respuesta
    uint8_t header;
    stream_recv_header(sockets.memoria,&header);

    if(header == HEADER_OK){
    
        t_buffer* buffer_respuesta = buffer_create();
        stream_recv_buffer(sockets.memoria,buffer_respuesta);
        char* datos = buffer_read_string(buffer_respuesta);
        buffer_destroy(buffer_respuesta);
        
        // Verificar tamaño
        size_t datos_len = strlen(datos);
        if(datos_len != paginacion.tam_pagina) {
            log_warning(logger, "Tamaño de página recibida (%zu) no coincide con esperado (%u)", 
                       datos_len, paginacion.tam_pagina);
            
            // Normalizar el tamaño
            char* pagina_ajustada = malloc(paginacion.tam_pagina + 1);
            if(pagina_ajustada == NULL) {
                free(datos);
                return NULL;
            }
            
            memset(pagina_ajustada, ' ', paginacion.tam_pagina);
            memcpy(pagina_ajustada, datos, datos_len > paginacion.tam_pagina ? paginacion.tam_pagina : datos_len);
            pagina_ajustada[paginacion.tam_pagina] = '\0';
            
            free(datos);
            log_trace(logger, "Página ajustada: %s", pagina_ajustada);
            return pagina_ajustada;
        }

        log_trace(logger, "Página recibida: %s", datos);
        return datos;
    
    
    } else if(header == HEADER_pagina_vacia){
    
        stream_recv_empty_buffer(sockets.memoria);
        char* buffer_log = malloc(paginacion.tam_pagina +1);
        memset(buffer_log, ' ', paginacion.tam_pagina);
        buffer_log[paginacion.tam_pagina] = '\0';
        
        log_trace(logger,"Se trajo de memoria una pagina vacia");
        return buffer_log;
    } 
    
    log_error(logger,"Memoria no pudo responder la solicitud de lectura");
    return NULL;   
}

// void cache_desalojar_proceso() {
//     if (cache == NULL) return;

//     // Liberar todos los nodos y sus entradas
//     if (cache->cabeza != NULL) {
//         t_nodo_cache* actual = cache->cabeza;
//         t_nodo_cache* siguiente = NULL;
        
//         do {
//             siguiente = actual->siguiente;
            
//             // Verificar si la entrada fue modificada
//             if (actual->entrada != NULL) {
//                 if (fue_modificada(actual->entrada)) {
//                     actualizar_memoria(actual->entrada->pid,actual->entrada->contenido,actual->entrada->direccion_fisica);
//                     log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", actual->entrada->pid, actual->entrada->nro_pagina, actual->entrada->direccion_fisica);
//                 }
//                 // Liberar contenido de la entrada
//                 if (actual->entrada->contenido != NULL) {
//                     free(actual->entrada->contenido);
//                 }
//                 free(actual->entrada);
//             }
//             free(actual);
//             actual = siguiente;
//         } while (actual != cache->cabeza);

//         log_debug(logger,"Proceso desalojado de CACHE exitosamente");
//     }
// }

// Función auxiliar para verificar modificación
bool fue_modificada(t_entrada_cache* victima) {
    return victima->bit_modificado == 1;
}

void actualizar_memoria (uint32_t pid, char* contenido, uint32_t direccion_fisica) {
    
    t_buffer *buffer_serializado = buffer_create();

    log_trace(logger,"Contenido de la pagina: %s", contenido);
    // uint16_t tamanio_pagina= strlen(contenido);
    // log_trace(logger,"Tamaño de la pagina: %u", tamanio_pagina);

    buffer_add(buffer_serializado, &pid, sizeof(uint32_t));
    buffer_add(buffer_serializado, &direccion_fisica, sizeof(uint32_t));
    buffer_add_string(buffer_serializado, contenido);

    paquete_crear_y_enviar(sockets.memoria, HEADER_actualizar_pagina_completa, buffer_serializado);
    buffer_destroy(buffer_serializado);

    uint8_t headerConfirmacion;
    stream_recv_header(sockets.memoria, &headerConfirmacion);
    stream_recv_empty_buffer(sockets.memoria);

    if (headerConfirmacion != HEADER_OK){
        log_warning(logger,"No se pudo actualizar la pagina en memoria");
        return;
    }
    log_debug(logger,"Pagina actualizada en memoria exitosamente");
}

char* cache_read(uint32_t pid, uint32_t nro_pagina, uint32_t desplazamiento, uint32_t size){

    log_trace(logger,"Buscando entrada para READ de la pag %u desplazamiento %u tamaño %u", nro_pagina, desplazamiento, size);

    t_entrada_cache* entrada = cache_obtener_entrada(pid, nro_pagina);
            
    if (desplazamiento + size > entrada->tam_pagina) {
        log_error(logger, "Error en cache_read, excede el tamanio de pagina");
        return NULL;
    }
    
    char* datos_leidos = malloc(size + 1);
    memcpy(datos_leidos, entrada->contenido + desplazamiento, size);
    datos_leidos[size] = '\0';
    return datos_leidos;
}

void cache_write(uint32_t pid, uint32_t nro_pagina, uint32_t desplazamiento, char* datos){

    t_entrada_cache* entrada = cache_obtener_entrada(pid, nro_pagina);
    uint16_t size = sizeof(datos);

    if (desplazamiento + size > entrada->tam_pagina) {
        log_error(logger, "Error en cache_read, excede el tamanio de pagina");
        return;
    }

    insertar_string_en_posicion(entrada->contenido, desplazamiento, datos);
    entrada->bit_modificado = 1;
}

void insertar_string_en_posicion(char* pagina, size_t posicion, char* contenido) {

    uint8_t longitud_pagina = strlen(pagina);
    if(longitud_pagina != paginacion.tam_pagina){
        log_warning(logger,"La pagina tiene tamaño %u", longitud_pagina);
        return;
    }
    // log_trace(logger,"La pagina tiene tamaño %u", longitud_pagina);

    uint8_t longitud_contenido = strlen(contenido);
    if (posicion + longitud_contenido > longitud_pagina) {
        log_warning(logger,"El valor a escribir excede los limites de la pagina");
        return;
    }

    memcpy(pagina + posicion, contenido, longitud_contenido);

    char* pagina_log = malloc(longitud_pagina + 1);
    memcpy(pagina_log, pagina, longitud_pagina);
    pagina_log[longitud_pagina] = '\0';

    log_trace(logger,"Se escribio en CACHE la pagina: %s", pagina_log);
    free(pagina_log);
}

void cache_desalojar_proceso() {
    if (cache == NULL) return;

    if (cache->cabeza != NULL) {
        t_nodo_cache* actual = cache->cabeza;
        t_nodo_cache* siguiente = NULL;
        
        do {
            siguiente = actual->siguiente;
            
            if (actual->entrada != NULL) {
                if (fue_modificada(actual->entrada)) {
                    actualizar_memoria(actual->entrada->pid, actual->entrada->contenido, actual->entrada->direccion_fisica);
                    log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", actual->entrada->pid, actual->entrada->nro_pagina, actual->entrada->direccion_fisica);
                }
                
                free(actual->entrada->contenido);
                free(actual->entrada);
            }
            free(actual);
            actual = siguiente;
        } while (actual != cache->cabeza);

        log_debug(logger,"Proceso desalojado de CACHE exitosamente");
    }
    
    // Resetear la cache sin liberarla
    cache->cabeza = NULL;
    cache->mano = NULL;
    cache->cantidad = 0;
}

void cache_destruir() {
    if (cache == NULL) return;

    // Primero desalojar contenido
    cache_desalojar_proceso();
    
    // Luego liberar la estructura principal
    free(cache);
    cache = NULL;
    log_debug(logger,"CACHE liberada exitosamente");
}

void simular_retardo(){
    if(cpu_config->retardo_cache > 0){
        usleep(cpu_config->retardo_cache * 1000);
    }
    log_debug(logger,"Retardo CACHE...");
}