#include "cicloInstruccion.h"
#include "peticioneskernel.h"

//dependiendo del header que recibo, me fijo si uso una funcion para recibir pcb
t_pcb* recibir_instruccion_kernel(int socket){

    // recibo el buffer
    t_buffer* buffer = buffer_create();
    stream_recv_buffer (socket, buffer);
    t_pcb* pcb = deserializar_pcb(buffer);

    buffer_destroy(buffer);

    return pcb;
}

t_instruccion* buscar_proxima_instruccion(t_pcb* pcb, int socket_memoria){

    // para enviar pcb a memoria
    // Serializamos el PCB
    t_buffer *buffer_serializado = serializar_pcb(pcb);

    // Usamos el header definido para este propósito 
    uint8_t header = HEADER_pcb_a_ejecutar;

    // Enviamos el paquete
    paquete_crear_y_enviar(socket_memoria, header, buffer_serializado);

    // Liberamos el buffer después de enviar
    free(buffer_serializado->stream);
    free(buffer_serializado);

    // recibo el char que contiene a la instruccion
    // Paso 1: recibo el header
    uint8_t header = stream_recv_header(socket_memoria);

    // acá se van a deserializar la instruccion y sus argumentos
    t_instruccion* instr = malloc(sizeof(t_instruccion));

    // funcion que verifica el header, y dependiendo de la instruccion que llego, hace lo que le pideron.
    // verificarInstruccion(header); ----> falta implementar, es para meter todo lo que viene ahora, ahi

    switch (header)
    {
        // los return son para cuando arme la funcion

        case HEADER_instruccion_NOOP:
            // Representa la instrucción No Operation, es decir, va a consumir solamente el tiempo del 
            // ciclo de instrucción.
            stream_recv_empty_buffer(socket_memoria);
            
            instr->nombre = header;
            instr->argumentos = NULL;
            

            break;


        case HEADER_instruccion_WRITE:
        // (Dirección, Datos): Escribe los datos del parámetro datos en la dirección física obtenida
        // a partir de la dirección lógica que se encuentra en el parámetro Dirección, el campo
        // datos será siempre una cadena de caracteres sin espacios.
            t_buffer *buffer = malloc(sizeof(t_buffer));
            stream_recv_buffer(socket_memoria, buffer);

            deserializar_instruccion(buffer, header);

            break;
        //deserializar

        
        case HEADER_instruccion_READ:
        // (Dirección, Tamaño): Lee el valor de memoria correspondiente a la dirección física obtenida 
        // a partir de la dirección lógica que se encuentra en el parámetro Dirección, de un tamaño
        // determinado por el parámetro Tamaño y lo imprime por pantalla y en el Log 
        // Obligatorio correspondiente.
            t_buffer *buffer = malloc(sizeof(t_buffer));
            stream_recv_buffer(socket_memoria, buffer);
        
            deserializar_instruccion(buffer, header);
            
            break;
        
        
        case HEADER_instruccion_GOTO:
        // (Valor): Actualiza el PC o Program Counter del proceso al valor pasado por parámetro.
            t_buffer *buffer = malloc(sizeof(t_buffer));
            stream_recv_buffer(socket_memoria, buffer);

            deserializar_instruccion(buffer, header);

            break;
    

        case HEADER_instruccion_IO:
        // (Dispositivo, Tiempo)
            t_buffer *buffer = malloc(sizeof(t_buffer));
            stream_recv_buffer(socket_memoria, buffer);

            deserializar_instruccion(buffer, header);

            break;
    
    
        case HEADER_instruccion_INIT_PROC:
        // (Archivo de instrucciones, Tamaño)
            t_buffer *buffer = malloc(sizeof(t_buffer));
            stream_recv_buffer(socket_memoria, buffer);

            deserializar_instruccion(buffer, header);

            break;
    

        case HEADER_instruccion_DUMP_MEMORY:
            stream_recv_empty_buffer(socket_memoria);

            instr->nombre = header;
            instr->argumentos = NULL;

            break;
    

        case HEADER_instruccion_EXIT:
            stream_recv_empty_buffer(socket_memoria); 
    
            instr->nombre = header;
            instr->argumentos = NULL;
    
            break;
    

        default:
            free(instr);
            return NULL;

    // logear un error de header incorrecto (no es una instruccion)
    }

    // Liberar buffer
    free(buffer->stream);
    free(buffer);

    return instr;

}

