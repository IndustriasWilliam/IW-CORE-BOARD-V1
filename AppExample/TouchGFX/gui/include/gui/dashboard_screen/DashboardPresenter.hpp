#ifndef DASHBOARDPRESENTER_HPP
#define DASHBOARDPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>
#include <gui/common/SensorData.hpp>

using namespace touchgfx;

class DashboardView;

/**
 * Presenter do painel de sensores (Conceito B). Mantem as 8 temperaturas e a
 * mascara de selecao, e calcula as estatisticas (|delta|, media, desvio).
 */
class DashboardPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    DashboardPresenter(DashboardView& v);
    virtual ~DashboardPresenter() {}

    virtual void activate();
    virtual void deactivate();

    /** Chamado pelo Model a cada nova leitura dos sensores. */
    virtual void temperaturesUpdated(const int16_t* temps);

    /** Alterna a selecao de um sensor (callback vindo da View). */
    void toggleSensorSelection(uint8_t index, bool selected);

    const int16_t* getTemperatures() const { return temperatures; }
    uint8_t getSelectedMask() const { return selectedMask; }

    /** Acesso ao Model (para ler/gravar configuracoes a partir da View). */
    Model* getModel() { return model; }

private:
    DashboardPresenter();

    DashboardView& view;

    int16_t temperatures[iw::NUM_SENSORS];
    uint8_t selectedMask;

    void recomputeAndPublish();
};

#endif // DASHBOARDPRESENTER_HPP
