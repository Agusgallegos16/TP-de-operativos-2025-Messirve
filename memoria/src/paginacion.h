#ifndef MEMORIA_PAGINACION_H
#define MEMORIA_PAGINACION_H

#include "memoria_utils.h"
#include "main.h"
#include "estructuras.h"

void inicializar_frames();
bool hay_frames_suficientes(uint32_t paginas_necesarias);
void liberar_frame(int i);
int obtener_frame_libre();
t_tabla* crear_tabla (uint32_t nivel);
void destruir_tabla(t_tabla* tabla, uint32_t nivel);


#endif