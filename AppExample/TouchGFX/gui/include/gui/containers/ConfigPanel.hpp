#ifndef CONFIG_PANEL_HPP
#define CONFIG_PANEL_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <gui/containers/FooterButton.hpp>
#include <gui/containers/VirtualKeyboard.hpp>

using namespace touchgfx;

/**
 * Painel de configuracao reutilizavel (overlay full-screen) em formato de
 * FORMULARIO: ate 4 campos em 2 colunas, botoes Voltar/Salvar (e opcional
 * "Gerar"). O teclado virtual fica OCULTO por padrao e aparece ao tocar num
 * campo; some ao confirmar (Enter no ultimo campo), ao tocar fora dos campos
 * ou ao usar os botoes.
 */
class ConfigPanel : public Container
{
public:
    enum PanelAction { PANEL_SAVE = 0, PANEL_BACK, PANEL_GENERATE };

    static const uint8_t MAX_FIELDS = 4;

    ConfigPanel();
    virtual ~ConfigPanel() {}

    void setup(int16_t screenW, int16_t screenH);

    /**
     * Configura o painel.
     * @param title    titulo.
     * @param labels   vetor de rotulos dos campos (TypedText).
     * @param count    numero de campos (1..MAX_FIELDS).
     * @param showGenerate mostra o botao "Gerar".
     */
    void configure(TypedText title, const TypedText* labels, uint8_t count,
                   bool showGenerate);

    void setFieldText(uint8_t idx, const char* text);
    const char* getFieldText(uint8_t idx) const { return editBuf[idx]; }

    void setActionCallback(GenericCallback<uint8_t>& cb) { actionCallback = &cb; }

    virtual void handleClickEvent(const ClickEvent& event);

private:
    static const uint8_t FIELD_MAX = 39;

    int16_t scrW, scrH;
    uint8_t fieldsUsed;
    int8_t  focusField; // -1 = nenhum

    Box background;
    TextArea titleText;

    TextArea fieldLabel[MAX_FIELDS];
    Box fieldBox[MAX_FIELDS];
    TextAreaWithOneWildcard fieldValue[MAX_FIELDS];
    Unicode::UnicodeChar fieldValueBuf[MAX_FIELDS][FIELD_MAX + 1];
    char editBuf[MAX_FIELDS][FIELD_MAX + 1];
    int16_t boxX[MAX_FIELDS], boxY[MAX_FIELDS], boxW[MAX_FIELDS], boxH;

    FooterButton btnSave;
    FooterButton btnBack;
    FooterButton btnGenerate;

    VirtualKeyboard keyboard;

    Callback<ConfigPanel, uint8_t, char> kbCallback;
    void onKey(uint8_t action, char c);

    Callback<ConfigPanel, uint8_t> btnCallback;
    void onButton(uint8_t id);

    GenericCallback<uint8_t>* actionCallback;

    void refreshField(uint8_t idx);
    void setFocus(int8_t idx);   // -1 esconde o teclado
    void showKeyboard(bool show);
};

#endif // CONFIG_PANEL_HPP
