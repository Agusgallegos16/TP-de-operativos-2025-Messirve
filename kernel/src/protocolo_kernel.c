#include "protocolo_kernel.h"

//con cpu  

bool enviar_a_cpu(t_planificadores* planificador, t_pcb* pcb){
    
    if(pcb == NULL) {
        log_error(logger, "Se intento enviar PCB nulo a CPU");
        return false;
    }
    pthread_mutex_lock(&planificador->mutex_cpu);
    t_cpu_conectada* cpu = obtener_cpu_disponible(planificador);
    uint32_t pid = pcb->pid;
    uint32_t pc = pcb->programCounter;
    
    //verifica que haya cpus disponibles
    if (cpu == NULL) {
        pthread_mutex_unlock(&planificador->mutex_cpu);
        log_warning(logger, "No hay CPUs disponibles. Reencolando PID %d", pcb->pid);
        pthread_mutex_lock(&planificador->mutex_ready);
        queue_push(planificador->cola_ready, pcb);
        pthread_mutex_unlock(&planificador->mutex_ready);
        sem_post(&planificador->semaforo_ready);
        return false;
    }
    // asigna el socket al pcb
    cpu->disponible = false;
    cpu->pcb_asignado = pcb;
    pcb->cpu_socket = cpu->socket_dispatch;
    pthread_mutex_unlock(&planificador->mutex_cpu);

    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &pid, sizeof(uint32_t));
    buffer_add(buffer, &pc, sizeof(uint32_t));
    paquete_crear_y_enviar(cpu->socket_dispatch, HEADER_pcb, buffer);
    if(buffer == NULL) {
        log_error(logger, "Error al serializar PCB %d", pcb->pid);
        liberar_cpu(planificador, cpu->socket_dispatch);
        return false;
    }
    log_info(logger, "PID %d enviado a CPU (PC: %d, socket: %d)", pid, pc, cpu->socket_dispatch);
    return true;
}

t_cpu_conectada* obtener_cpu_disponible(t_planificadores* planificador){ 
    for(int i = 0; i < list_size(planificador->cpus_conectadas); i++){
        t_cpu_conectada* cpu = list_get(planificador->cpus_conectadas, i);
        if(cpu->disponible){
            return cpu;
        }
    }
    return NULL;
}


//cuando se conecta una nueva cpu
void registrar_socket_cpu(t_planificadores* planificador, char* id_cpu, int socket_dispatch, int socket_interrupt){
    pthread_mutex_lock(&planificador->mutex_cpu);

    t_cpu_conectada* cpu_encontrada = NULL;

    // Buscar si ya existe una entrada para esta CPU
    for (int i = 0; i < list_size(planificador->cpus_conectadas); i++) {
        t_cpu_conectada* cpu = list_get(planificador->cpus_conectadas, i);
        if (strcmp(cpu->id, id_cpu) == 0) {
            cpu_encontrada = cpu;
            break;
        }
    }

    if (cpu_encontrada) {
        // La CPU ya estaba registrada, completamos el socket que falta
        if (socket_dispatch != -1) {
            cpu_encontrada->socket_dispatch = socket_dispatch;
        }
        if (socket_interrupt != -1) {
            cpu_encontrada->socket_interrupt = socket_interrupt;
        }
    }else{
        // Es una CPU nueva, creamos la entrada
        t_cpu_conectada* nueva_cpu = malloc(sizeof(t_cpu_conectada));
        nueva_cpu->id = strdup(id_cpu);
        nueva_cpu->socket_dispatch = socket_dispatch;
        nueva_cpu->socket_interrupt = socket_interrupt;
        nueva_cpu->disponible = true;
        nueva_cpu->pcb_asignado = NULL;
        list_add(planificador->cpus_conectadas, nueva_cpu);
        log_info(logger, "Nueva CPU '%s' registrada.", id_cpu);
    }

    // Comprobamos si la CPU ya tiene ambos sockets para marcarla como completamente disponible
    for (int i = 0; i < list_size(planificador->cpus_conectadas); i++) {
        t_cpu_conectada* cpu = list_get(planificador->cpus_conectadas, i);
        if (strcmp(cpu->id, id_cpu) == 0 && cpu->socket_dispatch != -1 && cpu->socket_interrupt != -1) {
            cpu->disponible = true;
            log_info(logger, "CPU '%s' conectada correctamente.", id_cpu);
        }
    }
    pthread_mutex_unlock(&planificador->mutex_cpu);
}

