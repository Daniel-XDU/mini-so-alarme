#ifndef CONFIGURACAO_H
#define CONFIGURACAO_H

#include "tipos.h"

//valores usados quando o arquivo nao existe ou um parametro e invalido
void configuracao_padrao(Config *c);

//le o arquivo chave=valor; avisos sao enviados ao registro (nunca mostram a senha)
int configuracao_carregar(Sistema *s, const char *arquivo);

//PIN valido: exatamente 4 digitos
int pin_valido(const char *pin);

#endif
