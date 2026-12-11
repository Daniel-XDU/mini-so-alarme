#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "plataforma.h"
#include "tipos.h"
#include "configuracao.h"
#include "registro.h"
#include "tarefas.h"
#include "interface.h"

static const char *nomes_sensores[NUM_SENSORES]={"Porta da frente","Janela da sala","Porta dos fundos","Sensor de movimento"};

int main(int argc, char *argv[]){
    Sistema s;
    Thread t_registro;
    Thread t_controlador;
    Thread t_monitor;
    const char *arquivo=(argc>1)?argv[1]:"config.txt";
    int i;

    plat_iniciar();
    memset(&s,0,sizeof(s));
    mutex_iniciar(&s.mutex);
    cond_iniciar(&s.parada);
    if(!fila_iniciar(&s.eventos,32) || !fila_iniciar(&s.registros,256)){
        printf("Erro: memoria insuficiente para as filas.\n");
        return 1;
    }
    for(i=0;i<NUM_SENSORES;i++){
        strncpy(s.nomes[i],nomes_sensores[i],TAM_NOME-1);
    }

    //a configuracao e lida antes das tarefas; os avisos ficam na fila de registros
    configuracao_carregar(&s,arquivo);
    registrar(&s,CAT_SISTEMA,"sistema iniciado");

    if(!thread_criar(&t_registro,tarefa_registro,&s) || !thread_criar(&t_controlador,tarefa_controlador,&s) || !thread_criar(&t_monitor,tarefa_monitor,&s)){
        printf("Erro: nao foi possivel criar as tarefas.\n");
        return 1;
    }

    //o menu roda na thread principal ate o usuario encerrar
    executar_menu(&s);

    //encerramento seguro: monitor -> controlador -> registro
    mutex_travar(&s.mutex);
    s.encerrando=1;
    cond_avisar_todos(&s.parada);
    mutex_liberar(&s.mutex);
    thread_esperar(t_monitor);

    fila_fechar(&s.eventos);
    thread_esperar(t_controlador);

    registrar(&s,CAT_SISTEMA,"sistema encerrado com seguranca");
    fila_fechar(&s.registros);
    thread_esperar(t_registro);

    fila_destruir(&s.eventos);
    fila_destruir(&s.registros);
    cond_destruir(&s.parada);
    mutex_destruir(&s.mutex);
    printf("Sistema encerrado.\n");
    return 0;
}
