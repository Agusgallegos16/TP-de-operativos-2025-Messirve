#include "hello.h"

t_log *iniciar_logger(t_config* config, char* nomArchivo, char* nomModulo){

    char *nivel= config_get_string_value (config, "LOG_LEVEL");
  	t_log *nuevo_logger=log_create (nomArchivo, nomModulo, true, log_level_from_string(nivel));

    return nuevo_logger;
}

t_config* iniciar_config(char* file)
{
	t_config* nuevo_config=	config_create (file);
	return nuevo_config;
}

// int iniciar_servidor(const char* puerto){
    
//     // Armar socket servidor
//     struct addrinfo hints; 
//     struct addrinfo* server_info;
    
//     memset(&hints, 0, sizeof(hints));

//     hints.ai_family = AF_INET;
//     hints.ai_socktype = SOCK_STREAM;
//     hints.ai_flags = AI_PASSIVE;    //Soy el servidor 


//     getaddrinfo(NULL, puerto, &hints, &server_info);

//     int socket_servidor = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);
//     bind(socket_servidor, server_info->ai_addr, server_info->ai_addrlen);
//     listen(socket_servidor, 1);


//     freeaddrinfo(server_info);
//     return socket_servidor;
// }

// void esperar_atender_cliente(int socket_servidor, t_log* logger)
// {
//     struct sockaddr_in direccion_cliente;
//     socklen_t tamanio_direccion = sizeof(direccion_cliente);

//     //aceptar conexiones entrante de memoria 
//     int socket_cliente = accept(socket_servidor, (struct sockaddr*)&direccion_cliente, &tamanio_direccion);
    
//     if(socket_cliente!=-1){
//         log_info(logger, "Conectada "); //Buscar la forma de poner a quien se esta conectando. 

//             //recibir y validar handshake
//         t_handshake handshake_recibido;
    
//         recv(socket_cliente, &handshake_recibido, sizeof(t_handshake), MSG_WAITALL);

//         if(handshake_recibido == HANDSHAKE_MEMORIA_KERNEL)
//         {
//             log_info(logger, "Handshake recibo"); //Recibido desde el cliente
//             t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
//             send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
//         } 
//         else {
//             log_error(logger, "Handshake invalido"); //recibo desde el cliente
//         }

//     }
    
// }

// int conectar_cliente(const char* puerto, const char* ip, t_log* logger) {

//     struct addrinfo hints, *server_info;
//     memset(&hints, 0, sizeof(hints));
    
//     hints.ai_family = AF_INET;
//     hints.ai_socktype = SOCK_STREAM;

//     getaddrinfo(ip, puerto, &hints, &server_info);

//     //crear el socket del cliente
//     int socket_kernel = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

//     //intenta conectar con el cliente
//     if(connect(socket_kernel, server_info->ai_addr, server_info->ai_addrlen ) != 0 )
//     {
//         log_error(logger, "No se pudo conectar");
//         return -1;
//     }

//     log_info(logger, "Conectado");
//     freeaddrinfo(server_info);

//     //Handshake
//     t_handshake handshake = HANDSHAKE_MEMORIA_KERNEL;

//     //envia el handshaje
//     send(socket_kernel, &handshake, sizeof(t_handshake), 0);
//     log_info(logger, "Handshake enviado");

//     t_handshake respuesta;

//     //espera la respuesta del kernel
//     recv(socket_kernel, &respuesta, sizeof(t_handshake), MSG_WAITALL);

//     if(respuesta == HANDSHAKE_OK_CONTINUE){
//         log_info(logger, "Handshake exitoso");
//         return 0;
//     }
//     else{
//         log_info(logger, "Handshake fallido");
//         return -1;
//     }
        

// }



void saludar(char* quien) {
    printf("Hola desde %s!!\n", quien);
}
