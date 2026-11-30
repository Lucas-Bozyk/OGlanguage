#pragma once

#include "expressao.h"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

namespace ogl {

struct PosicaoFonte {
    std::size_t deslocamento = 0; // Offset em bytes, iniciado em zero.
    std::size_t linha = 1;
    std::size_t coluna = 1;
};

class ErroDePadrao final : public std::runtime_error {
public:
    ErroDePadrao(std::string mensagem, PosicaoFonte posicao);
    const PosicaoFonte& posicao() const noexcept;

private:
    PosicaoFonte posicao_;
};

Expressao analisarPadrao(std::string_view fonte,
                         const Alfabeto& alfabeto = ALFABETO_EVENTOS);

// Formata o primeiro erro com linha, coluna e trecho marcado com ^.
std::string formatarErroPadrao(const ErroDePadrao& erro, std::string_view fonte);

} // namespace ogl
