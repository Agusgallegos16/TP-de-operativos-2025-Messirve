#include "protocolo_kernel.h"

//con cpu  

bool enviar_a_cpu(t_planificadores* planificador, t_cpu_conectada* cpu, t_pcb* pcb){
    if(pcb == NULL|| cpu == NULL){
        log_error(logger, "Se intento enviar PCB nulo a CPU");
        return false;
    }
    // enviar datos
    t_buffer* buffer = buffer_create();

    pthread_mutex_lock(&pcb->mutex_pcb);
    buffer_add(buffer, &pcb->pid, sizeof(uint32_t));
    buffer_add(buffer, &pcb->programCounter, sizeof(uint32_t));
    uint32_t pc_para_log = pcb->programCounter;
    pthread_mutex_unlock(&pcb->mutex_pcb);
    
    paquete_crear_y_enviar(cpu->socket_dispatch, HEADER_pcb, buffer);
    
    log_info(logger, "## PID: %d enviado a CPU %s (PC: %d, socket: %d)", pcb->pid, cpu->id, pc_para_log, cpu->socket_dispatch);
    buffer_destroy(buffer);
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
            sem_post(&planificador->semaforo_cpu_disponible);
            log_debug(logger, "CPU '%s' conectada correctamente.", id_cpu);
        }
    }
    pthread_mutex_unlock(&planificador->mutex_cpu);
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
        
        if (cpu->socket_dispatch == socket_dispatch) {
            // Removemos el elemento de la lista por su índice
            t_cpu_conectada* cpu_a_eliminar = list_remove(planificador->cpus_conectadas, i);
            
            // Y ahora lo destruimos, liberando toda su memoria asociada
            destruir_cpu_conectada(cpu_a_eliminar);
            
            encontrada = true;
            break; // Salimos del bucle una vez que lo encontramos y eliminamos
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
    log_debug(logger, "liberando cpu");
    pthread_mutex_lock(&planificador->mutex_cpu);
    
    bool encontrada = false;
    for (int i = 0; i < list_size(planificador->cpus_conectadas); i++) {
        t_cpu_conectada* cpu = list_get(planificador->cpus_conectadas, i);
        if (cpu->socket_dispatch == socket_dispatch){
            cpu->disponible = true;
            cpu->pcb_asignado = NULL;
            encontrada = true;
            sem_post(&planificador->semaforo_cpu_disponible);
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
        if (cpu->socket_dispatch == pcb->cpu_socket) { 
            if (cpu->socket_interrupt != -1) {
                uint32_t pid = pcb->pid;
                // t_buffer* buffer = buffer_create();
                // buffer_add(buffer, &pid, sizeof(uint32_t));
                // paquete_crear_y_enviar(cpu->socket_interrupt, HEADER_interrupcion, buffer);
                uint8_t header = HEADER_interrupcion;
                paquete_crear_y_enviar_vacio(cpu->socket_interrupt,header);
                log_debug(logger, "Interrupción enviada a PID %d (CPU %s) HEADER: %d", pid, cpu->id, HEADER_interrupcion);
                // buffer_destroy(buffer);
            } else {
                log_error(logger, "Se intentó desalojar PID %d pero la CPU %s aún no tiene un socket de interrupción válido.", pcb->pid, cpu->id);
            }
            break;
        }
    }
    pthread_mutex_unlock(&planificador->mutex_cpu);
    return true;
}

void destruir_cpu_conectada(void* cpu_void) {
    t_cpu_conectada* cpu = (t_cpu_conectada*)cpu_void;
    free(cpu->id);
    free(cpu);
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
    buffer_add_string(buffer_peticion, pcb->archivo_pseudocodigo);
    
    uint8_t header_respuesta;
    t_buffer* buffer_respuesta = realizar_transaccion_con_memoria(HEADER_solicitar_espacio, buffer_peticion, &header_respuesta);
    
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
    if (g_shutdown_flag) {
        log_debug(logger, "Transacción con Memoria cancelada, el Kernel está en modo shutdown.");
        buffer_destroy(buffer_peticion); 
        return NULL;
    }
    int socket_memoria = conectar_a_servidor(config_kernel->puerto_memoria, config_kernel->ip_memoria, logger, "MEMORIA", "Kernel");
    if (socket_memoria == -1) {
        log_error(logger, "No se pudo conectar con Memoria para realizar una transacción.");
        return NULL;
    }
    // 2. ENVIAR PETICIÓN
    paquete_crear_y_enviar(socket_memoria, header_peticion, buffer_peticion);
    buffer_destroy(buffer_peticion);
    // 3. ESPERAR RESPUESTA
    t_buffer* buffer_respuesta = NULL;
    if (paquete_recibir(socket_memoria, header_respuesta, &buffer_respuesta) == -1) {
        log_error(logger, "Fallo al recibir respuesta de Memoria.");
        close(socket_memoria);
        return NULL;
    }
    // 4. CERRAR
    close(socket_memoria);
    return buffer_respuesta;
}

void gestionar_proceso_inicial(int argc, char* argv[], t_planificadores* planificador){
    // Validar que se pasaron los argumentos necesarios
    if (argc < 4) {
        // Usamos el logger si ya está inicializado, sino printf.
        log_error(logger, "Error: Faltan argumentos. Uso: [RUTA_CONFIG][archivo_pseudocodigo] [tamanio_proceso]");
        exit(EXIT_FAILURE);
    }
    // Leer los argumentos de la línea de comandos
    char* path_pseudocodigo = argv[2];
    int tamanio_proceso = atoi(argv[3]);
    
    log_info(logger, "Creando proceso inicial. Archivo: %s, Tamaño: %d", path_pseudocodigo, tamanio_proceso);
        
    t_pcb* pcb_inicial = crear_pcb(0, path_pseudocodigo, tamanio_proceso);

    // Mover el PCB a la cola NEW
    mover_a_new(planificador, pcb_inicial);
}

