#include <gui/containers/Spinner.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>
#include <math.h>

Spinner::Spinner()
    : head(0), frameDiv(0)
{
    setTouchable(true); // consome toques enquanto visivel

    dim.setColor(touchgfx::Color::getColorFromRGB(0x0E, 0x11, 0x16));
    dim.setAlpha(170);
    add(dim);

    card.setColor(touchgfx::Color::getColorFromRGB(0x16, 0x1B, 0x22));
    add(card);

    for (uint8_t i = 0; i < NUM_DOTS; i++)
    {
        dots[i].setColor(dotColor(6));
        add(dots[i]);
    }

    message.setColor(touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0));
    add(message);
}

colortype Spinner::dotColor(uint8_t distance) const
{
    // distancia 0 = cabeca (mais brilhante); aumenta -> mais escuro
    switch (distance)
    {
    case 0:  return touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0);
    case 1:  return touchgfx::Color::getColorFromRGB(0xB8, 0xC0, 0xCC);
    case 2:  return touchgfx::Color::getColorFromRGB(0x8A, 0x93, 0xA0);
    case 3:  return touchgfx::Color::getColorFromRGB(0x5F, 0x68, 0x74);
    default: return touchgfx::Color::getColorFromRGB(0x39, 0x41, 0x4B);
    }
}

void Spinner::setup(int16_t screenW, int16_t screenH)
{
    setWidth(screenW);
    setHeight(screenH);

    dim.setPosition(0, 0, screenW, screenH);

    const int16_t cardW = 240;
    const int16_t cardH = 120;
    const int16_t cardX = (screenW - cardW) / 2;
    const int16_t cardY = (screenH - cardH) / 2;
    card.setPosition(cardX, cardY, cardW, cardH);

    // pontos em circulo, centrados na parte superior do cartao
    const int16_t cx = cardX + cardW / 2;
    const int16_t cy = cardY + 44;
    const float radius = 26.0f;
    const int16_t dotSize = 8;

    for (uint8_t i = 0; i < NUM_DOTS; i++)
    {
        float a = (2.0f * 3.14159265f * i) / NUM_DOTS - 1.5707963f; // comeca no topo
        int16_t dx = cx + (int16_t)(radius * cosf(a)) - dotSize / 2;
        int16_t dy = cy + (int16_t)(radius * sinf(a)) - dotSize / 2;
        dots[i].setPosition(dx, dy, dotSize, dotSize);
    }

    message.setPosition(cardX, cardY + 84, cardW, 20);
    message.setTypedText(TypedText(T_REPORT_BUSY));
}

void Spinner::setMessage(TypedText msg)
{
    message.setTypedText(msg);
    message.invalidate();
}

void Spinner::tick()
{
    // desacelera: avanca a cabeca a cada 4 frames
    if (++frameDiv < 4)
    {
        return;
    }
    frameDiv = 0;
    head = (uint8_t)((head + 1) % NUM_DOTS);

    for (uint8_t i = 0; i < NUM_DOTS; i++)
    {
        uint8_t dist = (uint8_t)((head + NUM_DOTS - i) % NUM_DOTS);
        dots[i].setColor(dotColor(dist));
        dots[i].invalidate();
    }
}
