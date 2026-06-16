#include <gui/common/ReportGenerator.hpp>
#include <gui/common/SensorData.hpp>
#include <gui/common/LogoBase64.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

extern "C" {
#include "ff.h"
#include "fatfs.h"   /* SDFatFS, SDPath */
}

namespace iw
{
/* ---------------- infra de escrita em stream (sem heap) ---------------- */
static FIL  s_fil;
static char s_buf[640];

static bool ensureSdMounted()
{
    static bool mounted = false;
    if (mounted)
    {
        return true;
    }
    if (f_mount(&SDFatFS, SDPath, 1) != FR_OK)
    {
        return false;
    }
    mounted = true;
    return true;
}

static bool Wn(const char* s, UINT n)
{
    UINT bw = 0;
    return (f_write(&s_fil, s, n, &bw) == FR_OK) && (bw == n);
}
static bool W(const char* s) { return Wn(s, (UINT)strlen(s)); }

static bool Wf(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(s_buf, sizeof(s_buf), fmt, ap);
    va_end(ap);
    if (n < 0) { return false; }
    if (n > (int)sizeof(s_buf) - 1) { n = sizeof(s_buf) - 1; }
    return Wn(s_buf, (UINT)n);
}

static void fmtDeci(char* buf, size_t len, int16_t deci)
{
    int16_t whole = deci / 10;
    int16_t frac = deci % 10;
    if (frac < 0) { frac = -frac; }
    snprintf(buf, len, "%d.%d", whole, frac);
}

static const char* orDash(const char* s) { return (s && s[0]) ? s : "-"; }

static void fmtClock(char* buf, size_t len, uint32_t epoch)
{
    time_t t = (time_t)epoch;
    struct tm* lt = localtime(&t);
    if (lt) { snprintf(buf, len, "%02d:%02d:%02d", lt->tm_hour, lt->tm_min, lt->tm_sec); }
    else    { snprintf(buf, len, "--:--:--"); }
}

static const char* rangeColor(int16_t deci)
{
    switch (classifyTemp(deci))
    {
    case RANGE_ALARM: return "#E24B4A";
    case RANGE_WARN:  return "#EF9F27";
    default:          return "#1D9E75";
    }
}

/* Cor distinta por sensor (linhas do grafico temporal). */
static const char* sensorColor(uint8_t i)
{
    static const char* c[8] = {
        "#378ADD", "#1D9E75", "#EF9F27", "#E24B4A",
        "#7F77DD", "#5DCAA5", "#D85A30", "#D4537E"
    };
    return c[i & 7];
}

bool generateHtmlReport(const int16_t* temps, uint8_t mask, const ReportMeta& meta)
{
    if (temps == 0 || meta.filename == 0)
    {
        return false;
    }
    if (!ensureSdMounted())
    {
        return false;
    }

    /* ---- normaliza nome: extensao .htm (8.3) + prefixo de volume ---- */
    char name[80];
    char path[96];
    size_t n = strlen(meta.filename);
    if (n >= 4 && strcmp(meta.filename + n - 4, ".htm") == 0)
    {
        snprintf(name, sizeof(name), "%s", meta.filename);
    }
    else
    {
        // remove extensao existente, se houver, e adiciona .htm
        snprintf(name, sizeof(name), "%s", meta.filename);
        char* dot = strrchr(name, '.');
        if (dot) { *dot = '\0'; }
        size_t ln = strlen(name);
        snprintf(name + ln, sizeof(name) - ln, ".htm");
    }
    if (strchr(name, ':') != 0 || name[0] == '/')
    {
        snprintf(path, sizeof(path), "%s", name);
    }
    else
    {
        snprintf(path, sizeof(path), "0:/%s", name);
    }
    printf("[HTML] gerando '%s'\r\n", path);

    if (f_open(&s_fil, path, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK)
    {
        printf("[HTML] f_open FALHOU\r\n");
        return false;
    }

    /* ---- data/hora ---- */
    char datebuf[28];
    const char* dateStr = meta.dateText;
    if (dateStr == 0 || dateStr[0] == '\0')
    {
        time_t t = time(NULL);
        struct tm* lt = localtime(&t);
        if (lt)
        {
            snprintf(datebuf, sizeof(datebuf), "%02d/%02d/%04d %02d:%02d",
                     lt->tm_mday, lt->tm_mon + 1, lt->tm_year + 1900,
                     lt->tm_hour, lt->tm_min);
            dateStr = datebuf;
        }
        else { dateStr = "-"; }
    }

    /* ---- estatisticas ---- */
    uint8_t count = selectedCount(mask);
    char vAvg[12], vStd[12], vDiff[12], vMin[12], vMax[12];
    int16_t mn = temps[0], mx = temps[0];
    for (uint8_t i = 1; i < NUM_SENSORS; i++)
    {
        if (temps[i] < mn) { mn = temps[i]; }
        if (temps[i] > mx) { mx = temps[i]; }
    }
    fmtDeci(vMin, sizeof(vMin), mn);
    fmtDeci(vMax, sizeof(vMax), mx);
    if (count > 0)
    {
        fmtDeci(vAvg, sizeof(vAvg), average(temps, mask));
        fmtDeci(vStd, sizeof(vStd), stdDeviation(temps, mask));
    }
    else { snprintf(vAvg, sizeof(vAvg), "--"); snprintf(vStd, sizeof(vStd), "--"); }
    // diferenca so faz sentido com EXATAMENTE 2 sensores selecionados
    if (count == 2) { fmtDeci(vDiff, sizeof(vDiff), pairDifference(temps, mask)); }
    else { snprintf(vDiff, sizeof(vDiff), "--"); }

    /* ================= HTML ================= */
    W("<!DOCTYPE html><html lang=\"pt-BR\"><head><meta charset=\"utf-8\">");
    W("<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">");
    W("<title>Relatorio de Temperaturas</title><style>");
    W(":root{--ink:#14171C;--acc:#26456E;--acc2:#3E6CA6;--mut:#5B6573;"
      "--line:#D4DAE1;--zeb:#F4F6F8;--head:#1B2733}"
      "*{box-sizing:border-box}"
      "body{margin:0;background:#eef1f5;color:var(--ink);"
      "font-family:'Segoe UI',Arial,Helvetica,sans-serif;font-size:14px}"
      ".page{max-width:900px;margin:24px auto;background:#fff;border-radius:10px;"
      "overflow:hidden;box-shadow:0 6px 24px rgba(20,40,70,.12)}"
      ".hd{background:var(--head);color:#fff;padding:22px 28px;display:flex;"
      "align-items:center;gap:20px;border-bottom:4px solid var(--acc2)}"
      ".hd img{height:54px}"
      ".hd h1{margin:0;font-size:22px;font-weight:600}"
      ".hd .sub{color:#7FA8D6;font-size:13px;margin-top:2px}"
      ".meta{display:flex;flex-wrap:wrap;gap:18px;padding:16px 28px;"
      "background:var(--zeb);border-bottom:1px solid var(--line);font-size:13px}"
      ".meta b{color:var(--acc);display:block;font-size:11px;text-transform:uppercase;"
      "letter-spacing:.04em}"
      ".sec{padding:20px 28px}"
      ".sec h2{font-size:15px;color:var(--acc);margin:0 0 12px;"
      "border-bottom:1px solid var(--line);padding-bottom:6px}"
      ".cards{display:flex;gap:12px;flex-wrap:wrap}"
      ".card{flex:1;min-width:120px;background:var(--acc);color:#fff;border-radius:8px;"
      "padding:14px 16px}"
      ".card .v{font-size:24px;font-weight:600}"
      ".card .l{font-size:11px;color:#C7D2DF;text-transform:uppercase}"
      "table{width:100%;border-collapse:collapse;font-size:13px}"
      "th{background:var(--acc);color:#fff;text-align:left;padding:8px 10px;font-weight:600}"
      "td{padding:7px 10px;border-bottom:1px solid var(--line)}"
      "tr:nth-child(even) td{background:var(--zeb)}"
      ".dot{display:inline-block;width:10px;height:10px;border-radius:2px;"
      "margin-right:8px;vertical-align:-1px}"
      ".ft{padding:14px 28px;color:var(--mut);font-size:11px;border-top:1px solid var(--line)}"
      "</style></head><body><div class=\"page\">");

    /* cabecalho */
    W("<div class=\"hd\"><img src=\"data:");
    W(logo_base64_mime);
    W(";base64,");
    W(logo_base64);
    W("\" alt=\"logo\"><div><h1>Relatorio de Temperaturas</h1>"
      "<div class=\"sub\">Industrias William - Monitor de Temperatura</div></div></div>");

    /* metadados */
    W("<div class=\"meta\">");
    Wf("<div><b>Data</b>%s</div>", dateStr);
    Wf("<div><b>Cliente</b>%s</div>", orDash(meta.client));
    Wf("<div><b>Local</b>%s</div>", orDash(meta.location));
    Wf("<div><b>Operador</b>%s</div>", orDash(meta.op));
    W("</div>");

    /* cards de estatistica */
    W("<div class=\"sec\"><h2>Resumo</h2><div class=\"cards\">");
    Wf("<div class=\"card\"><div class=\"v\">%s</div><div class=\"l\">Media (C)</div></div>", vAvg);
    Wf("<div class=\"card\"><div class=\"v\">%s</div><div class=\"l\">Desvio (C)</div></div>", vStd);
    Wf("<div class=\"card\"><div class=\"v\">%s</div><div class=\"l\">Diferenca (C)</div></div>", vDiff);
    Wf("<div class=\"card\"><div class=\"v\">%s / %s</div><div class=\"l\">Min / Max (C)</div></div>", vMin, vMax);
    W("</div></div>");

    /* grafico SVG temporal: uma linha por sensor (X=tempo, Y=temperatura) */
    W("<div class=\"sec\"><h2>Grafico temporal</h2>");
    {
        const int16_t* H = meta.history;
        uint8_t cols = meta.histCols;
        if (H == 0 || cols < 2)
        {
            W("<p style=\"color:#5B6573;font-size:12px\">"
              "Historico insuficiente para o grafico temporal.</p>");
        }
        else
        {
            const float top = 15.0f, chartH = 200.0f, base = top + chartH;
            const float left = 36.0f, plotW = 660.0f;
            const float step = plotW / (cols - 1);
            const float maxDeci = 1000.0f;

            W("<svg viewBox=\"0 0 720 250\" width=\"100%\" font-family=\"Segoe UI,Arial\">");
            // grade + eixo Y (0..100 C)
            for (int g = 0; g <= 4; g++)
            {
                float gy = top + (chartH * g) / 4.0f;
                int   gv = 100 - g * 25;
                Wf("<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" stroke=\"#ECEFF3\"/>",
                   (int)left, (int)gy, (int)(left + plotW), (int)gy);
                Wf("<text x=\"%d\" y=\"%d\" font-size=\"10\" fill=\"#9AA3AD\" text-anchor=\"end\">%d</text>",
                   (int)(left - 6), (int)(gy + 3), gv);
            }
            // uma polilinha por sensor
            char pts[330];
            for (uint8_t s = 0; s < NUM_SENSORS; s++)
            {
                int pp = 0;
                for (uint8_t j = 0; j < cols; j++)
                {
                    int16_t t = H[j * NUM_SENSORS + s];
                    if (t < 0) { t = 0; }
                    if (t > (int16_t)maxDeci) { t = (int16_t)maxDeci; }
                    int x = (int)(left + j * step);
                    int y = (int)(base - chartH * ((float)t / maxDeci));
                    if (pp < (int)sizeof(pts) - 16)
                    {
                        pp += snprintf(pts + pp, sizeof(pts) - pp, "%s%d,%d",
                                       (j ? " " : ""), x, y);
                    }
                }
                Wf("<polyline points=\"%s\" fill=\"none\" stroke=\"%s\" "
                   "stroke-width=\"2\" stroke-linejoin=\"round\"/>", pts, sensorColor(s));
            }

            // marcacoes de tempo no eixo X (inicio / meio / fim)
            if (meta.histTime != 0)
            {
                char ts[12];
                uint8_t mid = (uint8_t)((cols - 1) / 2);
                int ylab = (int)(base + 18);
                fmtClock(ts, sizeof(ts), meta.histTime[0]);
                Wf("<text x=\"%d\" y=\"%d\" font-size=\"10\" fill=\"#9AA3AD\" text-anchor=\"start\">%s</text>",
                   (int)left, ylab, ts);
                fmtClock(ts, sizeof(ts), meta.histTime[mid]);
                Wf("<text x=\"%d\" y=\"%d\" font-size=\"10\" fill=\"#9AA3AD\" text-anchor=\"middle\">%s</text>",
                   (int)(left + plotW / 2.0f), ylab, ts);
                fmtClock(ts, sizeof(ts), meta.histTime[cols - 1]);
                Wf("<text x=\"%d\" y=\"%d\" font-size=\"10\" fill=\"#9AA3AD\" text-anchor=\"end\">%s</text>",
                   (int)(left + plotW), ylab, ts);
            }
            Wf("<text x=\"%d\" y=\"%d\" font-size=\"10\" fill=\"#9AA3AD\" text-anchor=\"middle\">tempo</text>",
               (int)(left + plotW / 2.0f), (int)(base + 34));
            W("</svg>");

            // legenda dos sensores
            W("<div style=\"display:flex;flex-wrap:wrap;gap:12px;margin-top:8px;"
              "font-size:12px;color:#5B6573\">");
            for (uint8_t s = 0; s < NUM_SENSORS; s++)
            {
                Wf("<span><span class=\"dot\" style=\"background:%s\"></span>S%d</span>",
                   sensorColor(s), s + 1);
            }
            W("</div>");
        }
    }
    W("</div>");

    /* tabela de sensores */
    W("<div class=\"sec\"><h2>Leituras dos sensores</h2>"
      "<table><thead><tr><th>Sensor</th><th>Temperatura (C)</th>"
      "<th>Selecionado</th></tr></thead><tbody>");
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        char v[12]; fmtDeci(v, sizeof(v), temps[i]);
        bool sel = (mask & (1u << i)) != 0;
        Wf("<tr><td><span class=\"dot\" style=\"background:%s\"></span>S%d</td>"
           "<td>%s</td><td>%s</td></tr>",
           rangeColor(temps[i]), i + 1, v, sel ? "sim" : "-");
    }
    Wf("</tbody></table><p style=\"color:#5B6573;font-size:12px\">"
       "Sensores selecionados: %d de %d</p></div>", count, NUM_SENSORS);

    /* rodape */
    W("<div class=\"ft\">iW-CORE-BOARD - relatorio gerado automaticamente.</div>");
    W("</div></body></html>");

    FRESULT fc = f_close(&s_fil);
    if (fc != FR_OK)
    {
        printf("[HTML] f_close FALHOU fr=%d\r\n", (int)fc);
        return false;
    }
    printf("[HTML] OK salvo em '%s'\r\n", path);
    return true;
}
} // namespace iw
