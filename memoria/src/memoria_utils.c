#include "memoria_utils.h"


t_memoria_config config_memoria;
void* memoria_principal = NULL;

bool obtener_path_config(int argc, char* argv[], char** path_config) {
    if (argc < 2) {
        //printf("Error: faltan argumentos. Uso: %s [RUTA_CONFIG]\n", argv[0]);
        return false;
    }

    *path_config = argv[1];
    return true;
}

void cargar_configuracion(t_config* config) {

    config_memoria.puerto_escucha     = strdup(config_get_string_value(config, "PUERTO_ESCUCHA"));
    config_memoria.tam_memoria        = config_get_int_value(config, "TAM_MEMORIA");
    config_memoria.tam_pagina         = config_get_int_value(config, "TAM_PAGINA");
    config_memoria.entradas_por_tabla = config_get_int_value(config, "ENTRADAS_POR_TABLA");
    config_memoria.cantidad_niveles   = config_get_int_value(config, "CANTIDAD_NIVELES");
    config_memoria.retardo_memoria    = config_get_int_value(config, "RETARDO_MEMORIA");
    config_memoria.retardo_swap       = config_get_int_value(config, "RETARDO_SWAP");
    config_memoria.path_swapfile      = strdup(config_get_string_value(config, "PATH_SWAPFILE"));
    config_memoria.dump_path          = strdup(config_get_string_value(config, "DUMP_PATH"));
    config_memoria.log_level          = strdup(config_get_string_value(config, "LOG_LEVEL"));
    config_memoria.path_instrucciones = strdup(config_get_string_value(config, "PATH_INSTRUCCIONES"));
}

void destruir_configuracion(t_config* config){

    free(config_memoria.puerto_escucha);
    free(config_memoria.path_swapfile);
    free(config_memoria.dump_path);
    free(config_memoria.log_level);
    free(config_memoria.path_instrucciones);

    config_destroy(config);
}

char* generar_path_log(const char* path_config) {
    // Copiamos el path para no modificar el original
    char* config_path_copy = strdup(path_config);

    // Obtenemos solo el nombre del archivo (ej: "memoria1.config")
    char* base_name = basename(config_path_copy);

    // Buscamos la extensión para quitarla
    char* dot = strrchr(base_name, '.');
    if (dot != NULL) {
        *dot = '\0'; // Cortamos el string en el punto
    }

    // Creamos el nuevo path para el log
    // Asumimos que los logs se guardan en el directorio actual.
    char* path_log = malloc(strlen(base_name) + 5); // +5 por ".log" y '\0'
    sprintf(path_log, "%s.log", base_name);

    free(config_path_copy); // Liberamos la copia que creamos

    return path_log; // Devolvemos el nuevo path, que deberá ser liberado después
}

//reserva la memoria principal
void reservar_memoria_principal() {
    uint32_t tamanio = config_memoria.tam_memoria;
    memoria_principal = calloc(tamanio, 1);
    if (!memoria_principal) {
        //perror("No se pudo reservar memoria principal");
        log_info(logger_memoria, "No se pudo reservar la memoria principal");
        exit(EXIT_FAILURE);
    }
    log_info(logger_memoria, "## Memoria Principal reservada con éxito. Tamaño: %d bytes", tamanio);
}


void liberar_memoria_principal_y_bitmap_frames() {
    liberar_bitmap_frames();
    if (memoria_principal) {
        free(memoria_principal);
        memoria_principal = NULL;
    }
}

// Inicializa los mutex: mutex_memoria, mutex_swap
void inicializar_sincronizacion(void)
{
    pthread_mutex_init(&mutex_frames, NULL);
    pthread_mutex_init(&mutex_swap, NULL);
}

// Destruye los mutex: mutex_memoria, mutex_swap
void destruir_sincronizacion(void)
{
    pthread_mutex_destroy(&mutex_frames);
    pthread_mutex_destroy(&mutex_swap);
}

void cargar_instrucciones(t_proceso_memoria* proceso, const char* nombre_archivo) {
    const char* base = config_memoria.path_instrucciones;
    size_t len = strlen(base) + strlen(nombre_archivo) + 1;
    char* path = malloc(len);
    if (!path) {
        //log_error(logger_memoria, "No hay memoria para construir path de instrucciones");
        free(path);
        return;
    }

    snprintf(path, len, "%s%s", base, nombre_archivo);

    FILE* file = fopen(path, "r");
    if (!file) {
        log_info(logger_memoria, "No se pudo abrir archivo de instrucciones");
        free(path);
        return;
    }

    proceso->instrucciones = list_create();

    char* linea = NULL;

    ssize_t read;

    while ((read = getline(&linea, &len, file)) != -1) {
        // Eliminar saltos de línea CR/LF al final
        while (read > 0 && (linea[read-1] == '\n' || linea[read-1] == '\r')) {
            linea[--read] = '\0';
        }
        
        // Opcional: saltar líneas vacías?
        // if (read == 0) continue;

        // recortar espacios al inicio y al final?
        // char* start = linea;
        // while (*start && isspace((unsigned char)*start)) start++;
        // char* end = start + strlen(start) - 1;
        // while (end > start && isspace((unsigned char)*end)) *end-- = '\0';

        list_add(proceso->instrucciones, strdup(linea));
    }

    // while (getline(&linea, &len, file) != -1) {
    //     string_trim(&linea);
    //     list_add(instrucciones, strdup(linea));
    // }

    free(linea);
    fclose(file);
    free(path);

    log_info(logger_memoria, "## Se cargaron %d instrucciones", list_size(proceso->instrucciones));
}

// static char* obtener_siguiente_instruccion(t_instrucciones_proceso* instrucciones) {
    
