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

int iniciar_servidor(t_config* config){

    char* puerto= config_get_string_value(config,"PUERTO_ESCUCHA");
    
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


void saludar(char* quien) {
    printf("Hola desde %s!!\n", quien);
}
