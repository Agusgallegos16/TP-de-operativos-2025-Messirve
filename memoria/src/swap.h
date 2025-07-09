#ifndef MAIN_SWAP_H
#define MAIN_SWAP_H

#include <unistd.h>     // truncate
#include <fcntl.h>      // open
#include <sys/stat.h>   // permisos
#include "paginacion.h"


void inicializar_swap();
void bajar_a_swap_mutex(t_proceso_memoria proceso, uint32_t pagina);




#endif