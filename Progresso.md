# Mapa de progresso — OGLanguage



## Estado da etapa

O reconhecedor integrado do padrão regular está implementado: uma execução percorre texto → lexer/parser → AST → AFN de Thompson → AFD por subconjuntos → AFD mínimo → resposta para a cadeia. O executável imprime as contagens das três máquinas e compara as respostas de AFN, AFD e mínimo.

Verificação em 30/11/2026: `powershell -File Projeto/verificar.ps1` compilou com C++20/CMake e CTest aprovou **8/8 suítes**, incluindo parser, bateria de casos e interface de ponta a ponta. A pedido do usuário, também foi executada e registrada uma avaliação externa simulada com cinco casos inéditos; uma sessão com pessoa humana continua pendente somente se a orientação exigir literalmente esse tipo de participante.

## Requisitos vigentes — `Data/Sources.md`

- Uma execução integrada recebe um padrão da linguagem do grupo e uma cadeia de eventos.
- Não usa regex de biblioteca nem gerador de analisador.
- Para cada padrão mostra número de estados AFN, AFD e AFD mínimo.
- Informa erros de padrão com posição e rejeita evento fora do alfabeto com aviso e posição.
- Conserva a bateria de casos manuais no repositório e roda junto com os demais testes.
- Compara as três máquinas em uma faixa finita e explica no README a diferença entre evidência e prova.
- Registra padrão de crescimento, previsão antes da execução e contagem observada.
- README informa comandos, exemplo completo, localização das fases, decisões, terceiros e limites.
- `docs/` mantém especificação e decisões técnicas.

