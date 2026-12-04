# Comparação dos 63 exemplos EDGEwx

Gerado em 2026-12-01T14:45:14-03:00.

Catálogo: [boards.min.json](https://raw.githubusercontent.com/fkimagem/public/refs/heads/main/boards.min.json), consultado em 2026-12-01; SHA-256 `ea9f68d9f8a12cbbd2ec0b5896cc56e867b293ffbdbfbc2108ac1347d246dbc8`. Foram examinados 58 projetos de referência; as variantes com/sem câmera podem compartilhar a mesma referência.

Foram gerados arquivos para os 63 exemplos: **17 ESP32, 20 ESP32-S3 e 26 ESP32-P4**, sendo 58 sem câmera e 5 com câmera. **Na entrega original, 62 conjuntos estavam concluídos documentalmente e 1 pendente. A integração RGB/CH422G do exemplo 47 foi implementada em 2026-12-02, conforme atualização abaixo.** Cada pasta contém `.ino`, `.ewx`, `screenshot.png`, `example.properties` e `user_setup.h`. A autoria das telas, configuração, geração, exportação, salvamento, captura e reabertura foram realizadas pelo MCP EDGEwx. Não foram usados componentes ou estilos.

**A entrega original de 2026-12-01 não incluiu build, compilação, upload ou teste em hardware.** As verificações desta entrega são de arquivos, configuração, código gerado e capturas do editor. As capturas de câmera mostram a representação do editor, não uma imagem adquirida de um sensor.

Os 30 exemplos genéricos S3/P4 utilizam os mapeamentos autorizados pelo usuário em “Aplicar os mapeamentos propostos”. As referências em `display_models` foram apenas lidas. O `user_setup.h` global da biblioteca foi preservado. Antes de compilar futuramente, aplicar manualmente o `user_setup.h` do exemplo à instalação da biblioteca, guardando uma cópia do arquivo global anterior.


## Atualização RGB/CH422G em 2026-12-02

A implementação foi autorizada posteriormente na spec `rgb-gt911-ch422g.md`. O catálogo `boards.json` atual informa `useExpand=true` e `expandType=CH422G` para a placa 19. Foi encontrado um único `.ewx` com esse ID em toda a pasta examples: `edgewx/esp32s3/st7262_gt911`.

O exemplo 47 foi corrigido e regenerado: DATA11–15 (R), DATA5–10 (G), DATA0–4 (B), SDA8/SCL9/INT4, reset do touch em CH422G IO1, backlight IO2 e reset LCD IO3. GPIO2 permanece no RGB. Não há reset direto do touch no ESP32; `TOUCH_RST=-1` é apenas o estado do mapeamento, e a API `startTouchGT911AfterReset` seleciona explicitamente o novo modo. `TOUCH_GT911` foi preservado.

Também foram regenerados os três Guition `8048s043_gt911`, `4827s043_xpt2046` e `8048s070_gt911`, expondo os GPIOs RGB sem mudar seus valores, timings ou uso de isIPS. A geração, exportação, salvamento e reabertura offline usaram as classes do backend MCP recompiladas, por um comando de manutenção sem UI. A instância instalada do aplicativo não foi substituída. Os corpos dos INOs e os user_setup.h permanecem idênticos aos artefatos exportados; somente comentários de uso foram acrescentados. Os EWX mantêm telas, widgets, eventos, variáveis e addons; os PNGs foram preservados.

Validação: testes de backend RGB, persistência/MCP, regressões de geração e guia; testes simulados de sequência/falhas/concorrência CH422G e GT911 externo/legado; compilação para objeto dos quatro sketches RGB e das unidades alteradas da biblioteca em ESP32-S3, incluindo touch desativado. Não foi produzido/linkado firmware completo para toda a matriz e não houve upload ou nova captura de UI.

A compilação P4 normal encontrou uma colisão preexistente de `ek79007_init_operations` entre displaywx.h e Arduino_DSI_Display.h, reproduzida com o cabeçalho anterior. Ao isolá-la nos testes, também apareceu um `UNUSED(gesture)` sem ponto e vírgula no código anterior, sensível à definição desse macro. Esses bloqueios não foram corrigidos nos fontes instalados nesta entrega. Resultados da compilação P4 com isolamento desses bloqueios são evidência específica de regressão, não aprovação de um build normal P4.

O usuário já havia testado com sucesso o sketch manual com a correção física. A integração agora gerada ainda precisa de reteste em placa: cores, touch, backlight e reinicialização. A cópia do sketch testado e as evidências estão em [artifacts/rgb-ch422g](<C:/Users/Anglo/Documents/Qt/edgewx_fullqt/artifacts/rgb-ch422g>).

## Como interpretar

As colunas EWX e INO são comparadas separadamente: o arquivo antigo nem sempre é coerente com seu próprio código. `—` significa sinal ausente ou não declarado naquela fonte; não significa automaticamente GPIO -1. Uma divergência é uma diferença observada, não uma confirmação de defeito elétrico. Pinos desativados de SD não entram na comparação. Os pinos de câmera não se aplicam à variante sem câmera.

O ID antigo 25 do projeto `ST7796_YELLOW` foi associado ao novo device 28 pelo modelo ST7796, pelo touch XPT2046, pelo ESP32 integrado e pela inicialização do código. Esse é um vínculo parcial por identidade de hardware; não foi feita associação cega por número de ID.

## Cobertura dos 63 exemplos

| Nº | Novo exemplo | Referência em display_models | Correspondência | Resultado |
| ---: | --- | --- | --- | --- |
| 1 | [esp32s3/8048s043_gt911](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/8048s043_gt911>) | [Arduino1x__S3EMBED__S3_8048043](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__S3EMBED__S3_8048043/Arduino1x__S3EMBED__S3_8048043-20260225T11524.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 2 | [esp32s3/4827s043_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/4827s043_xpt2046>) | [Arduino1x__S3EMBED__S3_4827043](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__S3EMBED__S3_4827043/Arduino1x__S3EMBED__S3_4827043-20260225T11515.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 3 | [esp32s3/8048s070_gt911](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/8048s070_gt911>) | [Arduino1x__S3EMBED__S3_8048070](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__S3EMBED__S3_8048070/Arduino1x__S3EMBED__S3_8048070-20260225T11532.ewx>) | Exata quanto ao hardware | Com divergências — inicialização |
| 4 | [esp32/gc9a01](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/gc9a01>) | [Arduino1x__ESP32__GC9A01](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__GC9A01/Arduino1x__ESP32__GC9A01-20260225T11470.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 5 | [esp32s3/gc9a01](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/gc9a01>) | [Arduino1x__ESP32S3__GC9A01](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__GC9A01/Arduino1x__ESP32S3__GC9A01-20260225T11503.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 6 | [esp32p4/gc9a01](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/gc9a01>) | [Arduino1x__ESP32P4__GC9A01](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__GC9A01/Arduino1x__ESP32P4__GC9A01-20260225T11490.ewx>) | Exata quanto ao hardware | Com divergências — inicialização |
| 7 | [esp32/st7735_128x128](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7735_128x128>) | [Arduino1x__ESP32__ST7735_144in](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ST7735_144in/Arduino1x__ESP32__ST7735_144in-20260225T11480.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; opções do display |
| 8 | [esp32s3/st7735_128x128](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7735_128x128>) | [Arduino1x__ESP32S3__ST7735_144in](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ST7735_144in/Arduino1x__ESP32S3__ST7735_144in-20260225T11511.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; opções do display |
| 9 | [esp32p4/st7735_128x128](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7735_128x128>) | [Arduino1x__ESP32P4__ST7735_144in](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ST7735_144in/Arduino1x__ESP32P4__ST7735_144in-20260225T11494.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; opções do display |
| 10 | [esp32/st7789_240x240](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7789_240x240>) | [Arduino1x__ESP32__ST7789_240x240_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ST7789_240x240_NO_TOUCH/Arduino1x__ESP32__ST7789_240x240_NO_TOUCH-20260302T12102.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 11 | [esp32s3/st7789_240x240](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7789_240x240>) | [Arduino1x__ESP32S3__ST7789_240x240_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ST7789_240x240_NO_TOUCH/Arduino1x__ESP32S3__ST7789_240x240_NO_TOUCH-20260302T12103.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 12 | [esp32p4/st7789_240x240](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7789_240x240>) | [Arduino1x__ESP32P4__ST7789_240x240_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ST7789_240x240_NO_TOUCH/Arduino1x__ESP32P4__ST7789_240x240_NO_TOUCH-20260302T12103.ewx>) | Exata quanto ao hardware | Com divergências — inicialização |
| 13 | [esp32/st7735_128x160](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7735_128x160>) | [Arduino1x__ESP32__ST7735_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ST7735_NO_TOUCH/Arduino1x__ESP32__ST7735_NO_TOUCH-20260302T12070.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 14 | [esp32s3/st7735_128x160](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7735_128x160>) | [Arduino1x__ESP32S3__ST7735_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ST7735_NO_TOUCH/Arduino1x__ESP32S3__ST7735_NO_TOUCH-20260302T12070 (1).ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 15 | [esp32p4/st7735_128x160](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7735_128x160>) | [Arduino1x__ESP32P4__ST7735_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ST7735_NO_TOUCH/Arduino1x__ESP32P4__ST7735_NO_TOUCH-20260302T12071.ewx>) | Exata quanto ao hardware | Com divergências — inicialização |
| 16 | [esp32/ili9225](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9225>) | [Arduino1x__ESP32__ILI9225_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9225_NO_TOUCH/Arduino1x__ESP32__ILI9225_NO_TOUCH.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 17 | [esp32s3/ili9225](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9225>) | [Arduino1x__ESP32S3__ILI9225_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9225_NO_TOUCH/Arduino1x__ESP32S3__ILI9225_NO_TOUCH.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 18 | [esp32p4/ili9225](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9225>) | [Arduino1x__ESP32P4__ILI9225_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9225_NO_TOUCH/Arduino1x__ESP32P4__ILI9225_NO_TOUCH.ewx>) | Exata quanto ao hardware | Com divergências — inicialização |
| 19 | [esp32/ili9488_28_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_28_xpt2046>) | [Arduino1x__ESP32__ILI9488_XPT2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_XPT2046/Arduino1x__ESP32__ILI9488_XPT2046-20260302T12044.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; flag SPI |
| 20 | [esp32s3/ili9488_28_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_28_xpt2046>) | [Arduino1x__ESP32S3__ILI9488_XPT2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_XPT2046/Arduino1x__ESP32S3__ILI9488_XPT2046-20260302T12052.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; flag SPI |
| 21 | [esp32p4/ili9488_28_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_28_xpt2046>) | [Arduino1x__ESP32P4__ILI9488_XPT2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_XPT2046/Arduino1x__ESP32__ILI9488_XPT2046-20260302T12060.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; flag SPI |
| 22 | [esp32/st7789_240x320](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7789_240x320>) | [Arduino1x__ESP32__ST7789_320x240_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ST7789_320x240_NO_TOUCH/Arduino1x__ESP32__ST7789_320x240_NO_TOUCH-20260302T12120.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 23 | [esp32s3/st7789_240x320](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7789_240x320>) | [Arduino1x__ESP32S3__ST7789_320x240_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ST7789_320x240_NO_TOUCH/Arduino1x__ESP32S3__ST7789_320x240_NO_TOUCH-20260302T12121.ewx>) | Exata quanto ao hardware | Sem divergências detectadas nos campos comparáveis |
| 24 | [esp32p4/st7789_240x320](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7789_240x320>) | [Arduino1x__ESP32P4__ST7789_320x240_NO_TOUCH](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ST7789_320x240_NO_TOUCH/Arduino1x__ESP32P4__ST7789_320x240_NO_TOUCH-20260302T12121.ewx>) | Exata quanto ao hardware | Com divergências — inicialização |
| 25 | [esp32/ili9488_35_ft6236u](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_35_ft6236u>) | [Arduino1x__ESP32__ILI9488_35_FT6236](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_35_FT6236/Arduino1x__ESP32__ILI9488_35_FT6236-20260225T12182.ewx>) | Exata quanto ao hardware | Com divergências — GPIO; inicialização; orientação; log touch |
| 26 | [esp32s3/ili9488_35_ft6236u](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_35_ft6236u>) | [Arduino1x__ESP32S3__ILI9488_35_FT6236](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_35_FT6236/Arduino1x__ESP32S3__ILI9488_35_FT6236-20260225T12273.ewx>) | Exata quanto ao hardware | Com divergências — GPIO; inicialização; orientação; flag SPI; log touch |
| 27 | [esp32p4/ili9488_35_ft6236u](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_35_ft6236u>) | [Arduino1x__ESP32P4__ILI9488_35_FT6236](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_35_FT6236/Arduino1x__ESP32P4__ILI9488_35_FT6236-20260225T12245.ewx>) | Exata quanto ao hardware | Com divergências — GPIO; inicialização; orientação; flag SPI; log touch |
| 28 | [esp32/ili9488_35_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_35_xpt2046>) | [Arduino1x__ESP32__ILI9488_35_XPT2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_35_XPT2046/Arduino1x__ESP32__ILI9488_35_XPT2046-20260225T12190.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; orientação; flag SPI; log touch |
| 29 | [esp32s3/ili9488_35_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_35_xpt2046>) | [Arduino1x__ESP32S3__ILI9488_35_XPT2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_35_XPT2046/Arduino1x__ESP32S3__ILI9488_35_XPT2046-20260225T12282.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; orientação; log touch |
| 30 | [esp32p4/ili9488_35_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_35_xpt2046>) | [Arduino1x__ESP32P4__ILI9488_35_XPT2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_35_XPT2046/Arduino1x__ESP32P4__ILI9488_35_XPT2046-20260225T12253.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; orientação; log touch |
| 31 | [esp32/ili9488_40_ft6336u](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_40_ft6336u>) | [Arduino1x__ESP32__ILI9488_4_FT6336](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_4_FT6336/Arduino1x__ESP32__ILI9488_4_FT6336-20260225T12172.ewx>) | Exata quanto ao hardware | Com divergências — GPIO; orientação; log touch |
| 32 | [esp32s3/ili9488_40_ft6336u](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u>) | [Arduino1x__ESP32S3__ILI9488_4_FT6336](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336-20260225T12261.ewx>) | Parcial | Com divergências — GPIO; inicialização; chip; orientação; flag SPI; log touch |
| 33 | [esp32p4/ili9488_40_ft6336u](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_40_ft6336u>) | [Arduino1x__ESP32P4__ILI9488_4_FT6336](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_4_FT6336/Arduino1x__ESP32P4__ILI9488_4_FT6336-20260225T12194.ewx>) | Exata quanto ao hardware | Com divergências — GPIO; inicialização; orientação; log touch |
| 34 | [esp32/ili9488_40_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_40_xpt2046>) | [Arduino1x__ESP32__ILI9488_4_XPT2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_4_XPT2046/Arduino1x__ESP32__ILI9488_4_XPT2046-20260225T13033.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; orientação |
| 35 | [esp32s3/ili9488_40_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_xpt2046>) | [Arduino1x__ESP32S3__ILI9488_4_XPT2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_XPT2046/Arduino1x__ESP32S3__ILI9488_4_XPT2046-20260225T12265.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; orientação |
| 36 | [esp32p4/ili9488_40_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_40_xpt2046>) | [Arduino1x__ESP32P4__ILI9488_4_XPT2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_4_XPT2046/Arduino1x__ESP32P4__ILI9488_4_XPT2046-20260225T12203.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; orientação |
| 37 | [esp32s3/st7789_170x320_8bit](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7789_170x320_8bit>) | [Arduino1x__S3EMBED__ST7789_8bit](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__S3EMBED__ST7789_8bit/Arduino1x__S3EMBED__ST7789_8bit-20260225T12284.ewx>) | Exata quanto ao hardware | Com divergências — orientação; flag SPI; opções do display |
| 38 | [esp32/pcd8544](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/pcd8544>) | [Arduino1x__ESP32__PCD8544](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/i2c/esp32/Arduino1x__ESP32__PCD8544/Arduino1x__ESP32__PCD8544-20260225T12330.ewx>) | Exata quanto ao hardware | Com divergências — flag SPI |
| 39 | [esp32s3/pcd8544](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/pcd8544>) | [Arduino1x__ESP32S3__PCD8544](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/i2c/esp32s3/Arduino1x__ESP32S3__PCD8544/Arduino1x__ESP32S3__PCD8544-20260225T12365.ewx>) | Exata quanto ao hardware | Com divergências — flag SPI |
| 40 | [esp32p4/pcd8544](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/pcd8544>) | [Arduino1x__ESP32P4__PCD8544](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/i2c/esp32p4/Arduino1x__ESP32P4__PCD8544/Arduino1x__ESP32P4__PCD8544-20260225T12350.ewx>) | Exata quanto ao hardware | Com divergências — flag SPI |
| 41 | [esp32/ssd1306](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ssd1306>) | [Arduino1x__ESP32__SSD1306](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/i2c/esp32/Arduino1x__ESP32__SSD1306/Arduino1x__ESP32__SSD1306-20260225T12333.ewx>) | Exata quanto ao hardware | Com divergências — flag SPI |
| 42 | [esp32s3/ssd1306](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ssd1306>) | [Arduino1x__ESP32S3__SSD1306](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/i2c/esp32s3/Arduino1x__ESP32S3__SSD1306/Arduino1x__ESP32S3__SSD1306-20260225T12373.ewx>) | Exata quanto ao hardware | Com divergências — flag SPI |
| 43 | [esp32p4/ssd1306](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ssd1306>) | [Arduino1x__ESP32P4__SSD1306](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/i2c/esp32p4/Arduino1x__ESP32P4__SSD1306/Arduino1x__ESP32P4__SSD1306-20260225T12354.ewx>) | Exata quanto ao hardware | Com divergências — flag SPI |
| 44 | [esp32/st7565](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7565>) | [Arduino1x__ESP32__ST7565](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ST7565/Arduino1x__ESP32__ST7565-20260225T12341.ewx>) | Exata quanto ao hardware | Com divergências — flag SPI |
| 45 | [esp32s3/st7565](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7565>) | [Arduino1x__ESP32S3__ST7565](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ST7565/Arduino1x__ESP32S3__ST7565-20260225T12381.ewx>) | Exata quanto ao hardware | Com divergências — flag SPI |
| 46 | [esp32p4/st7565](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7565>) | [Arduino1x__ESP32P4__ST7565](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ST7565/Arduino1x__ESP32P4__ST7565-20260225T12361.ewx>) | Exata quanto ao hardware | Com divergências — flag SPI |
| 47 | [esp32s3/st7262_gt911](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7262_gt911>) | [Arduino1x__S3EMBED__WAVESHARE_ST7262](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__S3EMBED__WAVESHARE_ST7262/Arduino1x__S3EMBED__WAVESHARE_ST7262-20260225T12390.ewx>) | Parcial | **Pendente** — GPIO; inicialização; chip; flag SPI |
| 48 | [esp32p4/jd9365_gsl3680](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/jd9365_gsl3680>) | [Arduino1x__P4EMBED__WAVESHARE_DSI_10](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__WAVESHARE_DSI_10/Arduino1x__P4EMBED__WAVESHARE_DSI_10-20260225T12383.ewx>) | Parcial | Com divergências — inicialização; orientação; câmera/variante; flag SPI; macros da biblioteca |
| 49 | [esp32p4/jd9365_gsl3680_ov02c10](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/jd9365_gsl3680_ov02c10>) | [Arduino1x__P4EMBED__WAVESHARE_DSI_10](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__WAVESHARE_DSI_10/Arduino1x__P4EMBED__WAVESHARE_DSI_10-20260225T12383.ewx>) | Parcial | Com divergências — inicialização; orientação; flag SPI; referência parcial para câmera |
| 50 | [esp32/st7796_ft6336u](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7796_ft6336u>) | [Arduino1x__ESP32__BLACK_ST7796_35](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__BLACK_ST7796_35/Arduino1x__ESP32__BLACK_ST7796_35-20260225T12470.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; orientação; flag SPI |
| 51 | [esp32s3/st7796_ft6336u](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7796_ft6336u>) | [Arduino1x__ESP32S3__BLACK_ST7796_35](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__BLACK_ST7796_35/Arduino1x__ESP32S3__BLACK_ST7796_35-20260225T12485.ewx>) | Exata quanto ao hardware | Com divergências — GPIO; inicialização; orientação; flag SPI |
| 52 | [esp32p4/st7796_ft6336u](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7796_ft6336u>) | [Arduino1x__ESP32P4__BLACK_ST7796_35](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__BLACK_ST7796_35/Arduino1x__ESP32P4__BLACK_ST7796_35-20260225T12482.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; orientação; flag SPI |
| 53 | [esp32p4/jd9165_gt911](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/jd9165_gt911>) | [Arduino1x__P4EMBED__GUITION_DSI_7](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_7/Arduino1x__P4EMBED__GUITION_DSI_7-20260225T12494.ewx>) | Exata quanto ao hardware | Com divergências — flag SPI |
| 54 | [esp32/st7789_cst820](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7789_cst820>) | [Arduino1x__ESP32EMBED__GUITION_28](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32EMBED__GUITION_28/Arduino1x__ESP32EMBED__GUITION_28-20260225T12474.ewx>) | Exata quanto ao hardware | Com divergências — inicialização; orientação; flag SPI |
| 55 | [esp32p4/st7701_gt911](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911>) | [Arduino1x__P4EMBED__GUITION_DSI_4](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4-20260225T12491.ewx>) | Parcial | Com divergências — inicialização; orientação; câmera/variante; flag SPI; macros da biblioteca |
| 56 | [esp32p4/st7701_gt911_ov02c10](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911_ov02c10>) | [Arduino1x__P4EMBED__GUITION_DSI_4](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4-20260225T12491.ewx>) | Parcial | Com divergências — inicialização; orientação; flag SPI; referência parcial para câmera |
| 57 | [esp32p4/ili9881c_gt911](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9881c_gt911>) | [Arduino1x__P4_WAVESHARE__DSI_7](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4_WAVESHARE__DSI_7/Arduino1x__P4_WAVESHARE__DSI_7.ewx>) | Parcial | Com divergências — inicialização; câmera/variante; macros da biblioteca |
| 58 | [esp32p4/ili9881c_gt911_ov5647](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9881c_gt911_ov5647>) | [Arduino1x__P4_WAVESHARE__DSI_7](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4_WAVESHARE__DSI_7/Arduino1x__P4_WAVESHARE__DSI_7.ewx>) | Parcial | Com divergências — referência parcial para câmera |
| 59 | [esp32p4/ek79007_gt911](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ek79007_gt911>) | [Arduino1x__P4EMBED__FUNCTIONAL](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__FUNCTIONAL/Arduino1x__P4EMBED__FUNCTIONAL.ewx>) | Parcial | Com divergências — inicialização; câmera/variante; macros da biblioteca |
| 60 | [esp32p4/ek79007_gt911_sc2336](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ek79007_gt911_sc2336>) | [Arduino1x__P4EMBED__FUNCTIONAL](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__FUNCTIONAL/Arduino1x__P4EMBED__FUNCTIONAL.ewx>) | Parcial | Com divergências — referência parcial para câmera |
| 61 | [esp32p4/st7789_eye](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7789_eye>) | [Arduino1x__P4EMBED__EYE](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__EYE/Arduino1x__P4EMBED__EYE.ewx>) | Parcial | Com divergências — inicialização; câmera/variante; macros da biblioteca |
| 62 | [esp32p4/st7789_eye_ov2710](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7789_eye_ov2710>) | [Arduino1x__P4EMBED__EYE](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__EYE/Arduino1x__P4EMBED__EYE.ewx>) | Parcial | Com divergências — referência parcial para câmera |
| 63 | [esp32/st7796_xpt2046](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7796_xpt2046>) | [Arduino1x__ESP32EMBED__ST7796_YELLOW](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32EMBED__ST7796_YELLOW/Arduino1x__ESP32EMBED__ST7796_YELLOW-20260225T13064.ewx>) | Parcial | Com divergências — GPIO; inicialização; orientação; câmera/variante; opções do display; ID legado; referência parcial |

## Leitura rápida dos achados

| Exemplos | Grupo | Diferença e efeito | Ação |
| --- | --- | --- | --- |
| 6, 9, 12, 15, 18, 21, 24, 27, 30, 33, 36, 52 | SPI | O gerador atual seleciona FSPI; as referências selecionam HSPI. No core instalado, são periféricos distintos para P4. | Manter documentado; não trocar o seletor sem autorização. |
| 19, 20, 21, 34, 35, 36 | Touch/SPI | As referências usam a sobrecarga de GPIOs; os novos exemplos fornecem o mesmo objeto SPI ao display e ao XPT2046. | Compartilhamento aplicado conforme a regra aprovada; referências preservadas. |
| 3 | RGB | VSYNC front/pulso/back: novo 13/4/31, referência 12/13/10; clock novo 10 MHz, referência 12 MHz. | Comparar com a revisão física antes de propor alteração. |
| 7, 8, 9, 37, 63 | Opções do display | A opção IPS do novo projeto difere do código antigo; no ST7796 integrado também difere do EWX antigo. | Preservar a opção nativa do catálogo e registrar a divergência. |
| 32, 47 | Chip | O chip salvo na referência difere do novo exemplo ou do próprio INO antigo. | Correspondência parcial; não usar a pasta antiga como prova de identidade. |
| 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 48, 49, 50, 51, 52, 54, 55, 56, 63 | Orientação | Existem diferenças de rotação/dimensões; algumas referências também discordam do próprio INO. | Novo layout segue sua configuração nativa; preservar as referências. |
| 49, 56, 58, 60, 62 | Câmera | A referência não contém o widget de câmera; não fundamenta a demonstração completa desse recurso. | Comparação parcial da câmera; novo projeto inclui widget e inicialização nativos. |
| 63 | Backlight/identidade | ST7796_YELLOW usa ID legado 25; o novo device 28 inicializa DISP_LED=27, ausente no INO antigo. | Associação por hardware documentada; nenhuma alteração da referência. |

## Pinos

Valores apresentados na ordem **EWX / INO**. Quando ambos coincidem, aparece um único valor. Os links do sinal apontam para sua declaração no código novo; a referência aponta para a declaração antiga quando ela existe.

| Nº | Sinal | Novo EWX / INO | Referência EWX / INO | Código de referência | Efeito e ação |
| ---: | --- | --- | --- | --- | --- |
| 25 | [DISP_MISO](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:58>) | -1 | 19 / -1 | [INO:34](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_35_FT6236/Arduino1x__ESP32__ILI9488_35_FT6236.ino:34>) | A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 26 | [DISP_MISO](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:61>) | -1 | 18 / -1 | [INO:37](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_35_FT6236/Arduino1x__ESP32S3__ILI9488_35_FT6236.ino:37>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 26 | [TOUCH_SCL](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:66>) | 14 | 13 | [INO:42](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_35_FT6236/Arduino1x__ESP32S3__ILI9488_35_FT6236.ino:42>) | Mapeamento S3/P4 autorizado; usar a pinagem documentada no novo exemplo. |
| 26 | [TOUCH_SDA](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:67>) | 13 | 14 | [INO:43](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_35_FT6236/Arduino1x__ESP32S3__ILI9488_35_FT6236.ino:43>) | Mapeamento S3/P4 autorizado; usar a pinagem documentada no novo exemplo. |
| 27 | [DISP_MISO](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:58>) | -1 | 52 / -1 | [INO:34](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_35_FT6236/Arduino1x__ESP32P4__ILI9488_35_FT6236.ino:34>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 31 | [DISP_MISO](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:60>) | -1 | 19 / -1 | [INO:34](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_4_FT6336/Arduino1x__ESP32__ILI9488_4_FT6336.ino:34>) | A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 32 | [DISP_CS](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:65>) | 10 | 5 / 10 | [INO:39](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:39>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 32 | [DISP_DC](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:66>) | 8 | 2 / 8 | [INO:40](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:40>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 32 | [DISP_MISO](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:63>) | -1 | 52 / -1 | [INO:37](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:37>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 32 | [DISP_MOSI](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:62>) | 11 | 51 / 11 | [INO:36](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:36>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 32 | [DISP_RST](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:67>) | 9 | 4 / 9 | [INO:41](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:41>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 32 | [DISP_SCLK](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:64>) | 12 | 31 / 12 | [INO:38](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:38>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 32 | [TOUCH_INT](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:70>) | 18 | 52 / 18 | [INO:44](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:44>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 32 | [TOUCH_RST](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:71>) | 17 | 30 / 17 | [INO:45](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:45>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 32 | [TOUCH_SCL](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:68>) | 14 | 25 / 13 | [INO:42](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:42>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 32 | [TOUCH_SDA](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:69>) | 13 | 24 / 14 | [INO:43](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:43>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 33 | [DISP_MISO](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:60>) | -1 | 52 / -1 | [INO:34](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_4_FT6336/Arduino1x__ESP32P4__ILI9488_4_FT6336.ino:34>) | Novo usa o mapeamento S3/P4 autorizado. A referência discorda do próprio código; nenhuma correção automática aplicada. |
| 47 | [TOUCH_INT](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7262_gt911/st7262_gt911.ino:98>) | 10 | -1 | [INO:38](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__S3EMBED__WAVESHARE_ST7262/Arduino1x__S3EMBED__WAVESHARE_ST7262.ino:38>) | Pendente; resolver integração de hardware com autorização. |
| 47 | [TOUCH_RST](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7262_gt911/st7262_gt911.ino:99>) | 21 | 22 | [INO:39](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__S3EMBED__WAVESHARE_ST7262/Arduino1x__S3EMBED__WAVESHARE_ST7262.ino:39>) | Pendente; resolver integração de hardware com autorização. |
| 47 | [TOUCH_SDA](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7262_gt911/st7262_gt911.ino:97>) | 9 | 7 | [INO:37](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__S3EMBED__WAVESHARE_ST7262/Arduino1x__S3EMBED__WAVESHARE_ST7262.ino:37>) | Pendente; resolver integração de hardware com autorização. |
| 51 | [TOUCH_SCL](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7796_ft6336u/st7796_ft6336u.ino:68>) | 14 | 13 | [INO:42](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__BLACK_ST7796_35/Arduino1x__ESP32S3__BLACK_ST7796_35.ino:42>) | Mapeamento S3/P4 autorizado; usar a pinagem documentada no novo exemplo. |
| 51 | [TOUCH_SDA](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7796_ft6336u/st7796_ft6336u.ino:69>) | 13 | 14 | [INO:43](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__BLACK_ST7796_35/Arduino1x__ESP32S3__BLACK_ST7796_35.ino:43>) | Mapeamento S3/P4 autorizado; usar a pinagem documentada no novo exemplo. |
| 63 | [DISP_LED](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7796_xpt2046/st7796_xpt2046.ino:80>) | — / 27 | — | [INO](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32EMBED__ST7796_YELLOW/Arduino1x__ESP32EMBED__ST7796_YELLOW.ino>) | Inicialização adicional no gerador atual; conferir ao usar esta placa. |

## Inicialização de display, touch, SPI e câmera

Nos devices 9, 12, 14 e 28, o código novo usa o mesmo objeto SPI no display e em `startTouchXPT2046`, mantendo CS independente. No device 2, o display usa RGB paralelo e o XPT2046 mantém seu SPI próprio. As chamadas abaixo documentam diferenças efetivas; alterações apenas no nome da variável SPI não são consideradas divergências.

### 3 — esp32s3/8048s070_gt911

- Arduino_ESP32RGBPanel: novo `41,40,39,42,14,21,47,48,45,9,46,3,8,16,1,15,7,6,5,4,0,180,30,16,0,13,4,31,1,10000000,false,0,0,0` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/8048s070_gt911/8048s070_gt911.ino:75>)); referência `41,40,39,42,14,21,47,48,45,9,46,3,8,16,1,15,7,6,5,4,0,180,30,16,0,12,13,10,1,12000000,false,0,0,0` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__S3EMBED__S3_8048070/Arduino1x__S3EMBED__S3_8048070.ino:57>)).

### 6 — esp32p4/gc9a01

- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/gc9a01/gc9a01.ino:59>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__GC9A01/Arduino1x__ESP32P4__GC9A01.ino:44>)).

### 7 — esp32/st7735_128x128

- Arduino_ST7735: novo `bus,4,0,true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7735_128x128/st7735_128x128.ino:67>)); referência `bus,4,0,false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ST7735_144in/Arduino1x__ESP32__ST7735_144in.ino:62>)).

### 8 — esp32s3/st7735_128x128

- Arduino_ST7735: novo `bus,9,0,true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7735_128x128/st7735_128x128.ino:70>)); referência `bus,9,0,false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ST7735_144in/Arduino1x__ESP32S3__ST7735_144in.ino:65>)).

### 9 — esp32p4/st7735_128x128

- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7735_128x128/st7735_128x128.ino:58>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ST7735_144in/Arduino1x__ESP32P4__ST7735_144in.ino:44>)).
- Arduino_ST7735: novo `bus,4,0,true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7735_128x128/st7735_128x128.ino:67>)); referência `bus,4,0,false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ST7735_144in/Arduino1x__ESP32P4__ST7735_144in.ino:62>)).

### 12 — esp32p4/st7789_240x240

- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7789_240x240/st7789_240x240.ino:59>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ST7789_240x240_NO_TOUCH/Arduino1x__ESP32P4__ST7789_240x240_NO_TOUCH.ino:44>)).

### 15 — esp32p4/st7735_128x160

- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7735_128x160/st7735_128x160.ino:58>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ST7735_NO_TOUCH/Arduino1x__ESP32P4__ST7735_NO_TOUCH.ino:44>)).

### 18 — esp32p4/ili9225

- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9225/ili9225.ino:59>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9225_NO_TOUCH/Arduino1x__ESP32P4__ILI9225_NO_TOUCH.ino:44>)).

### 19 — esp32/ili9488_28_xpt2046

- Mesmo objeto SPI entre display e XPT2046: novo `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_28_xpt2046/ili9488_28_xpt2046.ino:96>)); referência `false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_XPT2046/Arduino1x__ESP32__ILI9488_XPT2046.ino:79>)).
- touch_arguments: novo `240,(320),(0),(21),&SPI_OBJECT,tft,(2500000),(27000000),(5)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_28_xpt2046/ili9488_28_xpt2046.ino:96>)); referência `240,(320),(0),(18),(23),(19),(21),tft,(2500000)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_XPT2046/Arduino1x__ESP32__ILI9488_XPT2046.ino:79>)).

### 20 — esp32s3/ili9488_28_xpt2046

- Mesmo objeto SPI entre display e XPT2046: novo `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_28_xpt2046/ili9488_28_xpt2046.ino:99>)); referência `false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_XPT2046/Arduino1x__ESP32S3__ILI9488_XPT2046.ino:82>)).
- touch_arguments: novo `240,(320),(0),(14),&SPI_OBJECT,tft,(2500000),(27000000),(10)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_28_xpt2046/ili9488_28_xpt2046.ino:99>)); referência `240,(320),(0),(12),(11),(18),(14),tft,(2500000)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_XPT2046/Arduino1x__ESP32S3__ILI9488_XPT2046.ino:82>)).

### 21 — esp32p4/ili9488_28_xpt2046

- Mesmo objeto SPI entre display e XPT2046: novo `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_28_xpt2046/ili9488_28_xpt2046.ino:96>)); referência `false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_XPT2046/Arduino1x__ESP32P4__ILI9488_XPT2046.ino:80>)).
- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_28_xpt2046/ili9488_28_xpt2046.ino:76>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_XPT2046/Arduino1x__ESP32P4__ILI9488_XPT2046.ino:57>)).
- touch_arguments: novo `240,(320),(0),(24),&SPI_OBJECT,tft,(2500000),(27000000),(5)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_28_xpt2046/ili9488_28_xpt2046.ino:96>)); referência `240,(320),(0),(31),(51),(52),(24),tft,(2500000)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_XPT2046/Arduino1x__ESP32P4__ILI9488_XPT2046.ino:80>)).

### 24 — esp32p4/st7789_240x320

- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7789_240x320/st7789_240x320.ino:59>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ST7789_320x240_NO_TOUCH/Arduino1x__ESP32P4__ST7789_320x240_NO_TOUCH.ino:43>)).

### 25 — esp32/ili9488_35_ft6236u

- touch_arguments: novo `320,(480),(0),(21),(22),-1,-1` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:92>)); referência `480,(320),(0),(21),(22),-1,-1` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_35_FT6236/Arduino1x__ESP32__ILI9488_35_FT6236.ino:77>)).
- TOUCH_MAP_X1: novo `320` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:51>)); referência `480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_35_FT6236/Arduino1x__ESP32__ILI9488_35_FT6236.ino:27>)).
- TOUCH_MAP_Y1: novo `480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:53>)); referência `320` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_35_FT6236/Arduino1x__ESP32__ILI9488_35_FT6236.ino:29>)).

