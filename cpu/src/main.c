#include <utils/hello.c>


int main(int argc, char* argv[]) {

    saludar("cpu");

    t_log* logger = iniciar_logger("cpu.config","cpu.log","cpu");

    // Inicio de IO:
    log_info("PID: <PID> - Inicio de IO - Tiempo: <TIEMPO_IO>");

    // Finalización de IO:
    log_info("PID: <PID> - Fin de IO");

    return 0;
}
