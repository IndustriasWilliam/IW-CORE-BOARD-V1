#ifndef SPINNER_HPP
#define SPINNER_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextArea.hpp>

using namespace touchgfx;

/**
 * Overlay full-screen com um spinner animado (pontos girando) e uma mensagem.
 * Escurece o fundo e bloqueia toques (consome o clique) enquanto visivel.
 * Chame tick() a cada frame (a partir do handleTickEvent da View) para animar.
 */
class Spinner : public Container
{
public:
    Spinner();
    virtual ~Spinner() {}

    void setup(int16_t screenW, int16_t screenH);
    void setMessage(TypedText msg);
    void tick();

    virtual void handleClickEvent(const ClickEvent& event) { (void)event; } // bloqueia toques

private:
    static const uint8_t NUM_DOTS = 12;

    Box dim;          // fundo escurecido
    Box card;         // cartao central
    Box dots[NUM_DOTS];
    TextArea message;

    uint8_t head;     // ponto "cabeca" (mais brilhante)
    uint8_t frameDiv; // divisor para desacelerar a animacao

    colortype dotColor(uint8_t distance) const;
};

#endif // SPINNER_HPP
