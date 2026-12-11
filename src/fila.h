#ifndef FILA_H
#define FILA_H

#include "plataforma.h"

#define TAM_TEXTO 128

//evento trocado entre as tarefas (comandos, leituras e registros de log)
typedef struct Evento{
    int tipo;
    int prioridade;   //1 = alta (emergencia), 0 = normal
    int indice;       //sensor afetado ou categoria do registro
    char texto[TAM_TEXTO];
}Evento;

//fila limitada e thread-safe com dois niveis de prioridade
typedef struct Fila{
    Evento *itens;    //dois aneis de tamanho capacidade: [0] normal e [1] alta
    int capacidade;
    int inicio[2];
    int quantidade[2];
    int fechada;
    Mutex mutex;
    Cond nao_vazia;
}Fila;

Evento evento_criar(int tipo, int prioridade, int indice, const char *texto);
int fila_iniciar(Fila *f, int capacidade);
int fila_inserir(Fila *f, const Evento *e);
int fila_retirar(Fila *f, Evento *e);
void fila_fechar(Fila *f);
void fila_destruir(Fila *f);

#endif
