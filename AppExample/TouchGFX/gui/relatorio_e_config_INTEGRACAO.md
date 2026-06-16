# Relatório PDF (PDFGen + FatFs) e Telas de Configuração

## 1. Ponte stdio → FatFs (já implementada)

`Core/Src/syscalls.c` foi reescrito para que descritores de arquivo >= 3 sejam
roteados ao FatFs (`f_open/f_read/f_write/f_lseek/f_close`), mantendo 0/1/2 no
console (UART). Assim a `PDFGen`, que usa `fopen/fwrite/fputc`, grava direto no
cartão SD sem alterações na lib.

- Tabela de até 4 arquivos abertos simultaneamente (`FAT_MAX_OPEN`).
- `_open` converte flags POSIX (de `fopen`) para modos FatFs.
- Inclui `ff.h` e `<fcntl.h>`.

## 2. Geração de relatório

`gui/src/common/ReportGenerator.cpp` (`iw::generateTemperatureReport`) monta um
PDF A4 com título, data/hora, tabela dos 8 sensores e estatísticas dos
selecionados (média, desvio, diferença), salvando via `pdf_save(pdf, caminho)`.
O caminho usa o nome configurado (ex.: `0:/relatorio.pdf`).

Disparo: na tela **Arquivo** do menu de config, botão **Gerar PDF**.

## 3. Telas de configuração

Implementadas como overlays full-screen na própria `Dashboard` (sem transições
do Designer). Botão **Config** do rodapé abre o `ConfigMenu` com três botões:

- **Rede / WiFi** → SSID + Senha
- **Broker MQTT** → Broker (IP/host) + Porta
- **Arquivo do relatório** → Nome do arquivo + botão **Gerar PDF**

Cada painel (`ConfigPanel`) tem campos editáveis por um **teclado virtual
QWERTY** (`VirtualKeyboard`), com Salvar/Voltar. Os valores são persistidos no
`Model` (`setWifiSsid`, `setMqttBroker`, `setMqttPort`, `setReportFilename`...).

Novos arquivos:
```
gui/include|src/common/ReportGenerator.*
gui/include|src/containers/VirtualKeyboard.*
gui/include|src/containers/ConfigPanel.*
gui/include|src/containers/ConfigMenu.*
```

## 4. PASSOS DE BUILD (obrigatório)

A `PDFGen` está fora do diretório varrido pelo TouchGFX (`gui/src`), então
precisa ser adicionada ao projeto STM32 (CubeIDE/Makefile/CMake):

1. **Fonte**: incluir `Middlewares/Third_Party/PDFGen/pdfgen.c` na lista de
   compilação.
2. **Include path**: adicionar `Middlewares/Third_Party/PDFGen`.
   - No CubeIDE: Project ▸ Properties ▸ C/C++ Build ▸ Settings ▸ Include paths
     e Source Location (ou marcar a pasta como Source Folder).
3. **Textos**: rodar **Generate Code** no TouchGFX (novos `T_KEY_LABEL`,
   `T_FIELD_VALUE`, `T_BTN_*`, `T_CFG_*`, `T_LBL_*`).
4. **SD montado**: garanta `f_mount(&SDFatFS, SDPath, 1)` antes de gerar o PDF
   (normalmente no início da app). `MX_FATFS_Init()` só linka o driver.

## 5. Simulador

A macro `SIMULATOR` é definida pelo TouchGFX no simulador. Lá o `fopen` do PC
grava o PDF no diretório de trabalho do simulador (não há SD). No hardware, sem
`SIMULATOR`, o stdio cai no FatFs/SD via `syscalls.c`.

## 6. Pendências sugeridas (não implementadas)

- Persistir as configs em flash/arquivo (hoje ficam só em RAM).
- Ligar a data/hora real do RTC ao parâmetro `dateText` do relatório.
- Validar porta MQTT (faixa 1..65535) e formato de IP no `ConfigPanel`.
- Aplicar SSID/senha/broker às stacks de WiFi/MQTT reais.
