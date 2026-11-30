#include "parser.h"
#include "test_utils.h"

#include <string>
#include <vector>

using namespace ogl;

namespace {

void exigirErro(const std::string& fonte, const std::string& trecho,
                std::size_t linha, std::size_t coluna) {
    try {
        (void)analisarPadrao(fonte);
        throw std::runtime_error("O parser aceitou um padrao malformado.");
    } catch (const ErroDePadrao& erro) {
        EXIGIR(std::string(erro.what()).find(trecho) != std::string::npos);
        EXIGIR(erro.posicao().linha == linha);
        EXIGIR(erro.posicao().coluna == coluna);
        const auto diagnostico = formatarErroPadrao(erro, fonte);
        EXIGIR(diagnostico.find("linha " + std::to_string(linha) + ", coluna " +
                                std::to_string(coluna)) != std::string::npos);
        EXIGIR(diagnostico.find('^') != std::string::npos);
    }
}

} // namespace

int main() {
    return teste::executar([] {
        const Alfabeto letras{"a", "b", "c"};
        EXIGIR(formaPrefixa(analisarPadrao("a,b|c", letras)) ==
               "(alt (concat (simbolo a) (simbolo b)) (simbolo c))");
        EXIGIR(formaPrefixa(analisarPadrao("a,b,c", letras)) ==
               "(concat (concat (simbolo a) (simbolo b)) (simbolo c))");
        EXIGIR(formaPrefixa(analisarPadrao("a|b|c", letras)) ==
               "(alt (alt (simbolo a) (simbolo b)) (simbolo c))");

        const auto mais = analisarPadrao("chuva+");
        const auto formaReduzida = analisarPadrao("chuva,chuva*");
        EXIGIR(mais == formaReduzida);
        EXIGIR(formaPrefixa(mais) ==
               "(concat (simbolo chuva) (estrela (simbolo chuva)))");
        EXIGIR(analisarPadrao("reservatorio_baixo?") ==
               Expressao::opcional(Expressao::simbolo("reservatorio_baixo")));

        const auto comentario = analisarPadrao("chuva // comentário até a quebra\r\n, solo_seco");
        EXIGIR(comentario == Expressao::concatenar(Expressao::simbolo("chuva"),
                                                   Expressao::simbolo("solo_seco")));
        EXIGIR(analisarPadrao("\"chuva\"") == Expressao::simbolo("chuva"));

        exigirErro("(chuva", "esperado ')' antes do fim", 1, 7);
        exigirErro("*chuva", "operador '*' sem operando", 1, 1);
        exigirErro("chuva|", "esperado padrão após '|'", 1, 7);
        exigirErro("chuva,,reservatorio_baixo", "esperado símbolo após ','", 1, 7);
        exigirErro("()", "grupo vazio não permitido", 1, 2);
        exigirErro("chuva**", "operador pós-fixo repetido", 1, 7);
        exigirErro("geada", "fora do alfabeto", 1, 1);
        exigirErro("// comentário\nchuva|", "esperado padrão após '|'", 2, 7);
        exigirErro("chuva #", "caractere inesperado", 1, 7);
        exigirErro("\"chuva", "literal sem aspas finais", 1, 7);
        exigirErro("", "padrão vazio", 1, 1);
        exigirErro("// comentário\rchuva|", "esperado padrão após '|'", 2, 7);
    });
}
