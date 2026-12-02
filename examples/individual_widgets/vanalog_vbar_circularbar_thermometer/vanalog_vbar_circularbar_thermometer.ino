// Visual layout regenerated with EDGEwx MCP; application logic preserved.
/*

--- English ---

This project is an example of displaying one analog value (from ADC on pin 16) using several
different visual widgets: VBar (vertical and horizontal), VAnalog, CircularBar, Thermometer and
Label. There are no touch callbacks; the loop reads the ADC, maps the value to 0–100 and to
-100–100, then updates all widgets inside startCustomDraw and finishCustomDraw so the display is
refreshed once per cycle. The same reading is shown as a vertical bar, a horizontal bar, a circular
progress bar, a thermometer (with a Label as subtitle for the numeric value) and a vertical analog
scale with arrow, so you can compare how each widget represents the value.

The project uses an ST7796 display, an FT6336U capacitive touch and an ESP32S3. Pin 16 is used as
analog input. The screen shows the title "Read ADC" and all widgets on a white background. The
Thermometer widget is linked to a Label that displays the current value with suffix "C".

The VBar, VAnalog, CircularBar and Thermometer widgets are updated in the loop with setValue(); the
VAnalog uses the -100 to 100 range so the arrow can move in both directions. The Label is updated
automatically by the Thermometer via its subtitle pointer. The loop runs every 2 seconds. Screen
drawing is done in screen0 with drawWidgetsOnScreen(0).

--- Português ---

Este projeto é um exemplo de exibição de um valor analógico (do ADC no pino 16) em vários widgets
visuais: VBar (vertical e horizontal), VAnalog, CircularBar, Thermometer e Label. Não há callbacks
de toque; o loop lê o ADC, mapeia o valor para 0–100 e para -100–100 e atualiza todos os widgets
entre startCustomDraw e finishCustomDraw para que o display seja atualizado uma vez por ciclo. A
mesma leitura é mostrada como barra vertical, barra horizontal, barra circular de progresso,
termômetro (com um Label como legenda do valor numérico) e escala analógica vertical com seta, para
comparar como cada widget representa o valor.

O projeto utiliza um display ST7796, um touch capacitivo FT6336U e um ESP32S3. O pino 16 é usado
como entrada analógica. A tela exibe o título "Read ADC" e todos os widgets sobre fundo branco. O
widget Thermometer está ligado a um Label que exibe o valor atual com sufixo "C".

Os widgets VBar, VAnalog, CircularBar e Thermometer são atualizados no loop com setValue(); o
VAnalog usa a faixa -100 a 100 para que a seta se mova nos dois sentidos. O Label é atualizado
automaticamente pelo Thermometer através do ponteiro subtitle. O loop executa a cada 2 segundos. O
desenho da tela é feito em screen0 com drawWidgetsOnScreen(0).

*/

// Include for plugins of chip 0
#if CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32S3
#define VSPI FSPI
#endif
// Include external libraries and files
#include <SPI.h>
#include <Arduino_GFX_Library.h>
// In DisplayWX/user_setup.h, enable DISP_DEFAULT and TOUCH_FT6336.
// Enable only the FT6336 touch driver for this hardware configuration.
#include <displaywx.h>
#include <fonts/RobotoRegular/RobotoRegular10pt7b.h>
#include <fonts/RobotoBold/RobotoBold14pt7b.h>
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoBold/RobotoBold7pt7b.h>


    /* Project setup:
    * MCU: ESP32S3
    * Display: ST7796
    * Touch: FT6336U
    */
// Defines for font and files
#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 480;
const int DISPLAY_H = 320;
const int DISP_FREQUENCY = 27000000;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_X1 = 320;
const int TOUCH_MAP_Y1 = 480;
const bool TOUCH_SWAP_XY = true;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = true;
const int DISP_MOSI = 11;
const int DISP_MISO = -1;
const int DISP_SCLK = 12;
const int DISP_CS = 10;
const int DISP_DC = 8;
const int DISP_RST = 9;
const int TOUCH_SCL = 13;
const int TOUCH_SDA = 14;
const int TOUCH_INT = 18;
const int TOUCH_RST = 17;
const uint8_t rotationScreen = 1; // This value can be changed depending of orientation of your screen
const bool isIPS = true; // Come display can use this as bigEndian flag

