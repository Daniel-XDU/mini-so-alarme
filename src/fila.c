#include <stdlib.h>
#include <string.h>
#include "fila.h"

Evento evento_criar(int tipo, int prioridade, int indice, const char *texto){
    Evento e;

    memset(&e,0,sizeof(e));
    e.tipo=tipo;
    e.prioridade=prioridade;
    e.indice=indice;
    if(texto!=NULL){
        strncpy(e.texto,texto,TAM_TEXTO-1);
    }
    return e;
}

int fila_iniciar(Fila *f, int capacidade){
    f->itens=malloc(sizeof(Evento)*2*capacidade);
    if(f->itens==NULL){
        return 0;
    }
    f->capacidade=capacidade;
    f->inicio[0]=0;
    f->inicio[1]=0;
    f->quantidade[0]=0;
    f->quantidade[1]=0;
    f->fechada=0;
    mutex_iniciar(&f->mutex);
    cond_iniciar(&f->nao_vazia);
    return 1;
}

//insere sem bloquear: se a fila estiver cheia ou fechada, o evento e descartado
int fila_inserir(Fila *f, const Evento *e){
    int nivel=e->prioridade?1:0;
    int pos;
    int ok=0;

    mutex_travar(&f->mutex);
    if(!f->fechada && f->quantidade[nivel]<f->capacidade){
        pos=(f->inicio[nivel]+f->quantidade[nivel])%f->capacidade;
        f->itens[nivel*f->capacidade+pos]=*e;
        f->quantidade[nivel]++;
        ok=1;
        cond_avisar(&f->nao_vazia);
    }
    mutex_liberar(&f->mutex);
    return ok;
}

//retira bloqueando (sem espera ocupada); devolve 0 quando a fila esta fechada e vazia
int fila_retirar(Fila *f, Evento *e){
    int nivel=-1;
    int ok=0;

    mutex_travar(&f->mutex);
    while(f->quantidade[0]+f->quantidade[1]==0 && !f->fechada){
        cond_esperar(&f->nao_vazia,&f->mutex);
    }
    //a prioridade alta sempre sai antes; dentro de cada nivel a ordem e FIFO
    if(f->quantidade[1]>0){
        nivel=1;
    }
    else if(f->quantidade[0]>0){
        nivel=0;
    }
    if(nivel>=0){
        *e=f->itens[nivel*f->capacidade+f->inicio[nivel]];
        f->inicio[nivel]=(f->inicio[nivel]+1)%f->capacidade;
        f->quantidade[nivel]--;
        ok=1;
    }
    mutex_liberar(&f->mutex);
    return ok;
}

void fila_fechar(Fila *f){
    mutex_travar(&f->mutex);
    f->fechada=1;
    cond_avisar_todos(&f->nao_vazia);
    mutex_liberar(&f->mutex);
}

void fila_destruir(Fila *f){
    cond_destruir(&f->nao_vazia);
    mutex_destruir(&f->mutex);
    free(f->itens);
    f->itens=NULL;
}
