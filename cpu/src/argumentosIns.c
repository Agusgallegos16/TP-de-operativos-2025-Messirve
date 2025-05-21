#include "argumentosIns.h"


// // ====== Funciones para deserializar argumentos de instrucciones ====== 

// ArgsWRITE* deserializar_write(t_buffer* buffer) {
//     void* stream = buffer->stream + buffer->offset;

//     ArgsWRITE* args = malloc(sizeof(ArgsWRITE));

//     memcpy(&args->direccion, stream, sizeof(uint32_t));
//     stream += sizeof(uint32_t);

//     uint32_t tam_valor;
//     memcpy(&tam_valor, stream, sizeof(uint32_t));
//     stream += sizeof(uint32_t);

//     args->valor = malloc(tam_valor + 1);
//     memcpy(args->valor, stream, tam_valor);
//     args->valor[tam_valor] = '\0';

//     return args;
// }

// ArgsREAD* deserializar_read(t_buffer* buffer) {
//     void* stream = buffer->stream + buffer->offset;

//     ArgsREAD* args = malloc(sizeof(ArgsREAD));

//     memcpy(&args->direccion, stream, sizeof(uint32_t));
//     stream += sizeof(uint32_t);
//     memcpy(&args->size, stream, sizeof(uint32_t));

//     return args;
// }

// ArgsGOTO* deserializar_goto(t_buffer* buffer) {
//     void* stream = buffer->stream + buffer->offset;

//     ArgsGOTO* args = malloc(sizeof(ArgsGOTO));
//     memcpy(&args->direccion, stream, sizeof(uint32_t));

//     return args;
// }

// ArgsIO* deserializar_io(t_buffer* buffer) {
//     void* stream = buffer->stream + buffer->offset;

//     ArgsIO* args = malloc(sizeof(ArgsIO));

//     uint32_t len_disp;
//     memcpy(&len_disp, stream, sizeof(uint32_t));
//     stream += sizeof(uint32_t);

//     args->dispositivo = malloc(len_disp + 1);
//     memcpy(args->dispositivo, stream, len_disp);
//     args->dispositivo[len_disp] = '\0';
//     stream += len_disp;

//     memcpy(&args->tiempo, stream, sizeof(uint32_t));

//     return args;
// }

// ArgsINIT_PROC* deserializar_init_proc(t_buffer* buffer) {
//     void* stream = buffer->stream + buffer->offset;

//     ArgsINIT_PROC* args = malloc(sizeof(ArgsINIT_PROC));

//     uint32_t len_nombre;
//     memcpy(&len_nombre, stream, sizeof(uint32_t));
//     stream += sizeof(uint32_t);

//     args->nombre_proceso = malloc(len_nombre + 1);
//     memcpy(args->nombre_proceso, stream, len_nombre);
//     args->nombre_proceso[len_nombre] = '\0';
//     stream += len_nombre;

//     memcpy(&args->tamanio, stream, sizeof(uint32_t));

//     return args;
// }
ArgsWRITE* deserializar_write(t_buffer* buffer) {
    ArgsWRITE* args = malloc(sizeof(ArgsWRITE));

    buffer_read(buffer, &args->direccion, sizeof(uint32_t));

    uint32_t tam_valor;
    buffer_read(buffer, &tam_valor, sizeof(uint32_t));

    args->valor = malloc(tam_valor + 1);
    buffer_read(buffer, args->valor, tam_valor);
    args->valor[tam_valor] = '\0';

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
