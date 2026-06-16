#include <gui/containers/StatusBar.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>

StatusBar::StatusBar()
{
    setWidth(BAR_W);
    setHeight(BAR_H);

    background.setPosition(0, 0, BAR_W, BAR_H);
    background.setColor(touchgfx::Color::getColorFromRGB(0x16, 0x1B, 0x22));
    add(background);

    // ---- Titulo (texto estatico) ----
    titleText.setPosition(12, 4, 240, BAR_H - 4);
    titleText.setColor(touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0));
    titleText.setTypedText(TypedText(T_STATUSBAR_TITLE));
    titleText.setWildcard(titleBuffer);
    Unicode::strncpy(titleBuffer, "", 28);
    add(titleText);

    // ---- Bateria: % (texto) ----
    batteryText.setPosition(BAR_W - 60, 4, 56, BAR_H - 4);
    batteryText.setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
    batteryText.setTypedText(TypedText(T_STATUSBAR_BATTERY)); // "<>%"
    batteryText.setWildcard(batteryBuffer);
    Unicode::snprintf(batteryBuffer, 6, "%d", 82);
    add(batteryText);

    // ---- Bateria: desenho com Box ----
    battBody.setPosition(BATT_X, BATT_Y, BATT_W, BATT_H);
    battBody.setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2)); // borda
    add(battBody);

    battInner.setPosition(BATT_X + 1, BATT_Y + 1, BATT_W - 2, BATT_H - 2);
    battInner.setColor(touchgfx::Color::getColorFromRGB(0x16, 0x1B, 0x22)); // vazio
    add(battInner);

    battFill.setPosition(BATT_X + 2, BATT_Y + 2, BATT_W - 4, BATT_H - 4);
    battFill.setColor(touchgfx::Color::getColorFromRGB(0x97, 0xC4, 0x59)); // carga
    add(battFill);

    battNub.setPosition(BATT_X + BATT_W, BATT_Y + 3, 2, BATT_H - 6);
    battNub.setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
    add(battNub);

    // ---- Wifi: 3 barras crescentes ----
    const int16_t wifiX = BATT_X - 26;
    const int16_t wifiBase = BATT_Y + BATT_H; // alinhado a base da bateria
    const colortype on = touchgfx::Color::getColorFromRGB(0x5D, 0xCA, 0xA5);
    for (int i = 0; i < 3; i++)
    {
        int16_t h = 4 + i * 4;
        wifiBars[i].setPosition(wifiX + i * 6, wifiBase - h, 4, h);
        wifiBars[i].setColor(on);
        add(wifiBars[i]);
    }

    // ---- Relogio ----
    clockText.setPosition(wifiX - 50, 4, 44, BAR_H - 4);
    clockText.setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
    clockText.setTypedText(TypedText(T_STATUSBAR_CLOCK)); // "<>"
    clockText.setWildcard(clockBuffer);
    Unicode::strncpy(clockBuffer, "14:32", 8);
    add(clockText);

    setBatteryLevel(82);
    setWifiConnected(true);
}

void StatusBar::setTitle(const Unicode::UnicodeChar* title)
{
    Unicode::strncpy(titleBuffer, title, 28);
    titleText.invalidate();
}

void StatusBar::setClock(const Unicode::UnicodeChar* clock)
{
    Unicode::strncpy(clockBuffer, clock, 8);
    clockText.invalidate();
}

void StatusBar::setWifiConnected(bool connected)
{
    const colortype on  = touchgfx::Color::getColorFromRGB(0x5D, 0xCA, 0xA5);
    const colortype off = touchgfx::Color::getColorFromRGB(0x44, 0x44, 0x41);
    for (int i = 0; i < 3; i++)
    {
        wifiBars[i].setColor(connected ? on : off);
        wifiBars[i].invalidate();
    }
}

void StatusBar::setBatteryLevel(uint8_t percent)
{
    if (percent > 100)
    {
        percent = 100;
    }

    Unicode::snprintf(batteryBuffer, 6, "%d", percent);
    batteryText.invalidate();

    // largura proporcional da carga (area interna util = BATT_W - 4)
    int16_t maxFill = BATT_W - 4;
    int16_t w = static_cast<int16_t>((maxFill * percent) / 100);
    if (w < 1 && percent > 0)
    {
        w = 1;
    }
    battFill.setWidth(w);

    colortype c;
    if (percent >= 50)      { c = touchgfx::Color::getColorFromRGB(0x97, 0xC4, 0x59); }
    else if (percent >= 20) { c = touchgfx::Color::getColorFromRGB(0xEF, 0x9F, 0x27); }
    else                    { c = touchgfx::Color::getColorFromRGB(0xE2, 0x4B, 0x4A); }
    battFill.setColor(c);
    battFill.invalidate();
}
