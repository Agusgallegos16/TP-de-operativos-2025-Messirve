#include "planificador.h"

// incicializo los planificadores largo y corto plazo
t_planificadores *inicializar_planificadores(){
    t_planificadores *planificador = malloc(sizeof(t_planificadores));
    // Corto plazo
    planificador->cola_ready = queue_create();
    planificador->cpus_conectadas = list_create();
    planificador->procesos_en_ejecucion = list_create();
    pthread_mutex_init(&planificador->mutex_ready, NULL);
    pthread_mutex_init(&planificador->mutex_execute, NULL);
    pthread_mutex_init(&planificador->mutex_cpu, NULL);
    pthread_mutex_init(&mutex_pid, NULL);
    sem_init(&planificador->semaforo_ready, 0, 0);
    sem_init(&planificador->semaforo_cpu_disponible, 0, 0);
    sem_init(&planificador->sem_desalojo_completado, 0, 0);

    // Medio plazo
    planificador->cola_susp_ready = queue_create();
    planificador->cola_susp_blocked = queue_create();
    pthread_mutex_init(&planificador->mutex_susp, NULL);

    // Largo plazo
    planificador->cola_new = queue_create();
    planificador->cola_exit = queue_create();
    pthread_mutex_init(&planificador->mutex_new, NULL);
    pthread_mutex_init(&planificador->mutex_exit, NULL);
    sem_init(&planificador->semaforo_new, 0, 0);
    sem_init(&planificador->sem_largo_plazo, 0, 0);

    return planificador;
}

void lanzar_hilos_planificador(t_planificadores* planificador, t_io_manager* io_manager){
    //corto plazo
    pthread_t* hilo_corto_plazo = malloc(sizeof(pthread_t));
    pthread_create(hilo_corto_plazo, NULL, hilo_planificador_corto_plazo, planificador);
    
    pthread_mutex_lock(&g_mutex_lista_hilos);
    list_add(g_lista_hilos, hilo_corto_plazo);
    pthread_mutex_unlock(&g_mutex_lista_hilos);
    log_debug(logger, "Creado hilo 'Corto Plazo' con ID Ptr: %p", hilo_corto_plazo);

    //medio plazo
    pthread_t* hilo_mediano_plazo = malloc(sizeof(pthread_t));
    pthread_create(hilo_mediano_plazo, NULL, hilo_planificador_mediano_plazo, io_manager);
    
    pthread_mutex_lock(&g_mutex_lista_hilos);
    list_add(g_lista_hilos, hilo_mediano_plazo);
    pthread_mutex_unlock(&g_mutex_lista_hilos);
    log_debug(logger, "Creado hilo 'Medio Plazo' con ID Ptr: %p", hilo_mediano_plazo);
    
    //largo plazo
    pthread_t* hilo_largo_plazo = malloc(sizeof(pthread_t));
    pthread_create(hilo_largo_plazo, NULL, hilo_planificador_largo_plazo, planificador);
    
    pthread_mutex_lock(&g_mutex_lista_hilos);
    list_add(g_lista_hilos, hilo_largo_plazo);
    pthread_mutex_unlock(&g_mutex_lista_hilos);
    log_debug(logger, "Creado hilo 'Largo Plazo' con ID Ptr: %p", hilo_largo_plazo);
    
    pthread_t hilo_enter;
    pthread_create(&hilo_enter, NULL, esperar_enter_largo_plazo, planificador);
    pthread_detach(hilo_enter);

}

