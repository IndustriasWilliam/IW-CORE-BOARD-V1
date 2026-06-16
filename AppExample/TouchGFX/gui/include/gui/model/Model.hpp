#ifndef MODEL_HPP
#define MODEL_HPP

#include <stdint.h>

class ModelListener;

class Model
{
public:
    Model();

    void bind(ModelListener* listener)
    {
        modelListener = listener;
    }

    void tick();

    /** Define as 8 temperaturas (decimos de grau) e notifica o presenter. */
    void setSensorTemperatures(const int16_t* temps);

    /** Acesso ao ultimo conjunto de leituras (8 valores, decimos de grau). */
    const int16_t* getSensorTemperatures() const { return sensorTemps; }

    /** Numero maximo de amostras no historico temporal. */
    static const uint8_t HIST_LEN = 32;

    /**
     * Copia o historico temporal (cronologico, mais antigo -> mais novo).
     * 'dst' recebe as temperaturas no layout dst[amostra*8 + sensor]; 'dstTime'
     * recebe o epoch (s) de cada amostra. Copia ate maxCols colunas.
     * Retorna o numero de amostras (colunas) copiadas.
     */
    uint8_t snapshotHistory(int16_t* dst, uint32_t* dstTime, uint8_t maxCols) const;

    /** Inicializa o MAX31865 (hardware). Chamar uma vez no boot. */
    void hwInit();
    /**
     * Le um canal por chamada (round-robin via shift register), com pipeline:
     * le o canal selecionado na chamada anterior e seleciona o proximo. Ao
     * completar um ciclo dos 8 sensores, atualiza o historico e notifica a GUI.
     * Deve ser chamada periodicamente de uma task de fundo (defaultTask), com
     * um atraso entre chamadas para acomodar a conversao do RTD (~50-70 ms).
     */
    void hwPollStep();

    /* ---- Configuracoes (persistidas em RAM; integre com flash/SD se desejar) ---- */
    void setWifiSsid(const char* s);
    const char* getWifiSsid() const { return wifiSsid; }
    void setWifiPassword(const char* s);
    const char* getWifiPassword() const { return wifiPass; }

    void setMqttBroker(const char* s);
    const char* getMqttBroker() const { return mqttBroker; }
    void setMqttPort(uint16_t p) { mqttPort = p; }
    uint16_t getMqttPort() const { return mqttPort; }

    void setReportFilename(const char* s);
    const char* getReportFilename() const { return reportFilename; }

    /* ---- Metadados do relatorio ---- */
    void setReportClient(const char* s);
    const char* getReportClient() const { return reportClient; }
    void setReportLocation(const char* s);
    const char* getReportLocation() const { return reportLocation; }
    void setReportOperator(const char* s);
    const char* getReportOperator() const { return reportOperator; }

protected:
    ModelListener* modelListener;

    static const uint8_t NUM_SENSORS = 8;
    int16_t sensorTemps[NUM_SENSORS];

    // historico temporal (cronologico; coluna 0 = mais antiga)
    int16_t hist[HIST_LEN][NUM_SENSORS];
    uint32_t histTime[HIST_LEN]; // epoch (s) de cada amostra
    uint8_t histCount;
    void pushHistory();

    char wifiSsid[33];
    char wifiPass[65];
    char mqttBroker[64];
    uint16_t mqttPort;
    char reportFilename[40];
    char reportClient[40];
    char reportLocation[40];
    char reportOperator[40];

#ifdef SIMULATOR
    // Geracao de dados de teste (somente no simulador)
    uint32_t simTickCounter;
    bool simInitialized;
    void simGenerateTemperatures();
#endif
};

#endif // MODEL_HPP
