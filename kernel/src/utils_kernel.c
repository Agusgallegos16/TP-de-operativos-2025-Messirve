#include "utils_kernel.h"
#include <libgen.h> 
#include "syscalls.h"   

char* generar_path_log(const char* path_config) {
    // Copiamos el path para no modificar el original
    char* config_path_copy = strdup(path_config);

    // Obtenemos solo el nombre del archivo (ej: "kernel_fifo.config")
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

bool inicializar_modulos_principales(int argc, char* argv[]) {
    if (argc < 2) {
        // No podemos usar el logger aún, así que usamos printf.
        printf("Error: Faltan argumentos. Uso: %s [RUTA_CONFIG] [...\n", argv[0]);
        return false;
    }

    char* path_config = argv[1];
    config_kernel = cargar_configuracion(path_config);
    if (config_kernel == NULL) {
        printf("Error al cargar la configuración desde %s\n", path_config);
        return false;
    }

    char* path_log = generar_path_log(path_config);
    logger = iniciar_logger_kernel(config_kernel, path_log, "kernel");
    if (logger == NULL) {
        printf("Error al iniciar el logger en %s\n", path_log);
        free(path_log);
        return false;
    }
    
    
    free(path_log);
    return true;
}