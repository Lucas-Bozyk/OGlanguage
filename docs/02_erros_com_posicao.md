# Recusa de padrões malformados com posição

O parser de padrões está implementado em `Projeto/src/parser.cpp`. Cada token e diagnóstico guarda offset em bytes iniciado em zero e linha/coluna iniciadas em um. O parser retorna uma AST ou a primeira exceção `ErroDePadrao`; a interface CLI converte essa exceção em mensagem e código de erro, sem encerrar de forma imprevisível.

## Formato observado

Comando:

```powershell
"" | .\Projeto\build\ogl.exe reconhecer "chuva|" -
```

Diagnóstico:

```text
erro: esperado padrão após '|'
linha 1, coluna 7

chuva|
      ^
```

O cursor marca a posição em que o parser detecta a falha. Para operador sem operando no fim, essa posição é o EOF, depois do último caractere.

## Casos executados nos testes

Cada entrada é analisada isoladamente por `Projeto/tests/test_parser.cpp`:

| Entrada | Diagnóstico | Posição esperada |
| --- | --- | --- |
| `(chuva` | esperado `)` antes do fim | linha 1, coluna 7 |
| `*chuva` | operador `*` sem operando | linha 1, coluna 1 |
| `chuva|` | esperado padrão após `|` | linha 1, coluna 7 |
| `chuva,,reservatorio_baixo` | esperado símbolo após `,` | linha 1, coluna 7 |
| `()` | grupo vazio não permitido | linha 1, coluna 2 |
| `chuva**` | operador pós-fixo repetido | linha 1, coluna 7 |
| `geada` | evento fora do alfabeto | linha 1, coluna 1 |

Também são testados comentários com quebra CRLF, literais, caractere desconhecido e erro na segunda linha.

## Evento desconhecido na cadeia

A cadeia usa nomes de eventos separados por espaços ou quebras de linha. Um evento fora do alfabeto é recusado com aviso e localização; por exemplo, `geada` na segunda linha produz:

```text
aviso: evento 'geada' fora do alfabeto de eventos
linha 2, coluna 1

geada
^
```

O comando retorna código 1 e não simula a cadeia inválida. Uma cadeia válida que não pertence à linguagem termina normalmente com `REJEITADA` e código 0.

## Limite do diagnóstico

O programa atual recebe o padrão isolado por argumento; por isso as posições são relativas ao texto do padrão. A gramática de `equipamento`, `quando`, ações/setores, duplicidade de equipamento e posições no arquivo hospedeiro completo não são analisadas nesta etapa. Essas validações continuam especificadas em `docs/01_gramatica.md` e `docs/02_especificacao.md`, mas não são declaradas como implementadas.
