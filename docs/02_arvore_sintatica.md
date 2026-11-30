# Leitura do padrão e árvore sintática

O reconhecedor integrado recebe o texto de um padrão da linguagem do grupo. O lexer e o parser recursivo-descendente implementados em `Projeto/src/parser.cpp` transformam o padrão na AST `Expressao`, de `Projeto/include/expressao.h`. Thompson recebe essa árvore, nunca o texto.

## Gramática implementada

```text
padrao       := alternacao ;
alternacao   := concatenacao ("|" concatenacao)* ;
concatenacao := posfixa ("," posfixa)* ;
posfixa      := primaria ("*" | "+" | "?")? ;
primaria     := EVENTO | LITERAL | "(" padrao ")" ;
EVENTO       := ID validado contra o alfabeto agrícola ;
LITERAL      := texto entre aspas validado contra o alfabeto agrícola ;
```

Pós-fixos têm precedência mais alta que concatenação; concatenação tem precedência mais alta que alternância. Os operadores binários associam à esquerda. Espaços, tabulações, quebras de linha e comentários `//` são ignorados fora de literais.

O parser não aceita concatenação implícita: a gramática do grupo escreve a vírgula. Assim, o exemplo da disciplina `(a|b)*c` corresponde à forma do grupo `(a|b)*,c` quando se usa uma AST com alfabeto `{a,b,c}`. O comando de terminal usa o alfabeto agrícola definido em `automato.h`.

## Normalização e AST

O núcleo da AST contém símbolo, ε interno, concatenação, alternância e estrela. Durante a análise, os atalhos são reduzidos:

```text
x+ → x,x*
x? → x|ε
```

Por exemplo, `solo_seco,(temperatura_alta|chuva)*` produz:

```text
(concat (simbolo solo_seco)
  (estrela (alt (simbolo temperatura_alta) (simbolo chuva))))
```

A forma prefixa estável é devolvida por `formaPrefixa`. A comparação estrutural de `chuva+` com `chuva,chuva*` é coberta por `test_parser`.

`Programa`, `Equipamento`, `Regra` e `Ação` continuam descritos na especificação da linguagem hospedeira, mas não são lidos por este executável integrado: o comando atual recebe um padrão e uma cadeia. O parser de padrões está separado de qualquer futura análise do fonte `.ogl`.

## Posições e diagnósticos

Cada token guarda offset em bytes a partir de zero e linha/coluna a partir de um. `ErroDePadrao` reporta a primeira falha detectada e o formatador aponta a coluna no trecho:

```text
erro: esperado padrão após '|'
linha 1, coluna 7

chuva|
      ^
```

Os casos de precedência, associação, grupos, reduções, comentário, literal, símbolo fora do alfabeto e seis formas de padrão malformado estão em `Projeto/tests/test_parser.cpp`.
