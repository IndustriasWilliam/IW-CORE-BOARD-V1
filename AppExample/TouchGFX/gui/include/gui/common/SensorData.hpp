#ifndef SENSOR_DATA_HPP
#define SENSOR_DATA_HPP

#include <stdint.h>

/**
 * Definicoes e utilitarios de estatistica para o painel de sensores (Conceito B).
 * Puro C++ (sem dependencia do framework) para permitir teste em PC.
 * Temperaturas sao tratadas em DECIMOS de grau (ex: 234 -> 23.4 C) para evitar
 * ponto flutuante no MCU.
 */
namespace iw
{
static const uint8_t NUM_SENSORS = 8;

enum TempRange
{
    RANGE_NORMAL = 0, // verde
    RANGE_WARN,       // ambar
    RANGE_ALARM       // vermelho
};

inline TempRange classifyTemp(int16_t tempDeci)
{
    if (tempDeci >= 600) // >= 60.0 C
    {
        return RANGE_ALARM;
    }
    if (tempDeci >= 350) // >= 35.0 C
    {
        return RANGE_WARN;
    }
    return RANGE_NORMAL;
}

inline int16_t average(const int16_t* temps, uint8_t selectedMask)
{
    int32_t sum = 0;
    uint8_t count = 0;
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        if (selectedMask & (1u << i))
        {
            sum += temps[i];
            count++;
        }
    }
    return (count == 0) ? 0 : static_cast<int16_t>(sum / count);
}

inline int16_t stdDeviation(const int16_t* temps, uint8_t selectedMask)
{
    int16_t mean = average(temps, selectedMask);
    int32_t acc = 0;
    uint8_t count = 0;
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        if (selectedMask & (1u << i))
        {
            int32_t d = temps[i] - mean;
            acc += d * d;
            count++;
        }
    }
    if (count == 0)
    {
        return 0;
    }
    int32_t variance = acc / count;

    // raiz quadrada inteira (Newton)
    int32_t x = variance;
    int32_t y = (x + 1) / 2;
    while (y < x)
    {
        x = y;
        y = (x + variance / x) / 2;
    }
    return static_cast<int16_t>(x);
}

/** Diferenca absoluta entre os DOIS primeiros sensores marcados (0 se < 2). */
inline int16_t pairDifference(const int16_t* temps, uint8_t selectedMask)
{
    int firstIdx = -1, secondIdx = -1;
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        if (selectedMask & (1u << i))
        {
            if (firstIdx < 0)      { firstIdx = i; }
            else if (secondIdx < 0){ secondIdx = i; break; }
        }
    }
    if (firstIdx < 0 || secondIdx < 0)
    {
        return 0;
    }
    int16_t d = temps[firstIdx] - temps[secondIdx];
    return (d < 0) ? static_cast<int16_t>(-d) : d;
}

inline uint8_t selectedCount(uint8_t selectedMask)
{
    uint8_t c = 0;
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        if (selectedMask & (1u << i)) { c++; }
    }
    return c;
}
} // namespace iw

#endif // SENSOR_DATA_HPP
