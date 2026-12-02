/*
 * EDGEwx display example / exemplo de tela
 * Device ID: 27
 * Placa: ESP32-P4 EYE
 * Chip: ESP32P4_EMBEDDED
 * Display: ST7789 - SPIDMA
 * Tela efetiva: 240 x 240; rotacao: 0 graus
 * Touch: None
 * Camera: OV2710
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
 * CAM_SDA = 7
 * CAM_SCL = 8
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
#include <fonts/RobotoBold/RobotoBold5pt7b.h>
#include <ESP_Video.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 240;
const int DISPLAY_H = 240;
const int DISP_FREQUENCY = 40000000;
const int CAM_SDA = 7;
const int CAM_SCL = 8;
const int CAM_FREQUENCY_SCCB = 24000000;
const int CAM_INT = -1;
const int CAM_RST = 26;
const int CAM_WIDTH = 1920;
const int CAM_HEIGHT = 1080;
const int CAM_I2C_PORT = 0;
const bool CAM_MIRROR_X = false;
const bool CAM_MIRROR_Y = false;
const int CAM_PIN_CLK = 11;
const int CAM_PIN_PWR_EN = 12;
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
CameraMipi w_3_camera_preview(12, 63, 0);
CameraMipi *widgets_CameraMipi[] = {&w_3_camera_preview};

void setup() {
    Serial.begin(115200);
    if (!myDisplay.getCamera().enableBoardPower(CAM_PIN_PWR_EN)){
        Serial.println("failed to enable camera/LCD power (GPIO CAM_PIN_PWR_EN)");
        return;
    }
    if (!myDisplay.getCamera().startXclk(CAM_PIN_CLK, CAM_FREQUENCY_SCCB)){
        return;
    }
    myDisplay.setRotationCamera(rotationScreen, CAM_MIRROR_X, CAM_MIRROR_Y);
    if(myDisplay.startCamera(CAM_I2C_PORT, CAM_SCL, CAM_SDA, 400000, CAM_RST, CAM_INT, CAM_WIDTH, CAM_HEIGHT)){
        myDisplay.getCamera().startPpa();
    }else{
        Serial.println("Camera not started");
    }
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
    myDisplay.printText("EDGEWX / CAMERA", 120, 21, C_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold6pt7b, {67, 10, 107, 15}, true);
    myDisplay.printText("ST7789", 120, 52, C_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold12pt7b, {78, 29, 85, 29}, true);
    tft->fillRoundRect(10, 61, 220, 126, 4, CFK_COLOR050);
    myDisplay.printText("OV2710", 120, 211, C_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold8pt7b, {91, 196, 59, 20}, true);
    myDisplay.printText("240 x 240 / ESP32P4", 120, 237, C_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold5pt7b, {73, 227, 95, 12}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        CameraMipiConfig config{};
        config.fps = 5;
        config.height = 122;
        config.showFps = false;
        config.showZoomLevel = false;
        config.width = 216;
        w_3_camera_preview.setup(config);
    }
    myDisplay.setCameraMipi(widgets_CameraMipi, 1);
}
