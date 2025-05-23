#include "paquete.h"

// Funciones estaticas o privadas de la biblioteca


//Envia un stream con un tamanio de buffer
static void paquete_enviar(int toSocket, void *streamToSend, uint32_t bufferSize) 
{
    // Variables creadas para el sizeof
    uint8_t header = 0;
    uint32_t size = 0;
    
    ssize_t bytesSent = send(toSocket, streamToSend, sizeof(header) + sizeof(size) + bufferSize, 0);
    
    // Chequeo que se haya enviado bien el stream
    if (bytesSent == -1) {
        printf("\e[0;31m__stream_send: Error en el envío del buffer [%s]\e[0m\n", strerror(errno));
    }

    return;
}

//Crea un paquete con un header y un buffer
static void *paquete_crear(uint8_t header, t_buffer *buffer) 
{
    void *streamToSend = malloc(sizeof(header) + sizeof(buffer->size) + buffer->size);
    
    // Creamos el stream
    int offset = 0;
    memcpy(streamToSend + offset, &header, sizeof(header));
    offset += sizeof(header);
    memcpy(streamToSend + offset, &(buffer->size), sizeof(buffer->size));
    offset += sizeof(buffer->size);
    memcpy(streamToSend + offset, buffer->stream, buffer->size);
    
    return streamToSend;
}


// Funciones publicas


void paquete_crear_y_enviar(int toSocket, uint8_t header, t_buffer *buffer) 
{
    void *stream = paquete_crear(header, buffer);
    paquete_enviar(toSocket, stream, buffer->size);
    free(stream);

    return;
}


// Enviamos un buffer vacio cuando solo queremos enviar un codigo de operacion en el header
void paquete_crear_y_enviar_vacio(int toSocket, uint8_t header) 
{
    t_buffer *emptyBuffer = buffer_create();
    paquete_crear_y_enviar(toSocket, header, emptyBuffer);
    buffer_destroy(emptyBuffer);

    return;
}

void stream_recv_buffer(int fromSocket, t_buffer *destBuffer)
{
    // Recibo el size del buffer
    ssize_t msgBytes = recv(fromSocket, &(destBuffer->size), sizeof(destBuffer->size), 0);
    
    // Chequeo que el size del buffer se haya recibido correctamente
    if (msgBytes == -1) {
        printf("\e[0;31mstream_recv_buffer: Error en la recepción del buffer [%s]\e[0m\n", strerror(errno));
    } 
    else if (destBuffer->size > 0) {
        // Recibo el stream del buffer
        destBuffer->stream = malloc(destBuffer->size);
        recv(fromSocket, destBuffer->stream, destBuffer->size, 0);
    }

    return;
}

// Utilizada para recibir un mensaje con solo codigo de operacion
// Y limpiar el buffer de recv
void stream_recv_empty_buffer(int fromSocket) 
{
    t_buffer *buffer = buffer_create();
    stream_recv_buffer(fromSocket, buffer);
    buffer_destroy(buffer);

    return;
}

int stream_recv_header(int fromSocket, uint8_t* header) 
{
    ssize_t msgBytes = recv(fromSocket, header, sizeof(uint8_t), 0);
    
    // Chequeo que se haya recibido el header o codigo de operacion correctamente
    if (msgBytes == -1) {
        printf("\e[0;31mstream_recv_buffer: Error en la recepción del header [%s]\e[0m\n", strerror(errno));
    }
    
    return msgBytes;
}


int paquete_recibir(int socket, uint8_t* header_out, t_buffer** buffer_out) 
{
    // 1. Recibe el header
    int bytes = stream_recv_header(socket, header_out);  

    if (bytes == -1 || bytes == 0){
        return bytes;               //si hubo error o desconexion ni crea el buffer
    }
    // 2. Crear y recibir el buffer
    t_buffer* buffer = buffer_create(); //usa malloc asi que hay que usar buffer_destroy
    stream_recv_buffer(socket, buffer);

    *buffer_out = buffer;
    return bytes;
}

//anterior

// #include "paquete.h"

// // Funciones estaticas o privadas de la biblioteca
// // Envia un stream con un tamanio de buffer
// static void paquete_enviar(int toSocket, void *streamToSend, uint32_t bufferSize, t_log* logger) 
// {
//     // Variables creadas para el sizeof
//     uint8_t header = 0;
//     uint32_t size = 0;
    
//     ssize_t bytesSent = send(toSocket, streamToSend, sizeof(header) + sizeof(size) + bufferSize, 0);
    
//     // Chequeo que se haya enviado bien el stream
//     if (bytesSent == -1) {
//         log_error(logger, "Error en el envio del buffer"); 
//     }

//     return;
// }

// // Crea un paquete con un header y un buffer
// static void *paquete_crear(uint8_t header, t_buffer *buffer) 
// {
//     void *streamToSend = malloc(sizeof(header) + sizeof(buffer->size) + buffer->size);
    
//     // Creamos el stream
//     int offset = 0;
//     memcpy(streamToSend + offset, &header, sizeof(header));
//     offset += sizeof(header);
//     memcpy(streamToSend + offset, &(buffer->size), sizeof(buffer->size));
//     offset += sizeof(buffer->size);
//     memcpy(streamToSend + offset, buffer->stream, buffer->size);
    
//     return streamToSend;
// }

// // Funciones publicas
// void paquete_crear_y_enviar(int toSocket, uint8_t header, t_buffer *buffer, t_log* logger) 
// {
//     void *stream = paquete_crear(header, buffer);
//     paquete_enviar(toSocket, stream, buffer->size, logger);
//     free(stream);

//     return;
// }

// // Enviamos un buffer vacio cuando solo queremos enviar un codigo de operacion en el header
// void paquete_crear_y_enviar_vacio(int toSocket, uint8_t header, t_log* logger) 
// {
//     t_buffer *emptyBuffer = buffer_create();
//     paquete_crear_y_enviar(toSocket, header, emptyBuffer, logger);
//     buffer_destroy(emptyBuffer);

//     return;
// }

// void stream_recv_buffer(int fromSocket, t_buffer *destBuffer, t_log* logger)
// {
//     // Recibo el size del buffer
//     ssize_t msgBytes = recv(fromSocket, &(destBuffer->size), sizeof(destBuffer->size), 0);
    
//     // Chequeo que el size del buffer se haya recibido correctamente
//     if (msgBytes == -1) {
//         log_error(logger, "Error en la recepcion del buffer"); 
//     } 
//     else if (destBuffer->size > 0) {
//         // Recibo el stream del buffer
//         destBuffer->stream = malloc(destBuffer->size);
//         recv(fromSocket, destBuffer->stream, destBuffer->size, 0);
//     }

//     return;
// }

// // Utilizada para recibir un mensaje con solo codigo de operacion
// // Y limpiar el buffer de recv
// void stream_recv_empty_buffer(int fromSocket, t_log* logger) 
// {
//     t_buffer *buffer = buffer_create();
//     stream_recv_buffer(fromSocket, buffer, logger);
//     buffer_destroy(buffer);

//     return;
// }

// uint8_t stream_recv_header(int fromSocket, t_log* logger) 
// {
//     uint8_t header;
//     ssize_t msgBytes = recv(fromSocket, &header, sizeof(header), 0);
    
//     // Chequeo que se haya recibido el header o codigo de operacion correctamente
//     if (msgBytes == -1) {
//         log_error(logger, "Error en la recepción del header"); 
//     }
    
//     return header;
// }