`Data/Skills.md` sugere organização C++/CMake (apesar do título citar C#). O projeto segue essa organização, usa C++20 e depende somente da biblioteca padrão e do CMake.

## Arquitetura

```text
texto do padrão
      │ Lexer / parser recursivo descendente
      ▼
AST regular (núcleo normalizado)
      │ Thompson
      ▼
AFN ── determinização por subconjuntos ──► AFD completo
      │ simula a cadeia                         │ minimização
      └─────────────────────────────────────────► AFD mínimo
                    comparação das respostas
```

O parser só lê `padrao`, não o arquivo hospedeiro `.ogl`. A cadeia de entrada é uma lista de eventos separados por espaço ou quebra de linha. O comando final é `ogl reconhecer <padrao> [arquivo|-]`; omitindo arquivo, lê da entrada padrão.

## Código e caminhos

### AST, parser e diagnóstico

- `Projeto/include/expressao.h`, `Projeto/src/expressao.cpp`: nós imutáveis de símbolo, ε interno, concatenação, alternância e estrela; forma prefixa e igualdade estrutural.
- `Projeto/include/parser.h`, `Projeto/src/parser.cpp`: lexer e parser recursivo descendente, comentários/literais, precedência e posições de byte/linha/coluna. `+` e `?` são reduzidos para `x,x*` e `x|ε`.
- `docs/02_arvore_sintatica.md`: gramática implementada, AST, normalização e limites.
- `docs/02_erros_com_posicao.md`: diagnóstico e casos de erro observados.

### Autômatos

- `Projeto/include/automato.h`: tipos compartilhados, alfabeto agrícola, `EPSILON`, `SEM_ESTADO`.
- `Projeto/include/afn.h`, `Projeto/src/afn.cpp`: fecho ε, mover, avançar e simulação.
- `Projeto/include/afd.h`, `Projeto/src/afd.cpp`: tabela AFD total/parcial.
- `Projeto/include/thompson.h`, `Projeto/src/thompson.cpp`: composição e conversão recursiva da AST.
- `Projeto/include/determinizacao.h`, `Projeto/src/determinizacao.cpp`: catálogo de subconjuntos, incluindo `∅`, com mapa dos estados de origem.
- `Projeto/include/minimizacao.h`, `Projeto/src/minimizacao.cpp`: completar transições, remover inalcançáveis, particionar e refinar até ponto fixo.
- `Projeto/main.cpp`: modo `reconhecer`, demonstrações legadas e estudo do caso `{a,b,c}`/crescimento.

### Testes e materiais

- `Projeto/tests/test_parser.cpp`: precedência, associação, normalização, posição e erros.
- `Projeto/tests/test_afn.cpp`, `test_afd.cpp`, `test_thompson.cpp`, `test_determinizacao.cpp`, `test_minimizacao.cpp`: unidades e propriedades das máquinas.
- `Projeto/tests/casos_manuais.tsv` + `Projeto/tests/test_bateria_manual.cpp`: 18 padrões/cadeias, vereditos e justificativas independentes, executados nas três máquinas.
- `Projeto/tests/test_interface.cmake`: exemplo end-to-end, cadeia válida/recusada, diagnósticos de padrão/evento e relatório de estudo.
- `Projeto/CMakeLists.txt`: oito suítes CTest. `Projeto/verificar.ps1`: build e testes em Windows.
- `Projeto/README.md`: comandos, exemplo, contagens, decisões citadas e lista dos limites ainda não implementados.
- `Projeto/PASSO_A_PASSO_MANUAL.md`, `Projeto/REGISTROS_MANUAIS.md`: instruções e ficha para as contas da disciplina.
- `docs/02_decisoes_tecnicas.md`: operadores, tabela, representação de conjuntos, erro e ausência de código de terceiros.


## Decisões e invariantes

- O lexer/parser é escrito à mão, sem regex de runtime nem gerador. Concatenação textual usa vírgula conforme a gramática construida anteriormente.
- O parser recebe o alfabeto agrícola por padrão; o teste de referência usa a mesma API com `{a,b,c}` e a forma `(a|b)*,c`.
- O núcleo da AST exclui nós `Mais` e `Opcional`; as fábricas os reduzem. ε não é evento digitável.
- AFN usa adjacências; AFD usa vetor de linhas/colunas na ordem do alfabeto.
- Conjuntos AFN são vetores ordenados sem duplicatas e chaves ordenáveis na construção de subconjuntos.
- `∅` vira estado absorvente no AFD; uma tabela parcial via `SEM_ESTADO` é completada pela minimização.
- A comparação em cadeia é contra todas as três máquinas; divergência numa cadeia é defeito certo. Concordar numa faixa não prova equivalência geral.
- Não foi reaproveitado trecho de terceiro. C++20 e biblioteca padrão são as únicas dependências de código; CMake é a ferramenta de build.

## Resultados executados

### Caso de referência do curso

O modo `ogl estudo` analisa o texto `(a|b)*,c` com alfabeto customizado `{a,b,c}`:

- Thompson: 10 estados, 12 transições, 9 ε.
- AFD completo: 5 estados; mínimo completo: 3 estados.
- Até comprimento 4: 121 cadeias, 15 aceitas, nenhuma divergência.
- `ababac` aceita; `abab` recusa.

### Uso integrado agrícola

```text
Padrao: solo_seco,(temperatura_alta|chuva)*,reservatorio_baixo
AFN: 12 estados, 14 transicoes, 10 transicoes epsilon
AFD: 6 estados
AFD minimo: 4 estados
Cadeia: solo_seco temperatura_alta chuva reservatorio_baixo
ACEITA
```

### Crescimento de estados

O padrão para cada `n` é `(a|b)*,a` seguido de `n−1` concatenações com `(a|b)`, sobre `{a,b}`. Previsão anotada para `n=6`: 65 estados AFD completos (64 configurações distintas de sufixo mais `∅`); contagem observada: 65.

| n | AFN | AFD completo | mínimo |
| ---: | ---: | ---: | ---: |
| 1 | 10 | 3 | 2 |
| 2 | 16 | 5 | 4 |
| 3 | 22 | 9 | 8 |
| 4 | 28 | 17 | 16 |
| 5 | 34 | 33 | 32 |
| 6 | 40 | 65 | 64 |

## Trabalho manual que continua

As 18 respostas esperadas da bateria executável têm justificativas no TSV e não são geradas pelas máquinas, são conferidas a mão as saídas esperadas. A avaliação externa está registrada em `docs/06_validacao_externa.md`;

## Limites funcionais ainda declarados

O executável não lê programa `.ogl` completo, não analisa declarações, nomes de equipamento, ações ou setores, não verifica duplicidade de equipamentos, não compila objeto de regras, não faz reconhecimento contínuo de trechos de fluxo, não reinicia reconhecedores por evento, não ordena disparos e não executa ações em máquina virtual. Não há integração com sensores/atuadores. A etapa entregue é reconhecimento de uma cadeia completa por um padrão isolado. Esses limites também encerram o README de `Projeto/`.

## Comandos

Na raiz:

```powershell
powershell -File Projeto/verificar.ps1
.\Projeto\build\ogl.exe reconhecer 'solo_seco,(temperatura_alta|chuva)*,reservatorio_baixo' Projeto/examples/cadeia_aceita.txt
.\Projeto\build\ogl.exe estudo
```

`Projeto/build/` é gerada e ignorada. `Data/` também é ignorada; o que a avaliação precisa está documentado ou copiado para `Projeto/` e `docs/`.
