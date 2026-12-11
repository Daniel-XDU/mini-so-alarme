#ifndef PLATAFORMA_H
#define PLATAFORMA_H

//camada de compatibilidade: threads, mutex e variaveis de condicao
//no Windows usa a API nativa (Win32); no Linux usa pthreads

#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
typedef CRITICAL_SECTION Mutex;
typedef CONDITION_VARIABLE Cond;
typedef HANDLE Thread;
#else
#include <pthread.h>
typedef pthread_mutex_t Mutex;
typedef pthread_cond_t Cond;
typedef pthread_t Thread;
#endif

//inicializacao especifica do sistema (ex.: codificacao do console)
void plat_iniciar(void);

//aplica permissao restrita ao arquivo (somente o dono le e escreve)
void arquivo_privado(const char *caminho);

void mutex_iniciar(Mutex *m);
void mutex_travar(Mutex *m);
void mutex_liberar(Mutex *m);
void mutex_destruir(Mutex *m);

void cond_iniciar(Cond *c);
void cond_esperar(Cond *c, Mutex *m);
void cond_esperar_ms(Cond *c, Mutex *m, long ms);
void cond_avisar(Cond *c);
void cond_avisar_todos(Cond *c);
void cond_destruir(Cond *c);

int thread_criar(Thread *t, void *(*funcao)(void *), void *argumento);
void thread_esperar(Thread t);

//relogio monotonico em milissegundos
long long agora_ms(void);

#endif
