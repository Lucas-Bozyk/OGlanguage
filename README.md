# OGLanguage

Projeto didático em C++20 para reconhecer padrões de eventos agrícolas com os autômatos construídos pelo grupo.

## Pipeline implementado

O comando `ogl reconhecer` lê um padrão da linguagem do grupo e uma cadeia de eventos; analisa o padrão, monta AST, constrói AFN por Thompson, determiniza, minimiza e compara as três máquinas antes de responder. Não usa biblioteca regex ou gerador de parser. Veja o [README de Projeto](Projeto/README.md) para comandos, exemplo reproduzível, resultados e limites.

```powershell
powershell -File Projeto/verificar.ps1
'solo_seco temperatura_alta chuva reservatorio_baixo' | .\Projeto\build\ogl.exe reconhecer 'solo_seco,(temperatura_alta|chuva)*,reservatorio_baixo' -
```


## Escopo que ainda não funciona

O programa reconhece uma expressão regular isolada e uma cadeia completa. Ainda não analisa um arquivo `.ogl` com declarações `equipamento/quando`, ações e setores; não compila regras para fluxo contínuo, não executa uma máquina virtual e não emite comandos para sensores/atuadores. O [README de Projeto](Projeto/README.md) termina com a lista detalhada desses limites.
