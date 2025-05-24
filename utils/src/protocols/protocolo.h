

#ifndef PROTOCOLO_H
#define PROTOCOLO_H

// Protocolo: Header(accion) + Tamaño(info) + Dato(info)

enum header  
{   
    HEADER_archivo_creado,
    HEADER_archivo_existe_en_filesystem,
    HEADER_archivo_no_existe_en_filesystem,
    HEADER_consulta_existencia_archivo,
    HEADER_compactar,
    HEADER_crear_segmento,
    HEADER_eliminar_segmento,
    HEADER_error,
    HEADER_escritura_finalizada,
    HEADER_escribir_cache,
    HEADER_pcb,

    // tipos de instrucciones
    HEADER_instruccion_NOOP,
    HEADER_instruccion_WRITE,
    HEADER_instruccion_READ,
    HEADER_instruccion_GOTO,
    HEADER_instruccion_IO,
    HEADER_instruccion_INIT_PROC,
    HEADER_instruccion_DUMP_MEMORY,
    HEADER_instruccion_EXIT,

    // agrego para cpu (se usa en kernel, pero deberia indicar motivo de la interrupcion)
    HEADER_interrupcion,
    
    HEADER_tiempo_io,
    HEADER_dispositivo_io,
    HEADER_lectura_finalizada,
    HEADER_lista_instrucciones,
    HEADER_memoria_compactada,
    HEADER_memoria_insuficiente,
    HEADER_necesita_compactacion,
    HEADER_out_of_memory,

    // para Instrucciones 
    HEADER_pcb_a_ejecutar,
    HEADER_pid,
    HEADER_proceso_bloqueado,
    HEADER_proceso_desalojado,
    HEADER_proceso_terminado,

    HEADER_segmento_creado,
    HEADER_segmento_destruido,
    HEADER_segmentation_fault,
    HEADER_solicitud_creacion_archivo,
    HEADER_solicitud_escribir_archivo,
    HEADER_solicitud_finalizacion_proceso,
    HEADER_solicitud_inicializacion_proceso,
    HEADER_solicitud_leer_archivo,
    HEADER_solicitud_modificar_tamanio_archivo,
    HEADER_tabla_segmentos,
    HEADER_tamanio_archivo_modificado,
   
    HEADER_solicitud_memoria_lectura,
    HEADER_memoria_confirmacion_lectura,
    HEADER_solicitud_memoria_escritura,
    HEADER_memoria_confirmacion_escritura
};
typedef enum header t_header;

// Handshakes de los distintos servidores y clientes
enum handshake 
{
    HANDSHAKE_consola,
    HANDSHAKE_kernel,
    HANDSHAKE_memoria,
    HANDSHAKE_cpu,
    HANDSHAKE_interrupt,
    HANDSHAKE_dispatch,
    HANDSHAKE_filesystem,
    HANDSHAKE_ok_continue,
    HANDSHAKE_io,
    HANDSHAKE_sin_asignar,
    HANDSHAKE_MEMORIA_KERNEL = 100,
    HANDSHAKE_OK_CONTINUE = 200
};
typedef enum handshake t_handshake;

#endif

