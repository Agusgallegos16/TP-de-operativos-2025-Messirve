#include "cache.h"

// ----- Inicializacion / Destruccion -----

void cache_inicializar(uint32_t capacidad) {
    if(cpu_config->entradas_cache == 0){
        return;
    }
    cache = malloc(sizeof(t_cache));
    if (cache == NULL) {
        log_error(logger, "Fallo al inicializar caché");
        exit(EXIT_FAILURE);
    }

    cache->entradas = list_create();
    cache->capacidad = capacidad;
    cache->cantidad = 0;
    cache->iterador_auxiliar = list_iterator_create(cache->entradas);
    log_debug(logger,"Cache inicializada");
}

void cache_destruir() {
    if(cpu_config->entradas_cache==0 || cache == NULL){
        return;
    }

    list_destroy_and_destroy_elements(cache->entradas, (void(*)(void*))entrada_cache_destruir);
    list_iterator_destroy(cache->iterador_auxiliar);
    free(cache);
    if(cache == NULL){
        log_debug(logger, "CACHE liberada");
    }
}

void entrada_cache_destruir(t_entrada_cache* entrada) {
    if (entrada == NULL){
        return;
    }

    // Liberar el contenido de la página si existe
    if (entrada->contenido != NULL) {
        free(entrada->contenido);
    }
    
    free(entrada);
}

void simular_retardo(){
    if(cpu_config->retardo_cache > 0){
        usleep(cpu_config->retardo_cache * 1000);
    }
}


// ----- Operaciones Basicas -----

void cache_actualizar_uso(uint32_t nro_pagina) {
    t_list_iterator* iter = list_iterator_create(cache->entradas);
    
    while(list_iterator_has_next(iter)) {
        t_entrada_cache* entrada = list_iterator_next(iter);
        
        if (entrada->nro_pagina == nro_pagina) {
            entrada->bit_uso = 1;
            break;
        }
    }
    list_iterator_destroy(iter);
}

void cache_eliminar_uso(uint32_t nro_pagina) {
    t_list_iterator* iter = list_iterator_create(cache->entradas);
    
    while(list_iterator_has_next(iter)) {
        t_entrada_cache* entrada = list_iterator_next(iter);
        
        if (entrada->nro_pagina == nro_pagina) {
            entrada->bit_uso = 0;
            break;
        }
    }
    list_iterator_destroy(iter);
}

void cache_actualizar_modificado(uint32_t nro_pagina) {
    t_list_iterator* iter = list_iterator_create(cache->entradas);
    
    while(list_iterator_has_next(iter)) {
        t_entrada_cache* entrada = list_iterator_next(iter);
        
        if (entrada->nro_pagina == nro_pagina) {
            entrada->bit_modificado = 1;
            break;
        }
    }
    list_iterator_destroy(iter);
}


t_entrada_cache* cache_obtener_entrada(uint32_t pid, uint32_t nro_pagina) {
    
    simular_retardo();
    
    t_entrada_cache* encontrada = NULL;


    if (cache->cantidad != 0){
        t_list_iterator* iterator = list_iterator_create(cache->entradas);

        while(list_iterator_has_next(iterator)) {
            t_entrada_cache* entrada = list_iterator_next(iterator);
        
            if (entrada->pid == pid && entrada->nro_pagina == nro_pagina) {

                cache_actualizar_modificado(nro_pagina);
                cache_actualizar_uso(nro_pagina);
                encontrada = entrada;

                log_info(logger, "PID: %d - CACHE HIT - Pagina: %d", pid, nro_pagina);
                break;
            }
        }
    } 

    if (encontrada == NULL){
        log_info(logger, "PID: %d - CACHE MISS - Pagina: %d", pid, nro_pagina);
    }
    
    return encontrada;
}

