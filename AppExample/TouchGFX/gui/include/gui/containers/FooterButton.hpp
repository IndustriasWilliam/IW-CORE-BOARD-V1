#ifndef FOOTER_BUTTON_HPP
#define FOOTER_BUTTON_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextArea.hpp>

using namespace touchgfx;

/**
 * Botao do rodape (tocavel). Mostra um rotulo centralizado e dispara um callback
 * com o id da acao ao ser liberado. Feedback visual no toque (muda a cor de
 * fundo). Sem bitmaps.
 */
class FooterButton : public Container
{
public:
    FooterButton();
    virtual ~FooterButton() {}

    void setup(uint8_t actionId, TypedText label, uint16_t w, uint16_t h);

    /** Realca como botao ativo/selecionado (ex.: aba atual). */
    void setActive(bool active);

    void setAction(GenericCallback<uint8_t>& callback) { action = &callback; }

    virtual void handleClickEvent(const ClickEvent& event);

private:
    uint8_t id;
    bool active;

    Box background;
    TextArea labelText;

    GenericCallback<uint8_t>* action;

    void applyColor(bool pressed);
};

#endif // FOOTER_BUTTON_HPP
