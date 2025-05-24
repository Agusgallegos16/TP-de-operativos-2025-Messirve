#ifndef INSTRUCCIONES_H
#define INSTRUCCIONES_H

#include "argumentosIns.h"
#include "cicloInstruccion.h"
#include "mmu.h"
#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>


// ====== Funciones para ejecutar instrucciones ======

void ejecutar_write(ArgsWRITE* args, t_log* logger, int socket_memoria);
void ejecutar_read(ArgsREAD* args, t_log* logger, int socket_memoria);
void ejecutar_goto(ArgsGOTO* args, t_pcb* pcb);
void ejecutar_io(ArgsIO* args, int socket_kernel);
void ejecutar_init_proc(ArgsINIT_PROC* args,int socket_kernel);
void ejecutar_dump_memory(int socket_kernel);
void ejecutar_exit(int socket_kernel);


#endif
