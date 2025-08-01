#include "main.h"
extern pthread_mutex_t g_mutex_lista_hilos_io;
extern t_list* g_lista_hilos_io;

int main(int argc, char* argv[]) {

    // ======= Validar Argumentos =======
    if (argc != 3) {
        fprintf(stderr, "Error: Se espera un único argumento: <nombre_dispositivo> <io>");
        return EXIT_FAILURE;
    }
        
    char* nombre_dispositivo = argv[1];
    char* id_dispositivo = argv[2];

    config = iniciar_config("io.config");
    logger = iniciar_logger_io(config,"io.log","io", id_dispositivo);

    g_lista_hilos_io = list_create();
    pthread_mutex_init(&g_mutex_lista_hilos_io, NULL);

    struct sigaction sa;
    sa.sa_handler = handle_shutdown_signal; 
    sigemptyset(&sa.sa_mask); 
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("Error al registrar el manejador de señal con sigaction");
        exit(EXIT_FAILURE);
    }

    // ======= conexión con Kernel (servidor) =========

    int socket_kernel = conectarse_con_kernel(logger, config, nombre_dispositivo);
    if (socket_kernel == -1){
        liberar_recursos(socket_kernel);
        return EXIT_FAILURE;
    }
    // ======= Atender pedidos del Kernel ========

    atender_kernel_io(socket_kernel);
    
    log_debug(logger, "Cancelando y esperando hilos de IO pendientes...");
    pthread_mutex_lock(&g_mutex_lista_hilos_io);
    for (int i = 0; i < list_size(g_lista_hilos_io); i++) {
        pthread_t* hilo = list_get(g_lista_hilos_io, i);
        pthread_cancel(*hilo); // 1. Enviamos señal de cancelación
    }
    for (int i = 0; i < list_size(g_lista_hilos_io); i++) {
        pthread_t* hilo = list_get(g_lista_hilos_io, i);
        pthread_join(*hilo, NULL); // 2. Esperamos a que terminen y limpien
    }
    pthread_mutex_unlock(&g_mutex_lista_hilos_io);

    list_destroy_and_destroy_elements(g_lista_hilos_io, free); // Liberamos la lista y los pthread_t*
    pthread_mutex_destroy(&g_mutex_lista_hilos_io);

    log_info(logger, "Módulo I/O finalizado correctamente.");
    liberar_recursos(socket_kernel);

    return 0;
}
