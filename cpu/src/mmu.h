#ifndef MMU_H
#define MMU_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include <cicloInstruccion.h>
#include "interrupciones.h"

// Declaración de structs para TLB y Cache
typedef struct {
    int pid;
    uint32_t numero_pagina;
    uint32_t marco;
    uint64_t timestamp;  // Para LRU
} entrada_tlb;

typedef struct {
    int pid;
    uint32_t numero_pagina;
    uint32_t marco;
    bool uso;              // Para CLOCK
    bool modificada;       // Si la página fue modificada en caché
    void* contenido;
} entrada_cache;


// Variables globales (declaradas extern)
extern entrada_tlb* tlb;
extern int tlb_entradas;

extern entrada_cache* cache;
extern int cache_entradas;
extern int puntero_clock;
extern uint32_t tamanio_pagina;


uint32_t traducir_direccion(uint32_t direccion_logica, uint32_t pid, t_log* logger, int socket_memoria);

// Buscar un contenido (frame + desplazamiento) en la caché de páginas
int buscar_en_cache(uint32_t pid, uint32_t numero_pagina);

// Buscar el marco de una página en la TLB
int buscar_en_tlb(uint32_t nro_pagina);

// Consultar a Memoria por el marco (frame) de la página
uint32_t consultar_tablas_de_paginas(uint32_t nro_pagina, uint32_t pid);


// Prototipos de funciones
void inicializar_tlb();
void liberar_tlb();

void inicializar_cache();
void liberar_cache();


#endif