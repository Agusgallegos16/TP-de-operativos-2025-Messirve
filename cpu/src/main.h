#ifndef MAIN_CPU_H
#define MAIN_CPU_H


#include <utils/common-utils.h>
#include "peticioneskernel.h"
#include "cache.h"
#include "tlb.h"
#include "estructuras.h"
#include "conexiones.h"

void handle_shutdown_signal(int signum);

#endif