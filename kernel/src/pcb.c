#include "pcb.h"

extern uint32_t proximo_pid; // El PID 0 es para el proceso inicial
extern pthread_mutex_t mutex_pid;

t_pcb* crear_pcb(uint32_t pid, const char* nombre_archivo_pseudocodigo, uint32_t tamanio){

    t_temporal* temp = temporal_create();
    t_pcb* pcb = malloc(sizeof(t_pcb));
    pcb->pid = pid;
    pcb->programCounter = 0;
    pcb->tamanio = tamanio;
    pthread_mutex_init(&pcb->mutex_pcb, NULL);
    pcb->archivo_pseudocodigo = strdup(nombre_archivo_pseudocodigo);
    pcb->estado = NEW;
    pcb->metricas_estado = dictionary_create();
    pcb->metricas_tiempo = dictionary_create();
    for (t_estado estado = NEW; estado <= SUSP_READY; estado++) {
        char* clave = estado_a_string(estado);
        uint32_t* contador_inicial = calloc(1, sizeof(uint32_t));
        dictionary_put(pcb->metricas_estado, clave, contador_inicial);
        uint64_t* tiempo_inicial = calloc(1, sizeof(uint64_t));
        dictionary_put(pcb->metricas_tiempo, clave, tiempo_inicial);
    }
    pcb->burst_estimado = config_kernel->estimacion_inicial; 
    
    pcb->burst_restante = 0;
    pcb->cpu_socket = -1;
    pcb->tiempo_inicio_estado = get_timestamp_ms();
    pcb->dispositivo_io = NULL;
    pcb->tiempo_bloqueo_io = 0;
    pcb->desalojo_en_curso = false;
    
    temporal_destroy(temp);
    return pcb;
}

void destruir_pcb(void* pcb_d){

    t_pcb* pcb = (t_pcb*)pcb_d;

    if (!pcb) return;
    pthread_mutex_destroy(&pcb->mutex_pcb);

    free(pcb->archivo_pseudocodigo);
    free(pcb->dispositivo_io);

    dictionary_destroy_and_destroy_elements(pcb->metricas_estado, free);
    dictionary_destroy_and_destroy_elements(pcb->metricas_tiempo, free);

    free(pcb);
}

t_pcb* buscar_pcb_por_pid(t_planificadores* planificador, int pid){
    t_pcb* resultado = NULL;

    pthread_mutex_lock(&planificador->mutex_execute);

    for (int i = 0; i < list_size(planificador->procesos_en_ejecucion); i++) {
        t_pcb* pcb = list_get(planificador->procesos_en_ejecucion, i);
        if (pcb->pid == pid) {
            resultado = pcb;
            break;
        }
    }

    pthread_mutex_unlock(&planificador->mutex_execute);
    return resultado;
}

t_pcb* buscar_pcb_en_lista(t_list* lista, int pid){
    if (!lista) return NULL;
    for (int i = 0; i < list_size(lista); i++) {
        t_pcb* pcb = list_get(lista, i);
        if (pcb->pid == pid) {
            return pcb;
        }
    }
    return NULL;
}
t_pcb* buscar_pcb_en_cola(t_queue* cola, int pid){
    if (!cola || queue_is_empty(cola)) return NULL;
    // Accedemos a la lista interna de la cola para una búsqueda de solo lectura.
    return buscar_pcb_en_lista(cola->elements, pid);
}

t_pcb* buscar_pcb_global(t_planificadores* planificador, t_io_manager* io_manager, int pid){
    t_pcb* pcb_encontrado = NULL;
    log_debug(logger, "Buscando pcb global en EXECUTE...");
    // Buscar en EXECUTE
    pthread_mutex_lock(&planificador->mutex_execute);
    pcb_encontrado = buscar_pcb_en_lista(planificador->procesos_en_ejecucion, pid);
    pthread_mutex_unlock(&planificador->mutex_execute);
    if (pcb_encontrado) return pcb_encontrado;

    log_debug(logger, "Buscando pcb global en READY...");
    // Buscar en READY
    pthread_mutex_lock(&planificador->mutex_ready);
    pcb_encontrado = buscar_pcb_en_cola(planificador->cola_ready, pid);
    pthread_mutex_unlock(&planificador->mutex_ready);
    if (pcb_encontrado) return pcb_encontrado;

    log_debug(logger, "Buscando pcb global en BLOCKED...");
    // Buscar en colas de BLOCKED 
    pthread_mutex_lock(&io_manager->mutex);
    t_list* todas_las_colas_io = dictionary_elements(io_manager->colas_de_espera);
    for (int i = 0; i < list_size(todas_las_colas_io); i++) {
        t_queue* cola_actual = list_get(todas_las_colas_io, i);
        pcb_encontrado = buscar_pcb_en_cola(cola_actual, pid);
        if (pcb_encontrado) {
            break; // Si lo encontramos, salimos del bucle
        }
    }
    list_destroy(todas_las_colas_io);
    
    if (pcb_encontrado) return pcb_encontrado;

    log_debug(logger, "Buscando pcb global en IO...");

    for (int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp = list_get(io_manager->dispositivos, i);
        pthread_mutex_lock(&disp->mutex);
        if (disp->pcb_actual != NULL && disp->pcb_actual->pid == pid) {
            pcb_encontrado = disp->pcb_actual;
        }
        pthread_mutex_unlock(&disp->mutex);
        if (pcb_encontrado) break;
    }
    pthread_mutex_unlock(&io_manager->mutex);
    if (pcb_encontrado) return pcb_encontrado;
    
    log_debug(logger, "Buscando pcb global en SUSPENDED...");
    // Buscar en colas de SUSPENDED
    pthread_mutex_lock(&planificador->mutex_susp);
    pcb_encontrado = buscar_pcb_en_cola(planificador->cola_susp_blocked, pid);
    if (!pcb_encontrado) {
        pcb_encontrado = buscar_pcb_en_cola(planificador->cola_susp_ready, pid);
    }
    pthread_mutex_unlock(&planificador->mutex_susp);
    if (pcb_encontrado) return pcb_encontrado;
    
    log_debug(logger, "Buscando pcb global en NEW...");
    // Buscar en NEW
    pthread_mutex_lock(&planificador->mutex_new);
    pcb_encontrado = buscar_pcb_en_cola(planificador->cola_new, pid);
    pthread_mutex_unlock(&planificador->mutex_new);
    if (pcb_encontrado) return pcb_encontrado;

    log_debug(logger, "Buscando pcb global en EXIT...");
    // Buscar en EXIT (útil por si se necesita justo antes de liberarlo)
    pthread_mutex_lock(&planificador->mutex_exit);
    pcb_encontrado = buscar_pcb_en_cola(planificador->cola_exit, pid);
    pthread_mutex_unlock(&planificador->mutex_exit);
    if (pcb_encontrado) return pcb_encontrado;

    // Si llega hasta acá, no está en ningún lado.
    //log_warning(logger, "No se pudo encontrar el PCB con PID: %d", pid);
    return NULL;
}

