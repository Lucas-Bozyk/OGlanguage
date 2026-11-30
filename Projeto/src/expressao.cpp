#include "expressao.h"

namespace ogl {

bool Expressao::operator==(const Expressao& outra) const {
    if (tipo_ != outra.tipo_ || valor_ != outra.valor_) return false;
    switch (tipo_) {
        case TipoExpressao::Simbolo:
        case TipoExpressao::Epsilon:
            return true;
        case TipoExpressao::Concatenacao:
        case TipoExpressao::Alternancia:
            return esquerda() == outra.esquerda() && direita() == outra.direita();
        case TipoExpressao::Estrela:
            return esquerda() == outra.esquerda();
    }
    return false;
}

std::string formaPrefixa(const Expressao& expressao) {
    switch (expressao.tipo()) {
        case TipoExpressao::Simbolo:
            return "(simbolo " + expressao.valor() + ")";
        case TipoExpressao::Epsilon:
            return "(epsilon)";
        case TipoExpressao::Concatenacao:
            return "(concat " + formaPrefixa(expressao.esquerda()) + " " +
                   formaPrefixa(expressao.direita()) + ")";
        case TipoExpressao::Alternancia:
            return "(alt " + formaPrefixa(expressao.esquerda()) + " " +
                   formaPrefixa(expressao.direita()) + ")";
        case TipoExpressao::Estrela:
            return "(estrela " + formaPrefixa(expressao.esquerda()) + ")";
    }
    return "(no-invalido)";
}

} // namespace ogl
