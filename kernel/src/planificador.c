#include "planificador.h"

// incicializo los planificadores largo y corto plazo
t_planificadores *inicializar_planificadores(){
    t_planificadores *planificador = malloc(sizeof(t_planificadores));
    // Corto plazo
    planificador->cola_ready = queue_create();
    planificador->cpus_conectadas = list_create();
    planificador->dispositivos = list_create();
    planificador->procesos_en_ejecucion = list_create();
    pthread_mutex_init(&planificador->mutex_ready, NULL);
    pthread_mutex_init(&planificador->mutex_execute, NULL);
    pthread_mutex_init(&planificador->mutex_cpu, NULL);
    sem_init(&planificador->semaforo_ready, 0, 0);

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
    pthread_t hilo_corto_plazo;
    pthread_create(&hilo_corto_plazo, NULL, hilo_planificador_corto_plazo, planificador);
    pthread_detach(hilo_corto_plazo);
    //medio plazo
    pthread_t hilo_mediano_plazo;
    pthread_create(&hilo_mediano_plazo, NULL, hilo_planificador_mediano_plazo, io_manager);
    pthread_detach(hilo_mediano_plazo);
    //largo plazo
    pthread_t hilo_largo_plazo;
    pthread_create(&hilo_largo_plazo, NULL, hilo_planificador_largo_plazo, planificador);
    pthread_detach(hilo_largo_plazo);

    pthread_t hilo_enter;
    pthread_create(&hilo_enter, NULL, esperar_enter_largo_plazo, planificador);
    pthread_detach(hilo_enter);
}

void liberar_planificadores(t_planificadores* planificador) {
    if (!planificador) return;
    // Colas y listas
    queue_destroy_and_destroy_elements(planificador->cola_ready, free);
    queue_destroy_and_destroy_elements(planificador->cola_susp_ready, free);
    queue_destroy_and_destroy_elements(planificador->cola_susp_blocked, free);
    queue_destroy_and_destroy_elements(planificador->cola_new, free);
    queue_destroy_and_destroy_elements(planificador->cola_exit, free);

    list_destroy_and_destroy_elements(planificador->cpus_conectadas, free);
    list_destroy_and_destroy_elements(planificador->dispositivos, free);
    list_destroy_and_destroy_elements(planificador->procesos_en_ejecucion, free);
    // Mutexes
    pthread_mutex_destroy(&planificador->mutex_ready);
    pthread_mutex_destroy(&planificador->mutex_execute);
    pthread_mutex_destroy(&planificador->mutex_cpu);
    pthread_mutex_destroy(&planificador->mutex_susp);
    pthread_mutex_destroy(&planificador->mutex_new);
    pthread_mutex_destroy(&planificador->mutex_exit);
    // Semáforos
    sem_destroy(&planificador->semaforo_ready);
    sem_destroy(&planificador->semaforo_new);
    sem_destroy(&planificador->sem_largo_plazo);

    free(planificador);
}

// planificador corto plazo

void mover_a_ready(t_planificadores *planificador, t_pcb *pcb)
{ // funcion para agregar procesos a ready
    if (pcb == NULL || planificador == NULL)
    {
        log_error(logger, "Error al enviar PID a READY");
        return;
    }
    if (pcb->burst_estimado == 0)
    {
        pcb->burst_estimado = config_kernel->estimacion_inicial;
        pcb->burst_restante = 0;
    }
    char *algoritmo = config_kernel->algoritmo_corto_plazo;
    actualizar_metricas_pcb(pcb, READY);
    pthread_mutex_lock(&planificador->mutex_ready);
    // Algoritmo FIFO
    if (strcmp(algoritmo, "FIFO") == 0)
    {
        queue_push(planificador->cola_ready, pcb);
    }
    // Algoritmo SJF/SRT
    else if (strcmp(algoritmo, "SJF") == 0 || strcmp(algoritmo, "SRT") == 0)
    {
        insertar_ordenado_srt_o_sfj(planificador, pcb);
    }
    else
    {
        log_error(logger, "algoritmo de planificacion no reconocido: %s", algoritmo);
    }
    pthread_mutex_unlock(&planificador->mutex_ready);
    sem_post(&planificador->semaforo_ready);
}

