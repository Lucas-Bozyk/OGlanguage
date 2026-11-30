# Testes da interface real: arquivos, stdin, recusas e erros de uso.
execute_process(COMMAND "${OGL_EXECUTAVEL}"
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida ERROR_VARIABLE erro)
file(READ "${OGL_EXEMPLOS}/saida_esperada.txt" esperado)
string(REPLACE "\r\n" "\n" saida "${saida}")
string(REPLACE "\r\n" "\n" esperado "${esperado}")
if(NOT codigo EQUAL 0 OR NOT saida STREQUAL esperado)
    message(FATAL_ERROR "Demonstracao difere da saida esperada: ${erro}\n${saida}")
endif()

foreach(modo IN ITEMS arquivo stdin)
    if(modo STREQUAL "arquivo")
        execute_process(COMMAND "${OGL_EXECUTAVEL}" thompson "${OGL_EXEMPLOS}/eventos_aceitos.txt"
            RESULT_VARIABLE codigo OUTPUT_VARIABLE saida)
    else()
        execute_process(COMMAND "${OGL_EXECUTAVEL}" thompson -
            INPUT_FILE "${OGL_EXEMPLOS}/eventos_aceitos.txt"
            RESULT_VARIABLE codigo OUTPUT_VARIABLE saida)
    endif()
    string(REPLACE "\r\n" "\n" saida "${saida}")
    if(NOT codigo EQUAL 0 OR NOT saida STREQUAL esperado)
        message(FATAL_ERROR "Leitura por ${modo} falhou: ${saida}")
    endif()
endforeach()

execute_process(COMMAND "${OGL_EXECUTAVEL}" thompson "${OGL_EXEMPLOS}/eventos_recusados.txt"
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida)
if(NOT codigo EQUAL 0 OR NOT saida MATCHES "REJEITADA")
    message(FATAL_ERROR "Cadeia com evento extra deveria ser recusada com codigo 0.")
endif()

execute_process(COMMAND "${OGL_EXECUTAVEL}" afd RESULT_VARIABLE codigo OUTPUT_VARIABLE saida)
if(NOT codigo EQUAL 0 OR NOT saida MATCHES "ACEITA")
    message(FATAL_ERROR "Exemplo do AFD manual falhou.")
endif()

file(WRITE "${OGL_TEMPORARIOS}/teste_vazio.txt" "")
file(WRITE "${OGL_TEMPORARIOS}/teste_desconhecido.txt" "geada solo_seco reservatorio_baixo\n")
foreach(nome IN ITEMS teste_vazio.txt teste_desconhecido.txt)
    execute_process(COMMAND "${OGL_EXECUTAVEL}" thompson "${OGL_TEMPORARIOS}/${nome}"
        RESULT_VARIABLE codigo OUTPUT_VARIABLE saida)
    if(NOT codigo EQUAL 0 OR NOT saida MATCHES "REJEITADA")
        message(FATAL_ERROR "Entrada ${nome} deveria ser recusada.")
    endif()
endforeach()

execute_process(COMMAND "${OGL_EXECUTAVEL}" thompson "${OGL_TEMPORARIOS}/arquivo_inexistente.txt"
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida ERROR_VARIABLE erro)
if(NOT codigo EQUAL 1 OR NOT erro MATCHES "Nao foi possivel abrir")
    message(FATAL_ERROR "Arquivo ausente deveria causar erro de leitura.")
endif()
execute_process(COMMAND "${OGL_EXECUTAVEL}" modo_inexistente
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida ERROR_VARIABLE erro)
if(NOT codigo EQUAL 1 OR NOT erro MATCHES "Uso:")
    message(FATAL_ERROR "Modo desconhecido deveria mostrar uso com codigo 1.")
endif()
execute_process(COMMAND "${OGL_EXECUTAVEL}" thompson - extra
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida ERROR_VARIABLE erro)
if(NOT codigo EQUAL 1 OR NOT erro MATCHES "Uso:")
    message(FATAL_ERROR "Argumentos em excesso deveriam causar erro de uso.")
endif()
execute_process(COMMAND "${OGL_EXECUTAVEL}" --help
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida)
if(NOT codigo EQUAL 0 OR NOT saida MATCHES "Uso:")
    message(FATAL_ERROR "Ajuda deveria mostrar uso com codigo 0.")
endif()
execute_process(COMMAND "${OGL_EXECUTAVEL}" estudo RESULT_VARIABLE codigo OUTPUT_VARIABLE saida)
if(NOT codigo EQUAL 0 OR NOT saida MATCHES "Comparacao: 121 cadeias, 15 aceitas, 0 divergencias" OR
   NOT saida MATCHES "Minimizacao: 5 estados antes, 3 depois" OR
   NOT saida MATCHES "6 \| 40 \| 65 \| 64")
    message(FATAL_ERROR "Relatorio dos modulos 4/5 ou crescimento de estados incorreto: ${saida}")
