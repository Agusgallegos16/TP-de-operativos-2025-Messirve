#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H
#include <utils/common-utils.h>

typedef struct{
    char* ip_memoria;
    char* puerto_memoria;
    char* puerto_escucha_dispatch;
    char* puerto_escucha_interrupt;
    char* puerto_escucha_io;
    char* algoritmo_corto_plazo;
    char* algoritmo_ingreso_a_ready;
    uint32_t estimacion_inicial;
    double alfa;
    uint32_t tiempo_suspension;
    char* log_level;
} t_config_kernel;

typedef enum {
    NEW,
    READY,
    EXECUTE,
    EXIT,
    BLOCKED,
    SUSP_BLOCKED,
    SUSP_READY
} t_estado;


typedef struct pcb{
    uint32_t pid;
    uint32_t programCounter;
    uint32_t tamanio;
    char* archivo_pseudocodigo; // no se si es necesario, creo que no
    t_estado estado;
    t_dictionary* metricas_estado;
    t_dictionary* metricas_tiempo;
    pthread_mutex_t mutex_pcb;
    double burst_estimado;
    double burst_restante;
    uint64_t tiempo_inicio_estado; // timestamp al entrar al estado actual
    //para manejar desalojo
    int cpu_socket; // socket de la CPU donde ejecuta
    uint32_t tiempo_inicio_ejecucion; //timestap cuando comienza a ejecutar
    char* dispositivo_io;
    uint32_t tiempo_bloqueo_io;
} t_pcb;

typedef struct{
    int socket_dispatch;
    int socket_interrupt;
    char* id;
    bool disponible;
    t_pcb* pcb_asignado;
} t_cpu_conectada;

//Estructura que guarda la info de los dispositivos IO conectados


typedef struct{
    //corto plazo
    t_list* cpus_conectadas;
    t_list* dispositivos;
    t_list* procesos_en_ejecucion;
    t_queue* cola_ready;
    pthread_mutex_t mutex_ready;
    pthread_mutex_t mutex_execute;
    pthread_mutex_t mutex_cpu;
    sem_t semaforo_ready;
    //medio plazo
    t_queue* cola_susp_ready;
    t_queue* cola_susp_blocked;
    pthread_mutex_t mutex_susp;
    //largo plazo
    t_queue* cola_new;
    t_queue* cola_exit;
    pthread_mutex_t mutex_new;
    pthread_mutex_t mutex_exit;
    sem_t semaforo_new;
    sem_t sem_largo_plazo;
} t_planificadores;

typedef struct{
    t_list* dispositivos;
    t_dictionary* colas_de_espera;
    pthread_mutex_t mutex;
    t_planificadores* planificador;
}t_io_manager;
typedef struct{
    char* nombre;
    int socket;
    bool disponible;
    uint32_t pid_proceso_actual;
    pthread_mutex_t mutex;
    t_io_manager* io_manager;
} t_dispositivo_io;

//para syscalls
typedef struct {
    uint32_t pid;
    uint32_t pc;
    int tamanio;
    char* path;
} t_syscall_init_proc;

typedef struct {
    uint32_t pid;
    uint32_t pc;
    uint32_t tiempo_bloqueo;
    char* nombre_dispositivo;
} t_syscall_io;

typedef struct {
    uint32_t pid;
    uint32_t pc;
} t_syscall_exit;

typedef struct{
    int cpu_dispatch;
    int cpu_interrupt;
    int socket_io;
} t_sockets;

typedef struct {
    int socket_cliente;
    t_planificadores* planificador;
    t_io_manager* io_manager;
} t_args_conexion_cpu;

typedef struct {
    int socket_cliente;
    t_io_manager* io_manager;
} t_args_conexion_io;

typedef struct {
    t_planificadores* planificador;
    t_io_manager* io_manager;
} t_args_servidores;

#endif