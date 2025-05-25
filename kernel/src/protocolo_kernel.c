#include "protocolo_kernel.h"

extern t_log* logger;
extern t_config_kernel* config;
//con cpu  

bool enviar_a_cpu(t_planificadores* planificador, t_pcb* pcb){
    
    if(pcb == NULL) {
        log_error(logger, "Se intento enviar PCB nulo a CPU");
        return false;
    }
    pthread_mutex_lock(&planificador->mutex_cpu);
    t_cpu_conectada* cpu = obtener_cpu_disponible(planificador->cpus_conectadas);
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

    t_buffer* buffer = serializar_datos_cpu(pid, pc);
    if(buffer == NULL) {
        log_error(logger, "Error al serializar PCB %d", pcb->pid);
        liberar_cpu(planificador, cpu->socket_dispatch);
        return false;
    }

    bool exito = true;
    if(send(cpu->socket_dispatch, buffer->stream, buffer->size, 0) <= 0){
        log_error(logger, "Error al enviar PID %d a CPU", pid);
        liberar_cpu(planificador, cpu->socket_dispatch);
        return exito = false;
    }
    buffer_destroy(buffer);
    if(!exito){ // reencola en caso de no poder enviar
        pthread_mutex_lock(&planificador->mutex_ready);
        queue_push(planificador->cola_ready, pcb);
        pthread_mutex_unlock(&planificador->mutex_ready);
        sem_post(&planificador->semaforo_ready);
        return false;
    }
    log_info(logger, "PID %d enviado a CPU (PC: %d, socket: %d)", pid, pc, cpu->socket_dispatch);
    return true;
}

t_cpu_conectada* obtener_cpu_disponible(t_list* cpus_conectadas){ 
    for(int i = 0; i < list_size(cpus_conectadas); i++){
        t_cpu_conectada* cpu = list_get(cpus_conectadas, i);
        if(cpu->disponible){
            return cpu;
        }
    }
    return NULL;
}


//cuando se conecta una nueva cpu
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

t_buffer* serializar_datos_cpu(uint32_t pid, uint32_t pc){
    t_buffer* buffer= buffer_create();
    t_header header = HEADER_dispatch;
    buffer_add(buffer, &header, sizeof(uint16_t));
    buffer_add(buffer, &pid, sizeof(uint32_t));
    buffer_add(buffer, &pc, sizeof(uint32_t));
    return buffer;
}

//enviar interrupciones (en SRT)
bool enviar_interrupcion(t_planificadores* planificador, t_pcb* pcb) {
    if(pcb == NULL || pcb->cpu_socket == -1) {
        log_error(logger, "Interrupción inválida: PCB nulo o sin socket");
        return false;
    }
    pthread_mutex_lock(&planificador->mutex_cpu);
    bool exito = false;
    for(int i = 0; i < list_size(planificador->cpus_conectadas); i++) {
        t_cpu_conectada* cpu = list_get(planificador->cpus_conectadas, i);
        if(cpu->socket_dispatch == pcb->cpu_socket) {
            t_header header = HEADER_interrupcion;
            uint32_t pid = pcb->pid;
            
            t_buffer* buffer = buffer_create();
            buffer_add(buffer, &header, sizeof(uint32_t));
            buffer_add(buffer, &pid, sizeof(uint32_t));
            
            if(send(cpu->socket_interrupt, buffer->stream, buffer->size, 0) > 0) {
                exito = true;
                log_debug(logger, "Interrupción enviada a PID %d (CPU %s)", 
                          pid, cpu->id);
            }
            
            buffer_destroy(buffer);
            break;
        }
    }
    pthread_mutex_unlock(&planificador->mutex_cpu);
    if(!exito) {
        log_error(logger, "Fallo en el envío de interrupción a PID %d", pcb->pid);
    }
    return exito;
}

// con memoria
bool solicitar_espacio_a_memoria(t_planificadores* planificador, t_pcb* pcb) {
    // Validación
    if(pcb == NULL || planificador == NULL) {
        log_error(logger, "Error: PCB o planificador inválido");
        return false;
    }
    // Crear mensaje de solicitud
    t_buffer* buffer = buffer_create();
    t_header header = HEADER_solicitar_espacio;
    buffer_add(buffer, &header, sizeof(uint32_t));
    // Datos del PCB
    buffer_add(buffer, &(pcb->pid), sizeof(uint32_t));
    buffer_add(buffer, &(pcb->tamanio), sizeof(uint32_t));
    //conectarse a memoria
    int socket_memoria = conectar_a_servidor(config->puerto_memoria, config->ip_memoria, logger, "MEMORIA", "KERNEL");
    if(socket_memoria == -1) {
        log_error(logger, "Error conectando a Memoria para PID %d", pcb->pid);
        buffer_destroy(buffer);
        return false;
    }
    // Envia solicitud
    if(send(socket_memoria, buffer->stream, buffer->size, 0) <= 0) {
        log_error(logger, "Error enviando solicitud a Memoria para PID %d", pcb->pid);
        close(socket_memoria);
        buffer_destroy(buffer);
        return false;
    }
    buffer_destroy(buffer);
    // Recibe respuesta
    uint32_t respuesta;
    if(recv(socket_memoria, &respuesta, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t)) {
        log_error(logger, "Error recibiendo respuesta de Memoria para PID %d", pcb->pid);
        close(socket_memoria);
        return false;
    }
    close(socket_memoria);
    bool aceptado = (respuesta == 1);
    if(aceptado) {
        log_info(logger, "Memoria aceptó PID %d (%d bytes)", pcb->pid, pcb->tamanio);
    } else {
        log_info(logger, "Memoria rechazó PID %d (sin espacio)", pcb->pid);
    }
    return aceptado;
}

void liberar_espacio_memoria(t_planificadores* planificador, uint32_t pid) {
    // Validación
    if(planificador == NULL) {
        log_error(logger, "Error: Planificador inválido al liberar memoria");
        return;
    }
    // Crea mensaje de liberación
    t_buffer* buffer = buffer_create();
    t_header header = HEADER_liberar_espacio;
    buffer_add(buffer, &header, sizeof(uint32_t));
    buffer_add(buffer, &pid, sizeof(uint32_t));
    
   //conectarse a memoria
    int socket_memoria = conectar_a_servidor(config->puerto_memoria, config->ip_memoria, logger, "MEMORIA", "KERNEL");
    if(socket_memoria == -1) {
        log_error(logger, "Error conectando a Memoria para liberar PID %d", pid);
        buffer_destroy(buffer);
        return;
    }
    // Enviar solicitud
    if(send(socket_memoria, buffer->stream, buffer->size, 0) <= 0) {
        log_error(logger, "Error enviando liberación a Memoria para PID %d", pid);
        close(socket_memoria);
        buffer_destroy(buffer);
        return;
    }
    buffer_destroy(buffer);
    // Recibir confirmación 
    uint32_t confirmacion;
    if(recv(socket_memoria, &confirmacion, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t)) {
        log_warning(logger, "Error recibiendo confirmación de Memoria para PID %d", pid);
    } else if(confirmacion != 1) {
        log_warning(logger, "Memoria no pudo liberar PID %d", pid);
    } else {
        log_info(logger, "Memoria liberada para PID %d", pid);
    }
    close(socket_memoria);
}
