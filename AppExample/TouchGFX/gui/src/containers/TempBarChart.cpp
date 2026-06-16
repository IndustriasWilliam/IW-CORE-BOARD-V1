#include <gui/containers/TempBarChart.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>

TempBarChart::TempBarChart()
    : areaW(0), areaH(0)
{
    background.setColor(touchgfx::Color::getColorFromRGB(0x12, 0x17, 0x1E));
    add(background);

    baseline.setColor(touchgfx::Color::getColorFromRGB(0x2A, 0x31, 0x3C));
    add(baseline);

    static const char* lbl[iw::NUM_SENSORS] =
        { "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8" };

    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        bars[i].setColor(touchgfx::Color::getColorFromRGB(0x1D, 0x9E, 0x75));
        add(bars[i]);

        values[i].setColor(touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0));
        values[i].setTypedText(TypedText(T_SENSORCARD_VALUE));
        values[i].setWildcard(valueBuf[i]);
        Unicode::strncpy(valueBuf[i], "--", 8);
        add(values[i]);

        labels[i].setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
        labels[i].setTypedText(TypedText(T_SENSORCARD_LABEL));
        labels[i].setWildcard(labelBuf[i]);
        Unicode::strncpy(labelBuf[i], lbl[i], 4);
        add(labels[i]);
    }
}

void TempBarChart::setup(uint16_t w, uint16_t h)
{
    areaW = w;
    areaH = h;
    setWidth(w);
    setHeight(h);

    background.setPosition(0, 0, w, h);

    const int16_t baseY = h - LABEL_H;        // linha de base das barras
    baseline.setPosition(0, baseY, w, 1);

    const int16_t slot = w / iw::NUM_SENSORS; // largura por sensor
    const int16_t barW = slot - 18;           // barra com folga lateral

    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        int16_t slotX = i * slot;
        int16_t barX = slotX + (slot - barW) / 2;

        // rotulo (embaixo)
        labels[i].setPosition(slotX, baseY + 1, slot, LABEL_H);

        // valor (no topo do slot)
        values[i].setPosition(slotX - 4, 0, slot + 8, VALUE_H);

        // barra zerada por enquanto (atualizada em updateData)
        bars[i].setPosition(barX, baseY - 1, barW, 1);
    }
}

void TempBarChart::formatDeci(Unicode::UnicodeChar* buf, uint16_t len, int16_t deci)
{
    int16_t whole = deci / 10;
    int16_t frac = deci % 10;
    if (frac < 0) { frac = -frac; }
    Unicode::snprintf(buf, len, "%d.%d", whole, frac);
}

void TempBarChart::updateData(const int16_t* temps)
{
    const int16_t baseY = areaH - LABEL_H;
    const int16_t maxBarH = baseY - VALUE_H - 2; // altura util das barras

    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        int16_t t = temps[i];
        if (t < 0) { t = 0; }

        int32_t hh = (static_cast<int32_t>(maxBarH) * t) / MAX_DECI;
        if (hh > maxBarH) { hh = maxBarH; }
        if (hh < 2)       { hh = 2; }
        int16_t barH = static_cast<int16_t>(hh);

        int16_t x = bars[i].getX();
        int16_t w = bars[i].getWidth();
        bars[i].setPosition(x, baseY - barH, w, barH);

        colortype c;
        switch (iw::classifyTemp(temps[i]))
        {
        case iw::RANGE_ALARM: c = touchgfx::Color::getColorFromRGB(0xE2, 0x4B, 0x4A); break;
        case iw::RANGE_WARN:  c = touchgfx::Color::getColorFromRGB(0xEF, 0x9F, 0x27); break;
        default:              c = touchgfx::Color::getColorFromRGB(0x1D, 0x9E, 0x75); break;
        }
        bars[i].setColor(c);

        formatDeci(valueBuf[i], 8, temps[i]);
        values[i].invalidate();
        bars[i].invalidate();
    }
    invalidate();
}