void mover_a_bloqued(t_planificadores *planificador, t_pcb *pcb, char *nombre_dispositivo)
{
    if (pcb == NULL || nombre_dispositivo == NULL || planificador == NULL)
    {
        log_error(logger, "Intento de bloquear proceso inválido");
        return;
    }
    // busca el dispositivo
    t_dispositivo_io *dispositivo = NULL;
    pthread_mutex_lock(&dispositivo->mutex);
    for (int i = 0; i < list_size(planificador->dispositivos); i++)
    {
        t_dispositivo_io *disp = list_get(planificador->dispositivos, i);
        if (strcmp(disp->nombre, nombre_dispositivo) == 0)
        {
            dispositivo = disp;
            break;
        }
    }
    if (dispositivo == NULL)
    {
        pthread_mutex_unlock(&dispositivo->mutex);
        log_error(logger, "Dispositivo %s no encontrado", nombre_dispositivo);
        return;
    }
    // Cambia de estado y registra
    int estado_anterior = pcb->estado;
    actualizar_metricas_pcb(pcb, BLOCKED);
    pcb->dispositivo_io = strdup(nombre_dispositivo);
    list_add(dispositivo->cola_bloqueados, pcb);
    pthread_mutex_unlock(&dispositivo->mutex);

    // si el proceso estaba en execute lo quita de la lista
    if (estado_anterior == EXECUTE)
    {
        pthread_mutex_lock(&planificador->mutex_execute);
        list_remove_element(planificador->procesos_en_ejecucion, pcb);
        pthread_mutex_unlock(&planificador->mutex_execute);
    }
    // Liberar CPU
    if (pcb->cpu_socket != -1)
    {
        liberar_cpu(planificador, pcb->cpu_socket);
        pcb->cpu_socket = -1;
    }
}

void *hilo_planificador_corto_plazo(void *arg)
{
    t_planificadores *planificador = (t_planificadores *)arg;
    while (1)
    {
        if (planificador == NULL)
        {
            log_error(logger, "Planificador es NULL");
            break;
        }
        sem_wait(&planificador->semaforo_ready); // espera que haya procesos en ready
        pthread_mutex_lock(&planificador->mutex_ready);
        t_pcb *pcb = queue_pop(planificador->cola_ready); // extrae el siguiente proceso de la cola
        pthread_mutex_unlock(&planificador->mutex_ready);

        bool enviado = false;
        for (int intento = 0; intento < 2 && !enviado; intento++)
        { // intenta 2 veces enviarlo, esperando un poco entre intentos
            enviado = enviar_a_cpu(planificador, pcb);
            if (!enviado)
                usleep(1000);
        }
        if (enviado)
        {
            pthread_mutex_lock(&planificador->mutex_execute);
            actualizar_metricas_pcb(pcb, EXECUTE);
            list_add(planificador->procesos_en_ejecucion, pcb);
            pthread_mutex_unlock(&planificador->mutex_execute);
        }
        else
        { // si no pudo enviar, lo reencola
            pthread_mutex_lock(&planificador->mutex_ready);
            mover_a_ready(planificador, pcb);
            pthread_mutex_unlock(&planificador->mutex_ready);
            log_warning(logger, "No hay CPUs disponibles. Reencolando PID %d", pcb->pid);
        }
    }
    return NULL;
}

// Algoritmo srt y sjf