bool registrar_cpu(t_planificadores* planificador, int socket_dispatch, int socket_interrupt, char* id) {

       if(socket_dispatch <= 0 || socket_interrupt <= 0 || id == NULL || strlen(id) == 0) {
        log_error(logger, "Parámetros inválidos al registrar CPU");
        return false;
    }
    //crear estructura de CPU
    t_cpu_conectada* cpu = malloc(sizeof(t_cpu_conectada));
      if(cpu == NULL) {
        log_error(logger, "Error de memoria al registrar CPU %s", id);
        return false;
    }
    cpu->socket_dispatch = socket_dispatch;
    cpu->socket_interrupt = socket_interrupt;
    cpu->id = strdup(id);
    cpu->disponible = true;
    cpu->pcb_asignado = NULL;

    pthread_mutex_lock(&planificador->mutex_cpu);
    //verifica que no este registrada
     for(int i = 0; i < list_size(planificador->cpus_conectadas); i++) {
        t_cpu_conectada* existente = list_get(planificador->cpus_conectadas, i);
        if(existente->socket_dispatch == socket_dispatch || 
           strcmp(existente->id, id) == 0) {
            log_warning(logger, "CPU ya registrada: %s (socket %d)", id, socket_dispatch);
            free(cpu->id);
            free(cpu);
            pthread_mutex_unlock(&planificador->mutex_cpu);
            return false;
        }
    }
    //se registra la CPU
    list_add(planificador->cpus_conectadas, cpu); 
    pthread_mutex_unlock(&planificador->mutex_cpu);
    
    log_info(logger, "CPU registrada - ID: %s, Dispatch: %d, Interrupt: %d", id, socket_dispatch, socket_interrupt);
    return true;
}


//si se desconecta una cpu
bool eliminar_cpu(t_planificadores* planificador, int socket_dispatch){
      if(socket_dispatch <= 0) {
        log_error(logger, "Socket inválido al eliminar CPU");
        return false;
    }
    pthread_mutex_lock(&planificador->mutex_cpu);
    bool encontrada = false;
    for (int i = 0; i < list_size(planificador->cpus_conectadas); i++) {
        t_cpu_conectada* cpu = list_get(planificador->cpus_conectadas, i);
        if (cpu->socket_dispatch == socket_dispatch){
            close(cpu->socket_dispatch);
            close(cpu->socket_interrupt);
            free(cpu->id);
            list_remove(planificador->cpus_conectadas, i);
            encontrada = true;
            break;
        }
    }
    pthread_mutex_unlock(&planificador->mutex_cpu);
    if(encontrada) {
        log_info(logger, "CPU eliminada correctamente (socket: %d)", socket_dispatch);
    } else {
        log_warning(logger, "CPU no encontrada al eliminar (socket: %d)", socket_dispatch);
    }
    return encontrada;
}


bool liberar_cpu(t_planificadores* planificador, int socket_dispatch){
    if(socket_dispatch <= 0) {
        log_error(logger, "Socket inválido al liberar CPU");
        return false;
    }
    pthread_mutex_lock(&planificador->mutex_cpu);
    bool encontrada = false;
    for (int i = 0; i < list_size(planificador->cpus_conectadas); i++) {
        t_cpu_conectada* cpu = list_get(planificador->cpus_conectadas, i);
        if (cpu->socket_dispatch == socket_dispatch) {
            cpu->disponible = true;
            cpu->pcb_asignado = NULL;
            encontrada = true;
            log_debug(logger, "CPU liberada - ID: %s, Socket Dispatch: %d", cpu->id, socket_dispatch);
            break;
        }
    }
    pthread_mutex_unlock(&planificador->mutex_cpu);
      if(!encontrada) {
        log_warning(logger, "CPU no encontrada al liberar (socket: %d)", socket_dispatch);
    }
    return encontrada;
}

