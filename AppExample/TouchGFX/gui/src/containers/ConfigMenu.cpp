#include <gui/containers/ConfigMenu.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>

ConfigMenu::ConfigMenu()
    : btnCallback(this, &ConfigMenu::onButton), actionCallback(0)
{
}

void ConfigMenu::setup(int16_t screenW, int16_t screenH)
{
    setWidth(screenW);
    setHeight(screenH);

    background.setPosition(0, 0, screenW, screenH);
    background.setColor(touchgfx::Color::getColorFromRGB(0x0E, 0x11, 0x16));
    add(background);

    titleText.setPosition(12, 10, screenW - 24, 26);
    titleText.setColor(touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0));
    titleText.setTypedText(TypedText(T_CFG_MENU_TITLE));
    add(titleText);

    const int16_t bw = 280;
    const int16_t bh = 40;
    const int16_t bx = (screenW - bw) / 2;
    int16_t by = 56;

    btnNetwork.setup(MENU_NETWORK, TypedText(T_CFG_BTN_NET), bw, bh);
    btnNetwork.setXY(bx, by);
    btnNetwork.setAction(btnCallback);
    add(btnNetwork);
    by += bh + 10;

    btnMqtt.setup(MENU_MQTT, TypedText(T_CFG_BTN_MQTT), bw, bh);
    btnMqtt.setXY(bx, by);
    btnMqtt.setAction(btnCallback);
    add(btnMqtt);
    by += bh + 10;

    btnFile.setup(MENU_FILE, TypedText(T_CFG_BTN_FILE), bw, bh);
    btnFile.setXY(bx, by);
    btnFile.setAction(btnCallback);
    add(btnFile);

    btnBack.setup(MENU_BACK, TypedText(T_BTN_BACK), 64, 22);
    btnBack.setXY(screenW - 12 - 64, 10);
    btnBack.setAction(btnCallback);
    add(btnBack);
}

void ConfigMenu::onButton(uint8_t id)
{
    if (actionCallback && actionCallback->isValid())
    {
        actionCallback->execute(id);
    }
}
