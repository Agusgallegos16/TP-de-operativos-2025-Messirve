#include "main.h"

// //servidor para conexion con memoria
// int iniciar_servidor_kernel(const char* puerto){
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

t_log* logger;  //DEFINICION GLOBAL

int main(int argc, char* argv[]) {

    saludar("kernel");

    t_config* config = iniciar_config("kernel.config");

    logger = iniciar_logger(config, "kernel.log", "kernel");

// ======= conexion MEMORIA(servidor) - KERNEL(cliente) =========

    char* puerto= config_get_string_value(config, "PUERTO_MEMORIA");

    char* ip= config_get_string_value(config, "IP");

    conectar_cliente(puerto, ip, logger, "Memoria");





// // Syscall recibida:
// //"## (<PID>) - Solicitó syscall: <NOMBRE_SYSCALL>"
// //chequear sysconf, dice chat que Recibe constantes predefinidas como:
// //_SC_PAGESIZE o _SC_PAGE_SIZE → tamaño de página de memoria
//     log_info(logger,"## (%d) - Solicitó syscall: %s", process_getpid, sysconf(process_getpid));

// // Creación de Proceso: 
//     log_info(logger,"## (<PID>) Se crea el proceso - Estado: NEW");

// // Motivo de Bloqueo: 
//     log_info(logger,"## (<PID>) - Bloqueado por IO: <DISPOSITIVO_IO>");

// // Fin de IO: 
//     log_info(logger,"## (<PID>) finalizó IO y pasa a READY");

// // Desalojo de SJF: 
//     log_info(logger,"## (<PID>) - Desalojado por fin de SJF");

// // Fin de Proceso: 
//     log_info(logger,"## (<PID>) - Finaliza el proceso");
    
// // Métricas de Estado: 
//     log_info(logger,"## (<PID>) - Métricas de estado: NEW (NEW_COUNT) (NEW_TIME), READY (READY_COUNT) (READY_TIME), …");

 	log_destroy(logger);

    return 0;
}

