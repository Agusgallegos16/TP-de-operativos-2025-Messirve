#include <utils/hello.h>
#include <utils/hello.c>


int main(int argc, char* argv[]) {

    t_log* logger = iniciar_logger("io.config","io.log","io");

    
    
    saludar("io");
    return 0;
}