int cache_traer_contenido(uint32_t pid, uint32_t nro_pagina, uint32_t direccion_fisica) {

    t_entrada_cache* victima = NULL;
    
    if (cache->cantidad == cache->capacidad){
        if (strcmp(cpu_config->reemplazo_cache, "CLOCK")){
            victima = cache_eliminar_victima_clock();
            log_debug(logger,"Eliminando vitima CACHE - Pagina %u por CLOCK", victima->nro_pagina);

        }
        if (strcmp(cpu_config->reemplazo_cache, "CLOCK-M")){
            victima = cache_eliminar_victima_clock_m();
            log_debug(logger,"Eliminando vitima CACHE - Pagina %u por CLOCK-M", victima->nro_pagina);

        }
    }
    
    log_trace(logger,"Buscando contenido en memoria...");

    char* nuevaPagina = traer_pagina_de_memoria(direccion_fisica, pid);

    if(nuevaPagina == NULL){
        log_error(logger,"No se pudo traer la nueva pagina a CACHE");
        return -1;
    }

    victima->bit_modificado = 0;
    victima->bit_uso = 1;
    victima->contenido = nuevaPagina;
    victima->nro_pagina = nro_pagina;
    victima->pid = pid;
    victima->tam_pagina = paginacion.tam_pagina;

    cache->cantidad++;

    log_info(logger,"PID: %u - Cache Add - Pagina: %u\n", pid, nro_pagina);

    return 1;
}


t_entrada_cache* cache_eliminar_victima_clock() {

    t_entrada_cache* victima = primeraVueltaClock();
    if (victima == NULL){
        victima = segundaVueltaClock();
        if (victima == NULL){
            return  NULL;
        }
    }

    if (fue_modificada(victima)){
        actualizar_memoria(victima->contenido, victima->direccion_fisica);
    }
    else{
        log_debug(logger,"La victima no fue modifica, no actualiza memoria");
    }

    return victima;
}


t_entrada_cache* cache_eliminar_victima_clock_m() {
    t_entrada_cache* victima = primeraVueltaClockM();
    if (victima == NULL){
        victima = primeraVueltaClockM();
        if (victima == NULL){
            victima = terceraVueltaClockM();
            if (victima == NULL){
                return NULL;
            }       
        }
    }

    if (fue_modificada(victima)){
        log_debug(logger,"La victima fue modificada, actualizando memoria...");
        actualizar_memoria(victima->contenido, victima->direccion_fisica);
    }

    return NULL;
}


bool fue_modificada (t_entrada_cache* victima){
    if (victima->bit_modificado == 1){
        return true;
    }
    return false;
}

void actualizar_memoria (char* contenido, uint32_t direccion_fisica) {
    
    t_buffer *buffer_serializado = buffer_create();
    
    buffer_add_string(buffer_serializado, contenido);
    buffer_add(buffer_serializado, &direccion_fisica, sizeof(uint32_t));

    paquete_crear_y_enviar(sockets.memoria, HEADER_actualizar_pagina_completa, buffer_serializado);
    buffer_destroy(buffer_serializado);
}

char* traer_pagina_de_memoria (uint32_t direccion_fisica, uint32_t pid){

    // mandar por socket la direccion y recibir el contenido (pagina)
    t_buffer *buffer_serializado = buffer_create();
    buffer_add(buffer_serializado, &pid, sizeof(uint32_t));
    buffer_add(buffer_serializado, &direccion_fisica, sizeof(uint32_t));
    paquete_crear_y_enviar(sockets.memoria, HEADER_leer_pagina_completa, buffer_serializado);

    // Esperar la respuesta
    t_buffer* buffer_respuesta;
    uint8_t header;
    paquete_recibir(sockets.memoria, &header, &buffer_respuesta);
    
    if(header != HEADER_OK){
        log_error(logger,"Memoria no pudo responder la solicitud de lectura");
        return NULL;
    }
    
    char* datos = buffer_read_string(buffer_respuesta);

    if (datos == NULL) {
        log_error(logger, "Error al leer pagina de memoria");
        buffer_destroy(buffer_serializado);
        buffer_destroy(buffer_respuesta);
        return NULL;
    }else{
        log_trace(logger,"Llego la pagina desde memoria");
    }

    buffer_destroy(buffer_serializado);
    buffer_destroy(buffer_respuesta);

    char* buffer_log = malloc(paginacion.tam_pagina + 1);
    memcpy(buffer_log, datos, paginacion.tam_pagina);
    buffer_log[paginacion.tam_pagina] = '\0';

    free(datos);
    
    log_trace(logger,"Se trajo de memoria: %s", buffer_log);

    return buffer_log;
}

