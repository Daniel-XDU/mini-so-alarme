#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "configuracao.h"
#include "registro.h"

void configuracao_padrao(Config *c){
    c->intervalo_monitoramento_ms=1000;
    c->tempo_sirene_ms=5000;
    c->tempo_bloqueio_ms=30000;
    c->max_tentativas=3;
    strcpy(c->senha,"1234");
}

int pin_valido(const char *pin){
    int i;

    if(strlen(pin)!=4){
        return 0;
    }
    for(i=0;i<4;i++){
        if(pin[i]<'0' || pin[i]>'9'){
            return 0;
        }
    }
    return 1;
}

//remove espacos e quebras de linha no inicio e no fim do texto
static char *aparar(char *texto){
    char *fim;

    while(*texto==' ' || *texto=='\t'){
        texto++;
    }
    fim=texto+strlen(texto);
    while(fim>texto && (fim[-1]==' ' || fim[-1]=='\t' || fim[-1]=='\r' || fim[-1]=='\n')){
        fim--;
    }
    *fim='\0';
    return texto;
}

//converte o valor para numero dentro do intervalo; devolve 0 se invalido
static int numero_valido(const char *valor, long minimo, long maximo, long *saida){
    char *fim;
    long n=strtol(valor,&fim,10);

    if(fim==valor || *fim!='\0'){
        return 0;
    }
    if(n<minimo || n>maximo){
        return 0;
    }
    *saida=n;
    return 1;
}

int configuracao_carregar(Sistema *s, const char *arquivo){
    FILE *f=fopen(arquivo,"r");
    Config *c=&s->config;
    char linha[256];
    char *chave;
    char *valor;
    char *igual;
    long n;
    int numero=0;

    configuracao_padrao(c);
    if(f==NULL){
        registrar(s,CAT_ALERTA,"%s nao encontrado: usando valores padrao",arquivo);
        return 0;
    }
    while(fgets(linha,sizeof(linha),f)!=NULL){
        numero++;
        chave=linha;
        if(numero==1 && strncmp(linha,"\xEF\xBB\xBF",3)==0){
            chave=linha+3;   //pula o BOM que alguns editores do Windows gravam no inicio
        }
        chave=aparar(chave);
        if(chave[0]=='\0' || chave[0]=='#'){
            continue;
        }
        igual=strchr(chave,'=');
        if(igual==NULL){
            registrar(s,CAT_ERRO,"%s, linha %d: falta o sinal '=' (linha ignorada)",arquivo,numero);
            continue;
        }
        *igual='\0';
        chave=aparar(chave);
        valor=aparar(igual+1);

        if(strcmp(chave,"intervalo_monitoramento_ms")==0){
            if(numero_valido(valor,100,60000,&n)){
                c->intervalo_monitoramento_ms=n;
            }
            else{
                registrar(s,CAT_ERRO,"valor invalido para %s (usando padrao)",chave);
            }
        }
        else if(strcmp(chave,"tempo_sirene_ms")==0){
            if(numero_valido(valor,1000,600000,&n)){
                c->tempo_sirene_ms=n;
            }
            else{
                registrar(s,CAT_ERRO,"valor invalido para %s (usando padrao)",chave);
            }
        }
        else if(strcmp(chave,"tempo_bloqueio_ms")==0){
            if(numero_valido(valor,1000,600000,&n)){
                c->tempo_bloqueio_ms=n;
            }
            else{
                registrar(s,CAT_ERRO,"valor invalido para %s (usando padrao)",chave);
            }
        }
        else if(strcmp(chave,"max_tentativas")==0){
            if(numero_valido(valor,1,10,&n)){
                c->max_tentativas=(int)n;
            }
            else{
                registrar(s,CAT_ERRO,"valor invalido para %s (usando padrao)",chave);
            }
        }
        else if(strcmp(chave,"senha")==0){
            if(pin_valido(valor)){
                strcpy(c->senha,valor);
            }
            else{
                registrar(s,CAT_ERRO,"valor invalido para %s: use 4 digitos (usando padrao)",chave);
            }
        }
        else{
            registrar(s,CAT_ERRO,"chave desconhecida em %s, linha %d: %s",arquivo,numero,chave);
        }
    }
    fclose(f);
    registrar(s,CAT_SISTEMA,"configuracao carregada de %s",arquivo);
    return 1;
}
