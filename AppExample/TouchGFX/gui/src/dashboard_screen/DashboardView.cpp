#include <gui/dashboard_screen/DashboardView.hpp>
#include <gui/common/ReportJob.h>
#include <gui/model/Model.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>
#include <stdlib.h>
#include <stdio.h>

DashboardView::DashboardView()
    : currentSection(SEC_NONE),
      spinnerHold(-1),
      selectionCallback(this, &DashboardView::onCardSelected),
      footerCallback(this, &DashboardView::onFooterAction),
      configMenuCallback(this, &DashboardView::onConfigMenu),
      configPanelCallback(this, &DashboardView::onConfigPanel)
{
    screenBg.setPosition(0, 0, SCREEN_W, SCREEN_H);
    screenBg.setColor(touchgfx::Color::getColorFromRGB(0x0E, 0x11, 0x16));
    add(screenBg);

    statusBar.setXY(0, 0);
    add(statusBar);

    buildSensorGrid();
    buildAnalysisPanel();
    buildGraph();
    buildFooter();
    buildConfig();
    buildSpinner();

    showGraphMode(false);    // inicia no modo de selecao
    hideConfigOverlays();    // overlays de config ocultos
}

void DashboardView::buildSpinner()
{
    spinner.setup(SCREEN_W, SCREEN_H);
    spinner.setVisible(false);
    add(spinner); // adicionado por ultimo: fica acima de tudo
}

void DashboardView::handleTickEvent()
{
    DashboardViewBase::handleTickEvent();

    if (!spinner.isVisible())
    {
        return;
    }

    spinner.tick();

    if (spinnerHold < 0)
    {
        // aguardando o termino do job na task de fundo
        int st = reportJob_state();
        if (st == REPORT_DONE_OK)
        {
            spinner.setMessage(TypedText(T_REPORT_OK));
            reportJob_ack();
            spinnerHold = 90; // ~1.5 s a 60 fps
        }
        else if (st == REPORT_DONE_FAIL)
        {
            spinner.setMessage(TypedText(T_REPORT_FAIL));
            reportJob_ack();
            spinnerHold = 90;
        }
    }
    else
    {
        if (--spinnerHold <= 0)
        {
            spinner.setVisible(false);
            spinner.invalidate();
            spinnerHold = -1;
        }
    }
}

void DashboardView::buildSensorGrid()
{
    const uint16_t gridX = 6;
    const uint16_t gridY = BAR_H + 4;
    const uint16_t colGap = 6;
    const uint16_t rowGap = 4;
    const uint16_t cardW = 125;
    const uint16_t cardH = 46;

    static const char* labels[iw::NUM_SENSORS] =
        { "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8" };

    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        uint8_t col = i % 2;
        uint8_t row = i / 2;
        Unicode::UnicodeChar lbl[6];
        Unicode::strncpy(lbl, labels[i], 6);

        cards[i].setup(i, lbl);
        cards[i].setXY(gridX + col * (cardW + colGap),
                       gridY + row * (cardH + rowGap));
        cards[i].setSelectionAction(selectionCallback);
        add(cards[i]);
    }
}

