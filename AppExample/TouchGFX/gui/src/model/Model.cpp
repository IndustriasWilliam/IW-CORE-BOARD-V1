#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>
#include <string.h>
#include <time.h>

#ifdef SIMULATOR
#include <cstdlib>
#else
extern "C" {
#include "main.h"
#include "spi.h"
#include "MAX31865.h"
/* Seletor de canal (1 MAX31865 + mux por shift register), definido em
 * freertos.c (tornado nao-static). */
bool ShiftRegisterSelectChannel(uint8_t channel);
}
static Max31865_t s_rtd;
static uint8_t    s_hwCh = 0;
static int16_t    s_hwTemps[8];
#endif

/* Ponteiro para a instancia do Model, para as pontes C chamadas da defaultTask. */
static Model* s_modelInstance = 0;

Model::Model() : modelListener(0), mqttPort(1883), histCount(0)
#ifdef SIMULATOR
    , simTickCounter(0), simInitialized(false)
#endif
{
    // valores iniciais (decimos de grau): mesmos do mockup
    static const int16_t init[NUM_SENSORS] =
        { 234, 241, 418, 229, 682, 250, 237, 385 };
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        sensorTemps[i] = init[i];
    }
    s_modelInstance = this;
    pushHistory(); // primeira amostra

    // valores padrao de configuracao
    strncpy(wifiSsid, "", sizeof(wifiSsid) - 1);
    strncpy(wifiPass, "", sizeof(wifiPass) - 1);
    strncpy(mqttBroker, "192.168.0.10", sizeof(mqttBroker) - 1);
    strncpy(reportFilename, "report.htm", sizeof(reportFilename) - 1);
    strncpy(reportClient, "", sizeof(reportClient) - 1);
    strncpy(reportLocation, "", sizeof(reportLocation) - 1);
    strncpy(reportOperator, "", sizeof(reportOperator) - 1);
    wifiSsid[sizeof(wifiSsid) - 1] = '\0';
    wifiPass[sizeof(wifiPass) - 1] = '\0';
    mqttBroker[sizeof(mqttBroker) - 1] = '\0';
    reportFilename[sizeof(reportFilename) - 1] = '\0';
    reportClient[sizeof(reportClient) - 1] = '\0';
    reportLocation[sizeof(reportLocation) - 1] = '\0';
    reportOperator[sizeof(reportOperator) - 1] = '\0';
}

void Model::pushHistory()
{
    uint32_t now = (uint32_t)time(NULL);
    if (histCount < HIST_LEN)
    {
        for (uint8_t s = 0; s < NUM_SENSORS; s++)
        {
            hist[histCount][s] = sensorTemps[s];
        }
        histTime[histCount] = now;
        histCount++;
    }
    else
    {
        // desloca para a esquerda e insere a nova amostra no fim
        for (uint8_t c = 0; c < HIST_LEN - 1; c++)
        {
            for (uint8_t s = 0; s < NUM_SENSORS; s++)
            {
                hist[c][s] = hist[c + 1][s];
            }
            histTime[c] = histTime[c + 1];
        }
        for (uint8_t s = 0; s < NUM_SENSORS; s++)
        {
            hist[HIST_LEN - 1][s] = sensorTemps[s];
        }
        histTime[HIST_LEN - 1] = now;
    }
}

uint8_t Model::snapshotHistory(int16_t* dst, uint32_t* dstTime, uint8_t maxCols) const
{
    uint8_t cols = (histCount < maxCols) ? histCount : maxCols;
    uint8_t start = histCount - cols;
    for (uint8_t c = 0; c < cols; c++)
    {
        for (uint8_t s = 0; s < NUM_SENSORS; s++)
        {
            dst[c * NUM_SENSORS + s] = hist[start + c][s];
        }
        if (dstTime) { dstTime[c] = histTime[start + c]; }
    }
    return cols;
}

/* ------------------------- Leitura do hardware ------------------------- */
void Model::hwInit()
{
#ifndef SIMULATOR
    Max31865_init(&s_rtd, &hspi3, SPI_CS_GPIO_Port, SPI_CS_Pin, 3, 50);
    ShiftRegisterSelectChannel(0);
    s_hwCh = 0;
    for (uint8_t i = 0; i < NUM_SENSORS; i++) { s_hwTemps[i] = 0; }
#endif
}

