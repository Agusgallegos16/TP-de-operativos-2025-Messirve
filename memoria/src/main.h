#ifndef MAIN_MEMORIA_H
#define MAIN_MEMORIA_H
#include "memoria_utils.h"

//extern: avisa que la variable se encuentra en otro .c
extern t_log* logger ;

uint32_t cantidad_frames;
bool* bitmap_frames = NULL; // 1 = ocupado, 0 = libre


#endif