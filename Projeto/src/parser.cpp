#include "parser.h"

#include <algorithm>
#include <sstream>
#include <utility>
#include <vector>

namespace ogl {
namespace {

enum class TipoToken {
    Identificador, Literal, AbreParenteses, FechaParenteses, Alternancia,
    Concatenacao, Estrela, Mais, Opcional, Fim
};

struct Token {
    TipoToken tipo;
    std::string texto;
    PosicaoFonte posicao;
};

bool letraAscii(char caractere) {
    return (caractere >= 'a' && caractere <= 'z') ||
           (caractere >= 'A' && caractere <= 'Z');
}

bool digitoAscii(char caractere) { return caractere >= '0' && caractere <= '9'; }

bool espacoAscii(char caractere) {
    return caractere == ' ' || caractere == '\t' || caractere == '\n' ||
           caractere == '\r' || caractere == '\f' || caractere == '\v';
}

class Lexer {
public:
    explicit Lexer(std::string_view fonte) : fonte_(fonte) {}

    Token proximo() {
        ignorarTrivia();
        const PosicaoFonte inicio = posicao_;
        if (fim()) return {TipoToken::Fim, {}, inicio};

        const char atual = fonte_[posicao_.deslocamento];
        if (letraAscii(atual)) {
            const std::size_t inicioTexto = posicao_.deslocamento;
            avancar();
            while (!fim()) {
                const char caractere = fonte_[posicao_.deslocamento];
                if (!letraAscii(caractere) && !digitoAscii(caractere) && caractere != '_') break;
                avancar();
            }
            return {TipoToken::Identificador,
                    std::string(fonte_.substr(inicioTexto, posicao_.deslocamento - inicioTexto)), inicio};
        }
        if (atual == '"') return lerLiteral(inicio);

        avancar();
        switch (atual) {
            case '(': return {TipoToken::AbreParenteses, "(", inicio};
            case ')': return {TipoToken::FechaParenteses, ")", inicio};
            case '|': return {TipoToken::Alternancia, "|", inicio};
            case ',': return {TipoToken::Concatenacao, ",", inicio};
            case '*': return {TipoToken::Estrela, "*", inicio};
            case '+': return {TipoToken::Mais, "+", inicio};
            case '?': return {TipoToken::Opcional, "?", inicio};
            default:
                throw ErroDePadrao("caractere inesperado '" + std::string(1, atual) + "'", inicio);
        }
    }

private:
    bool fim() const noexcept { return posicao_.deslocamento >= fonte_.size(); }

    void avancar() {
        if (fim()) return;
        const char caractere = fonte_[posicao_.deslocamento++];
        if (caractere == '\r') {
            if (!fim() && fonte_[posicao_.deslocamento] == '\n') ++posicao_.deslocamento;
            ++posicao_.linha;
            posicao_.coluna = 1;
        } else if (caractere == '\n') {
            ++posicao_.linha;
            posicao_.coluna = 1;
        } else {
            ++posicao_.coluna;
        }
    }

    void ignorarTrivia() {
        while (!fim()) {
            const char caractere = fonte_[posicao_.deslocamento];
            if (espacoAscii(caractere)) {
                avancar();
            } else if (caractere == '/' && posicao_.deslocamento + 1 < fonte_.size() &&
                       fonte_[posicao_.deslocamento + 1] == '/') {
                while (!fim() && fonte_[posicao_.deslocamento] != '\n' &&
                       fonte_[posicao_.deslocamento] != '\r') avancar();
            } else {
                break;
            }
        }
    }

    Token lerLiteral(PosicaoFonte inicio) {
        avancar(); // Aspas de abertura.
        const std::size_t inicioTexto = posicao_.deslocamento;
        while (!fim() && fonte_[posicao_.deslocamento] != '"' &&
               fonte_[posicao_.deslocamento] != '\n' && fonte_[posicao_.deslocamento] != '\r') {
            avancar();
        }
        if (fim() || fonte_[posicao_.deslocamento] != '"') {
            throw ErroDePadrao("literal sem aspas finais", posicao_);
        }
        const std::string texto(fonte_.substr(inicioTexto, posicao_.deslocamento - inicioTexto));
        avancar();
        if (texto.empty()) throw ErroDePadrao("símbolo literal vazio", inicio);
        return {TipoToken::Literal, texto, inicio};
    }

    std::string_view fonte_;
    PosicaoFonte posicao_;
};

bool ehPosfixo(TipoToken tipo) {
    return tipo == TipoToken::Estrela || tipo == TipoToken::Mais || tipo == TipoToken::Opcional;
}

std::size_t inicioDaLinha(std::string_view fonte, std::size_t deslocamento) {
    std::size_t inicio = 0;
    const std::size_t limite = std::min(deslocamento, fonte.size());
    for (std::size_t i = 0; i < limite; ++i) {
        if (fonte[i] == '\r') {
            inicio = i + 1;
            if (i + 1 < limite && fonte[i + 1] == '\n') {
                ++i;
                inicio = i + 1;
            }
        } else if (fonte[i] == '\n') {
            inicio = i + 1;
        }
    }
    return inicio;
}

class Parser {
public:
    Parser(std::string_view fonte, const Alfabeto& alfabeto)
        : fonte_(fonte), lexer_(fonte), alfabeto_(alfabeto), atual_(lexer_.proximo()) {}