void liberar_planificadores(t_planificadores* planificador) {
    if (!planificador) return;

    // --- FASE 1: Recolectar Punteros ÚNICOS a todos los PCBs ---
    t_list* todos_los_pcbs = list_create();
    
    // Función auxiliar para agregar un PCB a la lista maestra solo si no existe ya.
    void _agregar_pcb_si_no_existe(t_list* lista_maestra, void* pcb) {
        if (pcb == NULL) return;
        bool _es_el_mismo_pcb(void* pcb_en_lista) {
            return pcb_en_lista == pcb;
        }
        if (!list_any_satisfy(lista_maestra, _es_el_mismo_pcb)) {
            list_add(lista_maestra, pcb);
        }
    }

    // Recorremos manualmente cada lista/cola y recolectamos los PCBs.
    for (int i = 0; i < list_size(planificador->cola_new->elements); i++) {
        _agregar_pcb_si_no_existe(todos_los_pcbs, list_get(planificador->cola_new->elements, i));
    }
    for (int i = 0; i < list_size(planificador->cola_ready->elements); i++) {
        _agregar_pcb_si_no_existe(todos_los_pcbs, list_get(planificador->cola_ready->elements, i));
    }
    for (int i = 0; i < list_size(planificador->cola_susp_ready->elements); i++) {
        _agregar_pcb_si_no_existe(todos_los_pcbs, list_get(planificador->cola_susp_ready->elements, i));
    }
    for (int i = 0; i < list_size(planificador->cola_susp_blocked->elements); i++) {
        _agregar_pcb_si_no_existe(todos_los_pcbs, list_get(planificador->cola_susp_blocked->elements, i));
    }
    for (int i = 0; i < list_size(planificador->cola_exit->elements); i++) {
        _agregar_pcb_si_no_existe(todos_los_pcbs, list_get(planificador->cola_exit->elements, i));
    }
    for (int i = 0; i < list_size(planificador->procesos_en_ejecucion); i++) {
        _agregar_pcb_si_no_existe(todos_los_pcbs, list_get(planificador->procesos_en_ejecucion, i));
    }

    // --- FASE 2: Destrucción Segura ---
    log_debug(logger, "Finalizando %d procesos que quedaron en el sistema...", list_size(todos_los_pcbs));
    list_destroy_and_destroy_elements(todos_los_pcbs, (void*)destruir_pcb);

    // --- FASE 3: Liberar Estructuras Vacías ---
    queue_destroy(planificador->cola_new);
    queue_destroy(planificador->cola_ready);
    queue_destroy(planificador->cola_susp_ready);
    queue_destroy(planificador->cola_susp_blocked);
    queue_destroy(planificador->cola_exit);
    list_destroy(planificador->procesos_en_ejecucion);

    // El resto de la limpieza...
    list_destroy_and_destroy_elements(planificador->cpus_conectadas, (void*)destruir_cpu_conectada);

    pthread_mutex_destroy(&planificador->mutex_ready); 
    pthread_mutex_destroy(&planificador->mutex_execute);
    pthread_mutex_destroy(&planificador->mutex_cpu);
    pthread_mutex_destroy(&planificador->mutex_susp);
    pthread_mutex_destroy(&planificador->mutex_new);
    pthread_mutex_destroy(&planificador->mutex_exit);
    pthread_mutex_destroy(&mutex_pid);

    sem_destroy(&planificador->semaforo_ready);
    sem_destroy(&planificador->semaforo_new);
    sem_destroy(&planificador->sem_largo_plazo);
    sem_destroy(&planificador->semaforo_cpu_disponible);
    sem_destroy(&planificador->sem_desalojo_completado);

    free(planificador);
    log_debug(logger, "planificadores liberados");
}

// planificador corto plazo

void mover_a_ready(t_planificadores *planificador, t_pcb *pcb)
{ // funcion para agregar procesos a ready
    if (pcb == NULL || planificador == NULL){
        log_error(logger, "Error al enviar PID a READY");
        return;
    }
    if (pcb->burst_restante == 0){
        pcb->burst_restante = pcb->burst_estimado;
    }
    char *algoritmo = config_kernel->algoritmo_corto_plazo;
    actualizar_metricas_pcb(pcb, READY);
    pthread_mutex_lock(&planificador->mutex_ready);
    // Algoritmo FIFO
    if (strcmp(algoritmo, "FIFO") == 0){
        queue_push(planificador->cola_ready, pcb);
    }
    // Algoritmo SJF/SRT
    else if(strcmp(algoritmo, "SJF") == 0 || strcmp(algoritmo, "SRT") == 0){
        insertar_ordenado_srt_o_sfj(planificador, pcb);
    }   
    pthread_mutex_unlock(&planificador->mutex_ready);
    sem_post(&planificador->semaforo_ready);
}

