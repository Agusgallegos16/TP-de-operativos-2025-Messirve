#ifndef MAIN_SWAP_H
#define MAIN_SWAP_H

#include <unistd.h>     // truncate
#include <fcntl.h>      // open
#include <sys/stat.h>   // permisos
#include "paginacion.h"


void inicializar_swap();
void bajar_a_swap(t_proceso_memoria* proceso, uint32_t pagina);
void subir_desde_swap(uint32_t pid, uint32_t pagina);
void eliminar_paginas_de_proceso_en_swap(uint32_t pid);
void liberar_swap();




#endif