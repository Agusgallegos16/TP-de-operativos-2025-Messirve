#ifndef MAIN_MEMORIA_H
#define MAIN_MEMORIA_H
#include "paginacion.h"
#include <unistd.h>

//extern: avisa que la variable se encuentra en otro .c
extern t_log* logger_memoria;
extern pthread_mutex_t mutex_memoria;
extern pthread_mutex_t mutex_swap;

#endif