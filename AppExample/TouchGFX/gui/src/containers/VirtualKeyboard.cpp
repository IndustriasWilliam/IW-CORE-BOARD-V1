#include <gui/containers/VirtualKeyboard.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>

VirtualKeyboard::VirtualKeyboard()
    : areaW(0), shift(false), keyCount(0), keyCallback(0)
{
    setTouchable(true); // recebe os toques e faz hit-testing por coordenadas
    background.setColor(touchgfx::Color::getColorFromRGB(0x0E, 0x11, 0x16));
    add(background);
}

void VirtualKeyboard::addKey(int16_t x, int16_t y, int16_t w, char baseChar,
                             uint8_t action, bool isShift, const char* fixedLabel)
{
    if (keyCount >= MAX_KEYS)
    {
        return;
    }
    uint8_t i = keyCount;
    keys[i].x = x;
    keys[i].y = y;
    keys[i].w = w;
    keys[i].h = KEY_H;
    keys[i].baseChar = baseChar;
    keys[i].action = action;
    keys[i].isShift = isShift;

    keyBox[i].setPosition(x, y, w, KEY_H);
    keyBox[i].setColor(touchgfx::Color::getColorFromRGB(0x1F, 0x26, 0x30));
    add(keyBox[i]);

    keyLbl[i].setPosition(x, y + (KEY_H - 16) / 2, w, 16);
    keyLbl[i].setColor(touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0));
    keyLbl[i].setTypedText(TypedText(T_KEY_LABEL)); // wildcard <string>, alinhado ao centro
    keyLbl[i].setWildcard(keyBuf[i]);
    if (fixedLabel != 0)
    {
        Unicode::strncpy(keyBuf[i], fixedLabel, 8);
    }
    else
    {
        char c[2] = { baseChar, 0 };
        Unicode::strncpy(keyBuf[i], c, 8);
    }
    add(keyLbl[i]);

    keyCount++;
}

void VirtualKeyboard::setup(uint16_t w)
{
    areaW = w;
    setWidth(w);
    setHeight(KB_HEIGHT);
    background.setPosition(0, 0, w, KB_HEIGHT);

    keyCount = 0;

    const int16_t gap = 2;
    const int16_t kw = static_cast<int16_t>((w - 11 * gap) / 10); // 10 colunas
    const int16_t startX = gap;

    int16_t y = gap;

    // Fileira 0: digitos
    const char* row0 = "1234567890";
    for (int i = 0; i < 10; i++)
    {
        addKey(startX + i * (kw + gap), y, kw, row0[i], KEY_CHAR, false, 0);
    }
    y += KEY_H + VGAP;

    // Fileira 1: q..p
    const char* row1 = "qwertyuiop";
    for (int i = 0; i < 10; i++)
    {
        addKey(startX + i * (kw + gap), y, kw, row1[i], KEY_CHAR, false, 0);
    }
    y += KEY_H + VGAP;

    // Fileira 2: a..l (9 teclas, leve indentacao)
    const char* row2 = "asdfghjkl";
    int16_t x2 = startX + (kw + gap) / 2;
    for (int i = 0; i < 9; i++)
    {
        addKey(x2 + i * (kw + gap), y, kw, row2[i], KEY_CHAR, false, 0);
    }
    y += KEY_H + VGAP;

    // Fileira 3: Shift + z..m (7) + Backspace
    const char* row3 = "zxcvbnm";
    int16_t wideW = static_cast<int16_t>(kw * 1.5f);
    int16_t x3 = startX;
    addKey(x3, y, wideW, 0, KEY_CHAR, true, "shift");
    x3 += wideW + gap;
    for (int i = 0; i < 7; i++)
    {
        addKey(x3, y, kw, row3[i], KEY_CHAR, false, 0);
        x3 += kw + gap;
    }
    addKey(x3, y, wideW, 0, KEY_BACKSPACE, false, "del");
    y += KEY_H + VGAP;

    // Fileira 4: simbolos + espaco (largo) + OK(enter)
    int16_t x4 = startX;
    const char* syms = "@.-_/:";
    for (int i = 0; i < 6; i++)
    {
        addKey(x4, y, kw, syms[i], KEY_CHAR, false, 0);
        x4 += kw + gap;
    }
    int16_t spaceW = static_cast<int16_t>(w - x4 - gap - (wideW + gap));
    addKey(x4, y, spaceW, ' ', KEY_CHAR, false, "espaco");
    x4 += spaceW + gap;
    addKey(x4, y, wideW, 0, KEY_ENTER, false, "OK");

    relabel();
}

void VirtualKeyboard::relabel()
{
    for (uint8_t i = 0; i < keyCount; i++)
    {
        if (keys[i].action == KEY_CHAR && keys[i].baseChar != 0 &&
            !keys[i].isShift)
        {
            char c = keys[i].baseChar;
            // letras: aplica shift; demais (digitos/simbolos/espaco) inalterados
            if (shift && c >= 'a' && c <= 'z')
            {
                c = static_cast<char>(c - 'a' + 'A');
            }
            if (c != ' ') // a tecla de espaco mantem o rotulo "espaco"
            {
                char s[2] = { c, 0 };
                Unicode::strncpy(keyBuf[i], s, 8);
                keyLbl[i].invalidate();
            }
        }
    }
}

int VirtualKeyboard::hitTest(int16_t lx, int16_t ly) const
{
    for (uint8_t i = 0; i < keyCount; i++)
    {
        if (lx >= keys[i].x && lx < keys[i].x + keys[i].w &&
            ly >= keys[i].y && ly < keys[i].y + keys[i].h)
        {
            return i;
        }
    }
    return -1;
}

void VirtualKeyboard::handleClickEvent(const ClickEvent& event)
{
    if (event.getType() != ClickEvent::RELEASED)
    {
        return;
    }

    int i = hitTest(event.getX(), event.getY());
    if (i < 0)
    {
        return;
    }

    if (keys[i].isShift)
    {
        shift = !shift;
        relabel();
        return;
    }

    if (!keyCallback || !keyCallback->isValid())
    {
        return;
    }

    switch (keys[i].action)
    {
    case KEY_BACKSPACE:
        keyCallback->execute(KEY_BACKSPACE, 0);
        break;
    case KEY_ENTER:
        keyCallback->execute(KEY_ENTER, 0);
        break;
    case KEY_CHAR:
    default:
    {
        char c = keys[i].baseChar;
        if (shift && c >= 'a' && c <= 'z')
        {
            c = static_cast<char>(c - 'a' + 'A');
        }
        keyCallback->execute(KEY_CHAR, c);
        break;
    }
    }
}