### 26 — esp32s3/ili9488_35_ft6236u

- touch_arguments: novo `320,(480),(0),(13),(14),-1,-1` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:95>)); referência `320,(480),(0),(14),(13),-1,-1` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_35_FT6236/Arduino1x__ESP32S3__ILI9488_35_FT6236.ino:80>)).

### 27 — esp32p4/ili9488_35_ft6236u

- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:72>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_35_FT6236/Arduino1x__ESP32P4__ILI9488_35_FT6236.ino:54>)).
- touch_arguments: novo `320,(480),(0),(24),(25),-1,-1` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:92>)); referência `480,(320),(0),(24),(25),-1,-1` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_35_FT6236/Arduino1x__ESP32P4__ILI9488_35_FT6236.ino:77>)).
- TOUCH_MAP_X1: novo `320` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:51>)); referência `480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_35_FT6236/Arduino1x__ESP32P4__ILI9488_35_FT6236.ino:27>)).
- TOUCH_MAP_Y1: novo `480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_35_ft6236u/ili9488_35_ft6236u.ino:53>)); referência `320` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_35_FT6236/Arduino1x__ESP32P4__ILI9488_35_FT6236.ino:29>)).

### 28 — esp32/ili9488_35_xpt2046

- recalibrate: novo `false`; referência `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_35_XPT2046/Arduino1x__ESP32__ILI9488_35_XPT2046.ino:82>)).

### 29 — esp32s3/ili9488_35_xpt2046

- recalibrate: novo `false`; referência `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_35_XPT2046/Arduino1x__ESP32S3__ILI9488_35_XPT2046.ino:80>)).

