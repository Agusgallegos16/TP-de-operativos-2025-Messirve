// #include "cache.h"

// // ----- Inicializacion / Destruccion -----

// void cache_inicializar(uint32_t capacidad) {
//     if(cpu_config->entradas_cache == 0){
//         return;
//     }
//     cache = malloc(sizeof(t_cache));
//     if (cache == NULL) {
//         log_error(logger, "Fallo al inicializar caché");
//         exit(EXIT_FAILURE);
//     }

//     cache->entradas = list_create();
//     cache->capacidad = capacidad;
//     cache->cantidad = 0;
//     cache->iterador_auxiliar = 0;
//     log_debug(logger,"Cache inicializada");
// }

// void cache_destruir() {
//     if(cpu_config->entradas_cache==0 || cache == NULL){
//         return;
//     }

//     list_destroy_and_destroy_elements(cache->entradas, (void(*)(void*))entrada_cache_destruir);
//     free(cache);
//     if(cache == NULL){
//         log_debug(logger, "CACHE liberada");
//     }
// }

// void entrada_cache_destruir(t_entrada_cache* entrada) {
//     if (entrada == NULL){
//         return;
//     }

//     // Liberar el contenido de la página si existe
//     if (entrada->contenido != NULL) {
//         free(entrada->contenido);
//     }
    
//     free(entrada);
// }

// void simular_retardo(){
//     if(cpu_config->retardo_cache > 0){
//         usleep(cpu_config->retardo_cache * 1000);
//     }
//     log_debug(logger,"Retardo CACHE...");
// }


// // ----- Operaciones Basicas -----

// void cache_actualizar_uso(uint32_t nro_pagina) {
//     t_list_iterator* iter = list_iterator_create(cache->entradas);
    
//     while(list_iterator_has_next(iter)) {
//         t_entrada_cache* entrada = list_iterator_next(iter);
        
//         if (entrada->nro_pagina == nro_pagina) {
//             entrada->bit_uso = 1;
//         }
//     }
//     list_iterator_destroy(iter);
// }

// void cache_eliminar_uso(uint32_t nro_pagina) {
//     t_list_iterator* iter = list_iterator_create(cache->entradas);
    
//     while(list_iterator_has_next(iter)) {
//         t_entrada_cache* entrada = list_iterator_next(iter);
        
//         if (entrada->nro_pagina == nro_pagina) {
//             entrada->bit_uso = 0;
//         }
//     }
//     list_iterator_destroy(iter);
// }

// void cache_actualizar_modificado(uint32_t nro_pagina) {
//     t_list_iterator* iter = list_iterator_create(cache->entradas);
    
//     while(list_iterator_has_next(iter)) {
//         t_entrada_cache* entrada = list_iterator_next(iter);
        
//         if (entrada->nro_pagina == nro_pagina) {
//             entrada->bit_modificado = 1;
//         }
//     }
//     list_iterator_destroy(iter);
// }


// t_entrada_cache* cache_obtener_entrada(uint32_t pid, uint32_t nro_pagina) {
    
//     simular_retardo();
//     t_entrada_cache* encontrada = NULL;

//     if (cache->cantidad != 0){
//         t_list_iterator* iterator = list_iterator_create(cache->entradas);

//         while(list_iterator_has_next(iterator)) {
//             t_entrada_cache* entrada = list_iterator_next(iterator);
        
//             if (entrada->pid == pid && entrada->nro_pagina == nro_pagina) {

//                 cache_actualizar_modificado(nro_pagina);
//                 cache_actualizar_uso(nro_pagina);
//                 encontrada = entrada;

//                 log_info(logger, "PID: %d - CACHE HIT - Pagina: %d", pid, nro_pagina);
//                 break;
//             }
//         }
//         list_iterator_destroy(iterator);
//     } 
//     if (encontrada == NULL){
//         log_info(logger, "PID: %d - CACHE MISS - Pagina: %d", pid, nro_pagina);
//     }
//     return encontrada;
// }

// int cache_traer_contenido(uint32_t pid, uint32_t nro_pagina, uint32_t marco) {

//     t_entrada_cache* victima = NULL;
//     uint32_t direccion_fisica = marco*paginacion.tam_pagina;
    
//     if(cache->cantidad < cache->capacidad){
//         log_trace(logger,"Todavia hay entradas libres en CACHE");

