#ifndef CONFIG_MENU_HPP
#define CONFIG_MENU_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <gui/containers/FooterButton.hpp>

using namespace touchgfx;

/**
 * Menu de configuracao (overlay full-screen): titulo e tres botoes
 * (Rede/WiFi, Broker MQTT, Arquivo) + Voltar. Notifica via actionCallback.
 */
class ConfigMenu : public Container
{
public:
    enum MenuAction { MENU_NETWORK = 0, MENU_MQTT, MENU_FILE, MENU_BACK };

    ConfigMenu();
    virtual ~ConfigMenu() {}

    void setup(int16_t screenW, int16_t screenH);
    void setActionCallback(GenericCallback<uint8_t>& cb) { actionCallback = &cb; }

private:
    Box background;
    TextArea titleText;

    FooterButton btnNetwork;
    FooterButton btnMqtt;
    FooterButton btnFile;
    FooterButton btnBack;

    Callback<ConfigMenu, uint8_t> btnCallback;
    void onButton(uint8_t id);

    GenericCallback<uint8_t>* actionCallback;
};

#endif // CONFIG_MENU_HPP