void insertar_ordenado_srt_o_sfj(t_planificadores *planificador, t_pcb *pcb)
{
    pthread_mutex_lock(&planificador->mutex_ready);

    // Lista temporal para ordenar
    t_list *lista_temp = list_create();
    // Saca todos los elementos de la cola y los agrega a la lista
    while (!queue_is_empty(planificador->cola_ready))
    {
        t_pcb *pcb_cola = queue_pop(planificador->cola_ready);
        if (pcb_cola != NULL)
        {
            list_add(lista_temp, pcb_cola);
        }
        // Insertar el nuevo PCB en la posición correcta en orden ascendente segun burst_estimado
        bool insertado = false;
        for (int i = 0; i < list_size(lista_temp); i++)
        {
            t_pcb *otro_pcb = list_get(lista_temp, i);
            if (pcb->burst_estimado < otro_pcb->burst_estimado)
            {
                list_add_in_index(lista_temp, i, pcb);
                insertado = true;
                break;
            }
        }
        if (!insertado)
        {
            list_add(lista_temp, pcb);
            // Volver a llenar la cola
            for (int i = 0; i < list_size(lista_temp); i++)
            {
                queue_push(planificador->cola_ready, list_get(lista_temp, i));
            }
            list_destroy(lista_temp);
            if (strcmp(config_kernel->algoritmo_corto_plazo, "SRT") == 0)
            {
                verificar_desalojo(planificador, pcb);
            }
        }
    }
    pthread_mutex_unlock(&planificador->mutex_ready);
}

void actualizar_burst_estimado(t_pcb *pcb, uint32_t tiempo_real, bool fue_desalojado)
{
    float alpha = config_kernel->alfa;
    if (fue_desalojado)
    {
        pcb->burst_estimado = alpha * tiempo_real + (1 - alpha) * pcb->burst_estimado;
        pcb->burst_restante = pcb->burst_estimado - tiempo_real;
    }
    else
    {
        pcb->burst_estimado = alpha * tiempo_real + (1 - alpha) * pcb->burst_estimado;
        pcb->burst_restante = 0;
    }
    log_debug(logger, "Proceso %d - Nueva rafaga estimada: %.2f - Restante %.2f",
              pcb->pid, pcb->burst_estimado, pcb->burst_restante);
}

void verificar_desalojo(t_planificadores *planificador, t_pcb *nuevo)
{
    pthread_mutex_lock(&planificador->mutex_execute);
    for (int i = 0; i < list_size(planificador->procesos_en_ejecucion); i++)
    {
        t_pcb *en_exec = list_get(planificador->procesos_en_ejecucion, i);
        if (en_exec != NULL && nuevo->burst_estimado < en_exec->burst_restante)
        {
            log_info(logger, "## PID %d - Desalojado por algoritmo SRT", en_exec->pid);
            if (en_exec->cpu_socket != -1)
            {
                enviar_interrupcion(planificador, en_exec);
            }
            mover_a_ready(planificador, en_exec);
            list_remove(planificador->procesos_en_ejecucion, i);
            i--;
        }
    }
    pthread_mutex_unlock(&planificador->mutex_execute);
}


// planificador medio plazo
void *hilo_planificador_mediano_plazo(void *arg){
    t_io_manager *io_manager = (t_io_manager *)arg;
    t_planificadores *planificador = io_manager->planificador;
    while (1)
    {
        verificar_procesos_blocked(io_manager, planificador);

        cargar_procesos_susp_ready(planificador);

        sleep(1);
    }
    return NULL;
}

void verificar_procesos_blocked(t_io_manager *io_manager, t_planificadores *planificador)
{
    // verificar procesos blocked para suspender
    pthread_mutex_lock(&io_manager->mutex);
    for (int i = 0; i < list_size(io_manager->dispositivos); i++)
    {
        t_dispositivo_io *disp = list_get(io_manager->dispositivos, i);
        pthread_mutex_lock(&disp->mutex);

        for (int j = 0; j < list_size(disp->cola_bloqueados); j++)
        {
            t_pcb *pcb = list_get(disp->cola_bloqueados, j);
            uint64_t tiempo_blocked = temporal_gettime(temporal_create() - pcb->tiempo_inicio_estado);

            if (tiempo_blocked > config_kernel->tiempo_suspension)
            {
                suspender_proceso(planificador, pcb, disp);
                j--;
            }
        }
        pthread_mutex_unlock(&disp->mutex);
    }
    pthread_mutex_unlock(&io_manager->mutex);
}

