#include "recv.h"

int recv_con_interrupcion(int socket, void* buffer, size_t size) {
    fd_set read_fds;
    struct timeval timeout;
    
    while (!g_shutdown_flag) {
        FD_ZERO(&read_fds);
        FD_SET(socket, &read_fds);
        
        // Timeout corto para verificar la bandera periódicamente
        timeout.tv_sec = 1;  // Revisa cada 1 segundo
        timeout.tv_usec = 0;
        
        // Espera datos o timeout
        int ready = select(socket + 1, &read_fds, NULL, NULL, &timeout);
        
        if (ready == -1) {
            // perror("select");
            return -1;  // Error
        } else if (ready > 0 && FD_ISSET(socket, &read_fds)) {
            // ¡Datos disponibles! Llama a recv() bloqueante (no se colgará)
            return recv(socket, buffer, size, 0);
        }
        // Si timeout: vuelve a verificar g_shutdown_flag
    }
    
    // Si llegamos aquí, g_shutdown_flag == 1
    errno = EINTR;  // Indicar que fue interrumpido
    return -1;
}

int paquete_recibir_con_interrupcion(int socket, uint8_t* header_out, t_buffer** buffer_out) 
{
    // 1. Recibe el header
    int bytes = stream_recv_header_con_interrupcion(socket, header_out);  

    if (bytes == -1 || bytes == 0){
        return bytes;               //si hubo error o desconexion ni crea el buffer
    }
    // 2. Crear y recibir el buffer
    t_buffer* buffer = buffer_create(); //usa malloc asi que hay que usar buffer_destroy
    stream_recv_buffer_con_interrupcion(socket, buffer);

    *buffer_out = buffer;
    return bytes;
}

int stream_recv_header_con_interrupcion(int fromSocket, uint8_t* header) 
{
    int msgBytes = recv_con_interrupcion(fromSocket, header, sizeof(uint8_t));
    
    if (msgBytes == -1) {
        if (g_shutdown_flag) {
            // printf("Cerrando por señal...\n");
            return -1;
        }
    }
    return msgBytes;
}

void stream_recv_buffer_con_interrupcion(int fromSocket, t_buffer *destBuffer)
{
    // Recibo el size del buffer
    int msgBytes = recv_con_interrupcion(fromSocket, &(destBuffer->size), sizeof(destBuffer->size));

    if (msgBytes == -1) {
        if (g_shutdown_flag) {
            // printf("Cerrando por señal...\n");
            return;
        }
    } else if (destBuffer->size > 0) {
        // Recibo el stream del buffer
        destBuffer->stream = malloc(destBuffer->size);
        recv(fromSocket, destBuffer->stream, destBuffer->size, 0);
    }

    return;
}