void DashboardView::buildAnalysisPanel()
{
    const uint16_t panelX = 272;
    const uint16_t panelY = BAR_H + 4;
    const uint16_t panelW = SCREEN_W - panelX - 4;
    const uint16_t panelH = SCREEN_H - FOOTER_H - panelY - 4;

    analysisPanelBg.setPosition(panelX, panelY, panelW, panelH);
    analysisPanelBg.setColor(touchgfx::Color::getColorFromRGB(0x12, 0x17, 0x1E));
    add(analysisPanelBg);

    const uint16_t innerX = panelX + 10;
    const uint16_t halfW = (panelW - 20) / 2;

    selectedLabel.setPosition(innerX, panelY + 6, panelW - 20, 16);
    selectedLabel.setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
    selectedLabel.setTypedText(TypedText(T_ANALYSIS_SELECTED));
    add(selectedLabel);

    diffLabel.setPosition(innerX, panelY + 30, panelW - 20, 14);
    diffLabel.setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
    diffLabel.setTypedText(TypedText(T_ANALYSIS_DIFF_LABEL));
    add(diffLabel);

    diffValue.setPosition(innerX, panelY + 44, panelW - 20, 22);
    diffValue.setColor(touchgfx::Color::getColorFromRGB(0xEF, 0x9F, 0x27));
    diffValue.setTypedText(TypedText(T_ANALYSIS_VALUE)); // wildcard <string>
    diffValue.setWildcard(diffBuffer);
    Unicode::strncpy(diffBuffer, "--", 10);
    add(diffValue);

    meanLabel.setPosition(innerX, panelY + 74, halfW, 14);
    meanLabel.setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
    meanLabel.setTypedText(TypedText(T_ANALYSIS_MEAN_LABEL));
    add(meanLabel);

    meanValue.setPosition(innerX, panelY + 88, halfW, 20);
    meanValue.setColor(touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0));
    meanValue.setTypedText(TypedText(T_ANALYSIS_VALUE));
    meanValue.setWildcard(meanBuffer);
    Unicode::strncpy(meanBuffer, "--", 10);
    add(meanValue);

    stdLabel.setPosition(innerX + halfW, panelY + 74, halfW, 14);
    stdLabel.setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
    stdLabel.setTypedText(TypedText(T_ANALYSIS_STD_LABEL));
    add(stdLabel);

    stdValue.setPosition(innerX + halfW, panelY + 88, halfW, 20);
    stdValue.setColor(touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0));
    stdValue.setTypedText(TypedText(T_ANALYSIS_VALUE));
    stdValue.setWildcard(stdBuffer);
    Unicode::strncpy(stdBuffer, "--", 10);
    add(stdValue);
}

void DashboardView::buildGraph()
{
    const uint16_t gx = 6;
    const uint16_t gy = BAR_H + 4;
    const uint16_t gw = SCREEN_W - 12;
    const uint16_t gh = SCREEN_H - FOOTER_H - gy - 4;

    graphChart.setup(gw, gh);
    graphChart.setXY(gx, gy);
    add(graphChart);
}

static uint8_t maskFromPresenter(DashboardPresenter* p)
{
    return (p != 0) ? p->getSelectedMask() : 0;
}

void DashboardView::showGraphMode(bool graph)
{
    // widgets do modo "selecao" (grade + painel de analise)
    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        cards[i].setVisible(!graph);
    }
    analysisPanelBg.setVisible(!graph);
    selectedLabel.setVisible(!graph);
    diffLabel.setVisible(!graph);
    diffValue.setVisible(!graph);
    meanLabel.setVisible(!graph);
    meanValue.setVisible(!graph);
    stdLabel.setVisible(!graph);
    stdValue.setVisible(!graph);

    // widget do modo "grafico"
    graphChart.setVisible(graph);
    if (graph)
    {
        graphChart.redraw(maskFromPresenter(presenter));
    }

    invalidate();
}

void DashboardView::buildFooter()
{
    const int16_t footerY = SCREEN_H - FOOTER_H;

    footerBg.setPosition(0, footerY, SCREEN_W, FOOTER_H);
    footerBg.setColor(touchgfx::Color::getColorFromRGB(0x16, 0x1B, 0x22));
    add(footerBg);

    const uint16_t btnW = 120;
    const uint16_t btnH = 22;
    const uint16_t gap = 12;
    const int16_t totalW = 3 * btnW + 2 * gap;
    const int16_t startX = (SCREEN_W - totalW) / 2;
    const int16_t btnY = footerY + (FOOTER_H - btnH) / 2;

    TypedText labels[3] = { TypedText(T_FOOTER_SELECT),
                            TypedText(T_FOOTER_GRAPH),
                            TypedText(T_FOOTER_CONFIG) };

    for (uint8_t i = 0; i < 3; i++)
    {
        footerButtons[i].setup(i, labels[i], btnW, btnH);
        footerButtons[i].setXY(startX + i * (btnW + gap), btnY);
        footerButtons[i].setAction(footerCallback);
        add(footerButtons[i]);
    }
    footerButtons[ACTION_SELECT].setActive(true);
}