void mover_a_bloqued(t_planificadores *planificador, t_pcb *pcb){
    if (pcb == NULL || planificador == NULL){
        log_error(logger, "Intento de bloquear proceso inválido");
        return;
    }
    // Cambia de estado y registra
    int estado_anterior = pcb->estado;
    int socket_cpu_a_liberar = pcb->cpu_socket;

    actualizar_metricas_pcb(pcb, BLOCKED);

    // si el proceso estaba en execute lo quita de la lista
    if (estado_anterior == EXECUTE){
        pthread_mutex_lock(&planificador->mutex_execute);
        list_remove_element(planificador->procesos_en_ejecucion, pcb);
        pthread_mutex_unlock(&planificador->mutex_execute);
    // Liberar CPU
        if (socket_cpu_a_liberar != -1){
            liberar_cpu(planificador, pcb->cpu_socket);
            pcb->cpu_socket = -1;
        }
    }
    log_debug(logger, "PID %d bloqueado correctamente", pcb->pid);
}

void* hilo_planificador_corto_plazo(void* arg) {
    t_planificadores* planificador = (t_planificadores*)arg;
    while (!g_shutdown_flag) {
        // 1. Espera a que haya un PROCESO disponible
        pthread_mutex_lock(&planificador->mutex_ready);
        if(queue_is_empty(planificador->cola_ready)){
            log_debug(logger, "cola ready vacia");
        }
        pthread_mutex_unlock(&planificador->mutex_ready);
        sem_wait(&planificador->semaforo_ready);
        if (g_shutdown_flag) break;
        log_debug(logger, "esperando cpus disponbles...");
        // 2. Espera a que haya una CPU disponible
        sem_wait(&planificador->semaforo_cpu_disponible);
        if (g_shutdown_flag) break;
        
        // 3. Si llegamos aquí, sabemos que tenemos AMBOS. Los asignamos de forma atómica.
        pthread_mutex_lock(&planificador->mutex_ready);
        pthread_mutex_lock(&planificador->mutex_cpu);
        
        t_pcb* pcb = queue_pop(planificador->cola_ready);
        t_cpu_conectada* cpu = obtener_cpu_disponible(planificador);
        
        if (pcb && cpu) {
            cpu->disponible = false;
            pcb->cpu_socket = cpu->socket_dispatch;
        } else {
            if (pcb) queue_push(planificador->cola_ready, pcb);
            if (pcb) sem_post(&planificador->semaforo_ready);
            if (cpu) sem_post(&planificador->semaforo_cpu_disponible);
        }
        
        pthread_mutex_unlock(&planificador->mutex_cpu);
        pthread_mutex_unlock(&planificador->mutex_ready);
        
        // 4. Despachamos
        if (pcb && cpu) {
            actualizar_metricas_pcb(pcb, EXECUTE);
            
            pthread_mutex_lock(&planificador->mutex_execute);
            list_add(planificador->procesos_en_ejecucion, pcb);
            pthread_mutex_unlock(&planificador->mutex_execute);
            
            enviar_a_cpu(planificador, cpu, pcb);
        }
    
    }
    log_debug(logger, "Hilo de Corto Plazo finalizado.");
    return NULL;
}

// Algoritmo srt y sjf

void insertar_ordenado_srt_o_sfj(t_planificadores *planificador, t_pcb *pcb){
    // Lista temporal para ordenar
    t_list* lista_temporal = list_create();
    while (!queue_is_empty(planificador->cola_ready)) {
        list_add(lista_temporal, queue_pop(planificador->cola_ready));
    }
    list_add(lista_temporal, pcb);
    list_sort(lista_temporal, &comparador_sjf);
    for (int i = 0; i < list_size(lista_temporal); i++) {
        t_pcb* pcb_ordenado = list_get(lista_temporal, i);
        queue_push(planificador->cola_ready, pcb_ordenado);
    }
    list_destroy(lista_temporal);
}

