#ifndef MAIN_SWAP_H
#define MAIN_SWAP_H

#include <unistd.h>     // truncate
#include <fcntl.h>      // open
#include <sys/stat.h>   // permisos
#include "paginacion.h"


void inicializar_swap();
int suspender_proceso_mutex (uint32_t pid);
int subir_proceso_desde_swap_mutex(uint32_t pid);
void eliminar_paginas_de_proceso_en_swap(uint32_t pid);
void liberar_swap();




#endif