void cache_desalojar_proceso (uint32_t pid){

    if(cpu_config->entradas_cache == 0){
        return;
    }

    t_list_iterator* iterator = list_iterator_create(cache->entradas);

    while(list_iterator_has_next(iterator)) {
        t_entrada_cache* entrada = list_iterator_next(iterator);
        
        if (fue_modificada(entrada)){
            actualizar_memoria (entrada->contenido, entrada->direccion_fisica);

            log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", entrada->pid, entrada->nro_pagina, entrada->direccion_fisica);
        }

    // destruye los elementos de la cache, no la cache
    list_clean_and_destroy_elements(cache->entradas,(void(*)(void*))entrada_cache_destruir);
    }

    list_iterator_destroy(iterator);
    log_info(logger, "Se eliminaron las entradas de la caché del proceso %d", pid);

}

char* cache_read(uint32_t nro_pagina, uint32_t desplazamiento, uint32_t size) {

    if (size <= 0) {
        log_error(logger, "Error en cache_read, tamanio < 0");
        return NULL;
    }

    cache_actualizar_uso(nro_pagina);

    t_list_iterator* iterator = list_iterator_create(cache->entradas);
    char* datos_leidos = NULL;

    while (list_iterator_has_next(iterator)) {
        t_entrada_cache* entrada = list_iterator_next(iterator);
        if (nro_pagina == entrada->nro_pagina) {
            
            if (desplazamiento + size > entrada->tam_pagina) {
                log_error(logger, "Error en cache_read, excede el tamanio de pagina");
                break;
            }

            // Reservar memoria para la copia
            datos_leidos = malloc(size + 1);  // +1 para '\0'
            if (datos_leidos == NULL) {
                log_error(logger, "Error en cache_read, fallo en malloc");
                break;
            }

            // Copiar los datos
            memcpy(datos_leidos, entrada->contenido + desplazamiento, size);
            datos_leidos[size] = '\0';
            break;
        }
    }

    list_iterator_destroy(iterator);
    return datos_leidos;  // NULL si no se encontró la página o hubo error
}


void cache_write(uint32_t nro_pagina, uint32_t desplazamiento, char* datos){
    
    cache_actualizar_modificado(nro_pagina);
    cache_actualizar_uso(nro_pagina);
    
    t_list_iterator* iterator = list_iterator_create(cache->entradas);

    while(list_iterator_has_next(iterator)) {
        t_entrada_cache* entrada = list_iterator_next(iterator);

        if (nro_pagina == entrada->nro_pagina){    
            if (entrada->contenido != NULL) {
                free(entrada->contenido);
            }
            // Asignar nuevo contenido escrito
            insertar_string_en_posicion(&(entrada->contenido), desplazamiento, datos);
            }
    }
    list_iterator_destroy(iterator);
}


// void cache_agregar_entrada(uint32_t nro_pagina, char* datos, uint32_t pid, uint32_t dirFisica){
   
//     t_entrada_cache* nueva_entrada = malloc(sizeof(t_entrada_cache));

//     // Inicializar campos
//     nueva_entrada->pid = pid;
//     nueva_entrada->nro_pagina = nro_pagina;
//     nueva_entrada->bit_uso = 0;
//     nueva_entrada->bit_modificado = 0;
//     nueva_entrada->tam_pagina = paginacion.tam_pagina;
//     nueva_entrada->direccion_fisica = dirFisica;
    
