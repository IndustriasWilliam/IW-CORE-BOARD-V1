#include <gui/containers/ConfigPanel.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>
#include <string.h>

ConfigPanel::ConfigPanel()
    : scrW(0), scrH(0), fieldsUsed(0), focusField(-1),
      kbCallback(this, &ConfigPanel::onKey),
      btnCallback(this, &ConfigPanel::onButton),
      actionCallback(0)
{
    setTouchable(true);
    for (uint8_t i = 0; i < MAX_FIELDS; i++)
    {
        editBuf[i][0] = '\0';
    }
}

void ConfigPanel::setup(int16_t screenW, int16_t screenH)
{
    scrW = screenW;
    scrH = screenH;
    setWidth(screenW);
    setHeight(screenH);

    background.setPosition(0, 0, screenW, screenH);
    background.setColor(touchgfx::Color::getColorFromRGB(0x0E, 0x11, 0x16));
    add(background);

    titleText.setPosition(12, 6, screenW - 220, 24);
    titleText.setColor(touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0));
    add(titleText);

    // Botoes do topo (direita)
    const int16_t bw = 64, bh = 22, by = 6, gap = 6;
    btnGenerate.setup(PANEL_GENERATE, TypedText(T_BTN_GENERATE), 84, bh);
    btnGenerate.setXY(screenW - 12 - 84, by);
    btnGenerate.setAction(btnCallback);
    add(btnGenerate);

    btnSave.setup(PANEL_SAVE, TypedText(T_BTN_SAVE), bw, bh);
    btnSave.setXY(screenW - 12 - 84 - gap - bw, by);
    btnSave.setAction(btnCallback);
    add(btnSave);

    btnBack.setup(PANEL_BACK, TypedText(T_BTN_BACK), bw, bh);
    btnBack.setXY(screenW - 12 - 84 - gap - bw - gap - bw, by);
    btnBack.setAction(btnCallback);
    add(btnBack);

    // Campos em 2 colunas (acima da area do teclado)
    boxH = 24;
    const int16_t contentW = screenW - 24;
    const int16_t colW = (contentW - 12) / 2;
    const int16_t col0X = 12;
    const int16_t col1X = 12 + colW + 12;
    const int16_t row0Y = 50;
    const int16_t row1Y = 92;

    for (uint8_t i = 0; i < MAX_FIELDS; i++)
    {
        uint8_t col = i % 2;
        uint8_t row = i / 2;
        boxX[i] = col ? col1X : col0X;
        boxY[i] = row ? row1Y : row0Y;
        boxW[i] = colW;

        fieldLabel[i].setColor(touchgfx::Color::getColorFromRGB(0x9B, 0xA6, 0xB2));
        fieldLabel[i].setPosition(boxX[i], boxY[i] - 16, colW, 14);
        add(fieldLabel[i]);

        fieldBox[i].setPosition(boxX[i], boxY[i], colW, boxH);
        fieldBox[i].setColor(touchgfx::Color::getColorFromRGB(0x16, 0x1B, 0x22));
        add(fieldBox[i]);

        fieldValue[i].setColor(touchgfx::Color::getColorFromRGB(0xE6, 0xEA, 0xF0));
        fieldValue[i].setPosition(boxX[i] + 6, boxY[i] + (boxH - 16) / 2, colW - 12, 16);
        fieldValue[i].setTypedText(TypedText(T_FIELD_VALUE));
        fieldValue[i].setWildcard(fieldValueBuf[i]);
        Unicode::strncpy(fieldValueBuf[i], "", FIELD_MAX);
        add(fieldValue[i]);
    }

    // Teclado (oculto por padrao)
    keyboard.setup(screenW);
    keyboard.setXY(0, screenH - VirtualKeyboard::KB_HEIGHT);
    keyboard.setKeyCallback(kbCallback);
    keyboard.setVisible(false);
    add(keyboard);
}

void ConfigPanel::configure(TypedText title, const TypedText* labels,
                            uint8_t count, bool showGenerate)
{
    titleText.setTypedText(title);
    titleText.invalidate();

    if (count > MAX_FIELDS) { count = MAX_FIELDS; }
    fieldsUsed = count;

    for (uint8_t i = 0; i < MAX_FIELDS; i++)
    {
        bool used = (i < count);
        if (used) { fieldLabel[i].setTypedText(labels[i]); }
        fieldLabel[i].setVisible(used);
        fieldBox[i].setVisible(used);
        fieldValue[i].setVisible(used);
    }

    btnGenerate.setVisible(showGenerate);

    setFocus(-1); // teclado oculto ao abrir
    invalidate();
}

void ConfigPanel::setFieldText(uint8_t idx, const char* text)
{
    if (idx >= MAX_FIELDS) { return; }
    strncpy(editBuf[idx], text, FIELD_MAX);
    editBuf[idx][FIELD_MAX] = '\0';
    refreshField(idx);
}

void ConfigPanel::refreshField(uint8_t idx)
{
    Unicode::strncpy(fieldValueBuf[idx], editBuf[idx], FIELD_MAX);
    fieldValue[idx].invalidate();
}

void ConfigPanel::showKeyboard(bool show)
{
    keyboard.setVisible(show);
    keyboard.invalidate();
}

void ConfigPanel::setFocus(int8_t idx)
{
    if (idx >= (int8_t)fieldsUsed) { idx = -1; }
    focusField = idx;
    for (uint8_t i = 0; i < MAX_FIELDS; i++)
    {
        bool f = ((int8_t)i == focusField);
        fieldBox[i].setColor(f
            ? touchgfx::Color::getColorFromRGB(0x22, 0x30, 0x3F)
            : touchgfx::Color::getColorFromRGB(0x16, 0x1B, 0x22));
        fieldBox[i].invalidate();
    }
    showKeyboard(idx >= 0);
}

void ConfigPanel::onKey(uint8_t action, char c)
{
    if (focusField < 0) { return; }
    char* buf = editBuf[focusField];
    size_t len = strlen(buf);

    switch (action)
    {
    case VirtualKeyboard::KEY_CHAR:
        if (len < FIELD_MAX)
        {
            buf[len] = c;
            buf[len + 1] = '\0';
            refreshField(focusField);
        }
        break;
    case VirtualKeyboard::KEY_BACKSPACE:
        if (len > 0)
        {
            buf[len - 1] = '\0';
            refreshField(focusField);
        }
        break;
    case VirtualKeyboard::KEY_ENTER:
        if (focusField + 1 < (int8_t)fieldsUsed)
        {
            setFocus(focusField + 1); // proximo campo
        }
        else
        {
            setFocus(-1);             // ultimo: esconde o teclado
        }
        break;
    default:
        break;
    }
}

void ConfigPanel::onButton(uint8_t id)
{
    setFocus(-1); // esconde o teclado ao usar os botoes
    if (actionCallback && actionCallback->isValid())
    {
        actionCallback->execute(id);
    }
}

void ConfigPanel::handleClickEvent(const ClickEvent& event)
{
    if (event.getType() != ClickEvent::RELEASED)
    {
        return;
    }
    int16_t x = event.getX();
    int16_t y = event.getY();
    for (uint8_t i = 0; i < fieldsUsed; i++)
    {
        if (x >= boxX[i] && x < boxX[i] + boxW[i] &&
            y >= boxY[i] && y < boxY[i] + boxH)
        {
            setFocus((int8_t)i);
            return;
        }
    }
    // tocou fora dos campos: esconde o teclado
    setFocus(-1);
}
