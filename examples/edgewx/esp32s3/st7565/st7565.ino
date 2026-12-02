/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 18
 * Placa: ST7565
 * Chip: ESP32S3
 * Display: ST7565 - U8G2
 * Tela efetiva: 128 x 64; rotacao: 0 graus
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
 * DISP_SCLK = 12
 * DISP_DT = 11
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
#include <U8g2lib.h>
#include <displaywx.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 128;
const int DISPLAY_H = 64;
const int DISP_SCLK = 12;
const int DISP_DT = 11;
const int DISP_CS = 10;
const int DISP_DC = 8;
const int DISP_RST = 9;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void DisplayLab();

SPIClass spiPrimary(FSPI);
U8G2_ST7565_NHD_C12864_F_4W_SW_SPI *tft = nullptr;
void u8g2_prepare(void) {
    tft->setFont(u8g2_font_6x10_tf);
    tft->setFontRefHeightExtendedText();
    tft->setDrawColor(CFK_WHITE);
    tft->setFontPosTop();
    tft->setFontDirection(0);
}
DisplayWX myDisplay;

void setup() {
    Serial.begin(115200);
    tft = new U8G2_ST7565_NHD_C12864_F_4W_SW_SPI(U8G2_R0, DISP_SCLK, DISP_DT, DISP_CS, DISP_DC, DISP_RST);
    tft->begin();
    tft->enableUTF8Print();
    tft->clearBuffer();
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
    tft->setDrawColor(CFK_BLACK);
    tft->drawBox(4, 3, 32, 10);
    tft->setFont(u8g2_font_helvB08_tf);
    tft->setFontPosBaseline();
    tft->setFontMode(1);
    tft->setDrawColor(CFK_WHITE);
    tft->drawUTF8(4, 11, "EDGEWX");
    tft->setDrawColor(CFK_BLACK);
    tft->drawBox(4, 15, 71, 24);
    tft->setFont(u8g2_font_helvB10_tf);
    tft->setFontPosBaseline();
    tft->setFontMode(1);
    tft->setDrawColor(CFK_WHITE);
    tft->drawUTF8(4, 34, "ST7565");
    tft->setDrawColor(CFK_WHITE);
    tft->drawBox(4, 45, 18, 5);
    tft->setDrawColor(CFK_WHITE);
    tft->drawBox(24, 45, 18, 5);
    tft->setDrawColor(CFK_WHITE);
    tft->drawBox(44, 45, 18, 5);
    tft->setDrawColor(CFK_WHITE);
    tft->drawBox(64, 45, 18, 5);
    tft->setDrawColor(CFK_WHITE);
    tft->drawBox(84, 45, 18, 5);
    tft->setDrawColor(CFK_WHITE);
    tft->drawBox(104, 45, 18, 5);
    tft->setDrawColor(CFK_BLACK);
    tft->drawBox(4, 54, 62, 10);
    tft->setFont(u8g2_font_helvB08_tf);
    tft->setFontPosBaseline();
    tft->setFontMode(1);
    tft->setDrawColor(CFK_WHITE);
    tft->drawUTF8(4, 62, "128 x 64 / MONO");
    tft->setDrawColor(CFK_WHITE);
    myDisplay.drawWidgetsOnScreen(0);
    tft->sendBuffer();
}

void loadWidgets() {
}
