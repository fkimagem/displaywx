/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 15
 * Placa: ST7789 - 8bit
 * Chip: ESP32S3_EMBEDDED
 * Display: ST7789 - 8bit
 * Tela efetiva: 170 x 320; rotacao: 0 graus
 * Touch: None
 * Camera: None
 * Barramento: paralelo 8 bits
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
 * DISP_DC = 7
 * DISP_CS = 6
 * DISP_WR = 8
 * DISP_RD = 9
 * DISP_D0 = 39
 * DISP_D1 = 40
 * DISP_D2 = 41
 * DISP_D3 = 42
 * DISP_D4 = 45
 * DISP_D5 = 46
 * DISP_D6 = 47
 * DISP_D7 = 48
 * DISP_PWD = 15
 * DISP_RST = 5
 * SD_MISO = -1
 * SD_MOSI = -1
 * SD_SCLK = -1
 * SD_CS = -1
 */

#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold4pt7b.h>
#include <fonts/RobotoBold/RobotoBold9pt7b.h>
#include <fonts/RobotoBold/RobotoBold5pt7b.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 170;
const int DISPLAY_H = 320;
const int DISP_BL = 38;
const int DISP_DC = 7;
const int DISP_CS = 6;
const int DISP_WR = 8;
const int DISP_RD = 9;
const int DISP_D0 = 39;
const int DISP_D1 = 40;
const int DISP_D2 = 41;
const int DISP_D3 = 42;
const int DISP_D4 = 45;
const int DISP_D5 = 46;
const int DISP_D6 = 47;
const int DISP_D7 = 48;
const int DISP_PWD = 15;
const int DISP_RST = 5;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();

Arduino_DataBus *bus = nullptr;
Arduino_GFX *tft = nullptr;
DisplayWX myDisplay;

void setup() {
    Serial.begin(115200);
    pinMode(DISP_PWD, OUTPUT);
    digitalWrite(DISP_PWD, HIGH);
    pinMode(DISP_BL, OUTPUT);
    digitalWrite(DISP_BL, HIGH);
    bus = new Arduino_ESP32PAR8Q(DISP_DC, DISP_CS, DISP_WR, DISP_RD, DISP_D0, DISP_D1, DISP_D2, DISP_D3, DISP_D4, DISP_D5, DISP_D6, DISP_D7);
    tft = new Arduino_ST7789(bus, DISP_RST, rotationScreen, isIPS, 170, 320, 35, 0, 35, 0);
    tft->begin();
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
    myDisplay.printText("EDGEWX / DISPLAY", 85, 16, C_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold4pt7b, {50, 8, 71, 10}, true);
    myDisplay.printText("ST7789", 85, 40, C_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold9pt7b, {53, 23, 64, 22}, true);
    tft->fillCircle(63, 160, 28, CFK_COLOR074);
    tft->fillCircle(107, 160, 28, CFK_COLOR038);
    tft->fillCircle(85, 175, 20, CFK_COLOR014);
    tft->fillRect(10, 234, 26, 5, CFK_COLOR074);
    tft->fillRect(35, 234, 26, 5, CFK_COLOR014);
    tft->fillRect(60, 234, 26, 5, CFK_COLOR020);
    tft->fillRect(85, 234, 26, 5, CFK_COLOR038);
    tft->fillRect(110, 234, 26, 5, CFK_COLOR050);
    tft->fillRect(135, 234, 26, 5, CFK_COLOR062);
    myDisplay.printText("170 x 320", 85, 272, C_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold5pt7b, {63, 262, 45, 12}, true);
    myDisplay.printText("COLOR / NO TOUCH", 85, 309, C_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold4pt7b, {49, 301, 72, 10}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
}
