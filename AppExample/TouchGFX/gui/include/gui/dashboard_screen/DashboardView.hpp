#ifndef DASHBOARDVIEW_HPP
#define DASHBOARDVIEW_HPP

#include <gui_generated/dashboard_screen/DashboardViewBase.hpp>
#include <gui/dashboard_screen/DashboardPresenter.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <gui/containers/StatusBar.hpp>
#include <gui/containers/SensorCard.hpp>
#include <gui/containers/FooterButton.hpp>
#include <gui/containers/TempLineChart.hpp>
#include <gui/containers/ConfigMenu.hpp>
#include <gui/containers/ConfigPanel.hpp>
#include <gui/containers/Spinner.hpp>
#include <gui/common/SensorData.hpp>

/**
 * Tela principal (Conceito B):
 * - StatusBar (bateria, wifi, relogio) no topo.
 * - Grade 2x4 com os 8 cards de sensores selecionaveis a esquerda.
 * - Painel de analise a direita: diferenca |delta|, media e desvio padrao
 *   calculados apenas sobre os sensores selecionados.
 */
class DashboardView : public DashboardViewBase
{
public:
    DashboardView();
    virtual ~DashboardView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void handleTickEvent();

    void updateTemperatures(const int16_t* temps);
    void updateStats(int16_t diffDeci, int16_t meanDeci, int16_t stdDeci, uint8_t count);

protected:
    static const uint16_t SCREEN_W = 480;
    static const uint16_t SCREEN_H = 272;
    static const uint16_t BAR_H = 28;
    static const uint16_t FOOTER_H = 30;

    enum FooterAction { ACTION_SELECT = 0, ACTION_GRAPH, ACTION_CONFIG };

    Box screenBg;
    Box analysisPanelBg;
    Box footerBg;

    enum ConfigSection { SEC_NONE = 0, SEC_NET, SEC_MQTT, SEC_FILE };

    StatusBar statusBar;
    SensorCard cards[iw::NUM_SENSORS];
    FooterButton footerButtons[3];
    TempLineChart graphChart;

    ConfigMenu configMenu;
    ConfigPanel configPanel;
    ConfigSection currentSection;

    Spinner spinner;
    int16_t spinnerHold; // <0 = aguardando job; >=0 = contagem para esconder resultado

    Callback<DashboardView, uint8_t, bool> selectionCallback;
    void onCardSelected(uint8_t index, bool selected);

    Callback<DashboardView, uint8_t> footerCallback;
    void onFooterAction(uint8_t actionId);

    Callback<DashboardView, uint8_t> configMenuCallback;
    void onConfigMenu(uint8_t actionId);

    Callback<DashboardView, uint8_t> configPanelCallback;
    void onConfigPanel(uint8_t actionId);

    TextArea selectedLabel;

    TextArea diffLabel;
    TextAreaWithOneWildcard diffValue;
    Unicode::UnicodeChar diffBuffer[10];

    TextArea meanLabel;
    TextAreaWithOneWildcard meanValue;
    Unicode::UnicodeChar meanBuffer[10];

    TextArea stdLabel;
    TextAreaWithOneWildcard stdValue;
    Unicode::UnicodeChar stdBuffer[10];

    void buildSensorGrid();
    void buildAnalysisPanel();
    void buildGraph();
    void buildFooter();
    void buildConfig();
    void buildSpinner();
    void showGraphMode(bool graph);
    void showConfigMenu();
    void openConfigSection(ConfigSection sec);
    void hideConfigOverlays();
    void formatDeci(Unicode::UnicodeChar* buf, uint16_t len, int16_t deci);
};

#endif // DASHBOARDVIEW_HPP