### 30 — esp32p4/ili9488_35_xpt2046

- recalibrate: novo `false`; referência `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_35_XPT2046/Arduino1x__ESP32P4__ILI9488_35_XPT2046.ino:82>)).
- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_35_xpt2046/ili9488_35_xpt2046.ino:77>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_35_XPT2046/Arduino1x__ESP32P4__ILI9488_35_XPT2046.ino:57>)).

### 32 — esp32s3/ili9488_40_ft6336u

- touch_arguments: novo `320,(480),(0),(13),(14),(18),(17)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:99>)); referência `320,(480),(0),(14),(13),(18),(17)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_FT6336/Arduino1x__ESP32S3__ILI9488_4_FT6336.ino:82>)).

### 33 — esp32p4/ili9488_40_ft6336u

- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_40_ft6336u/ili9488_40_ft6336u.ino:76>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_4_FT6336/Arduino1x__ESP32P4__ILI9488_4_FT6336.ino:56>)).

### 34 — esp32/ili9488_40_xpt2046

- Mesmo objeto SPI entre display e XPT2046: novo `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_40_xpt2046/ili9488_40_xpt2046.ino:97>)); referência `false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_4_XPT2046/Arduino1x__ESP32__ILI9488_4_XPT2046.ino:80>)).
- touch_arguments: novo `320,(480),(0),(21),&SPI_OBJECT,tft,(2500000),(27000000),(5)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_40_xpt2046/ili9488_40_xpt2046.ino:97>)); referência `480,(320),(1),(18),(23),(19),(21),tft,(2500000)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_4_XPT2046/Arduino1x__ESP32__ILI9488_4_XPT2046.ino:80>)).
- Arduino_ILI9488_18bit: novo `bus,4,0,false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/ili9488_40_xpt2046/ili9488_40_xpt2046.ino:91>)); referência `bus,4,1,false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__ILI9488_4_XPT2046/Arduino1x__ESP32__ILI9488_4_XPT2046.ino:73>)).

### 35 — esp32s3/ili9488_40_xpt2046

- Mesmo objeto SPI entre display e XPT2046: novo `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_xpt2046/ili9488_40_xpt2046.ino:100>)); referência `false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_XPT2046/Arduino1x__ESP32S3__ILI9488_4_XPT2046.ino:83>)).
- touch_arguments: novo `320,(480),(0),(14),&SPI_OBJECT,tft,(2500000),(27000000),(10)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_xpt2046/ili9488_40_xpt2046.ino:100>)); referência `480,(320),(1),(12),(11),(18),(14),tft,(2500000)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_XPT2046/Arduino1x__ESP32S3__ILI9488_4_XPT2046.ino:83>)).
- Arduino_ILI9488_18bit: novo `bus,9,0,false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/ili9488_40_xpt2046/ili9488_40_xpt2046.ino:94>)); referência `bus,9,1,false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__ILI9488_4_XPT2046/Arduino1x__ESP32S3__ILI9488_4_XPT2046.ino:76>)).

### 36 — esp32p4/ili9488_40_xpt2046

- Mesmo objeto SPI entre display e XPT2046: novo `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_40_xpt2046/ili9488_40_xpt2046.ino:97>)); referência `false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_4_XPT2046/Arduino1x__ESP32P4__ILI9488_4_XPT2046.ino:80>)).
- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_40_xpt2046/ili9488_40_xpt2046.ino:77>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_4_XPT2046/Arduino1x__ESP32P4__ILI9488_4_XPT2046.ino:57>)).
- touch_arguments: novo `320,(480),(0),(24),&SPI_OBJECT,tft,(2500000),(27000000),(5)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_40_xpt2046/ili9488_40_xpt2046.ino:97>)); referência `480,(320),(1),(31),(51),(52),(24),tft,(2500000)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_4_XPT2046/Arduino1x__ESP32P4__ILI9488_4_XPT2046.ino:80>)).
- Arduino_ILI9488_18bit: novo `bus,4,0,false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9488_40_xpt2046/ili9488_40_xpt2046.ino:91>)); referência `bus,4,1,false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__ILI9488_4_XPT2046/Arduino1x__ESP32P4__ILI9488_4_XPT2046.ino:73>)).

### 47 — esp32s3/st7262_gt911

A divergência de touch antiga foi substituída pela integração CH422G descrita na atualização de 2026-12-02 acima. O reset é externo e a API mantém o driver GT911 comum.

### 48 — esp32p4/jd9365_gsl3680

- touch_arguments: novo `800,(1280),(0),(7),(8),(21),(22)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/jd9365_gsl3680/jd9365_gsl3680.ino:94>)); referência `1280,(800),(1),(7),(8),(21),(22)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__WAVESHARE_DSI_10/Arduino1x__P4EMBED__WAVESHARE_DSI_10.ino:76>)).
- Arduino_DSI_Display: novo `800,1280,bus,0,true,27,jd9365_init_operations,sizeof(jd9365_init_operations)/sizeof(lcd_init_cmd_t)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/jd9365_gsl3680/jd9365_gsl3680.ino:82>)); referência `800,1280,bus,1,true,27,jd9365_init_operations,sizeof(jd9365_init_operations)/sizeof(lcd_init_cmd_t)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__WAVESHARE_DSI_10/Arduino1x__P4EMBED__WAVESHARE_DSI_10.ino:63>)).

### 49 — esp32p4/jd9365_gsl3680_ov02c10

- sequencia_de_inicializacao: novo `myDisplay.setRotationCamera, myDisplay.startCamera, tft->begin, myDisplay.setDrawObject, myDisplay.startTouchGSL3680` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/jd9365_gsl3680_ov02c10/jd9365_gsl3680_ov02c10.ino:92>)); referência `tft->begin, myDisplay.setDrawObject, myDisplay.startTouchGSL3680` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__WAVESHARE_DSI_10/Arduino1x__P4EMBED__WAVESHARE_DSI_10.ino:66>)).
- touch_arguments: novo `800,(1280),(0),(7),(8),(21),(22)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/jd9365_gsl3680_ov02c10/jd9365_gsl3680_ov02c10.ino:114>)); referência `1280,(800),(1),(7),(8),(21),(22)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__WAVESHARE_DSI_10/Arduino1x__P4EMBED__WAVESHARE_DSI_10.ino:76>)).
- Arduino_DSI_Display: novo `800,1280,bus,0,true,27,jd9365_init_operations,sizeof(jd9365_init_operations)/sizeof(lcd_init_cmd_t)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/jd9365_gsl3680_ov02c10/jd9365_gsl3680_ov02c10.ino:102>)); referência `800,1280,bus,1,true,27,jd9365_init_operations,sizeof(jd9365_init_operations)/sizeof(lcd_init_cmd_t)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__WAVESHARE_DSI_10/Arduino1x__P4EMBED__WAVESHARE_DSI_10.ino:63>)).

### 50 — esp32/st7796_ft6336u

- touch_arguments: novo `320,(480),(0),(21),(22),(19),(15)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7796_ft6336u/st7796_ft6336u.ino:96>)); referência `480,(320),(1),(21),(22),(19),(15)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__BLACK_ST7796_35/Arduino1x__ESP32__BLACK_ST7796_35.ino:79>)).
- Arduino_ST7796: novo `bus,4,0,true,320,480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7796_ft6336u/st7796_ft6336u.ino:90>)); referência `bus,4,1,true,320,480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32__BLACK_ST7796_35/Arduino1x__ESP32__BLACK_ST7796_35.ino:72>)).

### 51 — esp32s3/st7796_ft6336u

- touch_arguments: novo `320,(480),(0),(13),(14),(18),(17)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7796_ft6336u/st7796_ft6336u.ino:99>)); referência `480,(320),(1),(14),(13),(18),(17)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__BLACK_ST7796_35/Arduino1x__ESP32S3__BLACK_ST7796_35.ino:82>)).
- Arduino_ST7796: novo `bus,9,0,true,320,480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32s3/st7796_ft6336u/st7796_ft6336u.ino:93>)); referência `bus,9,1,true,320,480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32s3/Arduino1x__ESP32S3__BLACK_ST7796_35/Arduino1x__ESP32S3__BLACK_ST7796_35.ino:75>)).

### 52 — esp32p4/st7796_ft6336u

- spi_selectors: novo `FSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7796_ft6336u/st7796_ft6336u.ino:76>)); referência `HSPI` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__BLACK_ST7796_35/Arduino1x__ESP32P4__BLACK_ST7796_35.ino:56>)).
- touch_arguments: novo `320,(480),(0),(24),(25),(52),(30)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7796_ft6336u/st7796_ft6336u.ino:96>)); referência `480,(320),(1),(24),(25),(52),(30)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__BLACK_ST7796_35/Arduino1x__ESP32P4__BLACK_ST7796_35.ino:79>)).
- Arduino_ST7796: novo `bus,4,0,true,320,480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7796_ft6336u/st7796_ft6336u.ino:90>)); referência `bus,4,1,true,320,480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32p4/Arduino1x__ESP32P4__BLACK_ST7796_35/Arduino1x__ESP32P4__BLACK_ST7796_35.ino:72>)).

