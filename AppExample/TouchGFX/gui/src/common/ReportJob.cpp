#include <gui/common/ReportJob.h>
#include <gui/common/ReportGenerator.hpp>
#include <string.h>

namespace
{
volatile int  s_state = REPORT_IDLE;
volatile bool s_pending = false;

static const uint8_t HIST_MAX = 32;
int16_t s_temps[8];
uint8_t s_mask = 0;
int16_t s_hist[HIST_MAX * 8];
uint32_t s_histTime[HIST_MAX];
uint8_t s_histCols = 0;
char    s_filename[40] = {0};
char    s_client[40] = {0};
char    s_location[40] = {0};
char    s_operator[40] = {0};

void copyField(char* dst, const char* src, size_t n)
{
    if (src) { strncpy(dst, src, n - 1); dst[n - 1] = '\0'; }
    else     { dst[0] = '\0'; }
}
}

extern "C" void reportJob_request(const int16_t* temps, uint8_t mask,
                                  const char* filename, const char* client,
                                  const char* location, const char* op,
                                  const int16_t* history, const uint32_t* histTime,
                                  uint8_t histCols)
{
    if (s_state == REPORT_BUSY)
    {
        return;
    }
    for (int i = 0; i < 8; i++)
    {
        s_temps[i] = temps[i];
    }
    s_mask = mask;
    if (histCols > HIST_MAX) { histCols = HIST_MAX; }
    s_histCols = histCols;
    if (history)
    {
        for (uint16_t k = 0; k < (uint16_t)histCols * 8; k++)
        {
            s_hist[k] = history[k];
        }
    }
    if (histTime)
    {
        for (uint8_t k = 0; k < histCols; k++)
        {
            s_histTime[k] = histTime[k];
        }
    }
    copyField(s_filename, filename, sizeof(s_filename));
    copyField(s_client,   client,   sizeof(s_client));
    copyField(s_location, location, sizeof(s_location));
    copyField(s_operator, op,       sizeof(s_operator));

    s_state = REPORT_BUSY;
    s_pending = true;
}

extern "C" int reportJob_state(void) { return s_state; }
extern "C" void reportJob_ack(void) { s_state = REPORT_IDLE; }

extern "C" void reportJob_process(void)
{
    if (!s_pending)
    {
        return;
    }
    s_pending = false;

    iw::ReportMeta meta;
    meta.filename = s_filename;
    meta.client   = s_client;
    meta.location = s_location;
    meta.op       = s_operator;
    meta.dateText = 0; // gerada de time() dentro do relatorio
    meta.history  = s_hist;
    meta.histTime = s_histTime;
    meta.histCols = s_histCols;

    bool ok = iw::generateHtmlReport(s_temps, s_mask, meta);
    s_state = ok ? REPORT_DONE_OK : REPORT_DONE_FAIL;
}