void DashboardView::onFooterAction(uint8_t actionId)
{
    // realca a aba ativa
    for (uint8_t i = 0; i < 3; i++)
    {
        footerButtons[i].setActive(i == actionId);
    }

    switch (actionId)
    {
    case ACTION_SELECT:
        showGraphMode(false); // grade + painel de analise
        break;
    case ACTION_GRAPH:
        showGraphMode(true);  // grafico de barras dos 8 sensores
        break;
    case ACTION_CONFIG:
        showConfigMenu();
        break;
    }
}

void DashboardView::buildConfig()
{
    configMenu.setup(SCREEN_W, SCREEN_H);
    configMenu.setActionCallback(configMenuCallback);
    add(configMenu);

    configPanel.setup(SCREEN_W, SCREEN_H);
    configPanel.setActionCallback(configPanelCallback);
    add(configPanel);
}

void DashboardView::hideConfigOverlays()
{
    configMenu.setVisible(false);
    configPanel.setVisible(false);
    currentSection = SEC_NONE;
}

void DashboardView::showConfigMenu()
{
    configPanel.setVisible(false);
    configMenu.setVisible(true);
    configMenu.invalidate();
}

void DashboardView::openConfigSection(ConfigSection sec)
{
    currentSection = sec;
    Model* m = (presenter != 0) ? presenter->getModel() : 0;

    switch (sec)
    {
    case SEC_NET:
    {
        TypedText labels[2] = { TypedText(T_LBL_SSID), TypedText(T_LBL_PASS) };
        configPanel.configure(TypedText(T_CFG_NET_TITLE), labels, 2, false);
        if (m != 0)
        {
            configPanel.setFieldText(0, m->getWifiSsid());
            configPanel.setFieldText(1, m->getWifiPassword());
        }
        break;
    }

    case SEC_MQTT:
    {
        TypedText labels[2] = { TypedText(T_LBL_BROKER), TypedText(T_LBL_PORT) };
        configPanel.configure(TypedText(T_CFG_MQTT_TITLE), labels, 2, false);
        if (m != 0)
        {
            configPanel.setFieldText(0, m->getMqttBroker());
            char portStr[8];
            snprintf(portStr, sizeof(portStr), "%u", (unsigned)m->getMqttPort());
            configPanel.setFieldText(1, portStr);
        }
        break;
    }

    case SEC_FILE:
    {
        TypedText labels[4] = { TypedText(T_LBL_CLIENT), TypedText(T_LBL_LOCAL),
                                TypedText(T_LBL_OPERATOR), TypedText(T_LBL_FILE) };
        configPanel.configure(TypedText(T_CFG_FILE_TITLE), labels, 4, true);
        if (m != 0)
        {
            configPanel.setFieldText(0, m->getReportClient());
            configPanel.setFieldText(1, m->getReportLocation());
            configPanel.setFieldText(2, m->getReportOperator());
            configPanel.setFieldText(3, m->getReportFilename());
        }
        break;
    }

    default:
        break;
    }

    configMenu.setVisible(false);
    configPanel.setVisible(true);
    configPanel.invalidate();
}

void DashboardView::onConfigMenu(uint8_t actionId)
{
    switch (actionId)
    {
    case ConfigMenu::MENU_NETWORK: openConfigSection(SEC_NET);  break;
    case ConfigMenu::MENU_MQTT:    openConfigSection(SEC_MQTT); break;
    case ConfigMenu::MENU_FILE:    openConfigSection(SEC_FILE); break;
    case ConfigMenu::MENU_BACK:
    default:
        hideConfigOverlays();
        invalidate();
        break;
    }
}

