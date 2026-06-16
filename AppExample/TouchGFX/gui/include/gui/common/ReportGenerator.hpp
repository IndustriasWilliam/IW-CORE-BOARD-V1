#ifndef REPORT_GENERATOR_HPP
#define REPORT_GENERATOR_HPP

#include <stdint.h>

/**
 * Geracao de relatorio HTML das temperaturas, gravado em STREAM direto no
 * cartao SD via FatFs (sem heap / sem stdio). Inclui CSS da marca, logo
 * embutido em base64, grafico SVG e metadados (data/cliente/local/operador).
 */
namespace iw
{
struct ReportMeta
{
    const char* filename;  // nome do arquivo (ex.: "report.htm"); .htm e adicionado
    const char* client;    // cliente
    const char* location;  // local
    const char* op;        // operador
    const char* dateText;  // data/hora; se NULL, gerada de time()
    // historico temporal (cronologico) layout history[coluna*8 + sensor]
    const int16_t* history;
    const uint32_t* histTime; // epoch (s) de cada amostra (para o eixo X)
    uint8_t histCols;      // numero de amostras no historico
};

/**
 * Gera o relatorio HTML com as 8 temperaturas e estatisticas dos sensores
 * selecionados (mascara). Retorna true em caso de sucesso.
 */
bool generateHtmlReport(const int16_t* temps, uint8_t mask, const ReportMeta& meta);
} // namespace iw

#endif // REPORT_GENERATOR_HPP
