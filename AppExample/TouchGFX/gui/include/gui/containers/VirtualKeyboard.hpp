#ifndef VIRTUAL_KEYBOARD_HPP
#define VIRTUAL_KEYBOARD_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>

using namespace touchgfx;

/**
 * Teclado virtual QWERTY desenhado com Box + TextArea (sem bitmaps).
 * Faz hit-testing por coordenadas (sem um Container por tecla) e dispara um
 * callback (acao, caractere) a cada toque liberado.
 *
 * Acoes: KEY_CHAR (caractere valido), KEY_BACKSPACE, KEY_ENTER.
 * Shift alterna maiusculas/minusculas e re-rotula as teclas.
 */
class VirtualKeyboard : public Container
{
public:
    enum KeyAction { KEY_CHAR = 0, KEY_BACKSPACE, KEY_ENTER };

    VirtualKeyboard();
    virtual ~VirtualKeyboard() {}

    /** Monta o teclado com a largura dada; a altura e fixa (5 fileiras). */
    void setup(uint16_t w);

    void setKeyCallback(GenericCallback<uint8_t, char>& cb) { keyCallback = &cb; }

    virtual void handleClickEvent(const ClickEvent& event);

    static const uint16_t KB_HEIGHT = 152;

private:
    static const uint8_t MAX_KEYS = 40;
    static const int16_t KEY_H = 28;
    static const int16_t VGAP = 3;

    struct KeyInfo
    {
        int16_t x, y, w, h;
        char baseChar;   // caractere base (minusculo) ou 0 para especiais
        uint8_t action;  // KeyAction
        bool isShift;    // tecla shift
    };

    uint16_t areaW;
    bool shift;
    uint8_t keyCount;

    KeyInfo keys[MAX_KEYS];
    Box keyBox[MAX_KEYS];
    TextAreaWithOneWildcard keyLbl[MAX_KEYS];
    Unicode::UnicodeChar keyBuf[MAX_KEYS][8];

    Box background;

    GenericCallback<uint8_t, char>* keyCallback;

    void addKey(int16_t x, int16_t y, int16_t w, char baseChar,
                uint8_t action, bool isShift, const char* fixedLabel);
    void relabel();
    int hitTest(int16_t lx, int16_t ly) const;
};

#endif // VIRTUAL_KEYBOARD_HPP
