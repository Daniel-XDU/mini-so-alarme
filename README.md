# Mini SO de Controle: Sistema de Alarme Residencial

Trabalho final da disciplina de Sistemas Operacionais II.
Aluno: Daniel Júnior Teixeira Pinheiro (atividade individual).

O programa simula um alarme residencial com sensores de portas e janelas, sirene
lógica, modos ARMADO e DESARMADO, registro de eventos em arquivo e interface de
linha de comando. Ele roda em espaço de usuário, com threads e comunicação entre
tarefas por filas em memória, e funciona no Windows e no Linux.

## Estrutura do projeto

```
mini-so-alarme/
├── src/
│   ├── plataforma.h / .c   camada de threads, mutex e condição (Win32 e pthreads)
│   ├── fila.h / .c         fila de eventos com duas prioridades e bloqueio sem espera ocupada
│   ├── tipos.h             estruturas compartilhadas (Sistema, Config, enums)
│   ├── configuracao.h / .c leitura e validação do config.txt
│   ├── registro.h / .c     tarefa de log (grava log.txt e mostra no console)
│   ├── tarefas.h / .c      tarefa periódica (monitor) e tarefa reativa (controlador)
│   ├── interface.h / .c    menu textual (thread principal)
│   └── main.c              inicialização, criação das threads e encerramento seguro
├── exemplos/
│   ├── log_teste.txt       log gerado em uma execução de teste
│   ├── saida_console_teste.txt
│   ├── config_invalido.txt arquivo com erros propositais para testar a validação
│   └── teste_demo.sh       roteiro automático de demonstração (Linux)
├── docs/Relatorio.pdf      relatório do trabalho
├── config.txt              parâmetros do sistema
├── build.bat               compilação no Windows (gcc/MinGW)
├── Makefile                compilação no Linux
└── .vscode/tasks.json      tarefas de compilação e execução no VS Code
```

## Como compilar

### Windows (recomendado para a apresentação)

É preciso ter o `gcc` (MinGW-w64) instalado e disponível no PATH. Para conferir, abra
o terminal e digite `gcc --version`.

Opção 1, pelo terminal da pasta do projeto:

```
build.bat
```

Opção 2, pelo VS Code: abra a pasta `mini-so-alarme` e pressione `Ctrl+Shift+B`.

Ambas as opções geram o arquivo `alarme.exe`.

### Linux

```
make
```

## Como executar

No Windows, dentro da pasta do projeto:

```
.\alarme.exe
```

Para usar outro arquivo de configuração:

```
.\alarme.exe exemplos\config_invalido.txt
```

No Linux:

```
./alarme
```

O programa lê `config.txt` (ou o arquivo informado) e grava os registros em `log.txt`,
na pasta de execução.

## Menu

| Opção | Função |
|---|---|
| 1 | Ver o estado do alarme, da sirene e dos sensores |
| 2 | Armar o alarme (exige PIN) |
| 3 | Desarmar o alarme (exige PIN) |
| 4 | Simular abertura de um sensor |
| 5 | Simular fechamento de um sensor |
| 6 | Simular falha de um sensor |
| 7 | Forçar leitura imediata dos sensores |
| 0 | Encerrar com segurança |

Sensores: 1 = Porta da frente, 2 = Janela da sala, 3 = Porta dos fundos, 4 = Sensor de movimento.

## Configuração (config.txt)

| Parâmetro | Padrão | Faixa aceita | Descrição |
|---|---|---|---|
| intervalo_monitoramento_ms | 1000 | 100 a 60000 | Período de leitura dos sensores (tarefa periódica) |
| tempo_sirene_ms | 5000 | 1000 a 600000 | Tempo que a sirene fica ligada após um disparo |
| tempo_bloqueio_ms | 30000 | 1000 a 600000 | Tempo de bloqueio dos comandos após tentativas erradas de PIN |
| max_tentativas | 3 | 1 a 10 | Número de PINs incorretos seguidos até o bloqueio |
| senha | 1234 | 4 dígitos | PIN exigido para armar e desarmar |

Valores inválidos ou desconhecidos não derrubam o programa: o parâmetro recebe o valor
padrão e um aviso de ERRO é registrado no log.

## Teste automático (Linux)

O script `exemplos/teste_demo.sh` executa a sequência de demonstração com pausas entre
os comandos:

```
bash exemplos/teste_demo.sh | ./alarme
```

## Registros (log.txt)

Cada linha tem data, hora, tipo e descrição:

```
[11/12/2026 10:58:45] [ALERTA] DISPARO: Porta dos fundos aberta com alarme ARMADO
```

Tipos: INFO, ALERTA, NEGADO, ERRO e SISTEMA. Os registros nunca mostram a senha.

## Principais mecanismos de SO utilizados

- Threads: monitor (periódica), controlador (reativa), registro (log) e menu (principal).
- Comunicação: filas limitadas em memória com dois níveis de prioridade.
- Sincronização: mutex para proteger o estado compartilhado e variáveis de condição
  para espera bloqueante, sem espera ocupada.
- Sistema de arquivos: leitura de configuração e gravação de log, com permissão 600
  no Linux.

## Limitações conhecidas

- O PIN fica em texto simples no config.txt. Em um sistema real, guardaríamos apenas
  um hash com sal.
- Os sensores são simulados pelo menu; não há leitura de hardware.
- A permissão restrita de arquivo só se aplica ao Linux. No Windows, a proteção depende
  das permissões da pasta (ACL).