// Prototypes for each screen
void screen0();
void loadWidgets();

// Prototypes for callback functions

// Create global SPI object
#if defined(CONFIG_IDF_TARGET_ESP32S3)
SPIClass spi_shared(FSPI);
#else
SPIClass spi_shared(HSPI);
#endif
Arduino_DataBus *bus = nullptr;
Arduino_GFX *tft = nullptr;
DisplayWX myDisplay;
// Create global objects. Constructor is: xPos, yPos and indexScreen
VBar vertbar1(50, 145, 0);
VBar vertbar2(50, 105, 0);
VAnalog vertalog1(283, 104, 0);
CircularBar circload1(172, 205, 0);
Thermometer thermometer1(375, 104, 0);
Label labelthermometer11(396, 271, 0);
Label *widgets_Label[] = {&labelthermometer11};
VAnalog *widgets_VAnalog[] = {&vertalog1};
VBar *widgets_VBar[] = {&vertbar1, &vertbar2};
CircularBar *widgets_CircularBar[] = {&circload1};
Thermometer *widgets_Thermometer[] = {&thermometer1};

const int pinAdc = 16;

void setup(){

    Serial.begin(115200);
    // Start SPI object for display
    spi_shared.begin(DISP_SCLK, DISP_MISO, DISP_MOSI);
    bus = new Arduino_HWSPI(DISP_DC, DISP_CS, DISP_SCLK, DISP_MOSI, DISP_MISO, &spi_shared);
    tft = new Arduino_ST7796(bus, DISP_RST, rotationScreen, isIPS, 320, 480);
    tft->begin(DISP_FREQUENCY);
    myDisplay.setDrawObject(tft); // Reference to object to draw on screen
    // Setup touch
    myDisplay.setTouchCorners(TOUCH_MAP_X0, TOUCH_MAP_X1, TOUCH_MAP_Y0, TOUCH_MAP_Y1);
    myDisplay.setInvertAxis(TOUCH_INVERT_X, TOUCH_INVERT_Y);
    myDisplay.setSwapAxis(TOUCH_SWAP_XY);
    myDisplay.startTouchFT6336(DISPLAY_W, DISPLAY_H, rotationScreen, TOUCH_SDA, TOUCH_SCL, TOUCH_INT, TOUCH_RST);
    //myDisplay.enableTouchLog();
    loadWidgets(); // This function is used to setup with widget individualy
    myDisplay.loadScreen(screen0); // Use this line to change between screens
    myDisplay.createTask(false, 3); // Initialize the task to read touch and draw

    pinMode(pinAdc, INPUT);
}

void loop(){

    int valueAdc = analogRead(pinAdc);
    int mappedValue0to100 = map(valueAdc, 0, 4095, 0, 100);
    int mappedValueMinus100to100 = map(valueAdc, 0, 4095, -100, 100);

    myDisplay.startCustomDraw();
    vertalog1.setValue(mappedValueMinus100to100, true); //Use this command to change widget value.
    vertbar1.setValue(mappedValue0to100); //Use this command to change widget value.
    vertbar2.setValue(mappedValue0to100); //Use this command to change widget value.
    circload1.setValue(mappedValue0to100); //Use this command to change widget value.
    thermometer1.setValue(mappedValue0to100); //Use this command to change widget value.
    myDisplay.finishCustomDraw();
    delay(2000);
}