void Model::hwPollStep()
{
#ifndef SIMULATOR
    // le o canal selecionado na chamada anterior (ja convertido)
    float t = 0.0f;
    if (Max31865_readTempC(&s_rtd, &t))
    {
        s_hwTemps[s_hwCh] = (int16_t)(t * 10.0f); // decimos de grau
    }

    // seleciona o proximo canal (acomoda durante o atraso da defaultTask)
    uint8_t next = (uint8_t)((s_hwCh + 1) % NUM_SENSORS);
    ShiftRegisterSelectChannel(next);

    // ciclo completo: publica as 8 leituras (historico + notifica a GUI)
    if (next == 0)
    {
        for (uint8_t i = 0; i < NUM_SENSORS; i++) { sensorTemps[i] = s_hwTemps[i]; }
        pushHistory();
        if (modelListener != 0)
        {
            modelListener->temperaturesUpdated(sensorTemps);
        }
    }
    s_hwCh = next;
#endif
}

/* Pontes C chamadas pela defaultTask (freertos.c). */
extern "C" void appsensors_init(void)
{
    if (s_modelInstance) { s_modelInstance->hwInit(); }
}
extern "C" void appsensors_step(void)
{
    if (s_modelInstance) { s_modelInstance->hwPollStep(); }
}

void Model::setReportClient(const char* s)
{
    strncpy(reportClient, s, sizeof(reportClient) - 1);
    reportClient[sizeof(reportClient) - 1] = '\0';
}

void Model::setReportLocation(const char* s)
{
    strncpy(reportLocation, s, sizeof(reportLocation) - 1);
    reportLocation[sizeof(reportLocation) - 1] = '\0';
}

void Model::setReportOperator(const char* s)
{
    strncpy(reportOperator, s, sizeof(reportOperator) - 1);
    reportOperator[sizeof(reportOperator) - 1] = '\0';
}

void Model::setWifiSsid(const char* s)
{
    strncpy(wifiSsid, s, sizeof(wifiSsid) - 1);
    wifiSsid[sizeof(wifiSsid) - 1] = '\0';
}

void Model::setWifiPassword(const char* s)
{
    strncpy(wifiPass, s, sizeof(wifiPass) - 1);
    wifiPass[sizeof(wifiPass) - 1] = '\0';
}

void Model::setMqttBroker(const char* s)
{
    strncpy(mqttBroker, s, sizeof(mqttBroker) - 1);
    mqttBroker[sizeof(mqttBroker) - 1] = '\0';
}

void Model::setReportFilename(const char* s)
{
    strncpy(reportFilename, s, sizeof(reportFilename) - 1);
    reportFilename[sizeof(reportFilename) - 1] = '\0';
}

void Model::setSensorTemperatures(const int16_t* temps)
{
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        sensorTemps[i] = temps[i];
    }
    pushHistory();
    if (modelListener != 0)
    {
        modelListener->temperaturesUpdated(sensorTemps);
    }
}

void Model::tick()
{
#ifdef SIMULATOR
    // Atualiza ~2x por segundo (assumindo 60 fps): a cada 30 ticks.
    if (++simTickCounter >= 30)
    {
        simTickCounter = 0;
        simGenerateTemperatures();
        pushHistory();
        if (modelListener != 0)
        {
            modelListener->temperaturesUpdated(sensorTemps);
        }
    }
#endif
}

#ifdef SIMULATOR
void Model::simGenerateTemperatures()
{
    if (!simInitialized)
    {
        srand(0x5A5A);
        simInitialized = true;
    }

    // Caminhada aleatoria suave em torno do valor atual, limitada a 0..100.0 C.
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        int16_t jitter = static_cast<int16_t>((rand() % 41) - 20); // -2.0 .. +2.0 C
        int16_t v = sensorTemps[i] + jitter;
        if (v < 0)    { v = 0; }
        if (v > 1000) { v = 1000; }
        sensorTemps[i] = v;
    }
}
#endif
