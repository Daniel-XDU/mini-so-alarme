CC=gcc
CFLAGS=-Wall -Wextra -O2
SRC=src/plataforma.c src/fila.c src/configuracao.c src/registro.c src/tarefas.c src/interface.c src/main.c

alarme: $(SRC) src/*.h
	$(CC) $(CFLAGS) -o alarme $(SRC) -lpthread

clean:
	rm -f alarme
