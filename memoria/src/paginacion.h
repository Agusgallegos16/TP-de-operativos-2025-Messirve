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
t_tabla* descubrir_tabla(t_proceso_memoria* proceso, t_tabla* raiz, uint32_t pagina);

void asignar_frame_a_pagina_pid(uint32_t pid, uint32_t pagina, int frame);

t_proceso_memoria* crear_proceso_mutex(uint32_t pid, uint32_t tamanio, char* archivo_pseudocodigo);

uint32_t obtener_pagina_de_tabla_de_ultimo_nivel(uint32_t pagina);
t_proceso_memoria* obtener_proceso_por_pid(uint32_t pid);
int obtener_frame_de_pagina(t_proceso_memoria* proceso, uint32_t pagina);
int obtener_frame_de_pagina_pid(uint32_t pid, uint32_t pagina);
int obtener_frame_de_pagina_y_sacar_validez(t_proceso_memoria* proceso, uint32_t pagina);
t_tabla* obtener_tabla_raiz (uint32_t pid);

void destruir_proceso_mutex(uint32_t pid);

void escribir_frame(uint32_t pid, int frame, void* datos);

void destruir_todos_los_procesos();
void liberar_bitmap_frames();
void destruir_diccionario();
// void restar_frames_libres(uint32_t cantidad);


#endif