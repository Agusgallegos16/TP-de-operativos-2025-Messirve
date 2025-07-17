#ifndef UTILS_KERNEL_H
#define UTILS_KERNEL_H
#include "syscalls.h"
#include "conexiones_kernel.h"

char* generar_path_log(const char* path_config);
bool inicializar_modulos_principales(int argc, char* argv[]);

#endif