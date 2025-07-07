#ifndef MAIN_MEMORIA_H
#define MAIN_MEMORIA_H
#include "paginacion.h"

//extern: avisa que la variable se encuentra en otro .c
extern t_log* logger;

extern uint32_t cantidad_frames;
extern uint32_t frames_libres;
extern bool* bitmap_frames; // 1 = ocupado, 0 = libre


#endif