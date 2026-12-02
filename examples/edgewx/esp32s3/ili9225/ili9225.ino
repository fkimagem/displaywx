/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 8
 * Placa: ILI9225 TFT 2.2in
 * Chip: ESP32S3
 * Display: ILI9225
 * Tela efetiva: 176 x 220; rotacao: 0 graus
 * Touch: None
 * Camera: None
 * Barramento: SPI hardware
 * SPI: Conforme inicializacao gerada
 *
 * Antes de compilar no seu ESP32:
 * 1. Selecione a placa/chip indicado e confira as ligacoes abaixo.
 * 2. Guarde uma copia do user_setup.h atual da biblioteca displaywx.
 * 3. Aplique o user_setup.h desta pasta na raiz da biblioteca displaywx.
 *    A biblioteca le seu proprio user_setup.h; a copia no sketch nao e aplicada automaticamente.
 * 4. Consulte relatorio-divergencias.md na raiz examples/edgewx.
 * Este exemplo foi gerado pelo MCP; nao foi compilado, carregado ou testado em hardware nesta entrega.
 *
 * Pinos configurados no projeto:
 * Cartao SD: desativado neste exemplo; os sinais SD_ abaixo nao sao inicializados.
 * DISP_MOSI = 11
 * DISP_MISO = -1
 * DISP_SCLK = 12
 * DISP_CS = 10
 * DISP_DC = 8
 * DISP_RST = 9
 * SD_MISO = -1
 * SD_MOSI = -1
 * SD_SCLK = -1
 * SD_CS = -1
 */

#if CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32S3
#define VSPI FSPI
#endif
#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold6pt7b.h>
#include <fonts/RobotoBold/RobotoBold12pt7b.h>
#include <fonts/RobotoBold/RobotoBold8pt7b.h>
#include <fonts/RobotoBold/RobotoBold4pt7b.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 176;
const int DISPLAY_H = 220;
const int DISP_FREQUENCY = 27000000;
const int DISP_MOSI = 11;
const int DISP_MISO = -1;
const int DISP_SCLK = 12;
const int DISP_CS = 10;
const int DISP_DC = 8;
const int DISP_RST = 9;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();

SPIClass spiPrimary(FSPI);
Arduino_DataBus *bus = nullptr;
Arduino_GFX *tft = nullptr;
DisplayWX myDisplay;

void setup() {
    Serial.begin(115200);
    spiPrimary.begin(DISP_SCLK, DISP_MISO, DISP_MOSI);
    bus = new Arduino_HWSPI(DISP_DC, DISP_CS, DISP_SCLK, DISP_MOSI, DISP_MISO, &spiPrimary);
    tft = new Arduino_ILI9225(bus, DISP_RST);
    tft->begin(DISP_FREQUENCY);
    tft->setRotation(rotationScreen);
    myDisplay.setDrawObject(tft);
    loadWidgets();
    myDisplay.loadScreen(DisplayLab);
    myDisplay.createTask(false, 3);
}

void loop() {
    delay(100);
}

void DisplayLab() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    myDisplay.printText("EDGEWX / DISPLAY", 88, 19, C_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold6pt7b, {35, 8, 106, 15}, true);
    myDisplay.printText("ILI9225", 88, 46, C_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold12pt7b, {47, 23, 83, 29}, true);
    tft->fillCircle(66, 110, 29, CFK_COLOR074);
    tft->fillCircle(110, 110, 29, CFK_COLOR038);
    tft->fillCircle(88, 125, 21, CFK_COLOR014);
    tft->fillRect(10, 161, 27, 5, CFK_COLOR074);
    tft->fillRect(36, 161, 27, 5, CFK_COLOR014);
    tft->fillRect(62, 161, 27, 5, CFK_COLOR020);
    tft->fillRect(88, 161, 27, 5, CFK_COLOR038);
    tft->fillRect(114, 161, 27, 5, CFK_COLOR050);
    tft->fillRect(140, 161, 27, 5, CFK_COLOR062);
    myDisplay.printText("176 x 220", 88, 195, C_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold8pt7b, {52, 180, 72, 20}, true);
    myDisplay.printText("COLOR / NO TOUCH", 88, 215, C_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold4pt7b, {52, 207, 72, 10}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
}