endif()
file(WRITE "${OGL_TEMPORARIOS}/integrado_aceito.txt"
    "solo_seco temperatura_alta chuva reservatorio_baixo\n")
file(WRITE "${OGL_TEMPORARIOS}/integrado_recusado.txt" "chuva solo_seco\n")
file(WRITE "${OGL_TEMPORARIOS}/integrado_vazio.txt" "")
execute_process(COMMAND "${OGL_EXECUTAVEL}" reconhecer
        "solo_seco,(temperatura_alta|chuva)*,reservatorio_baixo" "${OGL_TEMPORARIOS}/integrado_aceito.txt"
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida ERROR_VARIABLE erro)
if(NOT codigo EQUAL 0 OR NOT saida MATCHES "AFN: 12 estados, 14 transicoes, 10 transicoes epsilon" OR
   NOT saida MATCHES "AFD: 6 estados" OR NOT saida MATCHES "AFD minimo: 4 estados" OR
   NOT saida MATCHES "ACEITA")
    message(FATAL_ERROR "Pipeline integrado nao reconheceu o exemplo valido: ${erro}\n${saida}")
endif()
execute_process(COMMAND "${OGL_EXECUTAVEL}" reconhecer
        "solo_seco,(temperatura_alta|chuva)*,reservatorio_baixo"
        "${OGL_EXEMPLOS}/cadeia_aceita.txt"
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida ERROR_VARIABLE erro)
if(NOT codigo EQUAL 0 OR NOT saida MATCHES "Cadeia: solo_seco temperatura_alta chuva reservatorio_baixo" OR
   NOT saida MATCHES "ACEITA")
    message(FATAL_ERROR "O exemplo completo documentado no README falhou: ${erro}\n${saida}")
endif()
execute_process(COMMAND "${OGL_EXECUTAVEL}" reconhecer "solo_seco,chuva"
        "${OGL_TEMPORARIOS}/integrado_recusado.txt"
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida)
if(NOT codigo EQUAL 0 OR NOT saida MATCHES "REJEITADA")
    message(FATAL_ERROR "Pipeline integrado nao recusou a cadeia valida fora da linguagem.")
endif()
execute_process(COMMAND "${OGL_EXECUTAVEL}" reconhecer "chuva*"
        "${OGL_TEMPORARIOS}/integrado_vazio.txt"
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida ERROR_VARIABLE erro)
if(NOT codigo EQUAL 0 OR NOT saida MATCHES "Cadeia: epsilon" OR NOT saida MATCHES "ACEITA")
    message(FATAL_ERROR "Pipeline integrado deveria reconhecer a cadeia vazia em chuva*: ${erro}\n${saida}")
endif()
execute_process(COMMAND "${OGL_EXECUTAVEL}" reconhecer "chuva|"
        "${OGL_TEMPORARIOS}/integrado_vazio.txt"
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida ERROR_VARIABLE erro)
if(NOT codigo EQUAL 1 OR NOT erro MATCHES "linha 1, coluna 7" OR
   NOT erro MATCHES "\\^")
    message(FATAL_ERROR "Padrao malformado deveria apontar o erro e sua posicao: ${erro}")
endif()
file(WRITE "${OGL_TEMPORARIOS}/integrado_evento_desconhecido.txt" "chuva\ngeada\n")
execute_process(COMMAND "${OGL_EXECUTAVEL}" reconhecer "chuva*"
        "${OGL_TEMPORARIOS}/integrado_evento_desconhecido.txt"
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida ERROR_VARIABLE erro)
if(NOT codigo EQUAL 1 OR NOT erro MATCHES "aviso: evento 'geada' fora do alfabeto" OR
   NOT erro MATCHES "linha 2, coluna 1" OR NOT erro MATCHES "\\^")
    message(FATAL_ERROR "Evento fora do alfabeto deveria ser recusado com posicao: ${erro}")
endif()
execute_process(COMMAND "${OGL_EXECUTAVEL}" reconhecer "geada"
        "${OGL_TEMPORARIOS}/integrado_vazio.txt"
    RESULT_VARIABLE codigo OUTPUT_VARIABLE saida ERROR_VARIABLE erro)
if(NOT codigo EQUAL 1 OR NOT erro MATCHES "evento 'geada' fora do alfabeto" OR
   NOT erro MATCHES "linha 1, coluna 1")
    message(FATAL_ERROR "Evento desconhecido no padrao deveria apontar sua posicao: ${erro}")
endif()
message(STATUS "Interface legada e pipeline integrado passaram.")
