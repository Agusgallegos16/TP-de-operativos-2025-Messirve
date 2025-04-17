#ifdef PROTOCOLO_H
#define PROTOCOLO_H

// Codigo de operacion para handshake 
//Ahora esta puesto para la conexion de memoria con kernel, pero lo tenemos que pensar de manera general. 
/*
typedef enum {
    HANDSHAKE_MEMORIA = 100,            //Lo manda Memoria al conextarse
    HANDSHAKE_OK_CONTINUE = 200        //Lo responde el kernel si todo esta bien 
} t_handshake;
*/

enum handshake{
    HANDSHAKE_MEMORIA_KERNEL = 100,            //Lo manda Memoria al conextarse
    HANDSHAKE_OK_CONTINUE = 200         //Lo responde el kernel si todo esta bien 
};

typedef enum handshake t_handshake;



#endif