void DashboardView::onConfigPanel(uint8_t actionId)
{
    Model* m = (presenter != 0) ? presenter->getModel() : 0;

    if (actionId == ConfigPanel::PANEL_SAVE)
    {
        if (m != 0)
        {
            switch (currentSection)
            {
            case SEC_NET:
                m->setWifiSsid(configPanel.getFieldText(0));
                m->setWifiPassword(configPanel.getFieldText(1));
                break;
            case SEC_MQTT:
                m->setMqttBroker(configPanel.getFieldText(0));
                m->setMqttPort(static_cast<uint16_t>(atoi(configPanel.getFieldText(1))));
                break;
            case SEC_FILE:
                m->setReportClient(configPanel.getFieldText(0));
                m->setReportLocation(configPanel.getFieldText(1));
                m->setReportOperator(configPanel.getFieldText(2));
                m->setReportFilename(configPanel.getFieldText(3));
                break;
            default:
                break;
            }
        }
        showConfigMenu();
    }
    else if (actionId == ConfigPanel::PANEL_GENERATE)
    {
        if (m != 0)
        {
            // grava os campos do formulario no Model
            m->setReportClient(configPanel.getFieldText(0));
            m->setReportLocation(configPanel.getFieldText(1));
            m->setReportOperator(configPanel.getFieldText(2));
            m->setReportFilename(configPanel.getFieldText(3));

            // snapshot do historico temporal (valores + tempos) para o grafico
            static int16_t  histBuf[Model::HIST_LEN * 8];
            static uint32_t histTime[Model::HIST_LEN];
            uint8_t histCols = m->snapshotHistory(histBuf, histTime, Model::HIST_LEN);

            // dispara a geracao do HTML na task de fundo e mostra o spinner
            reportJob_request(presenter->getTemperatures(),
                              presenter->getSelectedMask(),
                              m->getReportFilename(),
                              m->getReportClient(),
                              m->getReportLocation(),
                              m->getReportOperator(),
                              histBuf, histTime, histCols);
            spinner.setMessage(TypedText(T_REPORT_BUSY));
            spinnerHold = -1;
            spinner.setVisible(true);
            spinner.invalidate();
        }
    }
    else // PANEL_BACK
    {
        showConfigMenu();
    }
}

void DashboardView::setupScreen()
{
    DashboardViewBase::setupScreen();
    if (presenter != 0)
    {
        updateTemperatures(presenter->getTemperatures());
    }
}

void DashboardView::tearDownScreen()
{
    DashboardViewBase::tearDownScreen();
}

void DashboardView::onCardSelected(uint8_t index, bool selected)
{
    if (presenter != 0)
    {
        presenter->toggleSensorSelection(index, selected);
    }
}

void DashboardView::updateTemperatures(const int16_t* temps)
{
    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        cards[i].setTemperature(temps[i]);
    }
    // acumula historico para a serie temporal; redesenha se o grafico estiver ativo
    graphChart.addSample(temps);
    if (graphChart.isVisible())
    {
        graphChart.redraw(maskFromPresenter(presenter));
    }
}

void DashboardView::formatDeci(Unicode::UnicodeChar* buf, uint16_t len, int16_t deci)
{
    int16_t whole = deci / 10;
    int16_t frac = deci % 10;
    if (frac < 0) { frac = -frac; }
    Unicode::snprintf(buf, len, "%d.%d", whole, frac);
}

void DashboardView::updateStats(int16_t diffDeci, int16_t meanDeci,
                                int16_t stdDeci, uint8_t count)
{
    // diferenca so com EXATAMENTE 2 sensores selecionados
    if (count != 2) { Unicode::strncpy(diffBuffer, "--", 10); }
    else            { formatDeci(diffBuffer, 10, diffDeci); }
    diffValue.invalidate();

    if (count == 0)
    {
        Unicode::strncpy(meanBuffer, "--", 10);
        Unicode::strncpy(stdBuffer, "--", 10);
    }
    else
    {
        formatDeci(meanBuffer, 10, meanDeci);
        formatDeci(stdBuffer, 10, stdDeci);
    }
    meanValue.invalidate();
    stdValue.invalidate();
}
