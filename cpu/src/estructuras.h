#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include <commons/collections/list.h>
#include <utils/common-utils.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libgen.h>
#include <signal.h>

typedef struct {
    char* ip_memoria;
    char* puerto_memoria;
    char* ip_kernel;
    char* puerto_kernel_dispatch;
    char* puerto_kernel_interrupt;
    int entradas_tlb;
    char* reemplazo_tlb;
    int entradas_cache;
    char* reemplazo_cache;
    int retardo_cache;
    char* log_level;
}t_config_cpu;


typedef struct entrada_cache {
    int pid;
    int nro_pagina;
    uint8_t bit_uso;
    uint8_t bit_modificado;
    char* contenido;          
    size_t tam_pagina;
    int direccion_fisica;
} t_entrada_cache;

typedef struct nodo_cache {
    t_entrada_cache* entrada;
    struct nodo_cache* siguiente;
} t_nodo_cache;

typedef struct {
    t_nodo_cache* cabeza;
    t_nodo_cache* mano;
    int capacidad;
    int cantidad;
} t_cache;


typedef struct entradas_tlb {
    uint32_t pid;
    uint32_t nro_pagina;
    uint32_t marco;
    uint64_t ultimo_acceso;
} t_entrada_tlb;


typedef struct tlb{
    t_list* entradas;
    uint32_t capacidad;
    uint32_t cantidad;
} t_tlb;


typedef struct sockets{
    int kernel_dispatch;
    int kernel_interrupt;
    int memoria;
} t_sockets;


typedef struct paginacion{
    uint32_t tam_pagina;
    uint32_t cant_niveles;
    uint32_t cant_entradas;
} t_paginacion;

typedef struct {
    uint32_t pid;
    uint32_t programCounter;
    int64_t tiempo_inicio;
} t_pcb;

typedef struct {
    uint8_t header;
    t_buffer* buffer;
} t_instruccion;

#pragma pack(push, 1)
typedef struct {
    uint8_t header;
    uint32_t pid;
} t_msg_interrupt;
#pragma pack(pop)

extern t_config_cpu* cpu_config;
extern t_cache* cache;
extern t_tlb* tlb;
extern t_log* logger;
extern t_temporal* tiempoEjecucion;
extern t_paginacion paginacion;
extern t_sockets sockets;
extern volatile sig_atomic_t g_shutdown_flag;




t_config_cpu* config_cargar(t_config* config_file);
void config_destruir();

void sockets_inicializar(t_sockets *socks, int dispatch, int interrupt, int memoria);

void solicitar_informacion_memoria(t_paginacion* paginacion);

char* generar_path_log(const char* path_config);

t_log* iniciar_logger_cpu(t_config* config, const char* id_cpu);

bool inicializar_configuracion_logger(int argc, char* argv[]);

t_pcb* deserializar_pcb(t_buffer *buffer);

t_buffer* serializar_pcb(t_pcb *pcb);

void pcb_destruir(t_pcb *pcb);

void instruccion_destruir (t_instruccion* instruccion);


#endif
