#include <gui/containers/TempLineChart.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>

TempLineChart::TempLineChart()
    : areaW(0), areaH(0), plotX(0), plotY(0), plotW(0), plotH(0), sampleCount(0)
{
    background.setColor(touchgfx::Color::getColorFromRGB(0x12, 0x17, 0x1E));
    add(background);

    for (int i = 0; i < 3; i++)
    {
        gridLines[i].setColor(touchgfx::Color::getColorFromRGB(0x2A, 0x31, 0x3C));
        add(gridLines[i]);
    }

    static const char* lbl[iw::NUM_SENSORS] =
        { "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8" };

    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        for (uint8_t j = 0; j < MAX_POINTS; j++)
        {
            history[i][j] = 0;
        }

        painters[i].setColor(sensorColor(i));

        for (uint8_t s = 0; s < SEG; s++)
        {
            segments[i][s].setLineWidth(2);
            segments[i][s].setPainter(painters[i]);
            segments[i][s].setVisible(false);
            add(segments[i][s]);
        }

        legendSwatch[i].setColor(sensorColor(i));
        legendSwatch[i].setVisible(false);
        add(legendSwatch[i]);

        legendLabel[i].setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
        legendLabel[i].setTypedText(TypedText(T_SENSORCARD_LABEL));
        legendLabel[i].setWildcard(legendBuf[i]);
        Unicode::strncpy(legendBuf[i], lbl[i], 4);
        legendLabel[i].setVisible(false);
        add(legendLabel[i]);
    }
}

colortype TempLineChart::sensorColor(uint8_t i) const
{
    switch (i)
    {
    case 0: return touchgfx::Color::getColorFromRGB(0x37, 0x8A, 0xDD); // azul
    case 1: return touchgfx::Color::getColorFromRGB(0x1D, 0x9E, 0x75); // verde
    case 2: return touchgfx::Color::getColorFromRGB(0xEF, 0x9F, 0x27); // ambar
    case 3: return touchgfx::Color::getColorFromRGB(0xE2, 0x4B, 0x4A); // vermelho
    case 4: return touchgfx::Color::getColorFromRGB(0x7F, 0x77, 0xDD); // roxo
    case 5: return touchgfx::Color::getColorFromRGB(0x5D, 0xCA, 0xA5); // teal
    case 6: return touchgfx::Color::getColorFromRGB(0xD8, 0x5A, 0x30); // coral
    default:return touchgfx::Color::getColorFromRGB(0xD4, 0x53, 0x7E); // rosa
    }
}

void TempLineChart::setup(uint16_t w, uint16_t h)
{
    areaW = w;
    areaH = h;
    setWidth(w);
    setHeight(h);

    background.setPosition(0, 0, w, h);

    plotX = MARGIN_L;
    plotY = MARGIN_TOP;
    plotW = w - MARGIN_L - MARGIN_R;
    plotH = h - MARGIN_TOP - MARGIN_BOT;

    // 3 linhas de grade horizontais (25%, 50%, 75%)
    for (int i = 0; i < 3; i++)
    {
        int16_t gy = plotY + (plotH * (i + 1)) / 4;
        gridLines[i].setPosition(plotX, gy, plotW, 1);
    }
}

int16_t TempLineChart::valueToY(int16_t deci) const
{
    if (deci < 0) { deci = 0; }
    if (deci > MAX_DECI) { deci = MAX_DECI; }
    int32_t off = (static_cast<int32_t>(plotH) * deci) / MAX_DECI;
    return static_cast<int16_t>(plotY + plotH - off);
}

int16_t TempLineChart::pointToX(uint8_t pointIdx) const
{
    return static_cast<int16_t>(plotX + (static_cast<int32_t>(plotW) * pointIdx) / SEG);
}

void TempLineChart::addSample(const int16_t* temps)
{
    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        for (uint8_t j = 0; j < MAX_POINTS - 1; j++)
        {
            history[i][j] = history[i][j + 1];
        }
        history[i][MAX_POINTS - 1] = temps[i];
    }
    if (sampleCount < MAX_POINTS)
    {
        sampleCount++;
    }
}

void TempLineChart::hideSensor(uint8_t i)
{
    for (uint8_t s = 0; s < SEG; s++)
    {
        segments[i][s].setVisible(false);
        segments[i][s].invalidate();
    }
}

void TempLineChart::redraw(uint8_t mask)
{
    // numero de pontos validos (alinhados a direita do historico)
    uint8_t valid = sampleCount;
    uint8_t firstIdx = (valid >= MAX_POINTS) ? 0 : (MAX_POINTS - valid);

    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        bool sel = (mask & (1u << i)) != 0;
        if (!sel || valid < 2)
        {
            hideSensor(i);
            continue;
        }

        uint8_t segUsed = 0;

        for (uint8_t p = firstIdx; p < MAX_POINTS - 1; p++)
        {
            uint8_t xi0 = p - firstIdx;
            int16_t x0 = pointToX(xi0);
            int16_t y0 = valueToY(history[i][p]);
            int16_t x1 = pointToX(xi0 + 1);
            int16_t y1 = valueToY(history[i][p + 1]);

            // bounding box do segmento (coords locais ao Line)
            int16_t minX = (x0 < x1) ? x0 : x1;
            int16_t minY = (y0 < y1) ? y0 : y1;
            int16_t bw = (x0 > x1 ? x0 - x1 : x1 - x0) + 4;
            int16_t bh = (y0 > y1 ? y0 - y1 : y1 - y0) + 4;

            Line& ln = segments[i][segUsed];
            ln.setPosition(minX - 2, minY - 2, bw, bh);
            ln.setLineWidth(2);
            ln.setStart(x0 - (minX - 2), y0 - (minY - 2));
            ln.setEnd(x1 - (minX - 2), y1 - (minY - 2));
            ln.setVisible(true);
            ln.invalidate();
            segUsed++;
        }

        // esconde segmentos nao usados
        for (uint8_t s = segUsed; s < SEG; s++)
        {
            segments[i][s].setVisible(false);
            segments[i][s].invalidate();
        }
    }

    layoutLegend(mask);
    invalidate();
}

void TempLineChart::layoutLegend(uint8_t mask)
{
    int16_t lx = plotX;
    const int16_t ly = 4;
    const int16_t sw = 10;   // swatch
    const int16_t gap = 6;
    const int16_t labelW = 22;

    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        bool sel = (mask & (1u << i)) != 0;
        legendSwatch[i].setVisible(sel);
        legendLabel[i].setVisible(sel);
        if (!sel)
        {
            legendSwatch[i].invalidate();
            legendLabel[i].invalidate();
            continue;
        }
        legendSwatch[i].setPosition(lx, ly + 2, sw, sw);
        legendLabel[i].setPosition(lx + sw + 2, ly, labelW, 16);
        legendSwatch[i].invalidate();
        legendLabel[i].invalidate();
        lx += sw + 2 + labelW + gap;
    }
}