### 54 — esp32/st7789_cst820

- touch_arguments: novo `240,(320),(0),(33),(32),(21),(25)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7789_cst820/st7789_cst820.ino:99>)); referência `320,(240),(0),(33),(32),(21),(25)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32EMBED__GUITION_28/Arduino1x__ESP32EMBED__GUITION_28.ino:83>)).
- TOUCH_MAP_X1: novo `240` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7789_cst820/st7789_cst820.ino:53>)); referência `320` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32EMBED__GUITION_28/Arduino1x__ESP32EMBED__GUITION_28.ino:28>)).
- TOUCH_MAP_Y1: novo `320` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7789_cst820/st7789_cst820.ino:55>)); referência `240` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32EMBED__GUITION_28/Arduino1x__ESP32EMBED__GUITION_28.ino:30>)).

### 55 — esp32p4/st7701_gt911

- touch_arguments: novo `480,(800),(0),(7),(8),(-1),(-1)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911/st7701_gt911.ino:95>)); referência `800,(480),(1),(7),(8),(-1),(-1)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4.ino:76>)).
- Arduino_DSI_Display: novo `480,800,bus,0,true,5,st7701_init_operations,sizeof(st7701_init_operations)/sizeof(lcd_init_cmd_t)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911/st7701_gt911.ino:83>)); referência `480,800,bus,1,true,5,st7701_init_operations,sizeof(st7701_init_operations)/sizeof(lcd_init_cmd_t)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4.ino:63>)).
- TOUCH_MAP_X1: novo `480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911/st7701_gt911.ino:49>)); referência `800` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4.ino:27>)).
- TOUCH_MAP_Y1: novo `800` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911/st7701_gt911.ino:51>)); referência `480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4.ino:29>)).