    Expressao analisar() {
        if (atual_.tipo == TipoToken::Fim) throw ErroDePadrao("padrão vazio", atual_.posicao);
        auto expressao = analisarAlternacao();
        if (atual_.tipo != TipoToken::Fim) {
            if (ehPosfixo(atual_.tipo)) {
                throw ErroDePadrao("operador pós-fixo repetido", atual_.posicao);
            }
            throw ErroDePadrao("token inesperado '" + atual_.texto + "' após o padrão", atual_.posicao);
        }
        return expressao;
    }

private:
    void avancar() { atual_ = lexer_.proximo(); }

    Expressao analisarAlternacao() {
        auto resultado = analisarConcatenacao();
        while (atual_.tipo == TipoToken::Alternancia) {
            avancar();
            if (atual_.tipo == TipoToken::Fim) {
                throw ErroDePadrao("esperado padrão após '|'", atual_.posicao);
            }
            if (atual_.tipo == TipoToken::FechaParenteses ||
                atual_.tipo == TipoToken::Concatenacao || atual_.tipo == TipoToken::Alternancia) {
                throw ErroDePadrao("esperado padrão após '|'", atual_.posicao);
            }
            resultado = Expressao::alternar(std::move(resultado), analisarConcatenacao());
        }
        return resultado;
    }

    Expressao analisarConcatenacao() {
        auto resultado = analisarPosfixa();
        while (atual_.tipo == TipoToken::Concatenacao) {
            avancar();
            if (atual_.tipo == TipoToken::Fim || atual_.tipo == TipoToken::FechaParenteses ||
                atual_.tipo == TipoToken::Concatenacao || atual_.tipo == TipoToken::Alternancia) {
                throw ErroDePadrao("esperado símbolo após ','", atual_.posicao);
            }
            resultado = Expressao::concatenar(std::move(resultado), analisarPosfixa());
        }
        return resultado;
    }

    Expressao analisarPosfixa() {
        auto resultado = analisarPrimaria();
        if (atual_.tipo == TipoToken::Estrela) {
            avancar();
            resultado = Expressao::estrela(std::move(resultado));
        } else if (atual_.tipo == TipoToken::Mais) {
            avancar();
            resultado = Expressao::mais(std::move(resultado));
        } else if (atual_.tipo == TipoToken::Opcional) {
            avancar();
            resultado = Expressao::opcional(std::move(resultado));
        }
        if (ehPosfixo(atual_.tipo)) {
            throw ErroDePadrao("operador pós-fixo repetido", atual_.posicao);
        }
        return resultado;
    }

    Expressao analisarPrimaria() {
        if (atual_.tipo == TipoToken::Identificador || atual_.tipo == TipoToken::Literal) {
            const Token simbolo = atual_;
            if (std::find(alfabeto_.begin(), alfabeto_.end(), simbolo.texto) == alfabeto_.end()) {
                throw ErroDePadrao("evento '" + simbolo.texto + "' fora do alfabeto", simbolo.posicao);
            }
            avancar();
            return Expressao::simbolo(simbolo.texto);
        }
        if (atual_.tipo == TipoToken::AbreParenteses) {
            avancar();
            if (atual_.tipo == TipoToken::FechaParenteses) {
                throw ErroDePadrao("grupo vazio não permitido", atual_.posicao);
            }
            if (atual_.tipo == TipoToken::Fim) {
                throw ErroDePadrao("esperado padrão antes de ')'", atual_.posicao);
            }
            auto interior = analisarAlternacao();
            if (atual_.tipo != TipoToken::FechaParenteses) {
                throw ErroDePadrao("esperado ')' antes do fim", atual_.posicao);
            }
            avancar();
            return interior;
        }
        if (ehPosfixo(atual_.tipo)) {
            throw ErroDePadrao("operador '" + atual_.texto + "' sem operando", atual_.posicao);
        }
        if (atual_.tipo == TipoToken::Alternancia) {
            throw ErroDePadrao("operador '|' sem operando à esquerda", atual_.posicao);
        }
        if (atual_.tipo == TipoToken::Concatenacao) {
            throw ErroDePadrao("operador ',' sem símbolo à esquerda", atual_.posicao);
        }
        throw ErroDePadrao("esperado símbolo ou '('", atual_.posicao);
    }

    std::string_view fonte_;
    Lexer lexer_;
    const Alfabeto& alfabeto_;
    Token atual_;
};

} // namespace

ErroDePadrao::ErroDePadrao(std::string mensagem, PosicaoFonte posicao)
    : std::runtime_error(std::move(mensagem)), posicao_(posicao) {}

const PosicaoFonte& ErroDePadrao::posicao() const noexcept { return posicao_; }

Expressao analisarPadrao(std::string_view fonte, const Alfabeto& alfabeto) {
    validarAlfabeto(alfabeto);
    return Parser(fonte, alfabeto).analisar();
}

std::string formatarErroPadrao(const ErroDePadrao& erro, std::string_view fonte) {
    const auto& posicao = erro.posicao();
    const std::size_t deslocamento = std::min(posicao.deslocamento, fonte.size());
    const std::size_t primeiro = inicioDaLinha(fonte, deslocamento);
    std::size_t fimLinha = fonte.find_first_of("\r\n", deslocamento);
    if (fimLinha == std::string_view::npos) fimLinha = fonte.size();

    std::ostringstream saida;
    saida << "erro: " << erro.what() << "\nlinha " << posicao.linha
          << ", coluna " << posicao.coluna << "\n\n";
    if (primeiro <= fimLinha) {
        const auto linha = fonte.substr(primeiro, fimLinha - primeiro);
        saida << linha << '\n';
        for (std::size_t i = primeiro; i < deslocamento; ++i) {
            saida << (fonte[i] == '\t' ? '\t' : ' ');
        }
        saida << '^';
    } else {
        saida << '^';
    }
    return saida.str();
}

} // namespace ogl