//ya tengo la instruccion, ahora dependiendo de que sea, la ejecuto
bool ejecutar_siguiente_instruccion(t_instruccion* instruccion, t_log* logger){

    switch (instruccion->header) {
        case HEADER_instruccion_NOOP:
            sleep(250);  // asi estaba en config
            log_info(logger," PID: <PID> - Ejecutando: NOOP");

            break;
        case HEADER_instruccion_WRITE:
            ejecutar_write((ArgsWRITE*) instruccion->argumentos);
            // ver si esto no va dentro de ejecutar, pq para mostrar los argumentos los tengo que deserializar
            log_info(logger," PID: <PID> - Ejecutando: WRITE - <%u> - <%s>", instruccion->argumentos);

            
            break;
        case HEADER_instruccion_READ:
            ejecutar_read((ArgsREAD*) instruccion->argumentos);
            break;
        case HEADER_instruccion_GOTO:
            ejecutar_goto((ArgsGOTO*) instruccion->argumentos);
            break;
        case HEADER_instruccion_IO:
            ejecutar_io((ArgsIO*) instruccion->argumentos);
            break;
        case HEADER_instruccion_INIT_PROC:
            ejecutar_init_proc((ArgsINIT_PROC*) instruccion->argumentos);
            break;
        case HEADER_instruccion_DUMP_MEMORY:
            ejecutar_dump();
            break;
        case HEADER_instruccion_EXIT:
            ejecutar_exit();
            break;
    }

    return false;
}
    


// instruccion_destroy(t_instruccion* instruccion){
    
//}


// ====== Funciones para castear instrucciones ====== (usan op_code en vez de t_header, CAMBIAR)

// estas funciones usan un t_instruccion con string en vez de header

t_instruccion* crear_instruccion_NOOP() {
    t_instruccion* instr = malloc(sizeof(t_instruccion));
    instr->nombre = strdup("NOOP");
    instr->argumentos = NULL;
    return instr;
}

t_instruccion* crear_instruccion_WRITE(uint32_t direccion, const char* valor) {
    ArgsWRITE* args = malloc(sizeof(ArgsWRITE));
    args->direccion = direccion;
    args->valor = strdup(valor);

    t_instruccion* instr = malloc(sizeof(t_instruccion));
    instr->nombre = strdup("WRITE");
    instr->argumentos = args;
    return instr;
}

t_instruccion* crear_instruccion_READ(uint32_t direccion, uint32_t size) {
    ArgsREAD* args = malloc(sizeof(ArgsREAD));
    args->direccion = direccion;
    args->size = size;

    t_instruccion* instr = malloc(sizeof(t_instruccion));
    instr->nombre = strdup("READ");
    instr->argumentos = args;
    return instr;
}

t_instruccion* crear_instruccion_GOTO(uint32_t direccion) {
    ArgsGOTO* args = malloc(sizeof(ArgsGOTO));
    args->direccion = direccion;

    t_instruccion* instr = malloc(sizeof(t_instruccion));
    instr->nombre = strdup("GOTO");
    instr->argumentos = args;
    return instr;
}

t_instruccion* crear_instruccion_IO(const char* dispositivo, uint32_t tiempo) {
    ArgsIO* args = malloc(sizeof(ArgsIO));
    args->dispositivo = strdup(dispositivo);
    args->tiempo = tiempo;

    t_instruccion* instr = malloc(sizeof(t_instruccion));
    instr->nombre = strdup("IO");
    instr->argumentos = args;
    return instr;
}

