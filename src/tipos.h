#ifndef TIPOS_H
#define TIPOS_H

#include "plataforma.h"
#include "fila.h"

#define NUM_SENSORES 4
#define TAM_NOME 32
#define TAM_PIN 8

//estados do alarme
enum Estado{ESTADO_DESARMADO, ESTADO_ARMADO, ESTADO_DISPARADO};

//tipos de evento trocados entre as tarefas
enum TipoEvento{EVT_SENSOR_ABRIU, EVT_SENSOR_FECHOU, EVT_FALHA_SENSOR, EVT_TICK, EVT_CMD_ARMAR, EVT_CMD_DESARMAR, EVT_REGISTRO};

//categorias dos registros de log
enum Categoria{CAT_INFO, CAT_ALERTA, CAT_NEGADO, CAT_ERRO, CAT_SISTEMA, NUM_CATEGORIAS};

//parametros lidos do arquivo config.txt
typedef struct Config{
    long intervalo_monitoramento_ms;
    long tempo_sirene_ms;
    long tempo_bloqueio_ms;
    int max_tentativas;
    char senha[TAM_PIN];
}Config;

//estado compartilhado entre as tarefas (acesso sempre protegido pelo mutex)
typedef struct Sistema{
    Mutex mutex;
    Cond parada;
    int encerrando;
    int leitura_forcada;
    int estado;
    int sirene;
    long long sirene_inicio;
    long long bloqueado_ate;
    int tentativas;
    char nomes[NUM_SENSORES][TAM_NOME];
    int sensor_aberto[NUM_SENSORES];
    int sensor_falha[NUM_SENSORES];
    Config config;
    Fila eventos;
    Fila registros;
}Sistema;

#endif
