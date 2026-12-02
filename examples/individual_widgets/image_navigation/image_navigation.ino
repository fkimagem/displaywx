// Visual layout regenerated with EDGEwx MCP; application logic preserved.
/*

--- English ---

This project is an example of using two Image widgets for navigation between two screens. Each image
is loaded from embedded pixel data (headers irightpng.h and ileftpng.h) and has a touch callback.
When the user touches the image on screen 0 (irightpng), the DisplayWX library calls irightpng_cb,
which prints to Serial and calls myDisplay.loadScreen(screen1) to switch to screen 1. When the user
touches the image on screen 1 (ileftpng), ileftpng_cb runs and calls myDisplay.loadScreen(screen0)
to return to screen 0. The images thus act as navigation arrows or buttons between the two screens.

The project uses an ST7796 display, an FT6336U capacitive touch and an ESP32S3. Screen 0 shows the
title "Screen 0" and the right image (e.g. a right arrow); screen 1 shows "Screen 1" and the left
image (e.g. a left arrow). Both screens use a white background and drawWidgetsOnScreen() for the
current screen index.

The Image widget displays bitmap graphics and can have a callback for touch. Both images are
configured with setupFromPixels() using pixel data, dimensions and an optional alpha mask. The
callbacks only perform navigation and debug output; the main loop is empty. Screen content is
drawn in screen0() and screen1(), each filling the background and drawing the widgets for that
screen.

--- Português ---

Este projeto é um exemplo de uso de dois widgets Image para navegação entre duas telas. Cada imagem
é carregada a partir de dados de pixels embutidos (headers irightpng.h e ileftpng.h) e possui um
callback de toque. Quando o usuário toca na imagem da tela 0 (irightpng), a biblioteca DisplayWX
chama irightpng_cb, que imprime no Serial e chama myDisplay.loadScreen(screen1) para ir à tela 1.
Quando o usuário toca na imagem da tela 1 (ileftpng), ileftpng_cb é executado e chama
myDisplay.loadScreen(screen0) para voltar à tela 0. As imagens funcionam assim como setas ou botões
de navegação entre as duas telas.

O projeto utiliza um display ST7796, um touch capacitivo FT6336U e um ESP32S3. A tela 0 exibe o
título "Screen 0" e a imagem da direita (por exemplo uma seta para a direita); a tela 1 exibe
"Screen 1" e a imagem da esquerda (por exemplo uma seta para a esquerda). Ambas as telas usam
fundo branco e drawWidgetsOnScreen() para o índice da tela atual.

O widget Image exibe gráficos em bitmap e pode ter um callback para toque. As duas imagens são
configuradas com setupFromPixels() usando dados de pixels, dimensões e máscara de transparência
opcional. As callbacks apenas realizam a navegação e a saída de debug; o loop principal fica vazio.
O conteúdo de cada tela é desenhado em screen0() e screen1(), cada uma preenchendo o fundo e
desenhando os widgets daquela tela.

*/

#include "irightpng.h"
#include "ileftpng.h"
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
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoBold/RobotoBold7pt7b.h>
#include <fonts/RobotoBold/RobotoBold50pt7b.h>
#include <fonts/RobotoBold/RobotoBold10pt7b.h>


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
void irightpng_cb();
void ileftpng_cb();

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
Image irightpng(388, 225, 0);
Image ileftpng(60, 225, 1);
Image *widgets_Image[] = {&irightpng, &ileftpng};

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
}

void loop(){

}

void screen0() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(20, 85, 440, 198, 12, CFK_GREY2);
    myDisplay.printText("IMAGE NAVIGATION", 24, 72, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {24, 35, 360, 47}, true);
    myDisplay.printText("DISPLAYWX   /   WIDGET LAB", 24, 27, L_BASELINE, CFK_COLOR057, CFK_GREY1, &RobotoBold7pt7b, {24, 14, 184, 17}, true);
    myDisplay.printText("IMAGE / Touch the arrow to change screens", 24, 314, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold7pt7b, {24, 301, 275, 17}, true);
    tft->fillRoundRect(24, 76, 58, 4, 2, CFK_COLOR057);
    myDisplay.printText("01", 240, 204, C_BASELINE, CFK_COLOR038, CFK_GREY2, &RobotoBold50pt7b, {184, 111, 113, 118}, true);
    myDisplay.printText("NEXT SCREEN", 240, 259, C_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold10pt7b, {175, 240, 130, 24}, true);
    myDisplay.drawWidgetsOnScreen(0);
}
void screen1() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(20, 85, 440, 198, 12, CFK_GREY2);
    myDisplay.printText("IMAGE NAVIGATION / 02", 24, 72, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {24, 35, 439, 47}, true);
    myDisplay.printText("DISPLAYWX   /   WIDGET LAB", 24, 27, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold7pt7b, {24, 14, 184, 17}, true);
    myDisplay.printText("IMAGE / Touch the arrow to change screens", 24, 314, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold7pt7b, {24, 301, 275, 17}, true);
    tft->fillRoundRect(24, 76, 58, 4, 2, CFK_COLOR038);
    myDisplay.printText("02", 240, 204, C_BASELINE, CFK_COLOR074, CFK_GREY2, &RobotoBold50pt7b, {184, 111, 113, 118}, true);
    myDisplay.printText("FIRST SCREEN", 240, 259, C_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold10pt7b, {173, 240, 134, 24}, true);
    myDisplay.drawWidgetsOnScreen(1);
}

// Configure each widgtes to be used
void loadWidgets() {
    {
        ImageFromPixelsConfig config{};
        config.angle = 0;
        config.backgroundColor = CFK_GREY2;
        config.cb = irightpng_cb;
        config.height = w_1_RightpngH;
        config.maskAlpha = w_1_RightpngMask;
        config.pixels = w_1_RightpngPixels;
        config.width = w_1_RightpngW;
        irightpng.setupFromPixels(config);
    }
    {
        ImageFromPixelsConfig config{};
        config.angle = 0;
        config.backgroundColor = CFK_GREY2;
        config.cb = ileftpng_cb;
        config.height = w_9_LeftpngH;
        config.maskAlpha = w_9_LeftpngMask;
        config.pixels = w_9_LeftpngPixels;
        config.width = w_9_LeftpngW;
        ileftpng.setupFromPixels(config);
    }
    myDisplay.setImage(widgets_Image, 2);
}

// This function is a callback of this element irightpng.
// You dont need call it. Make sure it is as short and quick as possible.
void irightpng_cb(){

    // Image Rightpng clicked
    Serial.println("Image Rightpng clicked");
    myDisplay.loadScreen(screen1);
}
// This function is a callback of this element ileftpng.
// You dont need call it. Make sure it is as short and quick as possible.
void ileftpng_cb(){

    // Image Leftpng clicked
    Serial.println("Image Leftpng clicked");
    myDisplay.loadScreen(screen0);
}