//         // Inicializar una entrada vacia en la posicion del iterador
//         victima = malloc(sizeof(t_entrada_cache));
//         list_add_in_index(cache->entradas,cache->iterador_auxiliar,victima);

//         if(cache->iterador_auxiliar>=0){
//             if(cache->iterador_auxiliar <= (cpu_config->entradas_cache - 1)){
//                 cache->iterador_auxiliar++;
//             }else{
//                 cache->iterador_auxiliar = 0;
//             }
//         }

//     } else if(cache->cantidad == cache->capacidad){
//         log_trace(logger,"Seleccionando victima de CACHE...");

//         if (strcmp(cpu_config->reemplazo_cache, "CLOCK")==0){
//             victima = cache_eliminar_victima_clock();
//             log_debug(logger,"Se elimino victima CACHE - Pagina %u por CLOCK", victima->nro_pagina);
//             cache->cantidad--;

//         }else if (strcmp(cpu_config->reemplazo_cache, "CLOCK-M")==0){
//             victima = cache_eliminar_victima_clock_m();
//             log_debug(logger,"Se elimino victima CACHE - Pagina %u por CLOCK-M", victima->nro_pagina);
//             cache->cantidad--;
//         }
//     } else {
//         log_error(logger,"La cache tiene mas paginas cargadas de las permitidas");
//     }
    
//     log_trace(logger,"Buscando contenido en memoria...");

//     char* nuevaPagina = traer_pagina_de_memoria(direccion_fisica, pid);

//     if(nuevaPagina == NULL){
//         log_error(logger,"No se pudo traer la nueva pagina a CACHE");
//         return -1;
//     }

//     victima->bit_modificado = 0;
//     victima->bit_uso = 1;
//     victima->contenido = nuevaPagina;
//     victima->nro_pagina = nro_pagina;
//     victima->pid = pid;
//     victima->tam_pagina = paginacion.tam_pagina;
//     victima->direccion_fisica = direccion_fisica;

//     cache->cantidad++;
    
//     log_info(logger,"PID: %u - Cache Add - Pagina: %u", pid, nro_pagina);
//     log_trace(logger,"El iterador esta en la entrada n° %d",cache->iterador_auxiliar);
//     return 1;
// }


// t_entrada_cache* cache_eliminar_victima_clock() {

//     t_entrada_cache* victima = primeraVueltaClock();
//     if (victima == NULL){
//         victima = segundaVueltaClock();
//         if (victima == NULL){
//             return  NULL;
//         }
//     }

//     if (fue_modificada(victima)){
//         log_debug(logger,"La victima fue modificada, actualizando memoria...");
//         actualizar_memoria(victima->pid,victima->contenido, victima->direccion_fisica);
//     }
//     else{
//         log_debug(logger,"La victima no fue modifica, no actualiza memoria");
//     }
//     if(victima->contenido != NULL){
//         free(victima->contenido);
//     }

//     return victima;
// }


// t_entrada_cache* cache_eliminar_victima_clock_m() {
//     t_entrada_cache* victima = primeraVueltaClockM();
//     if (victima == NULL){
//         victima = primeraVueltaClockM();
//         if (victima == NULL){
//             victima = terceraVueltaClockM();
//             if (victima == NULL){
//                 return NULL;
//             }
//         }
//     }

//     if (fue_modificada(victima)){
//         log_debug(logger,"La victima fue modificada, actualizando memoria...");
//         actualizar_memoria(victima->pid,victima->contenido, victima->direccion_fisica);
//     }
//     else{
//         log_debug(logger,"La victima no fue modifica, no actualiza memoria");
//     }
//     if(victima->contenido != NULL){
//         free(victima->contenido);
//     }

//     return victima;
// }


// bool fue_modificada (t_entrada_cache* victima){
//     if (victima->bit_modificado == 1){
//         return true;
//     }
//     return false;
// }

// void actualizar_memoria (uint32_t pid, char* contenido, uint32_t direccion_fisica) {
    
//     t_buffer *buffer_serializado = buffer_create();

//     log_trace(logger,"Contenido de la pagina: %s", contenido);
//     uint16_t tamanio_pagina= strlen(contenido);
//     log_trace(logger,"Tamaño de la pagina: %u", tamanio_pagina);

