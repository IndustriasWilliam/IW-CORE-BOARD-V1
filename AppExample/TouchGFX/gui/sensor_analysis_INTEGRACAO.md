# Painel de Sensores (Conceito B) — Integração na tela Dashboard

UI do Conceito B construída dentro da tela `Dashboard`, com containers
reutilizáveis e helper de estatística. **Sem dependência de bitmaps** (os ícones
de wifi/bateria são desenhados com `Box`), e com todos os textos já registrados
no banco de textos do projeto — assim a regeração do Designer não apaga mais
nada.

## Arquivos

```
gui/include/gui/common/SensorData.hpp                 (estatística: média, σ, |Δ|)
gui/include/gui/containers/StatusBar.hpp              (bateria/wifi via Box, relógio)
gui/src/containers/StatusBar.cpp
gui/include/gui/containers/SensorCard.hpp             (card selecionável por toque)
gui/src/containers/SensorCard.cpp
gui/include/gui/dashboard_screen/DashboardView.hpp    (UI completa)
gui/src/dashboard_screen/DashboardView.cpp
gui/include/gui/dashboard_screen/DashboardPresenter.hpp (estado + cálculo)
gui/src/dashboard_screen/DashboardPresenter.cpp
assets/texts/texts.xml                                (textos registrados — ver abaixo)
```

Temperaturas em **décimos de grau** (ex.: `234` = 23.4 °C) — sem ponto flutuante.

## Por que estava quebrando

Os IDs `T_STATUSBAR_*`, `T_SENSORCARD_*`, `T_ANALYSIS_*` e os `BITMAP_*` não
existiam no projeto. Ao simular, o TouchGFX regenera `TextKeysAndLanguages.hpp`
e `BitmapDatabase.hpp` a partir do projeto e apaga tudo que não estiver
declarado nos assets — daí o erro de compilação.

Correção aplicada:
- **Textos**: adicionados ao `assets/texts/texts.xml` (fonte de verdade que o
  Designer lê). Na próxima geração, `TextKeysAndLanguages.hpp` passa a conter os
  `T_*`. Wildcards escritos como `<>` (convenção do TouchGFX → caractere de
  substituição). Validado contra o parser do framework.
- **Bitmaps**: eliminados. `StatusBar` desenha bateria (corpo + carga
  proporcional + terminal) e wifi (3 barras) com `Box`. Nenhuma referência a
  `BITMAP_*` no código.

## Textos registrados (já no texts.xml)

| TextId               | Conteúdo  | Tipografia | Observação            |
|----------------------|-----------|------------|-----------------------|
| `STATUSBAR_TITLE`    | estático  | Small      | "Monitor de Temperatura" |
| `STATUSBAR_CLOCK`    | `<>`      | Small      | relógio (HH:MM)       |
| `STATUSBAR_BATTERY`  | `<>%`     | Small      | porcentagem           |
| `SENSORCARD_LABEL`   | `<>`      | Small      | S1..S8                |
| `SENSORCARD_VALUE`   | `<>`      | Default    | valor (ex 23.4)       |
| `ANALYSIS_SELECTED`  | estático  | Small      | "Selecionados"        |
| `ANALYSIS_DIFF_LABEL`| estático  | Small      | "Diferenca"           |
| `ANALYSIS_MEAN_LABEL`| estático  | Small      | "Media"               |
| `ANALYSIS_STD_LABEL` | estático  | Small      | "Desvio"              |
| `ANALYSIS_VALUE`     | `<>`      | Default    | valores do painel     |

As tipografias `Default/Large/Small` receberam `WildcardCharacters="0123456789.:-S"`
para gerar os glifos usados nos wildcards. Os rótulos estáticos já incluem seus
próprios glifos automaticamente.

> Os textos usam a fonte `verdana.ttf` (já configurada no projeto). Se quiser
> usar uma das fontes em `assets/fonts/` (Exo2, OpenSans, etc.), troque o atributo
> `Font` das tipografias no `texts.xml` ou pela aba Typographies do Designer.

## Passos para simular

1. Abra o projeto no TouchGFX Designer e clique em **Generate Code** (ou apenas
   rode a simulação — o build dispara a geração). Isso recria
   `TextKeysAndLanguages.hpp` com os `T_*`.
2. Garanta que `StatusBar.cpp` e `SensorCard.cpp` entrem na compilação. O fluxo
   padrão varre `gui/src/**`; se a lista for fixa, adicione-os.
3. Compile/simule.

## Alimentar dados reais

No `Model` (hoje vazio), adicione:

```cpp
// Model.hpp
#include <stdint.h>
int16_t sensorTemps[8];
```

E publique para o presenter ativo quando houver nova leitura (ex.: callback do
ADC/termopar):

```cpp
// onde tiver acesso ao DashboardPresenter ativo:
presenter->temperaturesUpdated(sensorTemps);
```

`DashboardPresenter::temperaturesUpdated()` já está implementado e recalcula
|Δ|, média e σ apenas dos sensores selecionados.

## Teste da matemática em PC

`SensorData.hpp` é puro C++:

```cpp
int16_t t[8] = {234,241,418,229,682,250,237,385};
uint8_t mask = (1<<0)|(1<<4);   // S1, S5
// average=458 (45.8), pairDifference=448 (44.8), stdDeviation=224 (22.4)
```
