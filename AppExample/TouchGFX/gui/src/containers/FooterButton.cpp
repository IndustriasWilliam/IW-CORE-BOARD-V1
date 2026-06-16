#include <gui/containers/FooterButton.hpp>
#include <touchgfx/Color.hpp>

FooterButton::FooterButton()
    : id(0), active(false), action(0)
{
    setTouchable(true);

    background.setPosition(0, 0, 1, 1);
    background.setColor(touchgfx::Color::getColorFromRGB(0x1F, 0x26, 0x30));
    add(background);

    labelText.setPosition(0, 0, 1, 1);
    labelText.setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
    add(labelText);
}

void FooterButton::setup(uint8_t actionId, TypedText label, uint16_t w, uint16_t h)
{
    id = actionId;
    setWidth(w);
    setHeight(h);

    background.setPosition(0, 0, w, h);

    labelText.setTypedText(label);
    // centralizacao horizontal vem do Alignment="Center" do texto no texts.xml;
    // aqui centralizamos verticalmente assumindo glifo ~16px
    int16_t ty = (static_cast<int16_t>(h) - 16) / 2;
    if (ty < 0) { ty = 0; }
    labelText.setPosition(0, ty, w, 16);

    applyColor(false);
}

void FooterButton::setActive(bool a)
{
    active = a;
    applyColor(false);
}

void FooterButton::applyColor(bool pressed)
{
    colortype bg;
    colortype fg;
    if (pressed)
    {
        bg = touchgfx::Color::getColorFromRGB(0x37, 0x8A, 0xDD);
        fg = touchgfx::Color::getColorFromRGB(0x04, 0x2C, 0x53);
    }
    else if (active)
    {
        bg = touchgfx::Color::getColorFromRGB(0x37, 0x8A, 0xDD);
        fg = touchgfx::Color::getColorFromRGB(0x04, 0x2C, 0x53);
    }
    else
    {
        bg = touchgfx::Color::getColorFromRGB(0x1F, 0x26, 0x30);
        fg = touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2);
    }
    background.setColor(bg);
    labelText.setColor(fg);
    background.invalidate();
    labelText.invalidate();
}

void FooterButton::handleClickEvent(const ClickEvent& event)
{
    if (event.getType() == ClickEvent::PRESSED)
    {
        applyColor(true);
    }
    else if (event.getType() == ClickEvent::RELEASED)
    {
        applyColor(false);
        if (action && action->isValid())
        {
            action->execute(id);
        }
    }
    else if (event.getType() == ClickEvent::CANCEL)
    {
        applyColor(false);
    }
}
