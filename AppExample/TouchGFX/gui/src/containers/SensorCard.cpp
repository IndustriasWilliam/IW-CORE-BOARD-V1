#include <gui/containers/SensorCard.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>

SensorCard::SensorCard()
    : sensorIndex(0), selected(false), selectionAction(0)
{
    setWidth(CARD_W);
    setHeight(CARD_H);
    setTouchable(true); // necessario para o Container receber eventos de clique

    selectBorder.setPosition(0, 0, CARD_W, CARD_H);
    selectBorder.setColor(touchgfx::Color::getColorFromRGB(0x37, 0x8A, 0xDD));
    selectBorder.setVisible(false);
    add(selectBorder);

    background.setPosition(0, 0, CARD_W, CARD_H);
    background.setColor(touchgfx::Color::getColorFromRGB(0x16, 0x1B, 0x22));
    add(background);

    rangeStripe.setPosition(0, 0, 4, CARD_H);
    rangeStripe.setColor(touchgfx::Color::getColorFromRGB(0x1D, 0x9E, 0x75));
    add(rangeStripe);

    labelText.setPosition(10, 4, 100, 16);
    labelText.setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
    labelText.setTypedText(TypedText(T_SENSORCARD_LABEL)); // wildcard <string>
    labelText.setWildcard(labelBuffer);
    Unicode::strncpy(labelBuffer, "S1", 6);
    add(labelText);

    valueText.setPosition(10, 20, 110, 24);
    valueText.setColor(touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0));
    valueText.setTypedText(TypedText(T_SENSORCARD_VALUE)); // wildcard <string>
    valueText.setWildcard(valueBuffer);
    Unicode::snprintf(valueBuffer, 8, "--");
    add(valueText);
}

void SensorCard::setup(uint8_t index, const Unicode::UnicodeChar* label)
{
    sensorIndex = index;
    Unicode::strncpy(labelBuffer, label, 6);
    labelText.invalidate();
}

void SensorCard::setTemperature(int16_t tempDeci)
{
    int16_t whole = tempDeci / 10;
    int16_t frac = tempDeci % 10;
    if (frac < 0) { frac = -frac; }
    Unicode::snprintf(valueBuffer, 8, "%d.%d", whole, frac);
    valueText.invalidate();
    applyRangeColor(tempDeci);
}

void SensorCard::applyRangeColor(int16_t tempDeci)
{
    colortype c;
    switch (iw::classifyTemp(tempDeci))
    {
    case iw::RANGE_ALARM: c = touchgfx::Color::getColorFromRGB(0xE2, 0x4B, 0x4A); break;
    case iw::RANGE_WARN:  c = touchgfx::Color::getColorFromRGB(0xEF, 0x9F, 0x27); break;
    default:              c = touchgfx::Color::getColorFromRGB(0x1D, 0x9E, 0x75); break;
    }
    rangeStripe.setColor(c);
    rangeStripe.invalidate();
}

void SensorCard::setSelected(bool sel)
{
    selected = sel;
    selectBorder.setVisible(sel);
    if (sel)
    {
        background.setPosition(2, 2, CARD_W - 4, CARD_H - 4);
        rangeStripe.setPosition(2, 2, 4, CARD_H - 4);
    }
    else
    {
        background.setPosition(0, 0, CARD_W, CARD_H);
        rangeStripe.setPosition(0, 0, 4, CARD_H);
    }
    invalidate();
}

void SensorCard::handleClickEvent(const ClickEvent& event)
{
    if (event.getType() == ClickEvent::RELEASED)
    {
        setSelected(!selected);
        if (selectionAction && selectionAction->isValid())
        {
            selectionAction->execute(sensorIndex, selected);
        }
    }
}
