#include "common-utils.h"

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

void saludar(char* quien) {
    printf("Hola desde %s!!\n", quien);
}
