# Registro de validação com outra pessoa

`Data/Sources.md` pede que alguém além de quem implementou proponha padrões e cadeias não escolhidos pelo grupo. O roteiro abaixo deve ser executado por uma pessoa avaliadora/colega. Não preencha os campos em branco com casos inventados pelos autores: registre o que a pessoa realmente propôs e a saída observada.

## Preparação

1. Compile o projeto seguindo `Projeto/README.md`.
2. Peça à pessoa para ler a sintaxe curta abaixo, sem mostrar os casos da bateria automática.
3. Peça que proponha pelo menos um padrão/cadeia para aceitação, um para recusa e um padrão malformado. Ela também deve escolher um evento desconhecido na cadeia.
4. Registre literalmente a entrada, a previsão independente, o comando usado, a saída integral e se o comportamento foi correto.

Sintaxe disponível: identificadores de eventos do alfabeto agrícola; agrupamento com `(...)`; concatenação com vírgula; alternância com `|`; pós-fixos `*`, `+`, `?`; espaços e comentários `//`. A cadeia contém eventos separados por espaços.

## Registro da sessão

| Campo | Registro |
| --- | --- |
| Nome ou identificação da pessoa (com consentimento) | |
| Data | |
| Versão/commit avaliado | |
| Sistema operacional e compilador | |
| Quem registrou a sessão | |

### Casos propostos pela pessoa

| Nº | Padrão e cadeia escritos pela pessoa | Resultado previsto e justificativa dela | Comando executado | Saída integral | Correto? / observação |
| ---: | --- | --- | --- | --- | --- |
| 1 — aceita | | | | | |
| 2 — recusa | | | | | |
| 3 — padrão malformado | | | | | |
| 4 — evento fora do alfabeto | | | | | |
| 5 — caso livre | | | | | |

Modelo de comando para padrões e cadeias válidos:

```powershell
'<cadeia de eventos>' | .\Projeto\build\ogl.exe reconhecer '<padrão>' -
```

Para um padrão malformado, registre também o código de saída, linha/coluna e o `^` do diagnóstico. Para evento desconhecido, confira que aparece o aviso e que a posição se refere à entrada da cadeia. Uma recusa válida deve mostrar contagens e `REJEITADA` com código 0; erro de padrão/cadeia deve retornar código diferente de zero e indicar o problema.

## Conclusão da sessão

| Pergunta | Resposta registrada |
| --- | --- |
| A pessoa conseguiu executar sem ajuda? | |
| Alguma mensagem foi ambígua ou apontou posição errada? | |
| Alguma entrada válida recebeu veredito incorreto? | |
| Defeitos encontrados e correções | |
| Repetição dos casos após correção | |

**Status:** sessão ainda precisa ser realizada e preenchida por uma pessoa externa ao grupo. Os testes automatizados e as execuções dos autores não substituem esta validação humana.
