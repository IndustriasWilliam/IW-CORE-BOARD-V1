#ifndef SENSOR_CARD_HPP
#define SENSOR_CARD_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <gui/common/SensorData.hpp>

using namespace touchgfx;

/**
 * Card de um sensor. Mostra rotulo (ex: "S1") e temperatura formatada. Faixa
 * vertical colorida a esquerda indica normal/aviso/alarme. Selecionavel por
 * toque: alterna o estado e dispara o callback (indice, novo estado).
 */
class SensorCard : public Container
{
public:
    SensorCard();
    virtual ~SensorCard() {}

    void setup(uint8_t index, const Unicode::UnicodeChar* label);
    void setTemperature(int16_t tempDeci);
    void setSelected(bool selected);
    bool isSelected() const { return selected; }

    void setSelectionAction(GenericCallback<uint8_t, bool>& callback)
    {
        selectionAction = &callback;
    }

    virtual void handleClickEvent(const ClickEvent& event);

private:
    static const uint16_t CARD_W = 125;
    static const uint16_t CARD_H = 46;

    uint8_t sensorIndex;
    bool selected;

    Box background;
    Box selectBorder;
    Box rangeStripe;

    TextAreaWithOneWildcard labelText;
    Unicode::UnicodeChar labelBuffer[6];

    TextAreaWithOneWildcard valueText;
    Unicode::UnicodeChar valueBuffer[8];

    GenericCallback<uint8_t, bool>* selectionAction;

    void applyRangeColor(int16_t tempDeci);
};

#endif // SENSOR_CARD_HPP
