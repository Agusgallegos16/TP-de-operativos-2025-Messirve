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

void* atender_cliente(void* args_void) {

     t_args_cliente* args = (t_args_cliente*) args_void;

    int socket_cliente = args->socket_cliente;
    t_log* logger = args->logger;
   

    free(args_void); // liberar la memoria reservada para los argumentos

    //recibir y validar handshake
    t_handshake handshake_recibido;
    recv(socket_cliente, &handshake_recibido, sizeof(t_handshake), MSG_WAITALL);

    //hay q agregar algo para saber quien se conecto
    char* cliente_nombre;

    if (handshake_recibido == HANDSHAKE_kernel)
        cliente_nombre = "Kernel";
    else if (handshake_recibido == HANDSHAKE_cpu)
        cliente_nombre = "CPU";
    else if (handshake_recibido == HANDSHAKE_dispatch)
        cliente_nombre = "CPU-Dispatch";
    else if (handshake_recibido == HANDSHAKE_interrupt)
        cliente_nombre = "CPU-Interrupt";
    else if (handshake_recibido == HANDSHAKE_io)
        cliente_nombre = "IO";
    else
        cliente_nombre = "Desconocido";
    

    log_info(logger, "Se conectó el cliente: %s", cliente_nombre);

    t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
    send(socket_cliente, &respuesta, sizeof(t_handshake), 0);


    while (1) {
        uint8_t header = 0;
        t_buffer* buffer;
        int paquete = paquete_recibir(socket_cliente, &header, &buffer);
        if (paquete == 0) {
            log_info(logger, "el cliente se desconecto");
            break; // cliente se desconectó
        }

        if (header == 1) { //depende que se envie en el header
            // manejar_init_proc(paquete, socket_cliente);
        }
        else if (header == 2) {
            // manejar_pedir_instruccion(paquete, socket_cliente);
        }
        else {
            log_warning(logger, "Operación desconocida.");
        }

        buffer_destroy(buffer);
    }   


    close(socket_cliente); // Cerrás el socket cuando terminás
    return NULL;
}

int esperar_atender_cliente(int socket_servidor, t_log* logger, const char* nombreModulo)
{
    struct sockaddr_in direccion_cliente;
    socklen_t tamanio_direccion = sizeof(direccion_cliente);

    //aceptar conexiones entrante de memoria 
    int socket_cliente = accept(socket_servidor, (struct sockaddr*)&direccion_cliente, &tamanio_direccion);
    
    if(socket_cliente!=-1)
    {
        log_info(logger, "Conectada con %s", nombreModulo); //Buscar la forma de poner a quien se esta conectando. 

        //recibir y validar handshake
        t_handshake handshake_recibido;
    
        recv(socket_cliente, &handshake_recibido, sizeof(t_handshake), MSG_WAITALL);

        if (
            (handshake_recibido == HANDSHAKE_kernel && strcmp(nombreModulo, "Kernel") == 0) ||
            (handshake_recibido == HANDSHAKE_cpu && strcmp(nombreModulo, "CPU") == 0) ||
            (handshake_recibido == HANDSHAKE_dispatch && strcmp(nombreModulo, "Dispatch") == 0) ||
            (handshake_recibido == HANDSHAKE_interrupt && strcmp(nombreModulo, "Interrupt") == 0) ||
            (handshake_recibido == HANDSHAKE_io && strcmp(nombreModulo, "IO") == 0)
        ) {
            log_info(logger, "Handshake recibido de %s", nombreModulo);
            t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
            send(socket_cliente, &respuesta, sizeof(t_handshake), 0);

            /*
                TENEMOS QUE MODIFICAR ESTA FUNCION PARA QUE DEVUELVA EL SOCKET ABIERTO. PARA QUE EN DONDE FUE LLAMADO
                SE DECIDA QUE HACER CON LA CONEXION, NO CERRARLA DE UNA */

            //close(socket_cliente); // Cerrás el socket cuando terminás
            return socket_cliente;
        }   else {
            log_error(logger, "Handshake invalido de %s", nombreModulo);
            close(socket_cliente);  //cerramos la conexion si el handshake es invalido

            return -1;
        }
    }
    return -1;  // Retorna -1 si no se aceptó ninguna conexión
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
            // log_info(logger, "Conectada con alguien"); | Buscar la forma de poner a quien se esta conectando. 
            t_args_cliente* args = malloc(sizeof(t_args_cliente));
            args->socket_cliente = socket_cliente;
            args->logger = logger;


            pthread_t hilo;
            //es un puntero de socket cliente, se pasa al hilo para que se sepa que cliente debe atender el servidor
            //al usar malloc cada hilo recibe su propio puntero independiente
            int* socket_cliente_ptr = malloc(sizeof(int));
            *socket_cliente_ptr = socket_cliente;   //lo copiamos a memoria dinamica
            pthread_create(&hilo, NULL, (void*) atender_cliente, (void*) args);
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

}
