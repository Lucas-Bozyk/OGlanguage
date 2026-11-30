#include "determinizacao.h"
#include "minimizacao.h"
#include "parser.h"
#include "test_utils.h"
#include "thompson.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace ogl;

namespace {

Cadeia lerCadeia(const std::string& texto) {
    if (texto == "<vazia>") return {};
    Cadeia cadeia;
    std::istringstream entrada(texto);
    Simbolo simbolo;
    while (entrada >> simbolo) cadeia.push_back(simbolo);
    return cadeia;
}

} // namespace

int main() {
    return teste::executar([] {
        std::ifstream arquivo("tests/casos_manuais.tsv");
        if (!arquivo) throw std::runtime_error("Não foi possível abrir tests/casos_manuais.tsv.");

        std::string linha;
        std::size_t numeroLinha = 0;
        std::size_t casos = 0;
        while (std::getline(arquivo, linha)) {
            ++numeroLinha;
            if (linha.empty() || linha.front() == '#') continue;
            const auto primeira = linha.find('\t');
            const auto segunda = primeira == std::string::npos ? primeira : linha.find('\t', primeira + 1);
            const auto terceira = segunda == std::string::npos ? segunda : linha.find('\t', segunda + 1);
            if (primeira == std::string::npos || segunda == std::string::npos ||
                terceira == std::string::npos) {
                throw std::runtime_error("Caso manual malformado na linha " + std::to_string(numeroLinha));
            }
            const auto padrao = linha.substr(0, primeira);
            const auto textoCadeia = linha.substr(primeira + 1, segunda - primeira - 1);
            const auto esperado = linha.substr(segunda + 1, terceira - segunda - 1);
            const bool respostaEsperada = esperado == "ACEITA";
            if (!respostaEsperada && esperado != "REJEITADA") {
                throw std::runtime_error("Veredito manual inválido na linha " + std::to_string(numeroLinha));
            }

            const auto arvore = analisarPadrao(padrao);
            const auto afn = thompson::construir(arvore);
            const auto afd = determinizar(afn);
            const auto minimo = minimizar(afd.automato);
            const auto cadeia = lerCadeia(textoCadeia);
            EXIGIR(afn.aceita(cadeia) == respostaEsperada);
            EXIGIR(afd.automato.aceita(cadeia) == respostaEsperada);
            EXIGIR(minimo.automato.aceita(cadeia) == respostaEsperada);
            ++casos;
        }
        EXIGIR(casos == 18);
    });
}
