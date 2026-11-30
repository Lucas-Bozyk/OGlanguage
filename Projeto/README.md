# OGLanguage — reconhecedor integrado

Este projeto C++20 recebe um padrão regular escrito na linguagem de eventos do grupo e uma cadeia, monta a AST, constrói AFN por Thompson, determiniza, minimiza e responde `ACEITA` ou `REJEITADA`. O fluxo é real: cada etapa consome a saída produzida pela anterior. Não usa biblioteca regex nem gerador de parser.

O executável reconhece o **padrão regular isolado**, não um arquivo `.ogl` completo com declarações `equipamento/quando`. Os limites estão no final deste README.

## Compilar e executar os testes

O projeto usa somente C++20, CMake e a biblioteca padrão. Para GCC, Clang ou MSVC com CMake disponível:

```sh
cmake -S Projeto -B Projeto/build -DCMAKE_BUILD_TYPE=Release
cmake --build Projeto/build --config Release
ctest --test-dir Projeto/build -C Release --output-on-failure
```

No Windows, o script conveniente localiza CMake/Ninja do Visual Studio e usa `g++` do MSYS2:

```powershell
powershell -File Projeto/verificar.ps1
```

Esse comando configura, compila e roda as oito suítes: parser, AFN, AFD, Thompson, determinização, minimização, bateria manual e interface integrada. Para depurar ou selecionar um compilador/gerador, use os comandos CMake acima.

## Usar o reconhecedor

O padrão é um argumento. A cadeia pode vir de um arquivo, da entrada padrão indicada por `-`, ou da entrada padrão omitindo o argumento de arquivo. Os eventos da cadeia são separados por espaços ou quebras de linha.

```powershell
'solo_seco temperatura_alta chuva reservatorio_baixo' |
    .\Projeto\build\ogl.exe reconhecer 'solo_seco,(temperatura_alta|chuva)*,reservatorio_baixo' -
```

Saída:

```text
Padrao: solo_seco,(temperatura_alta|chuva)*,reservatorio_baixo
AFN: 12 estados, 14 transicoes, 10 transicoes epsilon
AFD: 6 estados
AFD minimo: 4 estados
Cadeia: solo_seco temperatura_alta chuva reservatorio_baixo
ACEITA
```

O comando também aceita uma cadeia de arquivo:

```powershell
.\Projeto\build\ogl.exe reconhecer 'solo_seco,(temperatura_alta|chuva)*,reservatorio_baixo' Projeto/examples/cadeia_aceita.txt
```

Uma cadeia válida fora da linguagem produz `REJEITADA` e código de saída 0. Padrão malformado ou evento fora do alfabeto retorna código diferente de zero, com linha, coluna e cursor `^`. Para validar somente mensagens e posições:

```powershell
'' | .\Projeto\build\ogl.exe reconhecer 'chuva|' -
```

O programa mostra `erro: esperado padrão após '|'`, linha 1, coluna 7. Se a cadeia contiver `geada`, por exemplo, mostra um aviso com a posição e não executa o reconhecimento.

## Sintaxe do padrão

- Símbolos são eventos do alfabeto agrícola: `solo_seco`, `temperatura_alta`, `chuva`, `reservatorio_baixo`, `obstaculo_detectado`, `cultura_madura`.
- Concatenação usa vírgula: `solo_seco,chuva`.
- Alternância usa `|`: `chuva|reservatorio_baixo`.
- Agrupamento usa parênteses: `(temperatura_alta|chuva)*`.
- Pós-fixos: `*` (zero ou mais), `+` (uma ou mais), `?` (opcional).
- Espaços e comentários `//` são ignorados; literais entre aspas também são aceitos, desde que sejam eventos conhecidos.
- Pós-fixos têm precedência sobre concatenação, que tem precedência sobre alternância; os binários associam à esquerda.

`+` e `?` são reduzidos na AST para o núcleo de Thompson: `x+` vira `x,x*`; `x?` vira `x|ε`. ε é interno e não se digita como evento. A gramática do grupo exige vírgula de concatenação; o exemplo do curso `(a|b)*c` é representado na gramática do grupo por `(a|b)*,c`.