void screen0() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(20, 85, 440, 198, 12, CFK_GREY2);
    myDisplay.printText("SENSOR GALLERY", 24, 72, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {24, 35, 324, 47}, true);
    myDisplay.printText("DISPLAYWX   /   WIDGET LAB", 24, 27, L_BASELINE, CFK_COLOR074, CFK_GREY1, &RobotoBold7pt7b, {24, 14, 184, 17}, true);
    myDisplay.printText("ADC / One reading, multiple visual indicators", 24, 314, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold7pt7b, {24, 301, 281, 17}, true);
    tft->fillRoundRect(24, 76, 58, 4, 2, CFK_COLOR074);
    myDisplay.drawWidgetsOnScreen(0);
}

// Configure each widgtes to be used
void loadWidgets() {
    {
        VerticalBarConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.borderColor = CFK_GREY4;
        config.filledColor = CFK_COLOR038;
        config.height = 116;
        config.maxValue = 100;
        config.minValue = 0;
        config.orientation = Orientation::VERTICAL;
        config.round = 4;
        config.subtitle = nullptr;
        config.width = 25;
        config.minValue = 0;
        config.maxValue = 100;
        vertbar1.setup(config);
    }
    {
        VerticalBarConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.borderColor = CFK_GREY4;
        config.filledColor = CFK_COLOR074;
        config.height = 20;
        config.maxValue = 100;
        config.minValue = 0;
        config.orientation = Orientation::HORIZONTAL;
        config.round = 4;
        config.subtitle = nullptr;
        config.width = 180;
        config.minValue = 0;
        config.maxValue = 100;
        vertbar2.setup(config);
    }
    {
        VerticalAnalogConfig config{};
        config.arrowColor = CFK_COLOR074;
        config.backgroundColor = CFK_GREY2;
        config.borderColor = CFK_COLOR047;
        config.height = 154;
        config.maxValue = 100;
        config.minValue = -100;
        config.steps = 5;
        config.textColor = CFK_WHITE;
        config.width = 40;
        config.minValue = -100;
        config.maxValue = 100;
        vertalog1.setup(config);
    }
    {
        CircularBarConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.backgroundText = CFK_GREY2;
        config.color = CFK_COLOR038;
        config.endAngle = 0;
        config.font = &RobotoBold14pt7b;
        config.inverted = false;
        config.maxValue = 100;
        config.minValue = 0;
        config.radius = 48;
        config.showValue = true;
        config.startAngle = 0;
        config.textColor = CFK_WHITE;
        config.thickness = 13;
        config.minValue = 0;
        config.maxValue = 100;
        circload1.setup(config);
    }
    {
        ThermometerConfig config{};
        config.backgroundColor = CFK_GREY2;
        config.decimalPlaces = 0;
        config.filledColor = CFK_COLOR014;
        config.height = 138;
        config.markColor = CFK_GREY10;
        config.maxValue = 100;
        config.minValue = 0;
        config.subtitle = &labelthermometer11;
        config.unit = "C";
        config.width = 42;
        config.minValue = 0;
        config.maxValue = 100;
        thermometer1.setup(config);
    }
    {
        LabelConfig config{};
        config.backgroundAnchorX = 396.000000f;
        config.backgroundAnchorY = 252.000000f;
        config.backgroundColor = CFK_GREY2;
        config.backgroundDatum = TC_DATUM;
        config.datum = C_BASELINE;
        config.fillBackground = true;
        config.fontColor = CFK_COLOR014;
        config.fontFamily = &RobotoRegular10pt7b;
        config.prefix = "";
        config.suffix = "C";
        config.text = "50";
        config.textMetrics = &edgewx_text_RobotoRegular10;
        labelthermometer11.setup(config);
        labelthermometer11.setSuffix("C");
        labelthermometer11.setPrefix("");
    }
    myDisplay.setLabel(widgets_Label, 1);
    myDisplay.setVAnalog(widgets_VAnalog, 1);
    myDisplay.setVBar(widgets_VBar, 2);
    myDisplay.setCircularBar(widgets_CircularBar, 1);
    myDisplay.setThermometer(widgets_Thermometer, 1);
    vertbar1.setValue(50);
    vertbar2.setValue(50);
    vertalog1.setValue(50, true);
    circload1.setValue(50);
    thermometer1.setValue(50);
}


