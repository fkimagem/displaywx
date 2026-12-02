/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 27
 * Placa: ESP32-P4 EYE
 * Chip: ESP32P4_EMBEDDED
 * Display: ST7789 - SPIDMA
 * Tela efetiva: 240 x 240; rotacao: 0 graus
 * Touch: None
 * Camera: None
 * Barramento: SPI DMA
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
 * DISP_RST = 15
 * DISP_DC = 19
 * DISP_CS = 18
 * DISP_MOSI = 16
 * DISP_MISO = -1
 * DISP_SCLK = 17
 * DISP_LED = 20
 * SD_MISO = 39
 * SD_MOSI = 44
 * SD_SCLK = 43
 * SD_CS = 42
 */

#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold6pt7b.h>
#include <fonts/RobotoBold/RobotoBold12pt7b.h>
#include <fonts/RobotoBold/RobotoBold8pt7b.h>
#include <fonts/RobotoBold/RobotoBold4pt7b.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 240;
const int DISPLAY_H = 240;
const int DISP_FREQUENCY = 40000000;
const int DISP_RST = 15;
const int DISP_DC = 19;
const int DISP_CS = 18;
const int DISP_MOSI = 16;
const int DISP_MISO = -1;
const int DISP_SCLK = 17;
const int DISP_LED = 20;
const uint8_t rotationScreen = 0;
const bool isIPS = true;

void loadWidgets();
void DisplayLab();

SPIClass spiPrimary(FSPI);
Arduino_DataBus *bus = nullptr;
Arduino_GFX *tft = nullptr;
DisplayWX myDisplay;

void setup() {
    Serial.begin(115200);
    pinMode(DISP_LED, OUTPUT);
    digitalWrite(DISP_LED, LOW);
    bus = new Arduino_ESP32SPIDMA(DISP_DC, DISP_CS, DISP_SCLK, DISP_MOSI, DISP_MISO, SPI2_HOST + 1, false);
    tft = new Arduino_ST7789(bus, DISP_RST, rotationScreen, isIPS, DISPLAY_W, DISPLAY_H, 0, 0, 0, 0);
    tft->begin(DISP_FREQUENCY);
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
    myDisplay.printText("EDGEWX / DISPLAY", 120, 19, C_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold6pt7b, {67, 8, 106, 15}, true);
    myDisplay.printText("ST7789", 120, 46, C_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold12pt7b, {78, 23, 85, 29}, true);
    tft->fillCircle(90, 120, 39, CFK_COLOR074);
    tft->fillCircle(150, 120, 39, CFK_COLOR038);
    tft->fillCircle(120, 141, 28, CFK_COLOR014);
    tft->fillRect(10, 175, 38, 5, CFK_COLOR074);
    tft->fillRect(47, 175, 38, 5, CFK_COLOR014);
    tft->fillRect(83, 175, 38, 5, CFK_COLOR020);
    tft->fillRect(120, 175, 38, 5, CFK_COLOR038);
    tft->fillRect(157, 175, 38, 5, CFK_COLOR050);
    tft->fillRect(193, 175, 38, 5, CFK_COLOR062);
    myDisplay.printText("240 x 240", 120, 212, C_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold8pt7b, {84, 197, 72, 20}, true);
    myDisplay.printText("COLOR / NO TOUCH", 120, 234, C_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold4pt7b, {84, 226, 72, 10}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
}
