#include "afd.h"
#include "determinizacao.h"
#include "minimizacao.h"
#include "parser.h"
#include "thompson.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>

namespace {

ogl::AFN construirIrrigador() {
    const auto arvore = ogl::analisarPadrao(
        "solo_seco,(temperatura_alta|chuva)*,reservatorio_baixo");
    return ogl::thompson::construir(arvore);
}

ogl::Expressao construirCanonica() {
    return ogl::analisarPadrao("(a|b)*,c", {"a", "b", "c"});
}

ogl::Expressao construirCrescimento(std::size_t n) {
    std::string padrao = "(a|b)*,a";
    for (std::size_t i = 1; i < n; ++i) padrao += ",(a|b)";
    return ogl::analisarPadrao(padrao, {"a", "b"});
}

void enumerarCadeias(const ogl::Alfabeto& alfabeto, ogl::Cadeia& prefixo,
                     std::size_t restante, std::vector<ogl::Cadeia>& destino) {
    destino.push_back(prefixo);
    if (restante == 0) return;
    for (const auto& simbolo : alfabeto) {
        prefixo.push_back(simbolo);
        enumerarCadeias(alfabeto, prefixo, restante - 1, destino);
        prefixo.pop_back();
    }
}

std::size_t contarTransicoesVazias(const ogl::AFN& afn) {
    std::size_t total = 0;
    for (ogl::Estado estado = 0; estado < afn.quantidadeEstados(); ++estado) {
        for (const auto& transicao : afn.saidas(estado)) {
            if (transicao.simbolo == ogl::EPSILON) ++total;
        }
    }
    return total;
}

std::string lerTexto(std::istream& entrada) {
    std::string texto{std::istreambuf_iterator<char>(entrada), std::istreambuf_iterator<char>()};
    if (entrada.bad()) throw std::runtime_error("Falha na leitura da entrada.");
    return texto;
}

struct EventoForaDoAlfabeto {
    ogl::Simbolo evento;
    ogl::PosicaoFonte posicao;
};

ogl::Cadeia analisarCadeia(std::string_view fonte) {
    ogl::Cadeia cadeia;
    ogl::PosicaoFonte posicao;
    while (posicao.deslocamento < fonte.size()) {
        const char caractere = fonte[posicao.deslocamento];
        if (caractere == ' ' || caractere == '\t' || caractere == '\n' ||
            caractere == '\r' || caractere == '\f' || caractere == '\v') {
            if (caractere == '\r') {
                ++posicao.deslocamento;
                if (posicao.deslocamento < fonte.size() && fonte[posicao.deslocamento] == '\n') {
                    ++posicao.deslocamento;
                }
                ++posicao.linha;
                posicao.coluna = 1;
            } else if (caractere == '\n') {
                ++posicao.deslocamento;
                ++posicao.linha;
                posicao.coluna = 1;
            } else {
                ++posicao.deslocamento;
                ++posicao.coluna;
            }
            continue;
        }

        const ogl::PosicaoFonte inicio = posicao;
        const std::size_t inicioToken = posicao.deslocamento;
        while (posicao.deslocamento < fonte.size()) {
            const char atual = fonte[posicao.deslocamento];
            if (atual == ' ' || atual == '\t' || atual == '\n' || atual == '\r' ||
                atual == '\f' || atual == '\v') break;
            ++posicao.deslocamento;
            ++posicao.coluna;
        }
        const ogl::Simbolo evento(fonte.substr(inicioToken, posicao.deslocamento - inicioToken));
        if (std::find(ogl::ALFABETO_EVENTOS.begin(), ogl::ALFABETO_EVENTOS.end(), evento) ==
            ogl::ALFABETO_EVENTOS.end()) {
            throw EventoForaDoAlfabeto{evento, inicio};
        }
        cadeia.push_back(evento);
    }
    return cadeia;
}

std::string formatarErroCadeia(const EventoForaDoAlfabeto& erro, std::string_view fonte) {
    const auto deslocamento = std::min(erro.posicao.deslocamento, fonte.size());
    std::size_t inicio = 0;
    for (std::size_t i = 0; i < deslocamento; ++i) {
        if (fonte[i] == '\r') {
            inicio = i + 1;
            if (i + 1 < deslocamento && fonte[i + 1] == '\n') {
                ++i;
                inicio = i + 1;
            }
        } else if (fonte[i] == '\n') {
            inicio = i + 1;
        }
    }
    auto fim = fonte.find_first_of("\r\n", deslocamento);
    if (fim == std::string_view::npos) fim = fonte.size();

    std::ostringstream saida;
    saida << "aviso: evento '" << erro.evento << "' fora do alfabeto de eventos\nlinha "
          << erro.posicao.linha << ", coluna " << erro.posicao.coluna << "\n\n"
          << fonte.substr(inicio, fim - inicio) << '\n';
    for (std::size_t i = inicio; i < deslocamento; ++i) {
        saida << (fonte[i] == '\t' ? '\t' : ' ');
    }
    saida << '^';
    return saida.str();
}

int executarReconhecimento(const std::string& textoPadrao, std::istream& entradaEventos) {
    std::string textoCadeia;
    try {
        const auto arvore = ogl::analisarPadrao(textoPadrao);
        const auto afn = ogl::thompson::construir(arvore);
        const auto afd = ogl::determinizar(afn);
        const auto minimo = ogl::minimizar(afd.automato);
        std::cout << "Padrao: " << textoPadrao << '\n'
                  << "AFN: " << afn.quantidadeEstados() << " estados, "
                  << afn.quantidadeTransicoes() << " transicoes, "
                  << contarTransicoesVazias(afn) << " transicoes epsilon\n"
                  << "AFD: " << afd.automato.quantidadeEstados() << " estados\n"
                  << "AFD minimo: " << minimo.automato.quantidadeEstados() << " estados\n";
        textoCadeia = lerTexto(entradaEventos);
        const auto cadeia = analisarCadeia(textoCadeia);
        const bool aceitaAFN = afn.aceita(cadeia);
        const bool aceitaAFD = afd.automato.aceita(cadeia);
        const bool aceitaMinimo = minimo.automato.aceita(cadeia);
        if (aceitaAFN != aceitaAFD || aceitaAFD != aceitaMinimo) {
            std::cerr << "Erro interno: os reconhecedores integrados divergiram.\n";
            return 2;
        }

        std::cout << "Cadeia: ";
        if (cadeia.empty()) std::cout << "epsilon";
        else {
            for (std::size_t i = 0; i < cadeia.size(); ++i) {
                if (i > 0) std::cout << ' ';
                std::cout << cadeia[i];
            }
        }
        std::cout << '\n' << (aceitaMinimo ? "ACEITA\n" : "REJEITADA\n");
        return 0;
    } catch (const ogl::ErroDePadrao& erro) {
        std::cerr << ogl::formatarErroPadrao(erro, textoPadrao) << '\n';
        return 1;
    } catch (const EventoForaDoAlfabeto& erro) {
        std::cerr << formatarErroCadeia(erro, textoCadeia) << '\n';
        return 1;
    }
}

bool pertenceAoPadraoCanonico(const ogl::Cadeia& cadeia) {
    return !cadeia.empty() && cadeia.back() == "c" &&
        std::all_of(cadeia.begin(), cadeia.end() - 1, [](const ogl::Simbolo& simbolo) {
            return simbolo == "a" || simbolo == "b";
        });
}

void executarEstudo() {
    const ogl::Alfabeto alfabeto{"a", "b", "c"};
    const auto afn = ogl::thompson::construir(construirCanonica(), alfabeto);
    const auto determinizado = ogl::determinizar(afn);
    const auto minimizado = ogl::minimizar(determinizado.automato);

    std::vector<ogl::Cadeia> cadeias;
    ogl::Cadeia prefixo;
    enumerarCadeias(alfabeto, prefixo, 4, cadeias);
    std::size_t aceitas = 0, divergencias = 0;
    for (const auto& cadeia : cadeias) {
        const bool esperado = pertenceAoPadraoCanonico(cadeia);
        const bool aceitaAFN = afn.aceita(cadeia);
        const bool aceitaAFD = determinizado.automato.aceita(cadeia);
        const bool aceitaMinimo = minimizado.automato.aceita(cadeia);
        if (esperado) ++aceitas;
        if (aceitaAFN != esperado || aceitaAFD != esperado || aceitaMinimo != esperado) ++divergencias;
    }

    std::cout << "Modulo 4 e inicio do modulo 5: (a|b)*c\n"
              << "Thompson: " << afn.quantidadeEstados() << " estados, "
              << afn.quantidadeTransicoes() << " transicoes, "
              << contarTransicoesVazias(afn) << " transicoes epsilon\n"
              << "AFD por subconjuntos: " << determinizado.automato.quantidadeEstados()
              << " estados completos\n"
              << "Minimizacao: " << minimizado.estadosAntes << " estados antes, "
              << minimizado.automato.quantidadeEstados() << " depois\n"
              << "Comparacao: " << cadeias.size() << " cadeias, " << aceitas
              << " aceitas, " << divergencias << " divergencias\n"
              << "Crescimento para o n-esimo simbolo do fim ser a (alfabeto {a,b}):\n"
              << "n | AFN | AFD | minimo\n";
    for (std::size_t n = 1; n <= 6; ++n) {
        const auto crescimento = ogl::thompson::construir(construirCrescimento(n), {"a", "b"});
        const auto afd = ogl::determinizar(crescimento);
        const auto minimo = ogl::minimizar(afd.automato);
        std::cout << n << " | " << crescimento.quantidadeEstados() << " | "
                  << afd.automato.quantidadeEstados() << " | "
                  << minimo.automato.quantidadeEstados() << '\n';
    }
}

// AFD manual do modulo 3: exatamente solo_seco, temperatura_alta, temperatura_alta.
ogl::AFD construirAFDManual() {
    std::vector<ogl::ConjuntoEstados> tabela(5, ogl::ConjuntoEstados(6, 4));
    tabela[0][0] = 1;
    tabela[1][1] = 2;
    tabela[2][1] = 3;
    return {ogl::ALFABETO_EVENTOS, tabela, 0, {false, false, false, true, false}};
}

ogl::Cadeia lerEventos(std::istream& entrada) {
    ogl::Cadeia cadeia;
    std::string evento;
    while (entrada >> evento) cadeia.push_back(evento);
    if (entrada.bad() || (entrada.fail() && !entrada.eof())) {
        throw std::runtime_error("Falha na leitura dos eventos.");
    }
    return cadeia;
}

void mostrarConjunto(const ogl::ConjuntoEstados& estados) {
    std::cout << '{';
    for (std::size_t i = 0; i < estados.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << 'q' << estados[i];
    }
    std::cout << '}';
}

void executarThompson(const ogl::Cadeia& cadeia) {
    const auto afn = construirIrrigador();
    std::cout << "Padrao demonstrado: solo_seco,(temperatura_alta|chuva)*,reservatorio_baixo\n"
              << "AFN: " << afn.quantidadeEstados() << " estados, "
              << afn.quantidadeTransicoes() << " transicoes\n";
    const auto resultado = afn.simular(cadeia);
    for (std::size_t i = 0; i < resultado.passos.size(); ++i) {
        const auto& passo = resultado.passos[i];
        if (i == 0) std::cout << "Inicio: ";
        else std::cout << "Apos " << passo.evento << ": ";
        mostrarConjunto(passo.ativos);
        std::cout << '\n';
    }
    std::cout << (resultado.aceitou ? "ACEITA\n" : "REJEITADA\n");
}

void executarAFD(const ogl::Cadeia& cadeia) {
    const auto afd = construirAFDManual();
    const auto resultado = afd.simular(cadeia);
    std::cout << "AFD manual: solo_seco,temperatura_alta,temperatura_alta\n"
              << "Inicio: q" << resultado.passos.front() << '\n';
    for (std::size_t i = 0; i < cadeia.size(); ++i) {
        std::cout << "Apos " << cadeia[i] << ": ";
        const auto estado = resultado.passos[i + 1];
        if (estado == ogl::SEM_ESTADO) std::cout << "fora do alfabeto";
        else if (estado == afd.estadoDeErro()) std::cout << "erro";
        else std::cout << 'q' << estado;
        std::cout << '\n';
    }
    std::cout << (resultado.aceitou ? "ACEITA\n" : "REJEITADA\n");
}

void mostrarUso(std::ostream& saida) {
    saida << "Uso: ogl [thompson | afd] [arquivo_de_eventos | -]\n"
          << "     ogl reconhecer <padrao> [arquivo_de_eventos | -]\n"
          << "     ogl estudo\n"
          << "Sem arquivo, reconhecer le a cadeia da entrada padrao.\n"
          << "Eventos devem ser separados por espacos ou quebras de linha.\n";
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--help") {
            mostrarUso(std::cout);
            return 0;
        }
        const std::string modo = argc >= 2 ? argv[1] : "thompson";
        if (modo == "estudo") {
            if (argc != 2) {
                mostrarUso(std::cerr);
                return 1;
            }
            executarEstudo();
            return 0;
        }
        if (modo == "reconhecer") {
            if (argc < 3 || argc > 4) {
                mostrarUso(std::cerr);
                return 1;
            }
            if (argc == 4 && std::string(argv[3]) != "-") {
                std::ifstream entrada(argv[3], std::ios::binary);
                if (!entrada) throw std::runtime_error("Nao foi possivel abrir " + std::string(argv[3]));
                return executarReconhecimento(argv[2], entrada);
            }
            return executarReconhecimento(argv[2], std::cin);
        }
        if (argc > 3 || (modo != "thompson" && modo != "afd")) {
            mostrarUso(std::cerr);
            return 1;
        }
        ogl::Cadeia cadeia;
        if (argc == 3) {
            const std::string caminho = argv[2];
            if (caminho == "-") cadeia = lerEventos(std::cin);
            else {
                std::ifstream entrada(caminho);
                if (!entrada) throw std::runtime_error("Nao foi possivel abrir " + caminho);
                cadeia = lerEventos(entrada);
            }
        } else if (modo == "afd") {
            cadeia = {"solo_seco", "temperatura_alta", "temperatura_alta"};
        } else {
            cadeia = {"solo_seco", "temperatura_alta", "chuva", "reservatorio_baixo"};
        }
        if (modo == "afd") executarAFD(cadeia);
        else executarThompson(cadeia);
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "Erro: " << erro.what() << '\n';
        return 1;
    }
}
