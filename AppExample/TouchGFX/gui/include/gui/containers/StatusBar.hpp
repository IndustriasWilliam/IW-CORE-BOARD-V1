#ifndef STATUS_BAR_HPP
#define STATUS_BAR_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>

using namespace touchgfx;

/**
 * Barra de status superior (480 x 28): titulo a esquerda; relogio, indicador de
 * wifi e bateria (com %) a direita.
 *
 * Os indicadores de wifi e bateria sao desenhados com primitivas Box (sem
 * depender de bitmaps), evitando que a regeracao do TouchGFX Designer apague
 * referencias a imagens.
 */
class StatusBar : public Container
{
public:
    StatusBar();
    virtual ~StatusBar() {}

    void setTitle(const Unicode::UnicodeChar* title);
    void setClock(const Unicode::UnicodeChar* clock);
    void setWifiConnected(bool connected);
    void setBatteryLevel(uint8_t percent);

private:
    static const uint16_t BAR_W = 480;
    static const uint16_t BAR_H = 28;

    Box background;

    TextAreaWithOneWildcard titleText;
    Unicode::UnicodeChar titleBuffer[28];

    TextAreaWithOneWildcard clockText;
    Unicode::UnicodeChar clockBuffer[8];

    // Indicador de wifi: 3 barras crescentes
    Box wifiBars[3];

    // Indicador de bateria: corpo (borda + interior), terminal e preenchimento
    Box battBody;
    Box battInner;
    Box battFill;
    Box battNub;

    TextAreaWithOneWildcard batteryText;
    Unicode::UnicodeChar batteryBuffer[6];

    static const int16_t BATT_X = BAR_W - 86; // origem do icone de bateria
    static const int16_t BATT_Y = 8;
    static const int16_t BATT_W = 22;
    static const int16_t BATT_H = 12;
};

#endif // STATUS_BAR_HPP