//     buffer_add(buffer_serializado, &pid, sizeof(uint32_t));
//     buffer_add(buffer_serializado, &direccion_fisica, sizeof(uint32_t));
//     buffer_add_string(buffer_serializado, contenido);

//     paquete_crear_y_enviar(sockets.memoria, HEADER_actualizar_pagina_completa, buffer_serializado);
//     buffer_destroy(buffer_serializado);

//     uint8_t headerConfirmacion;
//     stream_recv_header(sockets.memoria, &headerConfirmacion);
//     stream_recv_empty_buffer(sockets.memoria);

//     if (headerConfirmacion != HEADER_OK){
//         log_warning(logger,"No se pudo actualizar la pagina en memoria");
//         return;
//     }
//     log_debug(logger,"Pagina actualizada en memoria exitosamente");
// }

// char* traer_pagina_de_memoria (uint32_t direccion_fisica, uint32_t pid){

//     // Mandar el pedido de pagina
//     t_buffer *buffer_serializado = buffer_create();
//     buffer_add(buffer_serializado, &pid, sizeof(uint32_t));
//     buffer_add(buffer_serializado, &direccion_fisica, sizeof(uint32_t));
//     paquete_crear_y_enviar(sockets.memoria, HEADER_leer_pagina_completa, buffer_serializado);
//     buffer_destroy(buffer_serializado);

//     log_trace(logger,"Pedido de pagina completa para CACHE enviado");
//     log_trace(logger,"Frame: %u", direccion_fisica);
//     log_trace(logger,"PID: %u", pid);

//     // Esperar la respuesta
//     uint8_t header;
//     stream_recv_header(sockets.memoria,&header);

//     if(header == HEADER_OK){
    
//         t_buffer* buffer_respuesta = buffer_create();
//         stream_recv_buffer(sockets.memoria,buffer_respuesta);

//         char* datos = buffer_read_string(buffer_respuesta);
//         buffer_destroy(buffer_respuesta);

//         if (datos == NULL) {
//             log_error(logger, "Error al leer pagina de memoria");
//             return NULL;
//         }
        
//         char* buffer = malloc(paginacion.tam_pagina + 1);
//         memcpy(buffer, datos, paginacion.tam_pagina);
//         buffer[paginacion.tam_pagina] = '\0';

//         if(strlen(buffer)==0){

//             memset(buffer, ' ', paginacion.tam_pagina);
//             buffer[paginacion.tam_pagina] = '\0';
//             log_trace(logger,"Se trajo de memoria una pagina vacia con header_ok");
//         }

//         free(datos);
        
//         log_trace(logger,"Se trajo de memoria: %s", buffer);

//         return buffer;  
//     } 

//     else if(header == HEADER_pagina_vacia){
    
//         stream_recv_empty_buffer(sockets.memoria);
//         char* buffer_log = malloc(paginacion.tam_pagina +1);
//         memset(buffer_log, ' ', paginacion.tam_pagina);
//         buffer_log[paginacion.tam_pagina] = '\0';
        
//         log_trace(logger,"Se trajo de memoria una pagina vacia");

//         return buffer_log;
//     } 
    
//     log_error(logger,"Memoria no pudo responder la solicitud de lectura");
//     return NULL;
    
// }

// void cache_desalojar_proceso (uint32_t pid){

//     if(cpu_config->entradas_cache == 0){
//         return;
//     }
//     t_list_iterator* iterator = list_iterator_create(cache->entradas);

//     while(list_iterator_has_next(iterator)) {
//         t_entrada_cache* entrada = list_iterator_next(iterator);
        
//         if (fue_modificada(entrada)){
//             actualizar_memoria (entrada->pid, entrada->contenido, entrada->direccion_fisica);

//             log_info(logger, "PID: %d - Memory Update - Página: %d - Frame: %d", entrada->pid,
//              entrada->nro_pagina, entrada->direccion_fisica);
//         }
//         // destruye los elementos de la cache, no la cache
//         list_clean_and_destroy_elements(cache->entradas,(void(*)(void*))entrada_cache_destruir);
//     }
//     list_iterator_destroy(iterator);
//     log_info(logger, "Se eliminaron las entradas de la caché del proceso %d", pid);

// }

