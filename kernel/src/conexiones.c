#include "main.h" 
#include "conexiones.h"

// Logger global (dsp cambiarlo y usar el de main)
extern t_log* logger;

void esperar_atender_memoria(int socket_servidor)
{
    struct sockaddr_in direccion_cliente;
    socklen_t tamanio_direccion = sizeof(direccion_cliente);

    //aceptar conexiones entrante de memoria 
    int socket_cliente = accept(socket_servidor, (struct sockaddr*)&direccion_cliente, &tamanio_direccion);
    
    if(socket_cliente!=-1){
        log_info(logger, "Memoria conectada al Kernel :)");

            //recibir y validar handshake
        t_handshake handshake_recibido;
    
        recv(socket_cliente, &handshake_recibido, sizeof(t_handshake), MSG_WAITALL);

        if(handshake_recibido == HANDSHAKE_MEMORIA_KERNEL)
        {
            log_info(logger, "Handshake recibo desde Memoria");
            t_handshake respuesta = HANDSHAKE_OK_CONTINUE;
            send(socket_cliente, &respuesta, sizeof(t_handshake), 0);
        } 
        else {
            log_error(logger, "Handshake invalido de Memoria");
        }

    }
    
}
