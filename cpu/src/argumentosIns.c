#include "argumentosIns.h"


// ====== Funciones para deserializar argumentos de instrucciones ====== 

ArgsWRITE* deserializar_write(t_buffer* buffer) {

    ArgsWRITE* args = malloc(sizeof(ArgsWRITE));

    buffer_read(buffer, &args->direccion, sizeof(uint32_t));
    args->valor = buffer_read_string(buffer);

    return args;
}

ArgsREAD* deserializar_read(t_buffer* buffer) {

    ArgsREAD* args = malloc(sizeof(ArgsREAD));

    buffer_read(buffer, &args->direccion, sizeof(uint32_t));
    buffer_read(buffer, &args->size, sizeof(uint32_t));

    return args;
}

ArgsGOTO* deserializar_goto(t_buffer* buffer) {
    
    ArgsGOTO* args = malloc(sizeof(ArgsGOTO));

    buffer_read(buffer, &args->direccion, sizeof(uint32_t));

    return args;
}

ArgsIO* deserializar_io(t_buffer* buffer) {
    
    ArgsIO* args = malloc(sizeof(ArgsIO));

    args->dispositivo = buffer_read_string(buffer);
    buffer_read(buffer, &args->tiempo, sizeof(uint32_t));

    return args;
}

ArgsINIT_PROC* deserializar_init_proc(t_buffer* buffer) {

    ArgsINIT_PROC* args = malloc(sizeof(ArgsINIT_PROC));

    args->nombre_proceso = buffer_read_string(buffer);
    buffer_read(buffer, &args->tamanio, sizeof(uint32_t));

    return args;
}