### 56 — esp32p4/st7701_gt911_ov02c10

- sequencia_de_inicializacao: novo `myDisplay.setRotationCamera, myDisplay.startCamera, tft->begin, myDisplay.setDrawObject, myDisplay.startTouchGT911` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911_ov02c10/st7701_gt911_ov02c10.ino:92>)); referência `tft->begin, myDisplay.setDrawObject, myDisplay.startTouchGT911` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4.ino:66>)).
- touch_arguments: novo `480,(800),(0),(7),(8),(-1),(-1)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911_ov02c10/st7701_gt911_ov02c10.ino:114>)); referência `800,(480),(1),(7),(8),(-1),(-1)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4.ino:76>)).
- Arduino_DSI_Display: novo `480,800,bus,0,true,5,st7701_init_operations,sizeof(st7701_init_operations)/sizeof(lcd_init_cmd_t)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911_ov02c10/st7701_gt911_ov02c10.ino:102>)); referência `480,800,bus,1,true,5,st7701_init_operations,sizeof(st7701_init_operations)/sizeof(lcd_init_cmd_t)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4.ino:63>)).
- TOUCH_MAP_X1: novo `480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911_ov02c10/st7701_gt911_ov02c10.ino:50>)); referência `800` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4.ino:27>)).
- TOUCH_MAP_Y1: novo `800` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911_ov02c10/st7701_gt911_ov02c10.ino:52>)); referência `480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__GUITION_DSI_4/Arduino1x__P4EMBED__GUITION_DSI_4.ino:29>)).