bool comparador_sjf(void* pcb1_void, void* pcb2_void){
    t_pcb* pcb1 = (t_pcb*)pcb1_void;
    t_pcb* pcb2 = (t_pcb*)pcb2_void;
    return pcb1->burst_restante <= pcb2->burst_restante;
}

void actualizar_burst_estimado(t_pcb* pcb, uint32_t tiempo_real_ejecutado, bool fue_desalojado){
    float alpha = config_kernel->alfa;
    if (fue_desalojado) {
        pcb->burst_restante -= tiempo_real_ejecutado;
        log_info(logger, "## PID: %d - Desalojado. Ráfaga restante: %.2f ms", pcb->pid, pcb->burst_restante);
    } else {
        pcb->burst_estimado = (alpha * tiempo_real_ejecutado) + ((1 - alpha) * pcb->burst_estimado);
        pcb->burst_restante = 0;
        log_info(logger, "## PID: %d - Ráfaga finalizada. Nueva estimación: %.2f ms", pcb->pid, pcb->burst_estimado);
    }
}

void verificar_desalojo(t_planificadores* planificador) {
    // Tomamos los locks en el orden correcto para evitar otros deadlocks.
    pthread_mutex_lock(&planificador->mutex_execute);
    pthread_mutex_lock(&planificador->mutex_ready);

    if (queue_is_empty(planificador->cola_ready) || list_is_empty(planificador->procesos_en_ejecucion)) {
        pthread_mutex_unlock(&planificador->mutex_ready);
        pthread_mutex_unlock(&planificador->mutex_execute);
        return;
    }

    t_pcb* mas_corto_en_ready = (t_pcb*)queue_peek(planificador->cola_ready);
    t_pcb* candidato_a_desalojar = NULL;
    
    for (int i = 0; i < list_size(planificador->procesos_en_ejecucion); i++) {
        t_pcb* en_exec = list_get(planificador->procesos_en_ejecucion, i);
        if (candidato_a_desalojar == NULL || en_exec->burst_restante > candidato_a_desalojar->burst_restante) {
            candidato_a_desalojar = en_exec;
        }
    }

    bool desalojo_necesario = false;
    if (candidato_a_desalojar != NULL && mas_corto_en_ready->burst_restante < candidato_a_desalojar->burst_restante) {
        log_debug(logger, "## PID: %d (%.2f ms) desaloja a PID: %d (%.2f ms)",
                  mas_corto_en_ready->pid, mas_corto_en_ready->burst_restante,
                  candidato_a_desalojar->pid, candidato_a_desalojar->burst_restante);
        
        enviar_interrupcion(planificador, candidato_a_desalojar);
        desalojo_necesario = true;
    }

    // --- CORRECCIÓN CLAVE ---
    // 1. Liberamos los mutex ANTES de la espera potencial.
    pthread_mutex_unlock(&planificador->mutex_ready);
    pthread_mutex_unlock(&planificador->mutex_execute);

    // 2. Si enviamos una interrupción, ahora esperamos de forma segura, sin tener locks tomados.
    if (desalojo_necesario) {
        sem_wait(&planificador->sem_desalojo_completado);
    }
}


// planificador medio plazo

void *hilo_planificador_mediano_plazo(void *arg){
    t_io_manager *io_manager = (t_io_manager *)arg;
    t_planificadores *planificador = io_manager->planificador;
    while (!g_shutdown_flag)
    {
        verificar_procesos_blocked(io_manager, planificador);

        cargar_procesos_susp_ready(planificador);

        sleep(1);
    }
    log_debug(logger, "Hilo de Mediano Plazo finalizado.");
    return NULL;
}