void suspender_proceso(t_planificadores *planificador, t_pcb *pcb, t_dispositivo_io *disp){
    actualizar_metricas_pcb(pcb, SUSP_BLOCKED);
    // mover a cola susp
    pthread_mutex_lock(&planificador->mutex_susp);
    queue_push(planificador->cola_susp_blocked, pcb);
    pthread_mutex_unlock(&planificador->mutex_susp);
    list_remove_element(disp->cola_bloqueados, pcb);
    // Swap out
    log_info(logger, "## PID: (%d) - Iniciando suspensión. Enviando SWAP_OUT a Memoria.", pcb->pid);
    
    t_buffer* buffer_peticion = buffer_create();
    buffer_add(buffer_peticion, &pcb->pid, sizeof(uint32_t));

    uint8_t header_respuesta;
    t_buffer* buffer_respuesta = realizar_transaccion_con_memoria(HEADER_swap_out, buffer_peticion, &header_respuesta);

    buffer_destroy(buffer_peticion);

    if (buffer_respuesta != NULL && header_respuesta == HEADER_manejo_exitoso) {
        log_info(logger, "## PID: (%d) - Memoria confirmó SWAP_OUT. Proceso suspendido.", pcb->pid);
        buffer_destroy(buffer_respuesta);
    } else {
        log_error(logger, "## PID: (%d) - Memoria falló al realizar SWAP_OUT.", pcb->pid);
        if (buffer_respuesta) buffer_destroy(buffer_respuesta);
    }
}

void cargar_procesos_susp_ready(t_planificadores *planificador)
{
    pthread_mutex_lock(&planificador->mutex_susp);

    if (queue_is_empty(planificador->cola_susp_ready)) {
        pthread_mutex_unlock(&planificador->mutex_susp);
        return;
    }

    t_pcb *pcb = queue_peek(planificador->cola_susp_ready);

    // Solicitar espacio en memoria principal.
    if (solicitar_espacio_a_memoria(pcb)) {
        
        // Si hay espacio, ordena el SWAP IN.
        log_info(logger, "## PID: (%d) - Espacio asignado. Enviando SWAP_IN a Memoria.", pcb->pid);
        t_buffer* buffer_peticion_swap = buffer_create();
        buffer_add(buffer_peticion_swap, &pcb->pid, sizeof(uint32_t));

        uint8_t header_respuesta_swap;
        t_buffer* buffer_respuesta_swap = realizar_transaccion_con_memoria(HEADER_swap_in, buffer_peticion_swap, &header_respuesta_swap);
        
        buffer_destroy(buffer_peticion_swap);

        if (buffer_respuesta_swap != NULL && header_respuesta_swap == HEADER_manejo_exitoso) {
            log_info(logger, "## PID: (%d) - Memoria confirmó SWAP_IN.", pcb->pid);
            
            // Si ambos pasos fueron exitosos, lo movemos a READY.
            pcb = queue_pop(planificador->cola_susp_ready);
            mover_a_ready(planificador, pcb);
            log_info(logger, "## PID: (%d) - Proceso des-suspendido y movido a READY.", pcb->pid);

            buffer_destroy(buffer_respuesta_swap);
        } else {
            log_error(logger, "## PID: (%d) - Memoria falló al realizar SWAP_IN. El proceso sigue en SUSP_READY.", pcb->pid);
            if (buffer_respuesta_swap) buffer_destroy(buffer_respuesta_swap);
        }

    } // Si no hay espacio, no hace nada y prueba en el siguiente ciclo.
    
    pthread_mutex_unlock(&planificador->mutex_susp);
}

// planificador largo plazo