//     // Asignar contenido
//     if (datos != NULL) {
//         nueva_entrada->contenido = strdup(datos);
//         nueva_entrada->tam_pagina = strlen(datos) + 1;
//     } else {
//         nueva_entrada->contenido = NULL;
//         nueva_entrada->tam_pagina = 0;
//     }
    
//     list_add(cache->entradas, nueva_entrada);
// }

// ======== Funciones auxiliares para algoritmoss ==========


// ====== Primera Vuelta: busca U=0 M=0 y modifica U=0 ======
t_entrada_cache* primeraVueltaClockM(){
    
    t_list_iterator* primeraMediaVuelta = cache->iterador_auxiliar;
    while(list_iterator_has_next(primeraMediaVuelta)) {
        t_entrada_cache* entrada = list_iterator_next(primeraMediaVuelta);

        if (entrada->bit_uso == 0 && entrada->bit_modificado == 0){ // encontre la victima
            // muevo el puntero y devuelvo la entrada
            cache->iterador_auxiliar = primeraMediaVuelta;
            return entrada; 
        }
        // va modificando el bit de uso
        cache_eliminar_uso(entrada->nro_pagina);
    }
    list_iterator_destroy(primeraMediaVuelta);


    t_list_iterator* primeraVuelta = cache->iterador_auxiliar;
    while(list_iterator_has_next(primeraVuelta)) {
        t_entrada_cache* entrada = list_iterator_next(primeraVuelta);
        
        if (list_iterator_index(primeraVuelta) == list_iterator_index(cache->iterador_auxiliar)){
            return NULL; // empieza la segunda vuelta   
        }
        if (entrada->bit_uso == 0 &&  entrada->bit_modificado == 0){ // encontre la victima
            // muevo el puntero y devuelvo la entrada
            cache->iterador_auxiliar = primeraMediaVuelta;
            return entrada; 
        }
        // va modificando el bit de uso
        cache_eliminar_uso(entrada->nro_pagina);
    }
    list_iterator_destroy(primeraVuelta);


    return NULL;
}

// ====== Segunda Vuelta: encuentra U=0 ======
t_entrada_cache* terceraVueltaClockM(){

    t_list_iterator* terceraMediaVuelta = cache->iterador_auxiliar;
    while(list_iterator_has_next(terceraMediaVuelta)) {
        t_entrada_cache* entrada = list_iterator_next(terceraMediaVuelta);
        
        if (entrada->bit_uso == 0 && entrada->bit_modificado == 1){ // encontre la victima
            // muevo el puntero y devuelvo la entrada
            cache->iterador_auxiliar = terceraMediaVuelta;
            return entrada; 
        }
    }
    list_iterator_destroy(terceraMediaVuelta);


    t_list_iterator* terceraVuelta = cache->iterador_auxiliar;
    while(list_iterator_has_next(terceraVuelta)) {
        t_entrada_cache* entrada = list_iterator_next(terceraVuelta);
        
        if (list_iterator_index(terceraVuelta) == list_iterator_index(cache->iterador_auxiliar)){
            return NULL; // ERROR
        }
        if (entrada->bit_uso == 0 && entrada->bit_modificado == 1){ // encontre la victima
            // muevo el puntero y devuelvo la entrada
            cache->iterador_auxiliar = terceraVuelta;
            return entrada; 
        }
    }
    list_iterator_destroy(terceraVuelta);

    return NULL;
}



