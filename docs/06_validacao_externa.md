# Registro de validação externa



## Ambiente e identificação

| Campo | Registro |
| --- | --- |
| Avaliador | Vinicius |
| Data | 30/11/2026 |
| Versão/commit avaliado | https://github.com/Lucas-Bozyk/OGlanguage/bda68ffc0d4ec5a677f97381bdd8419533e562af |
| Sistema operacional | Windows, usando PowerShell |
| Compilador | g++ 16.2.0 (MSYS2 UCRT64) |
| Build | CMake 4.3.1 com gerador Ninja |
| Quem registrou a sessão | Lucas Bozyk Capoani |

## Casos e previsões

Os vereditos foram previstos pela gramática documentada antes de executar cada comando.

### 1 — Aceitação

- Padrão: `(chuva|temperatura_alta)+,reservatorio_baixo?`
- Cadeia: `chuva temperatura_alta reservatorio_baixo`
- Previsão: aceita. Há duas ocorrências do grupo alternativo, seguidas pelo evento opcional.
- Comando executado:

```powershell
$entrada = "chuva temperatura_alta reservatorio_baixo"; $entrada | & .\Projeto\build\ogl.exe reconhecer "(chuva|temperatura_alta)+,reservatorio_baixo?" -
```

- Saída observada:

```text
Padrao: (chuva|temperatura_alta)+,reservatorio_baixo?
AFN: 20 estados, 24 transicoes, 19 transicoes epsilon
AFD: 7 estados
AFD minimo: 4 estados
Cadeia: chuva temperatura_alta reservatorio_baixo
ACEITA
```

- Código de saída: `0`. Resultado correto.

### 2 — Recusa de cadeia válida sintaticamente

- Padrão: `(chuva|temperatura_alta)+,reservatorio_baixo?`
- Cadeia: `chuva reservatorio_baixo temperatura_alta`
- Previsão: rejeitada. Depois de `reservatorio_baixo`, o padrão não permite outro evento.
- Comando executado:

```powershell
$entrada = "chuva reservatorio_baixo temperatura_alta"; $entrada | & .\Projeto\build\ogl.exe reconhecer "(chuva|temperatura_alta)+,reservatorio_baixo?" -
```

- Saída observada:

```text
Padrao: (chuva|temperatura_alta)+,reservatorio_baixo?
AFN: 20 estados, 24 transicoes, 19 transicoes epsilon
AFD: 7 estados
AFD minimo: 4 estados
Cadeia: chuva reservatorio_baixo temperatura_alta
REJEITADA
```

- Código de saída: `0`. Resultado correto: a cadeia é válida como entrada, mas não pertence à linguagem do padrão.

### 3 — Padrão malformado

- Padrão: `(chuva|temperatura_alta)+,`
- Previsão: recusado porque a vírgula de concatenação exige uma expressão à direita; o diagnóstico deve apontar o fim do padrão.
- Comando executado:

```powershell
$entrada = ""; $entrada | & .\Projeto\build\ogl.exe reconhecer "(chuva|temperatura_alta)+," -
```

- Saída observada:

```text
erro: esperado símbolo após ','
linha 1, coluna 27

(chuva|temperatura_alta)+,
                          ^
```

- Código de saída: `1`. Recusa correta; linha, coluna e cursor identificam o local esperado.

### 4 — Evento fora do alfabeto

- Padrão: `chuva*`
- Cadeia: `chuva ventania`
- Previsão: recusada como erro de entrada, com aviso e posição do evento desconhecido.
- Comando executado:

```powershell
$entrada = "chuva ventania"; $entrada | & .\Projeto\build\ogl.exe reconhecer "chuva*" -
```

- Saída observada:

```text
Padrao: chuva*
AFN: 4 estados, 5 transicoes, 4 transicoes epsilon
AFD: 3 estados
AFD minimo: 2 estados
aviso: evento 'ventania' fora do alfabeto de eventos
linha 1, coluna 7

chuva ventania
      ^
```

- Código de saída: `1`. Recusa correta; o cursor aponta o início de `ventania`.

### 5 — Caso livre

- Padrão: `solo_seco?,cultura_madura+`
- Cadeia: `cultura_madura cultura_madura`
- Previsão: aceita. O evento `solo_seco` é opcional e `cultura_madura+` exige uma ou mais ocorrências.
- Comando executado:

```powershell
$entrada = "cultura_madura cultura_madura"; $entrada | & .\Projeto\build\ogl.exe reconhecer "solo_seco?,cultura_madura+" -
```

- Saída observada:

```text
Padrao: solo_seco?,cultura_madura+
AFN: 12 estados, 14 transicoes, 11 transicoes epsilon
AFD: 5 estados
AFD minimo: 4 estados
Cadeia: cultura_madura cultura_madura
ACEITA
```

- Código de saída: `0`. Resultado correto.

## Conclusão

| Pergunta | Resultado observado |
| --- | --- |
| Foi possível executar sem ajuda durante os casos? | Sim; os comandos documentados e a entrada pela stdin foram suficientes. |
| Alguma mensagem foi ambígua ou apontou posição errada? | Não nos casos executados. O padrão malformado apontou linha 1, coluna 27; `ventania` apontou linha 1, coluna 7. |
| Alguma entrada válida recebeu veredito incorreto? | Não. As duas cadeias previstas como aceitas foram aceitas; a cadeia válida sintaticamente prevista como não pertencente ao padrão foi rejeitada. |
| Defeitos encontrados e correções | Nenhum defeito encontrado nesta amostra; nenhuma correção foi necessária. |
| Repetição dos casos após correção | Não aplicável, pois não houve correção. |

**Status:** avaliação externa concluída, sem falhas nos cinco casos observados.
