# Decisões técnicas da implementação

Este documento acompanha o código em `Projeto/`. As decisões são limitadas ao reconhecedor integrado solicitado pelo projeto final: receber um padrão regular na linguagem do grupo, ler uma cadeia de eventos e responder pela máquina construída. O parser do programa hospedeiro completo (blocos `equipamento`, ações e executor agrícola) permanece fora deste recorte.

## Leitura do padrão

**Escolha:** lexer manual e parser recursivo-descendente (`Projeto/src/parser.cpp`), com um método para cada nível da gramática: alternância, concatenação, pós-fixo e primária. Cada token conserva deslocamento em bytes, linha e coluna.

**Alternativas descartadas:** biblioteca de expressões regulares ou gerador de analisador. Além de proibidos pela especificação, eles esconderiam a AST e as máquinas que esta etapa precisa exercitar. Uma expressão regular da biblioteca poderia reconhecer uma cadeia, mas não provaria que o AFN, o AFD e o mínimo do grupo foram usados.

O lexer reconhece identificadores ASCII, literais entre aspas, pontuação de padrão, espaços e comentários `//`. Após a análise sintática, cada evento é validado contra o alfabeto do projeto. A primeira falha gera `ErroDePadrao` com posição e trecho marcado; o processo não encerra por exceção não tratada.

## Núcleo de operadores

**Escolha:** a AST abstrata contém símbolo, ε interno, concatenação, alternância e estrela. `+` e `?` são atalhos de leitura, reduzidos para `x,x*` e `x|ε` antes de Thompson. A ordem da gramática é pós-fixo, concatenação e alternância; os binários associam à esquerda.

**Alternativas descartadas:** manter nós próprios para `Mais` e `Opcional` duplicaria os casos do construtor sem acrescentar poder expressivo. Não há folha textual para ε, nem operador coringa, conjunto vazio ou retroreferência na gramática do grupo; ε é criado internamente na redução de `?` e nas transições de Thompson.

## Representação das transições

**AFN — escolha:** lista de adjacência, uma lista de `Transicao` por estado. Mantém apenas arestas existentes e suporta vários destinos para o mesmo evento e transições ε.

**AFD — escolha:** `vector` de linhas indexadas pelo estado e colunas na ordem fixa do alfabeto. Cada célula contém um estado de destino. A representação tabular faz a execução determinística ser uma consulta direta à linha/coluna.

**Alternativas descartadas:** matriz densa para o AFN armazenaria muitas células vazias e misturaria a relação não determinística; mapas por símbolo tornariam a ordem/completeza menos explícitas. O AFD aceita `SEM_ESTADO` temporariamente para representar uma lacuna de tabela parcial, e o minimizador a completa antes de refinar.

## Conjuntos de estados do AFN

**Escolha:** `ConjuntoEstados` é um `vector<Estado>` ordenado, sem duplicatas. Fecho ε e mover devolvem essa forma canônica. A determinização usa os vetores como chaves de `std::map` e guarda a tabela paralela `subconjuntos`, que liga o índice AFD ao conjunto original.

**Alternativas descartadas:** `unordered_set` não fornece diretamente uma chave ordenável nem uma ordem estável para relatório e testes; bitsets fixariam um limite de quantidade de estados e complicariam a leitura didática. A forma vetorial permite comparar, imprimir e inspecionar cada subconjunto.

## Estado de erro

**Escolha:** a construção de subconjuntos inclui `∅` quando alcançado. Todas as suas transições voltam a `∅`, por isso o AFD resultante é completo. O AFD também pode receber transições ausentes via `SEM_ESTADO`; nesse caso, o minimizador cria um estado de erro absorvente antes da busca de alcançabilidade.

**Alternativa descartada:** omitir o vazio produz um AFD parcial. Ele reconhece a mesma linguagem, mas não satisfaz a convenção de AFD total e dificulta comparar contagens e minimizar. A conclusão explícita evita que uma cadeia sem caminho reative a máquina.

## Minimização

O minimizador percorre estados desde o inicial, remove os inalcançáveis, separa finais de não finais e refina cada bloco usando a assinatura `(bloco atual, blocos dos destinos por símbolo)`. A partição é estável quando uma rodada não divide nenhum bloco. O AFD mínimo é remontado com uma linha para cada bloco.

## Dependências e autoria

O código do projeto foi escrito para este repositório e não contém trechos de terceiros reaproveitados. Usa apenas a biblioteca padrão C++20; CMake configura a compilação. Não se usa biblioteca regex, gerador de parser ou dependência de runtime específica do sistema operacional.
