#ifndef MAIN_CPU_H
#define MAIN_CPU_H

#include <utils/common-utils.h>
#include "peticioneskernel.h"
#include "cache.h"
#include "tlb.h"

typedef struct {
    int ip_memoria;
    int puerto_memoria;
    int ip_kernel;
    int puerto_kernel_dispatch;
    int puerto_kernel_interrupt;
    int entradas_tlb;
    char* reemplazo_tlb;
    int entradas_cache;
    char* reemplazo_cache;
    int retardo_cache;
    char* log_level;
}t_config_cpu;

extern t_config_cpu* config_cpu;
extern t_cache* cache;
extern t_tlb* tlb;


t_config_cpu* cargar_configuracion(char* path) {
    
    t_config* config_file = config_create(path);
    t_config_cpu* config = malloc(sizeof(t_config_cpu));
    
    // Cargar valores
    config->ip_memoria = strdup(config_get_string_value(config_file, "IP_MEMORIA"));
    config->puerto_memoria = strdup(config_get_string_value(config_file, "PUERTO_MEMORIA"));
    config->ip_kernel = strdup(config_get_string_value(config_file, "IP_KERNEL"));

    config->puerto_kernel_dispatch = strdup(config_get_string_value(config_file, "PUERTO_KERNEL_DISPATCH"));
    config->puerto_kernel_interrupt = strdup(config_get_string_value(config_file, "PUERTO_KERNEL_INTERRUPT"));

    config->entradas_tlb = config_get_int_value(config_file, "ENTRADAS_TLB");
    config->reemplazo_tlb = strdup(config_get_string_value(config_file, "REEMPLAZO_TLB"));

    config->entradas_cache = strdup(config_get_string_value(config_file, "ENTRADAS_CACHE"));
    config->reemplazo_cache = strdup(config_get_string_value(config_file, "REEMPLAZO_CACHE"));

    config->retardo_cache = config_get_int_value(config_file, "RETARDO_CACHE");
    config->log_level = strdup(config_get_string_value(config_file, "LOG_LEVEL"));

    config_destroy(config_file);
    return config;
}


#endif