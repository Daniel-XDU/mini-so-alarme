#include <stdio.h>
#include <string.h>
#include "tarefas.h"
#include "registro.h"

//ativa a sirene e muda o estado para DISPARADO (o motivo deve ser registrado antes)
static void disparar(Sistema *s){
    s->estado=ESTADO_DISPARADO;
    s->sirene=1;
    s->sirene_inicio=agora_ms();
    registrar(s,CAT_ALERTA,"sirene LIGADA");
}

//verifica se os comandos estao bloqueados por excesso de tentativas de PIN
static int comandos_bloqueados(Sistema *s){
    long long agora=agora_ms();

    if(s->bloqueado_ate>agora){
        registrar(s,CAT_NEGADO,"comando negado: bloqueio ativo por mais %ld s",(long)((s->bloqueado_ate-agora)/1000));
        return 1;
    }
    return 0;
}

//conta a tentativa de PIN incorreto e bloqueia os comandos ao atingir o limite
static void pin_incorreto(Sistema *s, const char *operacao){
    s->tentativas++;
    registrar(s,CAT_NEGADO,"%s negado: PIN incorreto (tentativa %d de %d)",operacao,s->tentativas,s->config.max_tentativas);
    if(s->tentativas>=s->config.max_tentativas){
        s->bloqueado_ate=agora_ms()+s->config.tempo_bloqueio_ms;
        s->tentativas=0;
        registrar(s,CAT_ALERTA,"limite de tentativas atingido: comandos bloqueados por %ld s",s->config.tempo_bloqueio_ms/1000);
    }
}

static void tratar_abertura(Sistema *s, int i){
    if(s->estado==ESTADO_ARMADO){
        registrar(s,CAT_ALERTA,"DISPARO: %s aberta com alarme ARMADO",s->nomes[i]);
        disparar(s);
    }
    else if(s->estado==ESTADO_DISPARADO){
        registrar(s,CAT_ALERTA,"%s aberta durante o disparo",s->nomes[i]);
    }
    else{
        registrar(s,CAT_INFO,"%s aberta (alarme DESARMADO)",s->nomes[i]);
    }
}

static void tratar_falha(Sistema *s, int i){
    registrar(s,CAT_ERRO,"falha simulada no sensor: %s",s->nomes[i]);
    if(s->estado==ESTADO_ARMADO){
        //fail-secure: falha de sensor com o alarme armado dispara o alarme
        registrar(s,CAT_ALERTA,"DISPARO por falha de sensor com alarme ARMADO (fail-secure)");
        disparar(s);
    }
}

static void tratar_armar(Sistema *s, const char *pin){
    int i;

    if(comandos_bloqueados(s)){
        return;
    }
    if(strcmp(pin,s->config.senha)!=0){
        pin_incorreto(s,"ARMAR");
        return;
    }
    if(s->estado!=ESTADO_DESARMADO){
        registrar(s,CAT_NEGADO,"ARMAR negado: o alarme nao esta DESARMADO");
        return;
    }
    for(i=0;i<NUM_SENSORES;i++){
        if(s->sensor_aberto[i]){
            registrar(s,CAT_NEGADO,"ARMAR negado: %s esta aberta",s->nomes[i]);
            return;
        }
    }
    s->estado=ESTADO_ARMADO;
    s->tentativas=0;
    registrar(s,CAT_INFO,"ALARME ARMADO");
}

static void tratar_desarmar(Sistema *s, const char *pin){
    if(comandos_bloqueados(s)){
        return;
    }
    if(strcmp(pin,s->config.senha)!=0){
        pin_incorreto(s,"DESARMAR");
        return;
    }
    if(s->estado==ESTADO_DESARMADO){
        registrar(s,CAT_NEGADO,"DESARMAR negado: o alarme ja esta DESARMADO");
        return;
    }
    s->estado=ESTADO_DESARMADO;
    s->sirene=0;
    s->tentativas=0;
    registrar(s,CAT_INFO,"ALARME DESARMADO");
}

//temporizacoes: desliga a sirene apos o tempo configurado e encerra o bloqueio de comandos
static void tratar_tick(Sistema *s){
    long long agora=agora_ms();

    if(s->sirene && agora-s->sirene_inicio>=s->config.tempo_sirene_ms){
        s->sirene=0;
        registrar(s,CAT_INFO,"sirene DESLIGADA pelo tempo limite");
    }
    if(s->bloqueado_ate>0 && agora>=s->bloqueado_ate){
        s->bloqueado_ate=0;
        registrar(s,CAT_SISTEMA,"bloqueio de comandos encerrado");
    }
}

void *tarefa_monitor(void *arg){
    Sistema *s=(Sistema *)arg;
    int anterior[NUM_SENSORES];
    int i;
    long long proxima;
    Evento e;

    memset(anterior,0,sizeof(anterior));
    while(1){
        mutex_travar(&s->mutex);
        if(s->encerrando){
            mutex_liberar(&s->mutex);
            break;
        }
        //leitura dos sensores simulados
        for(i=0;i<NUM_SENSORES;i++){
            if(s->sensor_falha[i]){
                s->sensor_falha[i]=0;
                e=evento_criar(EVT_FALHA_SENSOR,1,i,NULL);
                fila_inserir(&s->eventos,&e);
            }
            if(s->sensor_aberto[i]!=anterior[i]){
                anterior[i]=s->sensor_aberto[i];
                if(anterior[i]){
                    e=evento_criar(EVT_SENSOR_ABRIU,1,i,NULL);
                }
                else{
                    e=evento_criar(EVT_SENSOR_FECHOU,0,i,NULL);
                }
                fila_inserir(&s->eventos,&e);
            }
        }
        //pulso periodico para as temporizacoes do controlador
        e=evento_criar(EVT_TICK,0,0,NULL);
        fila_inserir(&s->eventos,&e);
        s->leitura_forcada=0;
        mutex_liberar(&s->mutex);

        //pausa controlada ate o proximo periodo; acorda antes se houver leitura forcada ou encerramento
        proxima=agora_ms()+s->config.intervalo_monitoramento_ms;
        mutex_travar(&s->mutex);
        while(!s->encerrando && !s->leitura_forcada && agora_ms()<proxima){
            cond_esperar_ms(&s->parada,&s->mutex,(long)(proxima-agora_ms()));
        }
        mutex_liberar(&s->mutex);
    }
    return NULL;
}

void *tarefa_controlador(void *arg){
    Sistema *s=(Sistema *)arg;
    Evento e;

    while(fila_retirar(&s->eventos,&e)){
        mutex_travar(&s->mutex);
        switch(e.tipo){
            case EVT_SENSOR_ABRIU:
                tratar_abertura(s,e.indice);
                break;
            case EVT_SENSOR_FECHOU:
                registrar(s,CAT_INFO,"%s fechada",s->nomes[e.indice]);
                break;
            case EVT_FALHA_SENSOR:
                tratar_falha(s,e.indice);
                break;
            case EVT_TICK:
                tratar_tick(s);
                break;
            case EVT_CMD_ARMAR:
                tratar_armar(s,e.texto);
                break;
            case EVT_CMD_DESARMAR:
                tratar_desarmar(s,e.texto);
                break;
            default:
                break;
        }
        mutex_liberar(&s->mutex);
    }
    return NULL;
}
