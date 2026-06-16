#ifndef TEMP_LINE_CHART_HPP
#define TEMP_LINE_CHART_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/canvas/Line.hpp>
#include <touchgfx/widgets/canvas/PainterRGB888.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <gui/common/SensorData.hpp>

using namespace touchgfx;

/**
 * Grafico de linhas (serie temporal) das temperaturas, exibindo APENAS os
 * sensores selecionados (mascara de bits). Cada sensor tem uma cor e uma
 * polilinha formada por segmentos Line (CanvasWidget — requer CWR habilitado).
 *
 * Mantem um historico das ultimas MAX_POINTS amostras por sensor. Chame
 * addSample() a cada nova leitura e redraw(mask) para atualizar o desenho.
 */
class TempLineChart : public Container
{
public:
    TempLineChart();
    virtual ~TempLineChart() {}

    void setup(uint16_t w, uint16_t h);

    /** Adiciona uma amostra (8 temperaturas em decimos de grau) ao historico. */
    void addSample(const int16_t* temps);

    /** Redesenha as linhas apenas dos sensores marcados em mask. */
    void redraw(uint8_t mask);

    static const uint8_t MAX_POINTS = 16;
    static const uint8_t SEG = MAX_POINTS - 1;

private:
    uint16_t areaW;
    uint16_t areaH;

    // Area de plotagem (dentro do container, descontando margens)
    int16_t plotX, plotY, plotW, plotH;
    static const int16_t MARGIN_TOP = 22;   // legenda
    static const int16_t MARGIN_BOT = 4;
    static const int16_t MARGIN_L = 4;
    static const int16_t MARGIN_R = 4;
    static const int16_t MAX_DECI = 1000;   // 100.0 C no topo

    Box background;
    Box gridLines[3];

    int16_t history[iw::NUM_SENSORS][MAX_POINTS];
    uint8_t sampleCount;

    Line segments[iw::NUM_SENSORS][SEG];
    PainterRGB888 painters[iw::NUM_SENSORS]; // um painter (cor) por sensor

    // Legenda: swatch + rotulo por sensor
    Box legendSwatch[iw::NUM_SENSORS];
    TextAreaWithOneWildcard legendLabel[iw::NUM_SENSORS];
    Unicode::UnicodeChar legendBuf[iw::NUM_SENSORS][4];

    colortype sensorColor(uint8_t i) const;
    int16_t valueToY(int16_t deci) const;
    int16_t pointToX(uint8_t pointIdx) const;
    void hideSensor(uint8_t i);
    void layoutLegend(uint8_t mask);
};

#endif // TEMP_LINE_CHART_HPP
