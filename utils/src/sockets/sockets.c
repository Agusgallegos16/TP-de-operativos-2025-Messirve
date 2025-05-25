#include "sockets.h"


int iniciar_servidor(const char* puerto){
    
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

void* atender_cliente(void* socket_cliente_void) {
    int socket_cliente = *((int*) socket_cliente_void);
    free(socket_cliente_void); // liberar la memoria reservada para el socket
    //recibir y validar handshake
    t_handshake handshake_recibido;
    
    recv(socket_cliente, &handshake_recibido, sizeof(t_handshake), MSG_WAITALL);

//hay q agregar algo para saber quien se conecto
    if (handshake_recibido == HANDSHAKE_kernel) {
        //agregar log de quien es el cliente
        t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
        // log_info(logger, "Conectada con kernel");
        send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
    }
    if (handshake_recibido == HANDSHAKE_cpu) {
        t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
        send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
    }
    if (handshake_recibido == HANDSHAKE_dispatch) {
        t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
        send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
    }
    if (handshake_recibido == HANDSHAKE_interrupt) {
        t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
        send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
    }
    if (handshake_recibido == HANDSHAKE_io) {
        t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
        send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
    }
    

    close(socket_cliente); // Cerrás el socket cuando terminás
    return NULL;
}

void esperar_atender_cliente(int socket_servidor, t_log* logger, const char* nombreModulo)
{
    struct sockaddr_in direccion_cliente;
    socklen_t tamanio_direccion = sizeof(direccion_cliente);

    //aceptar conexiones entrante de memoria 
    int socket_cliente = accept(socket_servidor, (struct sockaddr*)&direccion_cliente, &tamanio_direccion);
    
    if(socket_cliente!=-1){
        log_info(logger, "Conectada con %s", nombreModulo); //Buscar la forma de poner a quien se esta conectando. 

            //recibir y validar handshake
        t_handshake handshake_recibido;
    
        recv(socket_cliente, &handshake_recibido, sizeof(t_handshake), MSG_WAITALL);

        if (handshake_recibido == HANDSHAKE_kernel) {
            log_info(logger, "Handshake recibo de %s", nombreModulo); //Recibido desde el cliente
            t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
            send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
        }
        if (handshake_recibido == HANDSHAKE_cpu) {
            log_info(logger, "Handshake recibo de %s", nombreModulo); //Recibido desde el cliente
            t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
            send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
        }

        if (handshake_recibido == HANDSHAKE_dispatch) {
            log_info(logger, "Handshake recibo de %s", nombreModulo); //Recibido desde el cliente
            t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
            send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
        }
        if (handshake_recibido == HANDSHAKE_interrupt) {
            log_info(logger, "Handshake recibo de %s", nombreModulo); //Recibido desde el cliente
            t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
            send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
        }
        if (handshake_recibido == HANDSHAKE_io) {
            log_info(logger, "Handshake recibo de %s", nombreModulo); //Recibido desde el cliente
            t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
            send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
        }
        
        close(socket_cliente); // Cerrás el socket cuando terminás

        }
        
}


void esperar_atender_cliente_hilos(int socket_servidor, t_log* logger, const char* nombreServidor)
{
    struct sockaddr_in direccion_cliente;
    socklen_t tamanio_direccion = sizeof(direccion_cliente);

    //escuchar clientes siempre
    while(1)
    {
        //aceptar conexiones entrante de memoria 
        int socket_cliente = accept(socket_servidor, (struct sockaddr*)&direccion_cliente, &tamanio_direccion);
        if(socket_cliente!=-1)
        {
            log_info(logger, "Conectada con alguien"); //Buscar la forma de poner a quien se esta conectando. 
            
            pthread_t hilo;
            //es un puntero de socket cliente, se pasa al hilo para que se sepa que cliente debe atender el servidor
            //al usar malloc cada hilo recibe su propio puntero independiente
            int* socket_cliente_ptr = malloc(sizeof(int));
            *socket_cliente_ptr = socket_cliente;   //lo copiamos a memoria dinamica
            pthread_create(&hilo, NULL, (void*) atender_cliente, socket_cliente_ptr);
            pthread_detach(hilo);
        }
    }
    
}

int conectar_a_servidor(const char* puerto, const char* ip, t_log* logger, const char* nombreServidor, const char* nombreCliente) {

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
        log_error(logger, "No se pudo conectar a %s", nombreServidor);
        return -1;
    }

    log_info(logger, "Conectado a %s", nombreServidor);
    freeaddrinfo(server_info);

    //Handshake
    t_handshake handshake = HANDSHAKE_sin_asignar;

    if (strcmp(nombreCliente, "CPU") == 0) {
        handshake = HANDSHAKE_cpu;
    }
    if (strcmp(nombreCliente, "Kernel") == 0) {
        handshake = HANDSHAKE_kernel;
    }
    if (strcmp(nombreCliente, "CPU (Dispatch)") == 0) {
        handshake = HANDSHAKE_dispatch;
    }
    if (strcmp(nombreCliente, "CPU (Interrupt)") == 0) {
        handshake = HANDSHAKE_interrupt;
    }
    if (strcmp(nombreCliente, "Memoria") == 0) {
        handshake = HANDSHAKE_memoria;
    }
    if (strcmp(nombreCliente, "IO") == 0) {
        handshake = HANDSHAKE_io;
    }

    //envia el handshaje
    int send_correcto= send(socket_cliente, &handshake, sizeof(t_handshake), 0);
    if(send_correcto!=-1){
        log_info(logger, "Handshake enviado a %s", nombreServidor);
    }
    
    t_handshake respuesta;

    //espera la respuesta del cliente
    recv(socket_cliente, &respuesta, sizeof(t_handshake), MSG_WAITALL);

    if(respuesta == HANDSHAKE_OK_CONTINUE){
        log_info(logger, "Handshake exitoso con %s", nombreServidor);
        return socket_cliente;
    }
    else{
        log_info(logger, "Handshake fallido con %s", nombreServidor);
        return -1;
    }    

//implementar Enviar nombre a CPU



}
