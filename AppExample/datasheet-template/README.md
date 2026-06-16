# Template de Datasheet — Indústrias William

Gerador de datasheets no formato padrão da Indústrias William. Você edita um
arquivo de configuração (JSON) com os dados da placa e o script produz o PDF
pronto, com capa, logo, faixa de destaques, diagrama de blocos, tabelas e rodapé.

## Arquivos

- `generate_datasheet.py` — o gerador (não precisa editar).
- `config_example.json` — modelo de configuração já preenchido com a iW-Scott.
  Copie, renomeie e edite para cada placa nova.
- `assets/` — coloque aqui a logo, a foto/board-view e (opcional) uma imagem de
  diagrama de blocos pronta.

## Como criar o datasheet de uma placa nova

1. Crie uma pasta para a placa (ex.: uma nova pasta de projeto no Claude).
2. Copie para ela: `generate_datasheet.py`, uma cópia do `config_example.json`
   (renomeie, ex.: `config_minha-placa.json`) e as imagens (logo + board view).
3. Edite o JSON: troque textos, specs, pinos, aplicações e os blocos do diagrama.
4. Peça ao Claude (ou rode): `python3 generate_datasheet.py config_minha-placa.json`
5. O PDF `<product>_Datasheet.pdf` é gerado na mesma pasta.

## Campos do JSON (resumo)

- **product / company / subtitle / rev / doc_date / hw_date / family** — cabeçalho da capa.
- **assets.logo** — PNG da logo (transparência é preservada automaticamente).
- **assets.board_view** — imagem anotada da placa (opcional).
- **ribbon** — 3 a 4 pares `["número","rótulo"]` para a faixa de destaques.
- **overview** — lista de parágrafos. Use `**texto**` para negrito.
- **features** — lista de pares `["Rótulo:","valor"]`, dispostos em 2 colunas.
- **block_diagram** — `core` (title + lines) e `blocks` (lista). Cada bloco tem
  `title`, `sub`, `side` (`left`/`right`/`top`/`bottom`) e `flow` (`power`/`data`).
  O diagrama é desenhado automaticamente. Alternativamente, use
  `"block_diagram": {"image": "meu_diagrama.png"}` para uma imagem pronta.
- **board_intro / board_caption** — textos da seção da foto da placa.
- **electrical / power / buttons / mechanical / versions** — tabelas
  (`headers` + `rows`, e `intro`/`note` opcionais).
- **peripherals** — lista de `{title, text}`.
- **pinout** — tabela com `col_fracs` (largura das colunas) e `center_cols`
  (índices das colunas centralizadas).
- **applications** — lista de tags; `applications_note` é o parágrafo final.
- **footer_note** — rodapé legal do fim do documento.

Seções ausentes no JSON são puladas e a numeração se ajusta sozinha.

## Dependências

`reportlab`, `pillow` e `LibreOffice` (soffice). Já disponíveis no ambiente do Claude.