// ====== Primera Vuelta: busca U=0 y modifica U=0 ======
t_entrada_cache* primeraVueltaClock(){
    
    t_list_iterator* primeraMediaVuelta = cache->iterador_auxiliar;
    while (list_iterator_has_next(primeraMediaVuelta)) {
        t_entrada_cache* entrada = list_iterator_next(primeraMediaVuelta);

        if (entrada->bit_uso == 0){ // encontre la victima
            // muevo el puntero y devuelvo la entrada
            cache->iterador_auxiliar = primeraMediaVuelta;
            return entrada; 
        }
        // va modificando el bit de uso
        cache_eliminar_uso(entrada->nro_pagina);
    }
    list_iterator_destroy(primeraMediaVuelta);


    t_list_iterator* primeraVuelta = cache->iterador_auxiliar;
    while(list_iterator_has_next(primeraVuelta)) {
        t_entrada_cache* entrada = list_iterator_next(primeraVuelta);
        
        if (list_iterator_index(primeraVuelta) == list_iterator_index(cache->iterador_auxiliar)){
            return NULL; // empieza la segunda vuelta   
        }
        if (entrada->bit_uso == 0){ // encontre la victima
            // muevo el puntero y devuelvo la entrada
            cache->iterador_auxiliar = primeraMediaVuelta;
            return entrada; 
        }
        // va modificando el bit de uso
        cache_eliminar_uso(entrada->nro_pagina);
    }
    list_iterator_destroy(primeraVuelta);


    return NULL;
}


// ====== Segunda Vuelta: encuentra U=0 ======
t_entrada_cache* segundaVueltaClock(){

    t_list_iterator* segundaMediaVuelta = cache->iterador_auxiliar;
    while(list_iterator_has_next(segundaMediaVuelta)) {
        t_entrada_cache* entrada = list_iterator_next(segundaMediaVuelta);
        
        if (entrada->bit_uso == 0){ // encontre la victima
            // muevo el puntero y devuelvo la entrada
            cache->iterador_auxiliar = segundaMediaVuelta;
            return entrada; 
        }
    }
    list_iterator_destroy(segundaMediaVuelta);


    t_list_iterator* segundaVuelta = cache->iterador_auxiliar;
    while(list_iterator_has_next(segundaVuelta)) {
        t_entrada_cache* entrada = list_iterator_next(segundaVuelta);
        
        if (list_iterator_index(segundaVuelta) == list_iterator_index(cache->iterador_auxiliar)){
            return NULL; // termina la segunda vuelta, hubo un error
        }
        if (entrada->bit_uso == 0){ // encontre la victima
            // muevo el puntero y devuelvo la entrada
            cache->iterador_auxiliar = segundaVuelta;
            return entrada; 
        }
    }
    list_iterator_destroy(segundaVuelta);


    return NULL;
}

void insertar_string_en_posicion(char** contenido, size_t posicion, char* nuevo_byte) {
    // Validaciones robustas
    if (contenido == NULL || *contenido == NULL || nuevo_byte == NULL) {
        log_warning(logger, "Error: Parámetros inválidos (NULL)");
        return;
    }

    char* datos_originales = (char*)(*contenido);
    size_t longitud_original = strlen(datos_originales);
    size_t longitud_nuevo = strlen(nuevo_byte);

    if (posicion > longitud_original) {
        log_warning(logger, "Error: Posición de escritura fuera de rango");
        return;
    }

    // Reservar memoria para el nuevo string
    char* copia = malloc(longitud_original + longitud_nuevo + 1);  // +1 para '\0'
    if (copia == NULL) {
        log_error(logger, "Error: Fallo en malloc");
        return;
    }

    // Copiar parte inicial (antes de la posición)
    memcpy(copia, datos_originales, posicion);
    // Copiar nuevo string (sin su '\0')
    memcpy(copia + posicion, nuevo_byte, longitud_nuevo);
    // Copiar parte final (incluyendo '\0' original)
    memcpy(copia + posicion + longitud_nuevo, datos_originales + posicion, longitud_original - posicion + 1);

    // Liberar memoria antigua y actualizar puntero
    free(*contenido);
    *contenido = copia;
}