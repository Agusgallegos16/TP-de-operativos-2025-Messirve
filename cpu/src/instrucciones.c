#include "instrucciones.h"

ejecutar_write(ArgsWRITE* args){
// (Dirección, Datos): Escribe los datos del parámetro datos en la dirección física obtenida
// a partir de la dirección lógica que se encuentra en el parámetro Dirección, el campo
// datos será siempre una cadena de caracteres sin espacios.
        
//acá tengo q simular la MMU para traducir direccion


}

ejecutar_read(ArgsREAD* args){

// (Dirección, Tamaño): Lee el valor de memoria correspondiente a la dirección física obtenida 
// a partir de la dirección lógica que se encuentra en el parámetro Dirección, de un tamaño
// determinado por el parámetro Tamaño y lo imprime por pantalla y en el Log 
// Obligatorio correspondiente.
        

}

ejecutar_goto(ArgsGOTO* args){

// (Valor): Actualiza el PC o Program Counter del proceso al valor pasado por parámetro.



}

ejecutar_io(ArgsIO* args){

// (Dispositivo, Tiempo)


}

ejecutar_init_proc(ArgsINIT_PROC* args){

// (Archivo de instrucciones, Tamaño)


}


ejecutar_dump_memory(){

}


ejecutar_exit(){
    
}