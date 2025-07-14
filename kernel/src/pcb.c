#include "pcb.h"

t_pcb* crear_pcb(uint32_t pid, const char* nombre_archivo_pseudocodigo, int tamanio){
    t_temporal* temp = temporal_create();
    t_pcb* pcb = malloc(sizeof(t_pcb));
    pcb->pid = pid;
    pcb->programCounter = 0;
    pcb->tamanio = tamanio;
    pcb->archivo_pseudocodigo = strdup(nombre_archivo_pseudocodigo);
    pcb->estado = NEW;
    pcb->metricas_estado = dictionary_create();
    pcb->metricas_tiempo = dictionary_create();
    for(t_estado estado = NEW; estado<=SUSP_READY; estado++){
        char* clave = estado_a_string(estado);
        dictionary_put(pcb->metricas_tiempo, clave, (void*)0);
        dictionary_put(pcb->metricas_estado, clave, (void*)0);
    }
    pcb->burst_estimado = config_kernel->estimacion_inicial; 
    
    pcb->burst_restante = 0;
    pcb->cpu_socket = -1;
    pcb->tiempo_inicio_estado = temporal_gettime(temp);
    pcb->dispositivo_io = NULL;
    pcb->confirmacion_memoria = false;
    pcb->manejo_memoria = false;

    log_info(logger, "PCB creado - PID: %d", pid);
    temporal_destroy(temp);
    return pcb;
}

t_pcb* destruir_pcb(t_pcb* pcb){
    free(pcb->archivo_pseudocodigo);
    free(pcb->dispositivo_io);
    dictionary_destroy_and_destroy_elements(pcb->metricas_estado, free);
    dictionary_destroy_and_destroy_elements(pcb->metricas_tiempo, free);
    free(pcb);
    return pcb;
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

char* estado_a_string(t_estado estado) {
    static char* estados[] = {
        "NEW",
        "READY",
        "EXECUTE",
        "EXIT",
        "BLOQUED",
        "SUSP_BLOQUED",
        "SUSP_READY"
    };
    return estados[estado];
}

//funciones para actualizar metricas

void actualizar_metricas_pcb(t_pcb* pcb, t_estado nuevo_estado){
    
    t_temporal* temp = temporal_create();
    uint64_t ahora = temporal_gettime(temp);
    uint64_t tiempo_en_estado = ahora - pcb->tiempo_inicio_estado;
    pthread_mutex_lock(&pcb->mutex_pcb);

    //actualizar metricas de tiempo
    char clave_tiempo[50];
    uint64_t* tiempo_acumulado = dictionary_get(pcb->metricas_tiempo, clave_tiempo);
    if(tiempo_acumulado == NULL) {
        tiempo_acumulado = malloc(sizeof(uint64_t));
        *tiempo_acumulado = 0;
        dictionary_put(pcb->metricas_tiempo, clave_tiempo, tiempo_acumulado);
    }
    *tiempo_acumulado += tiempo_en_estado;

    //actualizar metricas de estado
    char clave_contador[50];
    uint32_t* contador = dictionary_get(pcb->metricas_estado, clave_contador);
    if(contador == NULL) {
        contador = malloc(sizeof(uint32_t));
        *contador = 0;
        dictionary_put(pcb->metricas_estado, clave_contador, contador);
    }
    (*contador)++;

    //log y actualizar estado
    log_info(logger, "## PID: %d - Cambio de estado: %s a %s", pcb->pid, estado_a_string(pcb->estado), estado_a_string(nuevo_estado));
     pcb->estado = nuevo_estado;
     pcb->tiempo_inicio_estado = ahora;
     pthread_mutex_unlock(&pcb->mutex_pcb);
}