void verificar_procesos_blocked(t_io_manager *io_manager, t_planificadores *planificador){
    
    // verificar procesos blocked para suspender
    t_list* pcb_a_suspender = list_create();
    
    pthread_mutex_lock(&io_manager->mutex);
    uint64_t ahora_ms = get_timestamp_ms();

    for (int i = 0; i < list_size(io_manager->dispositivos); i++) {
        t_dispositivo_io* disp = list_get(io_manager->dispositivos, i);
        
        if (!disp->disponible && disp->pcb_actual != NULL) {
            t_pcb* pcb_en_io = disp->pcb_actual;
        
            pthread_mutex_lock(&pcb_en_io->mutex_pcb);
            t_estado estado_actual = pcb_en_io->estado;
            uint64_t inicio_bloqueo = pcb_en_io->tiempo_inicio_estado;
            pthread_mutex_unlock(&pcb_en_io->mutex_pcb);

            // Solo consideramos suspender un proceso si su estado actual es BLOCKED.
            // Si ya está en SUSP_BLOCKED, lo ignoramos.
            if (estado_actual == BLOCKED) {
                uint64_t tiempo_en_blocked = ahora_ms - inicio_bloqueo;
                if (tiempo_en_blocked >= config_kernel->tiempo_suspension) {
                    list_add(pcb_a_suspender, pcb_en_io);
                }
            }
        } 
    }
    t_list* lista_de_colas = dictionary_elements(io_manager->colas_de_espera);
    for (int i = 0; i < list_size(lista_de_colas); i++) {
        t_queue* cola_actual = list_get(lista_de_colas, i);
        
        for (int j = 0; j < list_size(cola_actual->elements); j++) {
            t_pcb* pcb_en_cola = list_get(cola_actual->elements, j);
            
            pthread_mutex_lock(&pcb_en_cola->mutex_pcb);
            t_estado estado_actual = pcb_en_cola->estado;
            uint64_t inicio_bloqueo = pcb_en_cola->tiempo_inicio_estado;
            pthread_mutex_unlock(&pcb_en_cola->mutex_pcb);

            if (estado_actual == BLOCKED) {
                uint64_t tiempo_en_blocked = ahora_ms - inicio_bloqueo;
                if (tiempo_en_blocked >= config_kernel->tiempo_suspension) {
                    // Evitamos agregar un proceso que ya identificamos en la PARTE A
                    bool _es_el_mismo(void* p) { return p == pcb_en_cola; }
                    if (!list_any_satisfy(pcb_a_suspender, _es_el_mismo)) {
                        list_add(pcb_a_suspender, pcb_en_cola);
                    }
                }
            }
        }
    }
    list_destroy(lista_de_colas);
    pthread_mutex_unlock(&io_manager->mutex);
    
    if (!list_is_empty(pcb_a_suspender)){
        log_debug(logger, "Se encontraron %d procesos para suspender.", list_size(pcb_a_suspender));
        
        for(int i = 0; i < list_size(pcb_a_suspender); i++) {
            t_pcb* pcb = list_get(pcb_a_suspender, i);
            suspender_proceso(planificador, pcb, io_manager);
        }
    }
    list_destroy(pcb_a_suspender);
}

void suspender_proceso(t_planificadores *planificador, t_pcb *pcb, t_io_manager* io_manager){
    
    pthread_mutex_lock(&io_manager->mutex);

    if (pcb->estado != BLOCKED) {
        pthread_mutex_unlock(&io_manager->mutex);
        log_warning(logger, "Se intentó suspender el PID %d, pero ya no estaba en BLOCKED.", pcb->pid);
        return;
    }

    pthread_mutex_unlock(&io_manager->mutex);
    
    // mover a cola susp
    actualizar_metricas_pcb(pcb, SUSP_BLOCKED);
    pthread_mutex_lock(&planificador->mutex_susp);
    queue_push(planificador->cola_susp_blocked, pcb);
    pthread_mutex_unlock(&planificador->mutex_susp);
    
    // Swap out
    log_debug(logger, "## PID: %d - Iniciando suspensión. Enviando SWAP_OUT a Memoria.", pcb->pid);
    
    t_buffer* buffer_peticion = buffer_create();
    buffer_add(buffer_peticion, &pcb->pid, sizeof(uint32_t));

    uint8_t header_respuesta;
    t_buffer* buffer_respuesta = realizar_transaccion_con_memoria(HEADER_swap_out, buffer_peticion, &header_respuesta);

    if (buffer_respuesta != NULL && header_respuesta == HEADER_swap_out_exitoso) {
        log_info(logger, "## PID: %d - Memoria confirmó SWAP_OUT. Proceso suspendido.", pcb->pid);
        buffer_destroy(buffer_respuesta);
    } else {
        log_error(logger, "## PID: %d - Memoria falló al realizar SWAP_OUT.", pcb->pid);
        if (buffer_respuesta) buffer_destroy(buffer_respuesta);
    }
}


