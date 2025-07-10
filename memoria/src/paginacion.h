#ifndef MEMORIA_PAGINACION_H
#define MEMORIA_PAGINACION_H

#include "memoria_utils.h"
#include "main.h"
#include "estructuras.h"


void inicializar_frames();
bool hay_frames_suficientes(uint32_t paginas_necesarias);
void liberar_frame(int i);
int obtener_frame_libre();
t_tabla* crear_tabla_vacia();
t_tabla* descubrir_tabla(t_tabla* raiz, uint32_t pagina);
void asignar_frame_a_pagina(t_tabla* tabla, uint32_t pagina, int frame);
void asignar_frame_a_pagina_pid(uint32_t pid, uint32_t pagina, int frame);
void destruir_tabla(t_tabla* tabla, uint32_t nivel);
t_proceso_memoria* crear_proceso_mutex(uint32_t pid, int tamanio);
t_proceso_memoria* obtener_proceso_por_pid(uint32_t pid);
int obtener_frame_de_pagina(t_proceso_memoria proceso, uint32_t pagina);
int obtener_frame_de_pagina_y_sacar_validez(t_proceso_memoria proceso, uint32_t pagina);
void escribir_frame(int frame, void* datos);
void liberar_bitmap_frames();
void destruir_diccionario();
// void restar_frames_libres(uint32_t cantidad);


#endif