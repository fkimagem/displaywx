/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 17
 * Placa: SSD1306
 * Chip: ESP32S3
 * Display: SD1306
 * Tela efetiva: 128 x 32; rotacao: 0 graus
 * Touch: None
 * Camera: None
 * Barramento: interface do driver SD1306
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
 * DISP_SDA = 14
 * DISP_SCL = 13
 * DISP_RST = -1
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
#include <Adafruit_SSD1306.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold7pt7b.h>
#include <fonts/RobotoBold/RobotoBold4pt7b.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 128;
const int DISPLAY_H = 32;
const uint8_t DISP_ADDRESS = 0x3C;
const int DISP_SDA = 14;
const int DISP_SCL = 13;
const int DISP_RST = -1;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();

Adafruit_SSD1306 *tft = nullptr;
DisplayWX myDisplay;

void setup() {
    Serial.begin(115200);
    Wire.begin(DISP_SDA, DISP_SCL);
    tft = new Adafruit_SSD1306(128, 32, &Wire, DISP_RST);
    if(!tft->begin(SSD1306_SWITCHCAPVCC, DISP_ADDRESS, false, false)) {
        Serial.println("Failed to initialize SSD1306");
        for(;;);
    }
    myDisplay.setDrawObject(tft);
    loadWidgets();
    myDisplay.loadScreen(DisplayLab);
    myDisplay.createTask(false, 3);
}

void loop() {
    delay(100);
}

void DisplayLab() {
    myDisplay.setBackgroundColor(CFK_WHITE);
    myDisplay.printText("SSD1306", 3, 15, L_BASELINE, CFK_BLACK, CFK_WHITE, &RobotoBold7pt7b, {3, 2, 59, 17}, true);
    myDisplay.printText("128x32", 125, 12, R_BASELINE, CFK_BLACK, CFK_WHITE, &RobotoBold4pt7b, {98, 4, 27, 10}, true);
    tft->fillRect(4, 22, 10, 6, CFK_BLACK);
    tft->fillRect(19, 22, 10, 6, CFK_WHITE);
    tft->fillRect(34, 22, 10, 6, CFK_BLACK);
    tft->fillRect(49, 22, 10, 6, CFK_WHITE);
    tft->fillRect(64, 22, 10, 6, CFK_BLACK);
    tft->fillRect(79, 22, 10, 6, CFK_WHITE);
    tft->fillRect(94, 22, 10, 6, CFK_BLACK);
    tft->fillRect(109, 22, 10, 6, CFK_WHITE);
    myDisplay.drawWidgetsOnScreen(0);
    tft->display();
}

void loadWidgets() {
}
