#include "main.h" 
#include "conexiones.h"


// Logger global (dsp cambiarlo y usar el de main)
extern t_log* logger;


//servidor para conexion con memoria
int iniciar_servidor_kernel(const char* puerto){
    // Armar socket servidor
    struct addrinfo hints; 
    struct addrinfo* server_info;
    
    memset(&hints, 0, sizeof(hints));

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;    //Soy el servidor 


    getaddrinfo(NULL, puerto, &hints, &server_info);

    int socket_servidor = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);
    bind(socket_servidor, server_info->ai_addr, server_info->ai_addrlen);
    listen(socket_servidor, 1);


    freeaddrinfo(server_info);
    return socket_servidor;
}

void esperar_atender_memoria(int socket_servidor)
{
    struct sockaddr_in direccion_cliente;
    socklen_t tamanio_direccion = sizeof(direccion_cliente);

    //aceptar conexiones entrante de memoria 
    int socket_cliente = accept(socket_servidor, (struct sockaddr*)&direccion_cliente, &tamanio_direccion);
    log_info(logger, "Memoria conectada al Kernel :)");
    //PRUEBA
    //printf("Memoria conectada al Kernel :)");

    //recibir y validar handshake
    t_handshake handshake_recibido;
    
    recv(socket_cliente, &handshake_recibido, sizeof(t_handshake), MSG_WAITALL);

    if(handshake_recibido == HANDSHAKE_MEMORIA_KERNEL)
    {
        //PRUEBA
        //printf("Handshake recibido desde MEMORIA");
        log_info(logger, "Handshake recibo desde Memoria");
        t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
        send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
    } else {
        //PRUEBA
        //printf("Handshake INVALIDO de MEMORIA");
        log_error(logger, "Handshake invalido de Memoria");
    }


}