### 57 — esp32p4/ili9881c_gt911

- sequencia_de_inicializacao: novo `tft->begin, myDisplay.setDrawObject, myDisplay.startTouchGT911Waveshare` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9881c_gt911/ili9881c_gt911.ino:86>)); referência `myDisplay.setRotationCamera, myDisplay.startCamera, tft->begin, myDisplay.setDrawObject, myDisplay.startTouchGT911Waveshare` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4_WAVESHARE__DSI_7/Arduino1x__P4_WAVESHARE__DSI_7.ino:68>)).

### 59 — esp32p4/ek79007_gt911

- sequencia_de_inicializacao: novo `tft->begin, myDisplay.setDrawObject, myDisplay.startTouchGT911` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ek79007_gt911/ek79007_gt911.ino:84>)); referência `myDisplay.setRotationCamera, myDisplay.startCamera, tft->begin, myDisplay.setDrawObject, myDisplay.startTouchGT911` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__FUNCTIONAL/Arduino1x__P4EMBED__FUNCTIONAL.ino:69>)).

### 61 — esp32p4/st7789_eye

- sequencia_de_inicializacao: novo `tft->begin, myDisplay.setDrawObject` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7789_eye/st7789_eye.ino:72>)); referência `myDisplay.setRotationCamera, myDisplay.startCamera, tft->begin, myDisplay.setDrawObject` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__EYE/Arduino1x__P4EMBED__EYE.ino:54>)).