// char* cache_read(uint32_t nro_pagina, uint32_t desplazamiento, uint32_t size) {

//     if (size <= 0) {
//         log_error(logger, "Error en cache_read, tamanio < 0");
//         return NULL;
//     }

//     cache_actualizar_uso(nro_pagina);

//     t_list_iterator* iterator = list_iterator_create(cache->entradas);
//     char* datos_leidos = NULL;

//     while (list_iterator_has_next(iterator)) {
//         t_entrada_cache* entrada = list_iterator_next(iterator);
//         if (nro_pagina == entrada->nro_pagina) {
            
//             if (desplazamiento + size > entrada->tam_pagina) {
//                 log_error(logger, "Error en cache_read, excede el tamanio de pagina");
//                 break;
//             }
//             // Reservar memoria para la copia
//             datos_leidos = malloc(size + 1);  // +1 para '\0'
//             if (datos_leidos == NULL) {
//                 log_error(logger, "Error en cache_read, fallo en malloc");
//                 break;
//             }
//             memcpy(datos_leidos, entrada->contenido + desplazamiento, size);
//             datos_leidos[size] = '\0';
//             break;
//         }
//     }
//     list_iterator_destroy(iterator);
//     return datos_leidos;
// }


// void cache_write(uint32_t nro_pagina, uint32_t desplazamiento, char* datos){
    
//     cache_actualizar_modificado(nro_pagina);
//     cache_actualizar_uso(nro_pagina);
    
//     t_list_iterator* iterator = list_iterator_create(cache->entradas);

//     while(list_iterator_has_next(iterator)) {
//         t_entrada_cache* entrada = list_iterator_next(iterator);

//         if (nro_pagina == entrada->nro_pagina){    
//             insertar_string_en_posicion(entrada->contenido, desplazamiento, datos);
//         }
//     }
//     list_iterator_destroy(iterator);
// }


// // ======== Funciones auxiliares para algoritmoss ==========


// // ====== Primera Vuelta: busca U=0 M=0 y modifica U=0 ======
// t_entrada_cache* primeraVueltaClockM(){
    
//     t_list_iterator* primeraMediaVuelta = list_iterator_create(cache->entradas);
    
//     //Muevo el nuevo puntero hasta la posicion del auxiliar
//     while (list_iterator_has_next(primeraMediaVuelta) && list_iterator_index(primeraMediaVuelta)!= cache->iterador_auxiliar) {
//         list_iterator_next(primeraMediaVuelta);
//     }
    
//     while(list_iterator_has_next(primeraMediaVuelta)) {
//         t_entrada_cache* entrada = list_get(cache->entradas, list_iterator_index(primeraMediaVuelta));

//         if (entrada->bit_uso == 0 && entrada->bit_modificado == 0){ // encontre la victima
//             // muevo el puntero y devuelvo la entrada
//             list_iterator_next(primeraMediaVuelta);
//             cache->iterador_auxiliar = list_iterator_index(primeraMediaVuelta);
//             list_iterator_destroy(primeraMediaVuelta);
//             return entrada; 
//         }
//         // va modificando el bit de uso
//         cache_eliminar_uso(entrada->nro_pagina);
//         list_iterator_next(primeraMediaVuelta);
//     }
//     list_iterator_destroy(primeraMediaVuelta);

    
//     t_list_iterator* primeraVuelta = list_iterator_create(cache->entradas);

//     while(list_iterator_has_next(primeraVuelta)) {
//         t_entrada_cache* entrada = list_get(cache->entradas, list_iterator_index(primeraVuelta));
        
//         if (list_iterator_index(primeraVuelta) == cache->iterador_auxiliar){
//             list_iterator_destroy(primeraVuelta);
//             return NULL; // Empieza la segunda vuelta   
//         }
//         if (entrada->bit_uso == 0 &&  entrada->bit_modificado == 0){ // encontre la victima
//             // muevo el puntero y devuelvo la entrada
//             list_iterator_next(primeraVuelta);
//             cache->iterador_auxiliar = list_iterator_index(primeraVuelta);
//             list_iterator_destroy(primeraVuelta);
//             return entrada; 
//         }
//         // va modificando el bit de uso
//         cache_eliminar_uso(entrada->nro_pagina);
//         list_iterator_next(primeraVuelta);
//     }
//     list_iterator_destroy(primeraVuelta);