t_instruccion* crear_instruccion_INIT_PROC(const char* nombre_proc, uint32_t tamanio) {
    ArgsINIT_PROC* args = malloc(sizeof(ArgsINIT_PROC));
    args->nombre_proceso = strdup(nombre_proc);
    args->tamanio = tamanio;

    t_instruccion* instr = malloc(sizeof(t_instruccion));
    instr->nombre = strdup("INIT_PROC");
    instr->argumentos = args;
    return instr;
}

t_instruccion* crear_instruccion_DUMP_MEMORY() {
    t_instruccion* instr = malloc(sizeof(t_instruccion));
    instr->nombre = strdup("DUMP_MEMORY");
    instr->argumentos = NULL;
    return instr;
}

t_instruccion* crear_instruccion_EXIT() {
    t_instruccion* instr = malloc(sizeof(t_instruccion));
    instr->nombre = strdup("EXIT");
    instr->argumentos = NULL;
    return instr;
}


// ====== Funciones para deserializar instrucciones ====== 

ArgsWRITE* deserializar_write(t_buffer* buffer) {
    void* stream = buffer->stream + buffer->offset;

    ArgsWRITE* args = malloc(sizeof(ArgsWRITE));

    memcpy(&args->direccion, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    uint32_t tam_valor;
    memcpy(&tam_valor, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    args->valor = malloc(tam_valor + 1);
    memcpy(args->valor, stream, tam_valor);
    args->valor[tam_valor] = '\0';

    return args;
}

ArgsREAD* deserializar_read(t_buffer* buffer) {
    void* stream = buffer->stream + buffer->offset;

    ArgsREAD* args = malloc(sizeof(ArgsREAD));

    memcpy(&args->direccion, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    memcpy(&args->size, stream, sizeof(uint32_t));

    return args;
}

ArgsGOTO* deserializar_goto(t_buffer* buffer) {
    void* stream = buffer->stream + buffer->offset;

    ArgsGOTO* args = malloc(sizeof(ArgsGOTO));
    memcpy(&args->direccion, stream, sizeof(uint32_t));

    return args;
}

ArgsIO* deserializar_io(t_buffer* buffer) {
    void* stream = buffer->stream + buffer->offset;

    ArgsIO* args = malloc(sizeof(ArgsIO));

    uint32_t len_disp;
    memcpy(&len_disp, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    args->dispositivo = malloc(len_disp + 1);
    memcpy(args->dispositivo, stream, len_disp);
    args->dispositivo[len_disp] = '\0';
    stream += len_disp;

    memcpy(&args->tiempo, stream, sizeof(uint32_t));

    return args;
}

ArgsINIT_PROC* deserializar_init_proc(t_buffer* buffer) {
    void* stream = buffer->stream + buffer->offset;

    ArgsINIT_PROC* args = malloc(sizeof(ArgsINIT_PROC));

    uint32_t len_nombre;
    memcpy(&len_nombre, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    args->nombre_proceso = malloc(len_nombre + 1);
    memcpy(args->nombre_proceso, stream, len_nombre);
    args->nombre_proceso[len_nombre] = '\0';
    stream += len_nombre;

    memcpy(&args->tamanio, stream, sizeof(uint32_t));

    return args;
}

t_instruccion* deserializar_instruccion(t_buffer* buffer, t_header header) {
    t_instruccion* instruccion = malloc(sizeof(t_instruccion));
    instruccion->nombre = opcode;

    switch(header) {
        case HEADER_instruccion_WRITE:
            instruccion->argumentos = deserializar_write(buffer);
            break;
        case HEADER_instruccion_READ:
            instruccion->argumentos = deserializar_read(buffer);
            break;
        case HEADER_instruccion_GOTO:
            instruccion->argumentos = deserializar_goto(buffer);
            break;
        case HEADER_instruccion_IO:
            instruccion->argumentos = deserializar_io(buffer);
            break;
        case HEADER_instruccion_INIT_PROC:
            instruccion->argumentos = deserializar_init_proc(buffer);
            break;
        default:
            //fprintf(stderr, "Instrucción desconocida\n");-------> agregar un log
            free(instruccion);
            return NULL;
    }

    return instruccion;
}