### 63 — esp32/st7796_xpt2046

- touch_arguments: novo `320,(480),(0),(33),&SPI_OBJECT,tft,(2500000),(27000000),(15)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7796_xpt2046/st7796_xpt2046.ino:100>)); referência `480,(320),(1),(33),&SPI_OBJECT,tft,(2500000),(27000000),(15)` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32EMBED__ST7796_YELLOW/Arduino1x__ESP32EMBED__ST7796_YELLOW.ino:80>)).
- Arduino_ST7796: novo `bus,-1,0,false,320,480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7796_xpt2046/st7796_xpt2046.ino:94>)); referência `bus,-1,1,true,320,480` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32EMBED__ST7796_YELLOW/Arduino1x__ESP32EMBED__ST7796_YELLOW.ino:73>)).
- TOUCH_SWAP_XY: novo `false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7796_xpt2046/st7796_xpt2046.ino:59>)); referência `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32EMBED__ST7796_YELLOW/Arduino1x__ESP32EMBED__ST7796_YELLOW.ino:33>)).
- TOUCH_INVERT_Y: novo `false` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32/st7796_xpt2046/st7796_xpt2046.ino:54>)); referência `true` ([código](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/spi/esp32/Arduino1x__ESP32EMBED__ST7796_YELLOW/Arduino1x__ESP32EMBED__ST7796_YELLOW.ino:28>)).

## Câmeras

| Nº | Sensor no novo exemplo | Widget na referência | Inicialização nova | Inicialização na referência |
| ---: | --- | --- | --- | --- |
| 49 | OV02C10 | Não; comparação parcial | [linha 93](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/jd9365_gsl3680_ov02c10/jd9365_gsl3680_ov02c10.ino:93>) | Não identificada no INO antigo |
| 56 | OV02C10 | Não; comparação parcial | [linha 93](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7701_gt911_ov02c10/st7701_gt911_ov02c10.ino:93>) | Não identificada no INO antigo |
| 58 | OV5647 | Não; comparação parcial | [linha 91](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ili9881c_gt911_ov5647/ili9881c_gt911_ov5647.ino:91>) | [linha 69](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4_WAVESHARE__DSI_7/Arduino1x__P4_WAVESHARE__DSI_7.ino:69>) |
| 60 | SC2336 | Não; comparação parcial | [linha 93](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/ek79007_gt911_sc2336/ek79007_gt911_sc2336.ino:93>) | [linha 70](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__FUNCTIONAL/Arduino1x__P4EMBED__FUNCTIONAL.ino:70>) |
| 62 | OV2710 | Não; comparação parcial | [linha 85](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7789_eye_ov2710/st7789_eye_ov2710.ino:85>); [linha 89](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7789_eye_ov2710/st7789_eye_ov2710.ino:89>); [linha 93](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/edgewx/esp32p4/st7789_eye_ov2710/st7789_eye_ov2710.ino:93>) | [linha 47](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__EYE/Arduino1x__P4EMBED__EYE.ino:47>); [linha 51](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__EYE/Arduino1x__P4EMBED__EYE.ino:51>); [linha 55](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/examples/display_models/mipi dsi/esp32p4/Arduino1x__P4EMBED__EYE/Arduino1x__P4EMBED__EYE.ino:55>) |

## Outras configurações e inconsistências antigas

A orientação dos novos exemplos segue o projeto nativo criado a partir do catálogo. As diferenças abaixo foram registradas; não foram aplicadas correções às referências. Flags `sharedSpi` de projetos sem XPT2046 não comprovam, por si sós, diferença elétrica. `touchLog` controla a saída de diagnóstico serial.

A linha `user_setup.h` compara as macros desse arquivo, separadamente do INO.

