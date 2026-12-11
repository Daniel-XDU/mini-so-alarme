#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include "registro.h"

static const char *rotulos[NUM_CATEGORIAS]={"INFO","ALERTA","NEGADO","ERRO","SISTEMA"};

void registrar(Sistema *s, int categoria, const char *formato, ...){
    char texto[TAM_TEXTO];
    va_list args;
    Evento e;

    va_start(args,formato);
    vsnprintf(texto,sizeof(texto),formato,args);
    va_end(args);
    e=evento_criar(EVT_REGISTRO,0,categoria,texto);
    fila_inserir(&s->registros,&e);
}

void *tarefa_registro(void *arg){
    Sistema *s=(Sistema *)arg;
    Evento e;
    FILE *log;
    char hora[32];
    time_t agora;

    log=fopen("log.txt","a");
    if(log!=NULL){
        arquivo_privado("log.txt");
    }
    else{
        printf("Aviso: nao foi possivel abrir log.txt (registros apenas no console).\n");
    }
    while(fila_retirar(&s->registros,&e)){
        agora=time(NULL);
        strftime(hora,sizeof(hora),"%d/%m/%Y %H:%M:%S",localtime(&agora));
        printf("[%s] [%s] %s\n",hora,rotulos[e.indice],e.texto);
        if(log!=NULL){
            fprintf(log,"[%s] [%s] %s\n",hora,rotulos[e.indice],e.texto);
            fflush(log);
        }
    }
    if(log!=NULL){
        fclose(log);
    }
    return NULL;
}
