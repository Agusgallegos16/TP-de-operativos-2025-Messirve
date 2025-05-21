#ifndef INSTRUCCIONES_H
#define INSTRUCCIONES_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include <cicloInstruccion.h>
#include <argumentosIns.h>
#include <mmu.h>

// ====== Funciones para ejecutar instrucciones ======

void ejecutar_write(ArgsWRITE* args);
void ejecutar_read(ArgsREAD* args);
void ejecutar_goto(ArgsGOTO* args);
void ejecutar_io(ArgsIO* args);
void ejecutar_init_proc(ArgsINIT_PROC* args);
void ejecutar_dump_memory(void);
void ejecutar_exit(void);


#endif