//     return NULL;
// }

// // ====== Segunda Vuelta: encuentra U=0 ======
// t_entrada_cache* terceraVueltaClockM(){

//     t_list_iterator* terceraMediaVuelta = list_iterator_create(cache->entradas);

//     //Muevo el nuevo puntero hasta la posicion del auxiliar
//     while (list_iterator_has_next(terceraMediaVuelta) && list_iterator_index(terceraMediaVuelta)!= cache->iterador_auxiliar) {
//         list_iterator_next(terceraMediaVuelta);
//     }

//     while(list_iterator_has_next(terceraMediaVuelta)) {
//         t_entrada_cache* entrada = list_get(cache->entradas, list_iterator_index(terceraMediaVuelta));
        
//         if (entrada->bit_uso == 0 && entrada->bit_modificado == 1){ // encontre la victima
//             // muevo el puntero y devuelvo la entrada
//             list_iterator_next(terceraMediaVuelta);
//             cache->iterador_auxiliar = list_iterator_index(terceraMediaVuelta);
//             list_iterator_destroy(terceraMediaVuelta);
//             return entrada; 
//         }
//         list_iterator_next(terceraMediaVuelta);
//     }
//     list_iterator_destroy(terceraMediaVuelta);


//     t_list_iterator* terceraVuelta = list_iterator_create(cache->entradas);

//     while(list_iterator_has_next(terceraVuelta)) {
//         t_entrada_cache* entrada = list_get(cache->entradas, list_iterator_index(terceraVuelta));
        
//         if (list_iterator_index(terceraVuelta) == cache->iterador_auxiliar){
//             list_iterator_destroy(terceraVuelta);
//             return NULL; // ERROR
//         }
//         if (entrada->bit_uso == 0 && entrada->bit_modificado == 1){ // encontre la victima
//             // muevo el puntero y devuelvo la entrada
//             list_iterator_next(terceraVuelta);
//             cache->iterador_auxiliar = list_iterator_index(terceraVuelta);
//             list_iterator_destroy(terceraVuelta);
//             return entrada; 
//         }
//         list_iterator_next(terceraVuelta);
//     }
//     list_iterator_destroy(terceraVuelta);

//     return NULL;
// }



// // ====== Primera Vuelta: busca U=0 y modifica U=0 ======
// t_entrada_cache* primeraVueltaClock(){
//     log_warning(logger,"Ejecutando primeravuelta de Clock");

//     t_list_iterator* primeraMediaVuelta = list_iterator_create(cache->entradas);
    
//     //Muevo el nuevo puntero hasta la posicion del auxiliar
//     while (list_iterator_has_next(primeraMediaVuelta) && list_iterator_index(primeraMediaVuelta)!= cache->iterador_auxiliar) {
//         list_iterator_next(primeraMediaVuelta);
//     }
    
//     while (list_iterator_has_next(primeraMediaVuelta)) {
//         t_entrada_cache* entrada = list_get(cache->entradas, list_iterator_index(primeraMediaVuelta));

//         if (entrada->bit_uso == 0){ // encontre la victima
//             // Muevo el puntero y devuelvo la entrada
//             list_iterator_next(primeraMediaVuelta);
//             cache->iterador_auxiliar = list_iterator_index(primeraMediaVuelta);
//             list_iterator_destroy(primeraMediaVuelta);
//             log_warning(logger,"1ra Media Vuelta: Pagina %u con U=0", entrada->nro_pagina);
//             return entrada; 
//         }
//         // Va modificando el bit de uso
//         cache_eliminar_uso(entrada->nro_pagina);
//         list_iterator_next(primeraMediaVuelta);
//     }
//     list_iterator_destroy(primeraMediaVuelta);

//     // Empieza la segunda mitad de la primera vuelta
//     t_list_iterator* primeraVuelta = list_iterator_create(cache->entradas);
    
//     // Hasta que llegue a la posicion del auxiliar
//     while(list_iterator_has_next(primeraVuelta)) {
//         t_entrada_cache* entrada = list_get(cache->entradas, list_iterator_index(primeraVuelta));
        