void *hilo_planificador_largo_plazo(void *arg){
    t_planificadores *planificador = (t_planificadores *)arg;
    log_info(logger, "Planificador de largo plazo esperando ENTER...");
    sem_wait(&planificador->sem_largo_plazo);
    while (1){
        sem_wait(&planificador->semaforo_new);
        // Primero, chequear si hay algo en SUSP_READY, ya que tienen prioridad
        pthread_mutex_lock(&planificador->mutex_susp);
        bool susp_ready_vacia = queue_is_empty(planificador->cola_susp_ready);
        pthread_mutex_unlock(&planificador->mutex_susp);
        if (!susp_ready_vacia) {
            sem_post(&planificador->semaforo_new); // Devolvemos el "token"
            sleep(1); // Esperamos un poco antes de volver a chequear
            continue;
        }
        // Si esta vacia, avanza
        pthread_mutex_lock(&planificador->mutex_new);
        if (queue_is_empty(planificador->cola_new))
        {
            pthread_mutex_unlock(&planificador->mutex_new);
            continue;
        }
        if (strcmp(config_kernel->algoritmo_ingreso_a_ready, "PMCP") == 0)
        {
            ordenar_cola_new_PMCP(planificador);
        }
        t_pcb *pcb = queue_peek(planificador->cola_new); // solo mira el primero de la cola
        pthread_mutex_unlock(&planificador->mutex_new);

        // consultar lugar a memoria
        bool memoria_acepta = false;
        if (solicitar_espacio_a_memoria(pcb))
        { // desencola el proceso de la cola new y lo manda a ready
            pthread_mutex_lock(&planificador->mutex_new);
            pcb = queue_pop(planificador->cola_new);
            pthread_mutex_unlock(&planificador->mutex_new);
            memoria_acepta = true;
            log_info(logger, "memoria acepto el proceso: PID %d, NEW-> READY", pcb->pid);
            mover_a_ready(planificador, pcb);
        }
        if (!memoria_acepta)
        { // coloca el proceso al final de la cola NEW
            log_info(logger, "memoria sin espacio para el proceso: PID %d, espera en NEW", pcb->pid);
            sleep(1);
            sem_post(&planificador->semaforo_new);
        }
    }
    return NULL;
}

void mover_a_new(t_planificadores *planificador, t_pcb *pcb)
{
    if (pcb == NULL || planificador == NULL)
        return;
    t_temporal *temp = temporal_create();
    pcb->estado = NEW;
    pcb->tiempo_inicio_estado = temporal_gettime(temp);
    if (pcb->metricas_tiempo == NULL)
    {
        pcb->metricas_tiempo = dictionary_create();
        pcb->metricas_estado = dictionary_create();
        pthread_mutex_init(&pcb->mutex_pcb, NULL);
    }
    pthread_mutex_lock(&planificador->mutex_new);
    queue_push(planificador->cola_new, pcb);
    pthread_mutex_unlock(&planificador->mutex_new);
    sem_post(&planificador->semaforo_new);
    temporal_destroy(temp);
    log_info(logger, "## (%d) se crea el proceso - Estado: New", pcb->pid);
}

void mover_a_exit(t_planificadores *planificador, t_pcb *pcb)
{
    if (pcb == NULL || planificador == NULL)
    {
        log_error(logger, "## (%d) - Parametros invalidos en exit", pcb->pid);
    }

    int estado_anterior = pcb->estado;

    // Encolar para liberación
    pthread_mutex_lock(&planificador->mutex_exit);
    queue_push(planificador->cola_exit, pcb);
    pthread_mutex_unlock(&planificador->mutex_exit);
    actualizar_metricas_pcb(pcb, EXIT);

    // Si estaba en EXEC, liberar CPU
    if (estado_anterior == EXECUTE && pcb->cpu_socket != -1)
    {
        liberar_cpu(planificador, pcb->cpu_socket);
        log_info(logger, "##(%d) - CPU liberada", pcb->pid);
    }
    destruir_pcb(pcb);
    log_info(logger, "PID %d finalizado (EXIT)", pcb->pid);
}

// algoritmo PMCP
bool comparar_proceso_por_tamanio(void *a, void *b)
{
    t_pcb *pcb1 = (t_pcb *)a;
    t_pcb *pcb2 = (t_pcb *)b;
    return pcb1->tamanio < pcb2->tamanio;
}

void ordenar_cola_new_PMCP(t_planificadores *planificador)
{
    pthread_mutex_lock(&planificador->mutex_new);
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
    pthread_mutex_unlock(&planificador->mutex_new);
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
    pthread_mutex_init(&io_manager->mutex, NULL);
    io_manager->planificador = planificador;
    return io_manager;
}

void liberar_io_manager(t_io_manager* io_manager) {
    if (!io_manager) return;
    // Liberar la lista de dispositivos
    list_destroy_and_destroy_elements(io_manager->dispositivos, free);
    // Destruir el mutex
    pthread_mutex_destroy(&io_manager->mutex);
    // Liberar la estructura completa
    free(io_manager);
}