#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interface.h"
#include "configuracao.h"
#include "registro.h"

//le uma linha da entrada; devolve 0 se a entrada terminou
static int ler_linha(char *buffer, int tamanho){
    if(fgets(buffer,tamanho,stdin)==NULL){
        return 0;
    }
    buffer[strcspn(buffer,"\r\n")]='\0';
    return 1;
}

//le um numero dentro do intervalo: 0 = fim da entrada, -1 = invalido, 1 = valido
static int ler_numero(int minimo, int maximo, int *valor){
    char linha[64];
    char *fim;
    long n;

    if(!ler_linha(linha,sizeof(linha))){
        return 0;
    }
    n=strtol(linha,&fim,10);
    if(fim==linha || *fim!='\0' || n<minimo || n>maximo){
        return -1;
    }
    *valor=(int)n;
    return 1;
}

//pede o PIN e valida o formato antes de enviar o comando: 0 = fim, -1 = invalido, 1 = valido
static int pedir_pin(Sistema *s, char *pin){
    char linha[128];

    printf("PIN (4 digitos): ");
    if(!ler_linha(linha,sizeof(linha))){
        return 0;
    }
    if(!pin_valido(linha)){
        printf("PIN invalido: use exatamente 4 digitos.\n");
        registrar(s,CAT_NEGADO,"comando recusado: PIN com formato invalido");
        return -1;
    }
    strcpy(pin,linha);
    return 1;
}

static const char *texto_estado(int estado){
    if(estado==ESTADO_ARMADO){
        return "ALARME ARMADO";
    }
    if(estado==ESTADO_DISPARADO){
        return "ALARME DISPARADO";
    }
    return "ALARME DESARMADO";
}

static void mostrar_estado(Sistema *s){
    int i;
    long long agora;

    mutex_travar(&s->mutex);
    agora=agora_ms();
    printf("\n========== ESTADO DO SISTEMA ==========\n");
    printf("%s\n",texto_estado(s->estado));
    printf("Sirene: %s\n",s->sirene?"LIGADA":"DESLIGADA");
    if(s->bloqueado_ate>agora){
        printf("Comandos bloqueados por mais %ld s\n",(long)((s->bloqueado_ate-agora)/1000));
    }
    printf("Sensores:\n");
    for(i=0;i<NUM_SENSORES;i++){
        printf("  %d - %-20s %s\n",i+1,s->nomes[i],s->sensor_aberto[i]?"ABERTA":"fechada");
    }
    mutex_liberar(&s->mutex);
    printf("=======================================\n");
}

static void enviar_comando(Sistema *s, int tipo, const char *pin){
    Evento e=evento_criar(tipo,0,0,pin);

    if(!fila_inserir(&s->eventos,&e)){
        printf("Fila de comandos cheia: comando descartado.\n");
    }
}

//simula abertura, fechamento ou falha de um sensor e acorda o monitor para le-lo na hora
static void alterar_sensor(Sistema *s, int opcao){
    int indice;
    int resultado;

    printf("Numero do sensor (1 a %d): ",NUM_SENSORES);
    resultado=ler_numero(1,NUM_SENSORES,&indice);
    if(resultado<0){
        printf("Sensor invalido.\n");
        registrar(s,CAT_NEGADO,"numero de sensor invalido informado no menu");
        return;
    }
    if(resultado==0){
        return;
    }
    indice--;
    mutex_travar(&s->mutex);
    if(opcao==4){
        s->sensor_aberto[indice]=1;
    }
    else if(opcao==5){
        s->sensor_aberto[indice]=0;
    }
    else{
        s->sensor_falha[indice]=1;
    }
    s->leitura_forcada=1;
    cond_avisar(&s->parada);
    mutex_liberar(&s->mutex);
    printf("Simulacao aplicada em %s.\n",s->nomes[indice]);
}

void executar_menu(Sistema *s){
    int opcao=0;
    int resultado;
    char pin[TAM_PIN];

    while(1){
        printf("\n1 - Ver estado\n2 - Armar alarme\n3 - Desarmar alarme\n4 - Simular abertura de sensor\n5 - Simular fechamento de sensor\n6 - Simular falha de sensor\n7 - Forcar leitura dos sensores\n0 - Encerrar\nOpcao: ");
        resultado=ler_numero(0,7,&opcao);
        if(resultado==0){
            return;
        }
        if(resultado<0){
            printf("Opcao invalida: digite um numero de 0 a 7.\n");
            registrar(s,CAT_NEGADO,"comando invalido recebido no menu");
            continue;
        }
        switch(opcao){
            case 0:
                return;
            case 1:
                mostrar_estado(s);
                break;
            case 2:
            case 3:
                resultado=pedir_pin(s,pin);
                if(resultado==0){
                    return;
                }
                if(resultado>0){
                    enviar_comando(s,(opcao==2)?EVT_CMD_ARMAR:EVT_CMD_DESARMAR,pin);
                }
                break;
            case 4:
            case 5:
            case 6:
                alterar_sensor(s,opcao);
                break;
            case 7:
                mutex_travar(&s->mutex);
                s->leitura_forcada=1;
                cond_avisar(&s->parada);
                mutex_liberar(&s->mutex);
                printf("Leitura dos sensores solicitada.\n");
                break;
            default:
                break;
        }
    }
}
