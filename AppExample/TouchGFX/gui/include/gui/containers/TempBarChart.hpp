#ifndef TEMP_BAR_CHART_HPP
#define TEMP_BAR_CHART_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <gui/common/SensorData.hpp>

using namespace touchgfx;

/**
 * Grafico de barras das 8 temperaturas (Conceito C, usado na aba "Grafico").
 * Cada barra tem altura proporcional a temperatura e cor por faixa
 * (normal/aviso/alarme). Rotulo (S1..S8) embaixo e valor em cima.
 * Desenhado com Box + TextArea, sem bitmaps.
 *
 * Escala: 0 .. MAX_DECI (decimos de grau). Valores acima sao limitados ao topo.
 */
class TempBarChart : public Container
{
public:
    TempBarChart();
    virtual ~TempBarChart() {}

    /** Define a geometria do grafico (area total ocupada). */
    void setup(uint16_t w, uint16_t h);

    /** Atualiza as 8 temperaturas (decimos de grau). */
    void updateData(const int16_t* temps);

private:
    static const int16_t MAX_DECI = 1000; // 100.0 C no topo
    static const int16_t LABEL_H = 16;
    static const int16_t VALUE_H = 16;

    uint16_t areaW;
    uint16_t areaH;

    Box background;
    Box baseline;

    Box bars[iw::NUM_SENSORS];

    TextAreaWithOneWildcard labels[iw::NUM_SENSORS];
    Unicode::UnicodeChar labelBuf[iw::NUM_SENSORS][4];

    TextAreaWithOneWildcard values[iw::NUM_SENSORS];
    Unicode::UnicodeChar valueBuf[iw::NUM_SENSORS][8];

    void formatDeci(Unicode::UnicodeChar* buf, uint16_t len, int16_t deci);
};

#endif // TEMP_BAR_CHART_HPP