//enviar interrupciones (en SRT)
bool enviar_interrupcion(t_planificadores* planificador, t_pcb* pcb) {
    if(pcb == NULL || pcb->cpu_socket == -1) {
        log_error(logger, "Interrupción inválida: PCB nulo o sin socket");
        return false;
    }
    pthread_mutex_lock(&planificador->mutex_cpu);
    for(int i = 0; i < list_size(planificador->cpus_conectadas); i++) {
        t_cpu_conectada* cpu = list_get(planificador->cpus_conectadas, i);
        if(cpu->socket_dispatch == pcb->cpu_socket) {
            uint32_t pid = pcb->pid;
            t_buffer* buffer = buffer_create();
            buffer_add(buffer, &pid, sizeof(uint32_t));
            paquete_crear_y_enviar(cpu->socket_interrupt, HEADER_interrupcion, buffer);
            log_debug(logger, "Interrupción enviada a PID %d (CPU %s)", pid, cpu->id);
            buffer_destroy(buffer);
            break;
        }
    }
    return true;
}

// con memoria

bool solicitar_espacio_a_memoria(t_pcb* pcb){
    if(pcb == NULL ) {
        log_error(logger, "Error: PCB o planificador inválido");
        return false;
    }
    // Crear y envia mensaje de solicitud
    t_buffer* buffer_peticion = buffer_create();
    buffer_add(buffer_peticion, &(pcb->pid), sizeof(uint32_t));
    buffer_add(buffer_peticion, &(pcb->tamanio), sizeof(uint32_t));
    
    uint8_t header_respuesta;
    t_buffer* buffer_respuesta = realizar_transaccion_con_memoria(HEADER_solicitar_espacio, buffer_peticion, &header_respuesta);
    
    buffer_destroy(buffer_peticion);
    if (buffer_respuesta == NULL) {
        log_error(logger, "PID: %d - La transacción para solicitar espacio falló.", pcb->pid);
        return false;
    }
    bool exito = (header_respuesta == HEADER_confirmacion_exitosa);
    if(exito) {
        log_info(logger, "Memoria aceptó PID %d (%d bytes)", pcb->pid, pcb->tamanio);
    } else {
        log_warning(logger, "Memoria rechazó PID %d (sin espacio)", pcb->pid);
    }

    buffer_destroy(buffer_respuesta);
    return exito;
}


t_buffer* realizar_transaccion_con_memoria(t_header header_peticion, t_buffer* buffer_peticion, uint8_t* header_respuesta){
    
    // 1. CONECTAR
    int socket_memoria = conectar_a_servidor(config_kernel->puerto_memoria, config_kernel->ip_memoria, logger, "MEMORIA", "KERNEL");
    if (socket_memoria == -1) {
        log_error(logger, "No se pudo conectar con Memoria para realizar una transacción.");
        return NULL;
    }

    // 2. ENVIAR PETICIÓN
    paquete_crear_y_enviar(socket_memoria, header_peticion, buffer_peticion);

    // 3. ESPERAR RESPUESTA
    t_buffer* buffer_respuesta = buffer_create();
    if (paquete_recibir(socket_memoria, header_respuesta, &buffer_respuesta) == -1) {
        log_error(logger, "Fallo al recibir respuesta de Memoria.");
        buffer_destroy(buffer_respuesta);
        close(socket_memoria);
        return NULL;
    }

    // 4. CERRAR
    close(socket_memoria);

    return buffer_respuesta;
}

