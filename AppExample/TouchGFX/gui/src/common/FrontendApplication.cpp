#include <gui/common/FrontendApplication.hpp>
#include <touchgfx/canvas_widget_renderer/CanvasWidgetRenderer.hpp>

// Buffer usado pelo CanvasWidgetRenderer (necessario para widgets desenhados
// por canvas, como Line/Shape usados no grafico de linhas).
// Colocado na DTCMRAM (sem DMA) para liberar a RAM_D2 ao heap do newlib.
static uint8_t canvasBuffer[7200] __attribute__((section(".dtcm_data")));

FrontendApplication::FrontendApplication(Model& m, FrontendHeap& heap)
    : FrontendApplicationBase(m, heap)
{
    touchgfx::CanvasWidgetRenderer::setupBuffer(canvasBuffer, sizeof(canvasBuffer));
}
