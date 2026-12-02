/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 16
 * Placa: PCD8544
 * Chip: ESP32S3
 * Display: PDC8544
 * Tela efetiva: 84 x 48; rotacao: 0 graus
 * Touch: None
 * Camera: None
 * Barramento: SPI por software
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
 * DISP_DIN = 11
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
#include <Adafruit_GFX.h>
#include <Adafruit_PCD8544.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold4pt7b.h>
#include <fonts/RobotoBold/RobotoBold7pt7b.h>
#include <fonts/RobotoBold/RobotoBold3pt7b.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 84;
const int DISPLAY_H = 48;
const int DISP_DIN = 11;
const int DISP_SCLK = 12;
const int DISP_CS = 10;
const int DISP_DC = 8;
const int DISP_RST = 9;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();

SPIClass spiPrimary(FSPI);
Adafruit_PCD8544 *tft = nullptr;
DisplayWX myDisplay;

void setup() {
    Serial.begin(115200);
    tft = new Adafruit_PCD8544(DISP_SCLK, DISP_DIN, DISP_DC, DISP_CS, DISP_RST);
    tft->begin();
    tft->setContrast(75);
    tft->clearDisplay();
    myDisplay.setDrawObject(tft);
    loadWidgets();
    myDisplay.loadScreen(DisplayLab);
    myDisplay.createTask(false, 3);
}

void loop() {
    delay(100);
}

void DisplayLab() {
    myDisplay.setBackgroundColor(CFK_BLACK);
    myDisplay.printText("EDGEWX", 4, 11, L_BASELINE, CFK_WHITE, CFK_BLACK, &RobotoBold4pt7b, {4, 3, 32, 10}, true);
    myDisplay.printText("PCD8544", 4, 28, L_BASELINE, CFK_WHITE, CFK_BLACK, &RobotoBold7pt7b, {4, 15, 60, 17}, true);
    tft->fillRect(4, 29, 10, 5, CFK_WHITE);
    tft->fillRect(17, 29, 10, 5, CFK_WHITE);
    tft->fillRect(29, 29, 10, 5, CFK_WHITE);
    tft->fillRect(42, 29, 10, 5, CFK_WHITE);
    tft->fillRect(55, 29, 10, 5, CFK_WHITE);
    tft->fillRect(67, 29, 10, 5, CFK_WHITE);
    myDisplay.printText("84 x 48 / MONO", 4, 44, L_BASELINE, CFK_WHITE, CFK_BLACK, &RobotoBold3pt7b, {4, 38, 43, 8}, true);
    myDisplay.drawWidgetsOnScreen(0);
    tft->display();
}

void loadWidgets() {
}
