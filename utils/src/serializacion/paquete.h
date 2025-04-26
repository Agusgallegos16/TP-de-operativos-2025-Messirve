// /* // Bibliotecas usada para enviar buffers y mensajes entre modulos
// #ifndef PAQUETE_H
// #define PAQUETE_H

// // Bibliotecas 
// #include <utils/common-utils.h>
// // #include <serializacion/buffer.h>


// typedef struct {
//     uint32_t size; // Tamaño 
//     uint32_t offset; // Desplazamiento dentro del payload
//     void* stream; // Payload
// } t_buffer;

// /**
//  * @brief Crea un buffer vacío con un tamaño inicial dado y offset en 0.
//  * 
//  * @param size Tamaño inicial del buffer en bytes.
//  * @return Puntero al buffer creado.
//  */

// t_buffer *buffer_create(void);

// /**
//  * @brief Libera la memoria asociada a un buffer.
//  * 
//  * @param buffer Puntero al buffer a liberar.
//  */


// void buffer_destroy(t_buffer *buffer);

// /**
//  * @brief Agrega un bloque de datos al buffer en la posición actual y avanza el offset.
//  * 
//  * @param buffer Puntero al buffer.
//  * @param data Puntero al bloque de datos a copiar.
//  * @param size Cantidad de bytes a agregar.
//  */


// void buffer_add(t_buffer *self, void *streamToAdd, int size);

// /**
//  * @brief Lee un bloque de datos desde el buffer y avanza el offset.
//  * 
//  * @param buffer Puntero al buffer.
//  * @param data Dirección donde se guardarán los datos leídos.
//  * @param size Cantidad de bytes a leer.
//  */


// t_buffer *buffer_read(t_buffer *self, void *dest, int size, t_log* logger);


// void buffer_add_string(t_buffer *self, char *stringToAdd);

// char *buffer_read_string(t_buffer *self, t_log* logger);



// // Tipos
// // Headers de mensajes para ser enviados en los paquetes
// enum header
// {   
//     HEADER_archivo_creado,
//     HEADER_archivo_existe_en_filesystem,
//     HEADER_archivo_no_existe_en_filesystem,
//     HEADER_consulta_existencia_archivo,
//     HEADER_compactar,
//     HEADER_crear_segmento,
//     HEADER_eliminar_segmento,
//     HEADER_error,
//     HEADER_escritura_finalizada,
//     HEADER_instruccion_movin,
//     HEADER_instruccion_movout,
//     HEADER_instruccion_io,
//     HEADER_instruccion_fopen,
//     HEADER_instruccion_fclose,
//     HEADER_instruccion_fseek,
//     HEADER_instruccion_fread,
//     HEADER_instruccion_fwrite,
//     HEADER_instruccion_ftruncate,
//     HEADER_instruccion_wait,
//     HEADER_instruccion_signal,
//     HEADER_instruccion_create_segment,
//     HEADER_instruccion_delete_segment,
//     HEADER_instruccion_yield,
//     HEADER_instruccion_exit,
//     HEADER_tiempo_io,
//     HEADER_dispositivo_io,
//     HEADER_lectura_finalizada,
//     HEADER_lista_instrucciones,
//     HEADER_memoria_compactada,
//     HEADER_memoria_insuficiente,
//     HEADER_necesita_compactacion,
//     HEADER_out_of_memory,
//     HEADER_pcb_a_ejecutar,
//     HEADER_pid,
//     HEADER_proceso_bloqueado,
//     HEADER_proceso_desalojado,
//     HEADER_proceso_terminado,
//     HEADER_segmento_creado,
//     HEADER_segmento_destruido,
//     HEADER_segmentation_fault,
//     HEADER_solicitud_creacion_archivo,
//     HEADER_solicitud_escribir_archivo,
//     HEADER_solicitud_finalizacion_proceso,
//     HEADER_solicitud_inicializacion_proceso,
//     HEADER_solicitud_leer_archivo,
//     HEADER_solicitud_modificar_tamanio_archivo,
//     HEADER_tabla_segmentos,
//     HEADER_tamanio_archivo_modificado,
   
//     HEADER_solicitud_memoria_lectura,
//     HEADER_memoria_confirmacion_lectura,
//     HEADER_solicitud_memoria_escritura,
//     HEADER_memoria_confirmacion_escritura
// };
// typedef enum header t_header;

// // Handshakes de los distintos servidores y clientes
// enum handshake 
// {
//     HANDSHAKE_consola,
//     HANDSHAKE_kernel,
//     HANDSHAKE_memoria,
//     HANDSHAKE_cpu,
//     HANDSHAKE_interrupt,
//     HANDSHAKE_dispatch,
//     HANDSHAKE_filesystem,
//     HANDSHAKE_sin_asignar, 
//     HANDSHAKE_io,
//     HANDSHAKE_OK_CONTINUE         //Lo responde el kernel si todo esta bien 
// };
// typedef enum handshake t_handshake;


// // Prototipos
// /*
//  * @brief Envía un buffer previamente serializado, asignándole un header en su envío
//  *
//  * @example stream_send_buffer(socketModuloDestinatario, header, bufferSerializado);
//  */

// void paquete_crear_y_enviar(int toSocket, uint8_t header, t_buffer *buffer, t_log* logger);

// /*
//  * @brief Envía solamente el header del buffer (sin payload)
//  *
//  * @example stream_send_empty_buffer(socketModuloDestinatario, header,logger);
//  */

// void paquete_crear_y_enviar_vacio(int toSocket, uint8_t header, t_log* logger);

// /*
//  * @brief Recibe solamente el payload (stream de bytes) del buffer enviado
//  *
//  * @example stream_recv_buffer(socketModuloRemitente, destBuffer);
//  */


// void stream_recv_buffer(int fromSocket, t_buffer *destBufferm, t_log* logger);

// /*
//  * @brief En combinación con stream_recv_header/1, recibe un buffer que se
//  * sabe que vendrá con un payload vacío. En otras palabras, útil para casos en
//  * que se quiera recibir solamente un header (sin payload)
//  *
//  * @example stream_recv_header(socketModuloRemitente);
//  *          stream_recv_empty_buffer(socketModuloRemitente);
//  */

// void stream_recv_empty_buffer(int fromSocket, t_log* logger);

// /*
//  * @brief Recibe solamente el header del buffer enviado
//  *
//  * @example stream_recv_header(socketModuloRemitente);
//  */

// uint8_t stream_recv_header(int fromSocket, t_log* logger);


// // #endif

//  */