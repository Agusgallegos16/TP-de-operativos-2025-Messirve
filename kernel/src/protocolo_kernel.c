#include "protocolo_kernel.h"

//con cpu  

bool enviar_a_cpu(t_planificadores* planificador, t_cpu_conectada* cpu, t_pcb* pcb){
    if(pcb == NULL|| cpu == NULL){
        log_error(logger, "Se intento enviar PCB nulo a CPU");
        return false;
    }
    //Asigna CPU al PCB y PCB al CPU
    pthread_mutex_lock(&planificador->mutex_cpu);
    cpu->disponible = false;
    cpu->pcb_asignado = pcb;
    pcb->cpu_socket = cpu->socket_dispatch;
    pthread_mutex_unlock(&planificador->mutex_cpu);
    // enviar datos
    t_buffer* buffer = buffer_create();
    buffer_add(buffer, &pcb->pid, sizeof(uint32_t));
    buffer_add(buffer, &pcb->programCounter, sizeof(uint32_t));
    paquete_crear_y_enviar(cpu->socket_dispatch, HEADER_pcb, buffer);

    log_info(logger, "PID %d enviado a CPU %s (PC: %d, socket: %d)", pcb->pid, cpu->id, pcb->programCounter, cpu->socket_dispatch);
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
            log_info(logger, "CPU '%s' conectada correctamente.", id_cpu);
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
        if (cpu->socket_dispatch == socket_dispatch){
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

void gestionar_proceso_inicial(int argc, char* argv[], t_planificadores* planificador) {
    // Validar que se pasaron los argumentos necesarios
    if (argc < 3) {
        // Usamos el logger si ya está inicializado, sino printf.
        log_error(logger, "Error: Faltan argumentos. Uso: [RUTA_CONFIG][archivo_pseudocodigo] [tamanio_proceso]");
        exit(EXIT_FAILURE);
    }
    // Leer los argumentos de la línea de comandos
    char* path_pseudocodigo = argv[2];
    int tamanio_proceso = atoi(argv[3]);

    //  Crear el PCB inicial solo si el tamaño es mayor a 0, como indican las pruebas
    if (tamanio_proceso > 0) {
        log_info(logger, "Creando proceso inicial. Archivo: %s, Tamaño: %d", path_pseudocodigo, tamanio_proceso);
        
        t_pcb* pcb_inicial = crear_pcb(0, path_pseudocodigo, tamanio_proceso);
        
        // Mover el PCB a la cola NEW
        mover_a_new(planificador, pcb_inicial);
    } else {
        log_debug(logger, "Proceso inicial con tamaño 0. No se crea PCB para memoria, se esperan creaciones por syscall.");
    }
}
