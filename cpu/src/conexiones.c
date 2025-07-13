#include "conexiones.h"

int conectar_a_kernel(const char* puerto, const char* ip, t_log* logger, char* id_cpu, const char* servidor) {

    struct addrinfo hints, *server_info;
    memset(&hints, 0, sizeof(hints));
    
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    getaddrinfo(ip, puerto, &hints, &server_info);

    //crear el socket del cliente
    int socket_cliente = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    //intenta conectar con el cliente
    if(connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen ) != 0 )
    {
        log_error(logger, "No se pudo conectar a Kernel %s", servidor);
        return -1;
    }

    log_info(logger, "Conectado a Kernel");
    freeaddrinfo(server_info);

    // Enviar identificador de modulo
    t_handshake handshake = HANDSHAKE_cpu;
    if (send(socket_cliente, &handshake, sizeof(t_handshake), 0) == -1) {
        log_error(logger, "Error al enviar handshake a Kernel %s", servidor);
        close(socket_cliente);
        return -1;
    }
    log_info(logger, "Handshake CPU enviado a Kernel %s", servidor);

    // Enviar identificador numérico
    if (send(socket_cliente, &id_cpu, sizeof(int), 0) == -1) {
        log_error(logger, "Error al enviar ID a Kernel %s", servidor);
        close(socket_cliente);
        return -1;
    }
    
    // Espera la respuesta del Kernel
    t_handshake respuesta;
    recv(socket_cliente, &respuesta, sizeof(t_handshake), MSG_WAITALL);

    if(respuesta == HANDSHAKE_OK_CONTINUE){
        log_info(logger, "Handshake exitoso con Kernel %s", servidor);
        return socket_cliente;
    }
    else{
        log_info(logger, "Handshake fallido con Kernel %s", servidor);
        return -1;
    }    

}