//     if (instrucciones->puntero_instruccion_actual >= list_size(instrucciones->instrucciones)){
//         return NULL;
//     }
//     char* instruccion = list_get(instrucciones->instrucciones, instrucciones->puntero_instruccion_actual);
//     instrucciones->puntero_instruccion_actual++;
//     return instruccion;
// }

// char* obtener_instruccion_pedida(uint32_t pid, uint32_t pc){

//     t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
//     instrucciones->puntero_instruccion_actual = pc;
//     proceso->metricas->instrucciones_solicitadas++;
//     return obtener_siguiente_instruccion (instrucciones);
// }

char* obtener_instruccion_pedida(uint32_t pid, uint32_t pc){

    t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
    if (!proceso) {
       //log_error(logger_memoria, "## PID %u no encontrado al pedir instrucción", pid);
       return NULL;
    }
    proceso->metricas->instrucciones_solicitadas++;

    if (!proceso->instrucciones) {
        //log_error(logger_memoria, "## Lista de instrucciones NO inicializada");
        return NULL;
    }

    if (pc >= list_size(proceso->instrucciones)){
        //log_warning(logger_memoria, "## CPU intento acceder a una instruccion no disponible");
        return NULL;
    }

    return list_get(proceso->instrucciones, pc);
}

// Falta hacer free a lo que retorna, devuelve uint8_t* osea que se puede recorrer byte por byte por aritmetica de punteros
char* leer_memoria(uint32_t pid, uint32_t direccion_fisica, uint32_t cantidad_de_bytes){


   if (direccion_fisica + cantidad_de_bytes > config_memoria.tam_memoria) {
       //log_error(logger_memoria, "## Acceso fuera de los límites de memoria");

       return NULL;
   }
   char* buffer = malloc(cantidad_de_bytes+1);     
   memcpy(buffer, memoria_principal + direccion_fisica, cantidad_de_bytes);
   buffer[cantidad_de_bytes]= '\0';
  
   t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
   if (proceso != NULL) {
       proceso->metricas->lecturas++;
   }

   if( strlen(buffer) == 0){
        free(buffer);
        return NULL;
   }else {
        log_info(logger_memoria, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d", pid, direccion_fisica, cantidad_de_bytes);
   }
   return buffer;
}



void escribir_memoria(uint32_t pid, uint32_t direccion_fisica, char* datos, uint32_t cantidad_de_bytes) {

    memcpy(memoria_principal + direccion_fisica, datos, cantidad_de_bytes);

    t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
    if (proceso != NULL) {
        proceso->metricas->escrituras++;
    }

    log_info(logger_memoria, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d", pid, direccion_fisica, cantidad_de_bytes);
    //log_debug(logger_memoria, "Datos escritos: %s", datos);
}


int memory_dump(uint32_t pid) {

    t_proceso_memoria* proceso = obtener_proceso_por_pid(pid);
    if (!proceso) {
        log_info(logger_memoria, "## PID: %d - Dump fallido: proceso no encontrado", pid);
        return -1;
    }

    // time_t now = time(NULL);
    // struct tm* tm_info = localtime(&now);

    // Armado del nombre de archivo con timestamp HH:MM:SS:ms
    struct timeval tv;
    gettimeofday(&tv, NULL);
    struct tm* tm_info = localtime(&tv.tv_sec);
    int millis = tv.tv_usec / 1000;

    char filename[256];
    snprintf(filename, sizeof(filename), "%s%d-%02d:%02d:%02d:%03d.dmp", config_memoria.dump_path, pid, tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec, millis);
    // snprintf(filename, sizeof(filename), "%s%d-%04d:%02d:%02d:%02d:%02d:%02d.dmp", config_memoria.dump_path, pid,
    //          tm_info->tm_year + 1900, tm_info->tm_mon + 1, tm_info->tm_mday,
    //          tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec);


    //log_debug(logger_memoria, "Nombre archivo dump: %s", filename);

    FILE* dump_file = fopen(filename, "wb");
    if (!dump_file) {
        log_info(logger_memoria, "## PID: %d - Error creando archivo dump", pid);
        return -1;
    }

    uint32_t paginas_necesarias = proceso->paginas_necesarias;
    uint32_t tam_pagina = config_memoria.tam_pagina;
    uint32_t tamanio_proceso = proceso->tamanio;
    uint32_t bytes_restantes = tamanio_proceso;

    for (uint32_t pagina = 0; pagina < paginas_necesarias; pagina++) {
        uint32_t bytes_a_escribir = bytes_restantes >= tam_pagina ? tam_pagina : bytes_restantes;
        int frame = obtener_frame_de_pagina(proceso, pagina);

        if (frame != -1) {
            char* pag = malloc(tam_pagina);
            uint32_t direccion_fisica = frame * tam_pagina;
            memcpy(pag, memoria_principal + direccion_fisica, bytes_a_escribir);

            for (uint32_t i = 0; i < bytes_a_escribir; i++) {
                if (pag[i] == 0) {
                    pag[i] = '\0';   // ya es nulo, pero marcamos el final del string
                    break;           // cortamos en el primer nulo
                }
            }

            fwrite(pag, 1, strlen(pag), dump_file);
            free(pag);
        } else {
            
            uint8_t* zeros = calloc(1, bytes_a_escribir);
            fwrite(zeros, 1, bytes_a_escribir, dump_file);
            free(zeros);
        }

        bytes_restantes -= bytes_a_escribir;
    }

    fclose(dump_file);

    log_info(logger_memoria, "## PID: %d - Memory Dump solicitado", pid);

    return 0;
}



//la implemente porque pow devuelve double y no me gusta
uint32_t potencia(uint32_t base, uint32_t exp) { 
    uint32_t resultado = 1;
    for (uint32_t i = 0; i < exp; i++) {
        resultado *= base;
    }
    return resultado;
}

