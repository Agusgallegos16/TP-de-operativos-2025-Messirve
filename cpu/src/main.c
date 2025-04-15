#include <utils/hello.h>
#include <utils/hello.c>


int main(int argc, char* argv[]) {

    saludar("cpu");

    t_log* logger = iniciar_logger("cpu.config","cpu.log","cpu");

    return 0;
}