## Demonstração do módulo 4/5

```powershell
.\Projeto\build\ogl.exe estudo
```

O relatório lê padrões textuais pela mesma rotina de parser, usa alfabeto `{a,b,c}` para `(a|b)*c`, compara AFN/AFD/mínimo em todas as 121 cadeias até comprimento 4 e mede os padrões de crescimento. Referências verificadas: Thompson 10 estados, 12 transições, 9 ε; AFD completo 5 estados; mínimo completo 3; 15 aceitas e zero divergências no conjunto finito testado.

Para o padrão “o n-ésimo símbolo a partir do fim é `a`”, a previsão registrada para `n=6` é 65 estados no AFD: 64 configurações relevantes de sufixo mais o conjunto vazio. A execução observada também produziu 65. A tabela de `n=1..6` está abaixo:

| n | AFN | AFD completo | AFD mínimo |
| ---: | ---: | ---: | ---: |
| 1 | 10 | 3 | 2 |
| 2 | 16 | 5 | 4 |
| 3 | 22 | 9 | 8 |
| 4 | 28 | 17 | 16 |
| 5 | 34 | 33 | 32 |
| 6 | 40 | 65 | 64 |

A comparação das 121 cadeias detecta com certeza qualquer divergência nessas entradas. A concordância é evidência de que as máquinas preservam a linguagem no intervalo testado; não prova equivalência para todas as cadeias possíveis.

## Arquivos e responsabilidades

| Parte | Arquivos |
| --- | --- |
| Leitura, tokens, parser e posições | `include/parser.h`, `src/parser.cpp` |
| AST regular e forma prefixa | `include/expressao.h`, `src/expressao.cpp` |
| Tipos compartilhados e alfabeto | `include/automato.h` |
| AFN, fecho ε, movimento e simulação | `include/afn.h`, `src/afn.cpp` |
| AFD e tabela de transição | `include/afd.h`, `src/afd.cpp` |
| Thompson | `include/thompson.h`, `src/thompson.cpp` |
| Determinização e mapa estado/subconjunto | `include/determinizacao.h`, `src/determinizacao.cpp` |
| Minimização por partições | `include/minimizacao.h`, `src/minimizacao.cpp` |
| Interface de linha de comando e integração | `main.cpp` |
| Testes e entrada dos casos calculados à mão | `tests/test_*.cpp`, `tests/test_interface.cmake`, `tests/casos_manuais.tsv` |
| Decisões técnicas e especificação | `../docs/02_decisoes_tecnicas.md`, `../docs/01_gramatica.md`, `../docs/02_arvore_sintatica.md` |


`tests/casos_manuais.tsv` contém padrão, cadeia, veredito esperado e justificativa independente para 18 casos. O CTest passa cada caso pelas três máquinas.

## Documentação de avaliação

- `../docs/02_decisoes_tecnicas.md`: alternativas para operadores, tabela, conjuntos e erro; confirma que nenhum código de terceiros foi reaproveitado.
- `../docs/02_erros_com_posicao.md`: erros de padrão e cadeia com exemplos observados.
- `../docs/06_validacao_externa.md`: registro para padrões e cadeias propostos por alguém de fora do grupo. A sessão humana ainda precisa ser executada e preenchida.
- `../progress.md`: mapa do projeto e estado de continuidade.

## O que ainda não funciona

O executável não lê nem compila um arquivo `.ogl` inteiro: não analisa declarações `equipamento`, regras `quando`, ações, setores, equipamentos duplicados ou fonte hospedeiro com posições globais. Não constrói objeto compilado de regras, não acompanha um fluxo contínuo de sensores, não detecta trechos sobrepostos, não reinicia reconhecedores por evento e não emite linha do tempo de ações. Não há máquina virtual nem integração com sensores/atuadores. O modo atual responde somente se uma cadeia completa pertence a um padrão regular isolado. 
