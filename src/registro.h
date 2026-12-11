#ifndef REGISTRO_H
#define REGISTRO_H

#include "tipos.h"

//envia um registro para a tarefa de log (nao bloqueia)
void registrar(Sistema *s, int categoria, const char *formato, ...);

//tarefa de servico: grava os registros em log.txt e no console
void *tarefa_registro(void *arg);

#endif
