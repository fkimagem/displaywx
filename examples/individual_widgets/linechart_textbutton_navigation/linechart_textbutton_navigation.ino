// Visual layout regenerated with EDGEwx MCP; application logic preserved.
/*

--- English ---

This project is an example of a LineChart with one series and navigation between two screens. Screen 0
shows the chart (ADC on pin 16 mapped to 0–100, updated every 10 ms) and a "Next" button; screen 1
shows a message and a "Click here" button to return. The LineChart is configured with
workInBackground = true: the chart keeps receiving new values via push() even when the user is on
screen 1, so when they go back to screen 0 the graph already has the latest data and no points are
lost while the chart was not visible.

The number of series in the chart is one. By default the screen editor uses two series; here the
second line was given the same colour as the graph background, so it was removed during code
generation and only one series remains (one line and one Label as subtitle).

The project uses an ST7796 display, an FT6336U capacitive touch and an ESP32S3. The loop reads the
ADC, maps to 0–100, and calls linechart1.push(0, mappedValue) inside startCustomDraw and
finishCustomDraw. The "Next" button callback loads screen 1; the "Click here" button callback loads
screen 0. Screen drawing is done in screen0() and screen1() with drawWidgetsOnScreen() for the
current screen index.

--- Português ---

Este projeto é um exemplo de LineChart com uma série e navegação entre duas telas. A tela 0 exibe o
gráfico (ADC no pino 16 mapeado para 0–100, atualizado a cada 10 ms) e um botão "Next"; a tela 1
exibe uma mensagem e um botão "Click here" para voltar. O LineChart está configurado com
workInBackground = true: o gráfico continua recebendo novos valores via push() mesmo quando o
usuário está na tela 1, de modo que ao voltar para a tela 0 o gráfico já tem os dados mais recentes
e nenhum ponto é perdido enquanto o gráfico não estava visível.

A quantidade de séries no gráfico é uma. Por padrão o editor de tela usa duas séries; aqui a cor da
segunda linha ficou igual à cor de fundo do gráfico, então ela foi removida na geração de código e
permanece apenas uma série (uma linha e um Label como legenda).

O projeto utiliza um display ST7796, um touch capacitivo FT6336U e um ESP32S3. O loop lê o ADC,
mapeia para 0–100 e chama linechart1.push(0, mappedValue) entre startCustomDraw e finishCustomDraw.
O callback do botão "Next" carrega a tela 1; o callback do botão "Click here" carrega a tela 0. O
desenho das telas é feito em screen0() e screen1() com drawWidgetsOnScreen() para o índice da tela
atual.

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
#include <fonts/RobotoBold/RobotoBold10pt7b.h>
#include <fonts/RobotoBold/RobotoBold8pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular10pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular5pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular8pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular9pt7b.h>
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoBold/RobotoBold7pt7b.h>
#include <fonts/RobotoBold/RobotoBold11pt7b.h>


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
void screen1();
void loadWidgets();

// Prototypes for callback functions
void btnnext_cb();
void btnbackpage_cb();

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
LineChart linechart1(46, 101, 0);
TextButton btnnext(315, 237, 0);
Label labelchart11(55, 265, 0);
TextButton btnbackpage(130, 196, 1);
static uint16_t linechart1_colors[] = {CFK_COLOR038};
static Label *linechart1_subtitles[] = {&labelchart11};
Label *widgets_Label[] = {&labelchart11};
LineChart *widgets_LineChart[] = {&linechart1};
TextButton *widgets_TextButton[] = {&btnnext, &btnbackpage};

const int pinAdcFrequencyGenerator = 16;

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

    pinMode(pinAdcFrequencyGenerator, INPUT);
}

void loop(){

    int valueAdc = analogRead(pinAdcFrequencyGenerator);
    int mappedValue = map(valueAdc, 0, 4095, 0, 100);

    myDisplay.startCustomDraw();
    linechart1.push(0, mappedValue); //Use this line to add value in serie 0.
    myDisplay.finishCustomDraw();
    delay(10);
}

void screen0() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(20, 85, 440, 198, 12, CFK_GREY2);
    tft->fillRoundRect(35, 238, 235, 36, 12, CFK_GREY2);
    myDisplay.printText("LIVE SIGNAL", 24, 72, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {24, 35, 227, 47}, true);
    myDisplay.printText("DISPLAYWX   /   WIDGET LAB", 24, 27, L_BASELINE, CFK_COLOR057, CFK_GREY1, &RobotoBold7pt7b, {24, 14, 184, 17}, true);
    myDisplay.printText("LINECHART / Navigate between screens", 24, 314, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold7pt7b, {24, 301, 253, 17}, true);
    tft->fillRoundRect(24, 76, 58, 4, 2, CFK_COLOR057);
    myDisplay.drawWidgetsOnScreen(0);
}
void screen1() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(20, 85, 440, 198, 12, CFK_GREY2);
    myDisplay.printText("KEEP EXPLORING", 240, 157, C_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold20pt7b, {84, 120, 313, 47}, true);
    myDisplay.printText("LIVE SIGNAL / 02", 24, 72, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {24, 35, 306, 47}, true);
    myDisplay.printText("DISPLAYWX   /   WIDGET LAB", 24, 27, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold7pt7b, {24, 14, 184, 17}, true);
    myDisplay.printText("LINECHART / Navigate between screens", 24, 314, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold7pt7b, {24, 301, 253, 17}, true);
    tft->fillRoundRect(24, 76, 58, 4, 2, CFK_COLOR038);
    myDisplay.drawWidgetsOnScreen(1);
}

// Configure each widgtes to be used
void loadWidgets() {
    {
        LineChartConfig config{};
        config.amountSeries = 1;
        config.backgroundColor = CFK_GREY2;
        config.boldLine = true;
        config.borderColor = CFK_COLOR047;
        config.colorsSeries = linechart1_colors;
        config.font = &RobotoRegular8pt7b;
        config.gridColor = CFK_COLOR047;
        config.height = 126;
        config.maxPointsAmount = 512;
        config.maxValue = 100;
        config.minValue = 0;
        config.showDots = false;
        config.showZeroLine = true;
        config.subtitles = linechart1_subtitles;
        config.textColor = CFK_GREY10;
        config.verticalDivision = 5;
        config.width = 388;
        config.workInBackground = false;
        config.minValue = 0;
        config.maxValue = 100;
        config.workInBackground = true;
        linechart1.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_COLOR038;
        config.callback = btnnext_cb;
        config.fontFamily = &RobotoBold10pt7b;
        config.height = 37;
        config.radius = 10;
        config.text = "NEXT  >";
        config.textColor = CFK_GREY1;
        config.width = 120;
        btnnext.setup(config);
    }
    {
        LabelConfig config{};
        config.backgroundAnchorX = 55.000000f;
        config.backgroundAnchorY = 248.000000f;
        config.backgroundColor = CFK_GREY2;
        config.backgroundDatum = TL_DATUM;
        config.datum = L_BASELINE;
        config.fillBackground = true;
        config.fontColor = CFK_COLOR057;
        config.fontFamily = &RobotoRegular9pt7b;
        config.prefix = "";
        config.suffix = "";
        config.text = "ADC reading";
        config.textMetrics = &edgewx_text_RobotoRegular9;
        labelchart11.setup(config);
        labelchart11.setSuffix("");
        labelchart11.setPrefix("Line");
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_COLOR038;
        config.callback = btnbackpage_cb;
        config.fontFamily = &RobotoBold11pt7b;
        config.height = 48;
        config.radius = 10;
        config.text = "<  BACK TO SIGNAL";
        config.textColor = CFK_GREY1;
        config.width = 220;
        btnbackpage.setup(config);
    }
    myDisplay.setLabel(widgets_Label, 1);
    myDisplay.setLineChart(widgets_LineChart, 1);
    myDisplay.setTextButton(widgets_TextButton, 2);
}

// This function is a callback of this element btnnext.
// You dont need call it. Make sure it is as short and quick as possible.
void btnnext_cb(){

    Serial.print("Clicked on: ");Serial.println("btnnext_cb");
    myDisplay.loadScreen(screen1);
}
// This function is a callback of this element btnbackpage.
// You dont need call it. Make sure it is as short and quick as possible.
void btnbackpage_cb(){

    Serial.print("Clicked on: ");Serial.println("btnbackpage_cb");
    myDisplay.loadScreen(screen0);
}
