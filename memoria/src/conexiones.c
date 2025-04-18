#include "main.h"
#include "conexiones.h"

// Logger global (dsp cambiarlo y usar el de main)
extern t_log* logger;

//cliente para conexion con kernel 

int crear_conexion() {

    struct addrinfo hints, *server_info;
    memset(&hints, 0, sizeof(hints));
    
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    // prueba dsp modificar para usar el config bien
    //traduce IP y puero a estructura para conectar
    getaddrinfo("127.0.0.1", "8002", &hints, &server_info);

    //crear el socket del cliente
    int socket_kernel = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    //intenta conectar con el cliente
    if(connect(socket_kernel, server_info->ai_addr, server_info->ai_addrlen ) != 0 )
    {
        log_error(logger, "no se pudo conectar al Kernel");
        return -1;
    }

    log_info(logger, "Conectado al Kernel");
    freeaddrinfo(server_info);

    //Handshake
    t_handshake handshake = HANDSHAKE_MEMORIA_KERNEL;

    //envia el handshaje
    send(socket_kernel, &handshake, sizeof(t_handshake), 0);
    log_info(logger, "Handshake enviado a kernel");

    t_handshake respuesta;

    //espera la respuesta del kernel
    recv(socket_kernel, &respuesta, sizeof(t_handshake), MSG_WAITALL);

    if(respuesta == HANDSHAKE_OK_CONTINUE)
        log_info(logger, "handshake exitoso con el kernel");
    else
        log_info(logger, "handshake fallido con el kernel");

    return 0;


    


    return 0;
}