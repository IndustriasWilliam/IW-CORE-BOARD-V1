#include <gui/dashboard_screen/DashboardView.hpp>
#include <gui/dashboard_screen/DashboardPresenter.hpp>

DashboardPresenter::DashboardPresenter(DashboardView& v)
    : view(v), selectedMask(0)
{
    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        temperatures[i] = 0;
    }
    // selecao inicial de exemplo: S1 e S5
    selectedMask = (1u << 0) | (1u << 4);
}

void DashboardPresenter::activate()
{
    // Carrega o ultimo estado conhecido do Model.
    if (model != 0)
    {
        const int16_t* t = model->getSensorTemperatures();
        for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
        {
            temperatures[i] = t[i];
        }
        view.updateTemperatures(temperatures);
    }
    recomputeAndPublish();
}

void DashboardPresenter::deactivate()
{
}

void DashboardPresenter::temperaturesUpdated(const int16_t* temps)
{
    for (uint8_t i = 0; i < iw::NUM_SENSORS; i++)
    {
        temperatures[i] = temps[i];
    }
    view.updateTemperatures(temperatures);
    recomputeAndPublish();
}

void DashboardPresenter::toggleSensorSelection(uint8_t index, bool selected)
{
    if (index >= iw::NUM_SENSORS)
    {
        return;
    }
    if (selected) { selectedMask |=  (1u << index); }
    else          { selectedMask &= ~(1u << index); }
    recomputeAndPublish();
}

void DashboardPresenter::recomputeAndPublish()
{
    int16_t diff = iw::pairDifference(temperatures, selectedMask);
    int16_t mean = iw::average(temperatures, selectedMask);
    int16_t std  = iw::stdDeviation(temperatures, selectedMask);
    uint8_t count = iw::selectedCount(selectedMask);
    view.updateStats(diff, mean, std, count);
}