char* estado_a_string(t_estado estado) {
    static char* estados[] = {
        "NEW",
        "READY",
        "EXECUTE",
        "EXIT",
        "BLOCKED",
        "SUSP_BLOCKED",
        "SUSP_READY"
    };
    if (estado >= NEW && estado <= SUSP_READY) {
        return estados[estado];
    }
    //log_error(logger, "estado desconocido");
    return "DESCONOCIDO";
}

//funciones para actualizar metricas

void actualizar_metricas_pcb(t_pcb* pcb, t_estado nuevo_estado){
    
    uint64_t ahora = get_timestamp_ms();
    t_estado estado_anterior_log = pcb->estado;
    
    pthread_mutex_lock(&pcb->mutex_pcb);
    uint64_t tiempo_en_estado = ahora - pcb->tiempo_inicio_estado;
    char* clave_estado_anterior = estado_a_string(pcb->estado);
    
    //actualizar metricas de tiempo
    uint64_t* tiempo_acumulado = dictionary_get(pcb->metricas_tiempo, clave_estado_anterior);
    if(tiempo_acumulado == NULL) {
        tiempo_acumulado = malloc(sizeof(uint64_t));
        *tiempo_acumulado = 0;
        dictionary_put(pcb->metricas_tiempo, clave_estado_anterior, tiempo_acumulado);
    }
    *tiempo_acumulado += tiempo_en_estado;

    //actualizar metricas de estado
    char* clave_nuevo_estado = estado_a_string(nuevo_estado);
    uint32_t* contador = dictionary_get(pcb->metricas_estado, clave_nuevo_estado);
     if(contador == NULL) {
        contador = malloc(sizeof(uint32_t));
        *contador = 0;
        dictionary_put(pcb->metricas_estado, clave_nuevo_estado, contador);
    }
    (*contador)++;
    pcb->estado = nuevo_estado;
    pcb->tiempo_inicio_estado = ahora;
    
    pthread_mutex_unlock(&pcb->mutex_pcb);
    //log y actualizar estado
    log_info(logger, "## PID: %d - Cambio de estado: %s a %s", pcb->pid, estado_a_string(estado_anterior_log), estado_a_string(nuevo_estado));

}

void actualizar_metricas_pcb_unsafe(t_pcb* pcb, t_estado nuevo_estado){
    
    uint64_t ahora = get_timestamp_ms();
    t_estado estado_anterior_log = pcb->estado;
    
    uint64_t tiempo_en_estado = ahora - pcb->tiempo_inicio_estado;
    char* clave_estado_anterior = estado_a_string(pcb->estado);
    
    //actualizar metricas de tiempo
    uint64_t* tiempo_acumulado = dictionary_get(pcb->metricas_tiempo, clave_estado_anterior);
    if(tiempo_acumulado == NULL) {
        tiempo_acumulado = malloc(sizeof(uint64_t));
        *tiempo_acumulado = 0;
        dictionary_put(pcb->metricas_tiempo, clave_estado_anterior, tiempo_acumulado);
    }
    *tiempo_acumulado += tiempo_en_estado;

    //actualizar metricas de estado
    char* clave_nuevo_estado = estado_a_string(nuevo_estado);
    uint32_t* contador = dictionary_get(pcb->metricas_estado, clave_nuevo_estado);
     if(contador == NULL) {
        contador = malloc(sizeof(uint32_t));
        *contador = 0;
        dictionary_put(pcb->metricas_estado, clave_nuevo_estado, contador);
    }
    (*contador)++;
    pcb->estado = nuevo_estado;
    pcb->tiempo_inicio_estado = ahora;
    
    //log y actualizar estado
    log_info(logger, "## PID: %d - Cambio de estado: %s a %s", pcb->pid, estado_a_string(estado_anterior_log), estado_a_string(nuevo_estado));

}


void remover_pcb_de_cola(t_queue* cola, t_pcb* pcb_a_remover) {
    bool _es_el_pcb(void* elemento) {
        return (t_pcb*)elemento == pcb_a_remover;
    }
    list_remove_by_condition(cola->elements, _es_el_pcb);
}

uint32_t obtener_siguiente_pid() {
    pthread_mutex_lock(&mutex_pid);
    uint32_t pid_a_asignar = proximo_pid;
    proximo_pid++;
    pthread_mutex_unlock(&mutex_pid);
    return pid_a_asignar;
}