void cargar_procesos_susp_ready(t_planificadores *planificador){
    pthread_mutex_lock(&planificador->mutex_susp);

    while(!queue_is_empty(planificador->cola_susp_ready)){

        t_pcb *pcb = queue_peek(planificador->cola_susp_ready);
        t_buffer* buffer_peticion_swap = buffer_create();
        buffer_add(buffer_peticion_swap, &pcb->pid, sizeof(uint32_t));

        uint8_t header_respuesta_swap;
        t_buffer* buffer_respuesta_swap = realizar_transaccion_con_memoria(HEADER_swap_in, buffer_peticion_swap, &header_respuesta_swap);

        if (buffer_respuesta_swap != NULL && header_respuesta_swap == HEADER_swap_in_exitoso){
            log_info(logger, "## PID: %d - Memoria confirmó SWAP_IN.", pcb->pid);
            
            // Si ambos pasos fueron exitosos, lo movemos a READY.
            pcb = queue_pop(planificador->cola_susp_ready);
            mover_a_ready(planificador, pcb);
            if (strcmp(config_kernel->algoritmo_corto_plazo, "SRT") == 0) {
                verificar_desalojo(planificador);
            }
            log_debug(logger, "## PID: %d - Proceso des-suspendido y movido a READY.", pcb->pid);

            buffer_destroy(buffer_respuesta_swap);
        }else{
            log_error(logger, "## PID: %d - Memoria falló al realizar SWAP_IN.", pcb->pid);
            if (buffer_respuesta_swap != NULL){
                buffer_destroy(buffer_respuesta_swap);
                }
            break;
            }
        }
    pthread_mutex_unlock(&planificador->mutex_susp);
}

// planificador largo plazo

void* hilo_planificador_largo_plazo(void* arg) {
    t_planificadores* planificador = (t_planificadores*)arg;
    
    log_info(logger, "Planificador de largo plazo esperando ENTER...");
    sem_wait(&planificador->sem_largo_plazo);
    log_info(logger, "Planificador de largo plazo INICIADO.");

    while (!g_shutdown_flag) {
        // 1. Esperamos a que nos avisen que hay trabajo (llega un proceso nuevo o se libera memoria)
        sem_wait(&planificador->semaforo_new);
        if (g_shutdown_flag) break; 
        // 2. Verificamos la cola de mayor prioridad (SUSP_READY)
        pthread_mutex_lock(&planificador->mutex_susp);
        if (!queue_is_empty(planificador->cola_susp_ready)) {
            pthread_mutex_unlock(&planificador->mutex_susp);
            sem_post(&planificador->semaforo_new);
            sleep(1); 
            continue;
        }
        pthread_mutex_unlock(&planificador->mutex_susp);
        // 3. Procesamos la cola NEW.
        pthread_mutex_lock(&planificador->mutex_new);
        if (queue_is_empty(planificador->cola_new)) {
            pthread_mutex_unlock(&planificador->mutex_new);
            continue;
        }
        // Si es PMCP, ordenamos la cola antes de decidir
        if (strcmp(config_kernel->algoritmo_ingreso_a_ready, "PMCP") == 0) {
            ordenar_cola_new_PMCP(planificador);
        }
        t_pcb* pcb_a_evaluar = queue_peek(planificador->cola_new);
        pthread_mutex_unlock(&planificador->mutex_new);
        // 4. Intentamos admitir el proceso
        
        if (solicitar_espacio_a_memoria(pcb_a_evaluar)) {  // mutex?
            pthread_mutex_lock(&planificador->mutex_new);
            t_pcb* pcb_admitido = queue_pop(planificador->cola_new);
            pthread_mutex_unlock(&planificador->mutex_new);
            
            mover_a_ready(planificador, pcb_admitido);
            if (strcmp(config_kernel->algoritmo_corto_plazo, "SRT") == 0){
                verificar_desalojo(planificador);
                }

            sem_post(&planificador->semaforo_new);

        } else {
            log_warning(logger, "Memoria sin espacio para PID %d. Queda en NEW a la espera de que se libere memoria.", pcb_a_evaluar->pid);
        }
    }
    log_debug(logger, "Hilo de Largo Plazo finalizado.");
    return NULL;
}