| Nº | Campo | Novo | EWX de referência | INO / user_setup.h de referência |
| ---: | --- | --- | --- | --- |
| 7 | displayIPS | true | true | false |
| 8 | displayIPS | true | true | false |
| 9 | displayIPS | true | true | false |
| 19 | sharedSpi | 1 | 0 | — |
| 20 | sharedSpi | 1 | 0 | — |
| 21 | sharedSpi | 1 | 0 | — |
| 25 | rotation | 0 | 90 | 0 |
| 25 | touchLog | false | false | true |
| 25 | dimensoes | 320 x 480 | 480 x 320 | 480 x 320 |
| 26 | rotation | 0 | 90 | 0 |
| 26 | sharedSpi | 0 | 1 | — |
| 26 | touchLog | false | false | true |
| 26 | dimensoes | 320 x 480 | 480 x 320 | 320 x 480 |
| 27 | rotation | 0 | 90 | 0 |
| 27 | sharedSpi | 0 | 1 | — |
| 27 | touchLog | false | false | true |
| 27 | dimensoes | 320 x 480 | 480 x 320 | 480 x 320 |
| 28 | rotation | 0 | 90 | 0 |
| 28 | sharedSpi | 1 | 0 | — |
| 28 | touchLog | false | false | true |
| 28 | dimensoes | 320 x 480 | 480 x 320 | 320 x 480 |
| 29 | rotation | 0 | 90 | 0 |
| 29 | touchLog | false | false | true |
| 29 | dimensoes | 320 x 480 | 480 x 320 | 320 x 480 |
| 30 | rotation | 0 | 90 | 0 |
| 30 | touchLog | false | false | true |
| 30 | dimensoes | 320 x 480 | 480 x 320 | 320 x 480 |
| 31 | rotation | 0 | 90 | 0 |
| 31 | touchLog | false | false | true |
| 31 | dimensoes | 320 x 480 | 480 x 320 | 320 x 480 |
| 32 | chip | ESP32S3 | ESP32P4 | ESP32S3 |
| 32 | rotation | 0 | 90 | 0 |
| 32 | sharedSpi | 0 | 1 | — |
| 32 | touchLog | false | false | true |
| 32 | dimensoes | 320 x 480 | 480 x 320 | 320 x 480 |
| 33 | rotation | 0 | 90 | 0 |
| 33 | touchLog | false | false | true |
| 33 | dimensoes | 320 x 480 | 480 x 320 | 320 x 480 |
| 34 | rotation | 0 | 90 | 90 |
| 34 | dimensoes | 320 x 480 | 480 x 320 | 480 x 320 |
| 35 | rotation | 0 | 90 | 90 |
| 35 | dimensoes | 320 x 480 | 480 x 320 | 480 x 320 |
| 36 | rotation | 0 | 90 | 90 |
| 36 | dimensoes | 320 x 480 | 480 x 320 | 480 x 320 |
| 37 | rotation | 0 | 90 | 0 |
| 37 | sharedSpi | 0 | 1 | — |
| 37 | dimensoes | 170 x 320 | 320 x 170 | 170 x 320 |
| 37 | displayIPS | false | true | false |
| 38 | sharedSpi | 0 | 1 | — |
| 39 | sharedSpi | 0 | 1 | — |
| 40 | sharedSpi | 0 | 1 | — |
| 41 | sharedSpi | 0 | 1 | — |
| 42 | sharedSpi | 0 | 1 | — |
| 43 | sharedSpi | 0 | 1 | — |
| 44 | sharedSpi | 0 | 1 | — |
| 45 | sharedSpi | 0 | 1 | — |
| 46 | sharedSpi | 0 | 1 | — |
| 47 | chip | ESP32S3_EMBEDDED | ESP32P4_EMBEDDED | ESP32S3_EMBEDDED |
| 47 | sharedSpi | 0 | 1 | — |
| 48 | rotation | 0 | 90 | 90 |
| 48 | camera | 0 | 2 | — |
| 48 | sharedSpi | 0 | 1 | — |
| 48 | dimensoes | 800 x 1280 | 1280 x 800 | 1280 x 800 |
| 48 | user_setup.h | DISP_DEFAULT, TOUCH_GSL3680 | — | DISP_DEFAULT, TOUCH_GSL3680, CAM_OV02C10 |
| 49 | rotation | 0 | 90 | 90 |
| 49 | sharedSpi | 0 | 1 | — |
| 49 | dimensoes | 800 x 1280 | 1280 x 800 | 1280 x 800 |
| 50 | rotation | 0 | 90 | 90 |
| 50 | sharedSpi | 0 | 1 | — |
| 50 | dimensoes | 320 x 480 | 480 x 320 | 480 x 320 |
| 51 | rotation | 0 | 90 | 90 |
| 51 | sharedSpi | 0 | 1 | — |
| 51 | dimensoes | 320 x 480 | 480 x 320 | 480 x 320 |
| 52 | rotation | 0 | 90 | 90 |
| 52 | sharedSpi | 0 | 1 | — |
| 52 | dimensoes | 320 x 480 | 480 x 320 | 480 x 320 |
| 53 | sharedSpi | 0 | 1 | — |
| 54 | rotation | 0 | 90 | 0 |
| 54 | sharedSpi | 0 | 1 | — |
| 54 | dimensoes | 240 x 320 | 320 x 240 | 320 x 240 |
| 55 | rotation | 0 | 90 | 90 |
| 55 | camera | 0 | 2 | — |
| 55 | sharedSpi | 0 | 1 | — |
| 55 | dimensoes | 480 x 800 | 800 x 480 | 800 x 480 |
| 55 | user_setup.h | DISP_DEFAULT, TOUCH_GT911 | — | DISP_DEFAULT, TOUCH_GT911, CAM_OV02C10 |
| 56 | rotation | 0 | 90 | 90 |
| 56 | sharedSpi | 0 | 1 | — |
| 56 | dimensoes | 480 x 800 | 800 x 480 | 800 x 480 |
| 57 | camera | 0 | 1 | — |
| 57 | user_setup.h | DISP_DEFAULT, TOUCH_GT911_WAVESHARE | — | DISP_DEFAULT, TOUCH_GT911_WAVESHARE, CAM_OV5647 |
| 59 | camera | 0 | 3 | — |
| 59 | user_setup.h | DISP_DEFAULT, TOUCH_GT911 | — | DISP_DEFAULT, TOUCH_GT911, CAM_SC2336 |
| 61 | camera | 0 | 4 | — |
| 61 | user_setup.h | DISP_DEFAULT | — | DISP_DEFAULT, CAM_OV2710 |
| 63 | rotation | 0 | 90 | 90 |
| 63 | camera | 0 | 1 | — |
| 63 | dimensoes | 320 x 480 | 480 x 320 | 480 x 320 |
| 63 | displayIPS | false | true | true |

## Conferências e limites

- A equivalência `GFX_NOT_DEFINED = -1` foi normalizada conforme [Arduino_DataBus.h](<C:/arduino_edgewx/portable/sketchbook/libraries/GFX_Library_for_Arduino/src/Arduino_DataBus.h:15>).
- FSPI e HSPI permanecem diferenças reais nesta comparação: [esp32-hal-spi.h](<C:/arduino_edgewx/portable/packages/esp32/hardware/esp32/3.3.12/cores/esp32/esp32-hal-spi.h:35>) define FSPI como SPI2 e HSPI como SPI3 para S3/P4.
- Para FT6336U, o gerador usa `TOUCH_FT6336`, que é a macro reconhecida pela [biblioteca instalada](<C:/arduino_edgewx/portable/sketchbook/libraries/displaywx/src/displaywx.h:515>). Não foi criada uma macro a partir do nome do catálogo.

- Os 63 projetos foram reabertos pelo MCP com o INO correto associado; os 63 PNGs correspondem às capturas nativas.
- O corpo funcional de cada INO é idêntico ao exportado pelo MCP. Foram acrescentados somente comentários de identificação, pinagem e uso. Cada `user_setup.h` é idêntico ao artefato exportado.
- Dimensões, orientação, macros de touch/câmera, presença de interação nos modelos com touch e compartilhamento SPI exigido foram conferidos estaticamente.
- Referências preservadas: 294 arquivos, sem alteração de conteúdo: **sim**.
- `user_setup.h` global preservado: **sim**.

As evidências detalhadas da execução, estados MCP, manifestos de geração e comparação estão em [artifacts/edgewx-examples-20261201](<C:/Users/Anglo/Documents/Qt/edgewx_fullqt/artifacts/edgewx-examples-20261201>).

## Reteste pendente

A autorização de implementação e atualização do preset 19 foi atendida. O reteste físico da integração gerada cabe ao usuário. A compatibilidade de compilação P4 com a versão instalada de Arduino_GFX permanece registrada acima; nenhuma inicialização P4 foi alterada para contornar esse problema.
