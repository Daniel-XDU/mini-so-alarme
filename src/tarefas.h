#ifndef TAREFAS_H
#define TAREFAS_H

#include "tipos.h"

//tarefa periodica: le os sensores simulados e gera eventos quando algo muda
void *tarefa_monitor(void *arg);

//tarefa reativa: consome eventos da fila (alta prioridade primeiro) e aplica a logica do alarme
void *tarefa_controlador(void *arg);

#endif