void mover_a_new(t_planificadores *planificador, t_pcb *pcb)
{
    if (pcb == NULL || planificador == NULL)
        return;
    
    pthread_mutex_lock(&planificador->mutex_new);
    queue_push(planificador->cola_new, pcb);
    pthread_mutex_unlock(&planificador->mutex_new);
    char* clave_new = estado_a_string(NEW);
    uint32_t* contador = dictionary_get(pcb->metricas_estado, clave_new);
    if(contador) {
        (*contador)++;
    }
    sem_post(&planificador->semaforo_new);
    log_info(logger, "## PID: %d - Se crea el proceso, Estado: New", pcb->pid);
}

void mover_a_exit(t_planificadores *planificador, t_pcb *pcb){
    if (pcb == NULL || planificador == NULL){
        log_error(logger, "## PID: %d - Parametros invalidos en exit", pcb->pid);
    }

    // Encolar para liberación
    pthread_mutex_lock(&planificador->mutex_exit);
    queue_push(planificador->cola_exit, pcb);
    pthread_mutex_unlock(&planificador->mutex_exit);
    
    actualizar_metricas_pcb(pcb, EXIT);
    
    log_info(logger, "## PID: %d finalizado (EXIT)", pcb->pid);
}

// algoritmo PMCP
bool comparar_proceso_por_tamanio(void *a, void *b)
{
    t_pcb *pcb1 = (t_pcb *)a;
    t_pcb *pcb2 = (t_pcb *)b;
    return pcb1->tamanio < pcb2->tamanio;
}

void ordenar_cola_new_PMCP(t_planificadores *planificador){
    t_list *temp = list_create();
    while (!queue_is_empty(planificador->cola_new))
    {
        t_pcb *pcb = queue_pop(planificador->cola_new);
        if (pcb != NULL)
        {
            list_add(temp, pcb);
        }
    }
    list_sort(temp, comparar_proceso_por_tamanio);
    for (int i = 0; i < list_size(temp); i++)
    {
        t_pcb *pcb = list_get(temp, i);
        queue_push(planificador->cola_new, pcb);
    }
    list_destroy(temp);
}

void *esperar_enter_largo_plazo(void *arg){
    t_planificadores *planificador = (t_planificadores *)arg;
    getchar();
    sem_post(&planificador->sem_largo_plazo);
    return NULL;
}

t_io_manager* iniciar_io_manager(t_planificadores* planificador){
    t_io_manager* io_manager = malloc(sizeof(t_io_manager));
    io_manager->dispositivos = list_create();
    io_manager->colas_de_espera = dictionary_create();
    pthread_mutex_init(&io_manager->mutex, NULL);
    io_manager->planificador = planificador;
    return io_manager;
}

void liberar_io_manager(t_io_manager* io_manager) {
    if (!io_manager) return;
    // Liberar la lista de dispositivos
    list_destroy_and_destroy_elements(io_manager->dispositivos, destruir_dispositivo_io);
    dictionary_destroy_and_destroy_elements(io_manager->colas_de_espera, queue_destroy_with_pcbs);
    // Destruir el mutex
    pthread_mutex_destroy(&io_manager->mutex);
    // Liberar la estructura completa
    free(io_manager);
    log_debug(logger, "io manager liberada");
}