//         if (list_iterator_index(primeraVuelta) == cache->iterador_auxiliar){
//             list_iterator_destroy(primeraVuelta);
//             return NULL; // Empieza la segunda vuelta   
//         }
//         if (entrada->bit_uso == 0){ // Encontre la victima
//             // Muevo el puntero y devuelvo la entrada
//             list_iterator_next(primeraVuelta);
//             cache->iterador_auxiliar = list_iterator_index(primeraVuelta);
//             list_iterator_destroy(primeraVuelta);
//             log_warning(logger,"1ra Vuelta: Pagina %u con U=0", entrada->nro_pagina);
//             return entrada; 
//         }
//         // Va modificando el bit de uso
//         cache_eliminar_uso(entrada->nro_pagina);
//         list_iterator_next(primeraVuelta);
//     }
//     list_iterator_destroy(primeraVuelta);


//     return NULL;
// }


// // ====== Segunda Vuelta: encuentra U=0 ======
// t_entrada_cache* segundaVueltaClock(){

//     t_list_iterator* segundaMediaVuelta = list_iterator_create(cache->entradas);
    
//     //Muevo el nuevo puntero hasta la posicion del auxiliar
//     while (list_iterator_has_next(segundaMediaVuelta) && list_iterator_index(segundaMediaVuelta)!= cache->iterador_auxiliar) {
//         list_iterator_next(segundaMediaVuelta);
//     }

//     while(list_iterator_has_next(segundaMediaVuelta)) {
//         t_entrada_cache* entrada = list_get(cache->entradas, list_iterator_index(segundaMediaVuelta));
        
//         if (entrada->bit_uso == 0){ // Encontre la victima
//             // Muevo el puntero y devuelvo la entrada
//             list_iterator_next(segundaMediaVuelta);
//             cache->iterador_auxiliar =  list_iterator_index(segundaMediaVuelta);
//             list_iterator_destroy(segundaMediaVuelta);
//             log_warning(logger,"2da Media Vuelta: Pagina %u con U=0", entrada->nro_pagina);
//             return entrada; 
//         }
//         list_iterator_next(segundaMediaVuelta);
//     }
//     list_iterator_destroy(segundaMediaVuelta);


//     t_list_iterator* segundaVuelta = list_iterator_create(cache->entradas);

//     while(list_iterator_has_next(segundaVuelta)) {
//         t_entrada_cache* entrada = list_get(cache->entradas, list_iterator_index(segundaVuelta));
        
//         if (list_iterator_index(segundaVuelta) == cache->iterador_auxiliar){
//             return NULL; // Termina la segunda vuelta, hubo un error
//         }
//         if (entrada->bit_uso == 0){ // Encontre la victima
//             // Muevo el puntero y devuelvo la entrada
//             list_iterator_next(segundaVuelta);
//             cache->iterador_auxiliar = list_iterator_index(segundaVuelta);
//             list_iterator_destroy(segundaVuelta);
//             log_warning(logger,"2da Vuelta: Pagina %u con U=0", entrada->nro_pagina);
//             return entrada; 
//         }
//         list_iterator_next(segundaVuelta);
//     }
//     list_iterator_destroy(segundaVuelta);


//     return NULL;
// }

// void insertar_string_en_posicion(char* pagina, size_t posicion, char* contenido) {

//     // Validaciones
//     if (pagina == NULL || contenido == NULL) {
//         log_error(logger,"Argumentos invalidos para insertar_string");
//         return;
//     }

//     uint8_t longitud_pagina = strlen(pagina);
//     if(longitud_pagina != paginacion.tam_pagina){
//         log_warning(logger,"La pagina tiene tamaño %u", longitud_pagina);
//         return;
//     }
//     uint8_t longitud_contenido = strlen(contenido);

//     // Verificar que la posición + longitud no exceda la página
//     if (posicion + longitud_contenido > longitud_pagina) {
//         log_warning(logger,"El valor a escribir excede los limites de la pagina");
//         return;
//     }

//     // Copiar el contenido (pisando lo que había)
//     memcpy(pagina + posicion, contenido, longitud_contenido);


//     char* pagina_log = malloc(longitud_pagina + 1);
//     memcpy(pagina_log, pagina, longitud_pagina);
//     pagina_log[longitud_pagina] = '\0';

//     log_trace(logger,"Se escribio en CACHE la pagina: %s", pagina_log);

//     free(pagina_log);
// }


