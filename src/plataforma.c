#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include "plataforma.h"

#ifdef _WIN32

typedef struct ArgThread{
    void *(*funcao)(void *);
    void *argumento;
}ArgThread;

//adapta a assinatura das threads do Windows (DWORD WINAPI) a assinatura padrao usada no projeto
static DWORD WINAPI executar_thread(LPVOID p){
    ArgThread *a=(ArgThread *)p;
    void *(*funcao)(void *)=a->funcao;
    void *argumento=a->argumento;

    free(a);
    funcao(argumento);
    return 0;
}

void plat_iniciar(void){
    //console em UTF-8 para exibir corretamente os acentos
    SetConsoleOutputCP(CP_UTF8);
}

void arquivo_privado(const char *caminho){
    //no Windows as permissoes sao herdadas da pasta (ACL); nada a ajustar aqui
    (void)caminho;
}

void mutex_iniciar(Mutex *m){
    InitializeCriticalSection(m);
}

void mutex_travar(Mutex *m){
    EnterCriticalSection(m);
}

void mutex_liberar(Mutex *m){
    LeaveCriticalSection(m);
}

void mutex_destruir(Mutex *m){
    DeleteCriticalSection(m);
}

void cond_iniciar(Cond *c){
    InitializeConditionVariable(c);
}

void cond_esperar(Cond *c, Mutex *m){
    SleepConditionVariableCS(c,m,INFINITE);
}

void cond_esperar_ms(Cond *c, Mutex *m, long ms){
    SleepConditionVariableCS(c,m,(DWORD)ms);
}

void cond_avisar(Cond *c){
    WakeConditionVariable(c);
}

void cond_avisar_todos(Cond *c){
    WakeAllConditionVariable(c);
}

void cond_destruir(Cond *c){
    (void)c;
}

int thread_criar(Thread *t, void *(*funcao)(void *), void *argumento){
    ArgThread *a=malloc(sizeof(ArgThread));

    if(a==NULL){
        return 0;
    }
    a->funcao=funcao;
    a->argumento=argumento;
    *t=CreateThread(NULL,0,executar_thread,a,0,NULL);
    if(*t==NULL){
        free(a);
        return 0;
    }
    return 1;
}

void thread_esperar(Thread t){
    WaitForSingleObject(t,INFINITE);
    CloseHandle(t);
}

long long agora_ms(void){
    return (long long)GetTickCount64();
}

#else

#include <time.h>
#include <sys/stat.h>

void plat_iniciar(void){
}

void arquivo_privado(const char *caminho){
    //dono le e escreve; grupo e outros usuarios nao acessam
    chmod(caminho,S_IRUSR|S_IWUSR);
}

void mutex_iniciar(Mutex *m){
    pthread_mutex_init(m,NULL);
}

void mutex_travar(Mutex *m){
    pthread_mutex_lock(m);
}

void mutex_liberar(Mutex *m){
    pthread_mutex_unlock(m);
}

void mutex_destruir(Mutex *m){
    pthread_mutex_destroy(m);
}

void cond_iniciar(Cond *c){
    pthread_cond_init(c,NULL);
}

void cond_esperar(Cond *c, Mutex *m){
    pthread_cond_wait(c,m);
}

void cond_esperar_ms(Cond *c, Mutex *m, long ms){
    struct timespec ts;

    clock_gettime(CLOCK_REALTIME,&ts);
    ts.tv_sec+=ms/1000;
    ts.tv_nsec+=(ms%1000)*1000000L;
    if(ts.tv_nsec>=1000000000L){
        ts.tv_sec++;
        ts.tv_nsec-=1000000000L;
    }
    pthread_cond_timedwait(c,m,&ts);
}

void cond_avisar(Cond *c){
    pthread_cond_signal(c);
}

void cond_avisar_todos(Cond *c){
    pthread_cond_broadcast(c);
}

void cond_destruir(Cond *c){
    pthread_cond_destroy(c);
}

int thread_criar(Thread *t, void *(*funcao)(void *), void *argumento){
    return pthread_create(t,NULL,funcao,argumento)==0;
}

void thread_esperar(Thread t){
    pthread_join(t,NULL);
}

long long agora_ms(void){
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC,&ts);
    return (long long)ts.tv_sec*1000+ts.tv_nsec/1000000;
}

#endif
