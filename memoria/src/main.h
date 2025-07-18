#ifndef MAIN_MEMORIA_H
#define MAIN_MEMORIA_H
#include "conexiones.h"
#include <unistd.h>

//extern: avisa que la variable se encuentra en otro .c
extern t_log* logger_memoria;
extern pthread_mutex_t mutex_frames;
extern pthread_mutex_t mutex_swap;
extern t_list* instrucciones;

#endif