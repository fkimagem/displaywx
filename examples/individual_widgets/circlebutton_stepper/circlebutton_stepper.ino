// Visual layout regenerated with EDGEwx MCP; application logic preserved.
/*

--- English ---

This project is an example of using four CircleButton widgets to control a stepper motor driver (e.g.
A4988 or DRV8825). Three buttons set the microstep pins M0, M1 and M2; a fourth button enables or
disables the driver and starts/stops the step pulse task. When the user touches a button and its
state changes, the DisplayWX library calls the associated callback; the program uses these callbacks
to drive the driver pins and to resume or suspend the FreeRTOS task that toggles the STEP pin.

The project uses an ST7796 display, an FT6336U capacitive touch and an ESP32S3. Output pins 16, 4
and 5 drive M0, M1, M2; pin 6 is ENABLE; pins 15 and 21 are STEP and DIR. A task runs on core 0
generating step pulses; when the Enable button is pressed the task is resumed, when released it is
suspended. On screen, four CircleButtons are shown with labels "M0", "M1", "M2" and "Enable".

The CircleButton widget is a circular button that shows a visual change when pressed. Each of the
four buttons (btnm0, btnm1, btnm2, btnenable) is configured in loadWidgets with a callback. The
callbacks btnm0_cb, btnm1_cb and btnm2_cb read getStatus() and set the M0, M1, M2 pins; btnenable_cb
sets the ENABLE pin and calls vTaskResume or vTaskSuspend on the stepper task. All action is
triggered by touch and handled in the callbacks; the main loop is empty. Screen drawing is done in
screen0 with a white background and drawWidgetsOnScreen(0).

--- Português ---

Este projeto é um exemplo de uso de quatro widgets CircleButton para controlar um driver de motor de
passo (por exemplo A4988 ou DRV8825). Três botões definem os pinos de microstep M0, M1 e M2; um
quarto botão habilita ou desabilita o driver e inicia ou para a tarefa de pulsos de step. Quando o
usuário toca em um botão e o estado muda, a biblioteca DisplayWX chama o callback associado; o
programa usa essas callbacks para acionar os pinos do driver e para retomar ou suspender a tarefa
FreeRTOS que alterna o pino STEP.

O projeto utiliza um display ST7796, um touch capacitivo FT6336U e um ESP32S3. Os pinos de saída 16,
4 e 5 acionam M0, M1 e M2; o pino 6 é ENABLE; os pinos 15 e 21 são STEP e DIR. Uma tarefa roda
no core 0 gerando pulsos de step; quando o botão Enable é pressionado a tarefa é retomada, quando
solto é suspensa. Na tela são exibidos quatro CircleButtons com os rótulos "M0", "M1", "M2" e "Enable".

O widget CircleButton é um botão circular que muda de aparência ao ser pressionado. Cada um dos
quatro botões (btnm0, btnm1, btnm2, btnenable) foi configurado em loadWidgets com um callback. As
callbacks btnm0_cb, btnm1_cb e btnm2_cb leem getStatus() e definem os pinos M0, M1 e M2;
btnenable_cb define o pino ENABLE e chama vTaskResume ou vTaskSuspend na tarefa do stepper. Toda a
ação é disparada pelo toque e tratada nas callbacks; o loop principal fica vazio. O desenho da tela
é feito em screen0 com fundo branco e drawWidgetsOnScreen(0).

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
#include <fonts/RobotoBold/RobotoBold12pt7b.h>
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoBold/RobotoBold7pt7b.h>
#include <fonts/RobotoBold/RobotoBold8pt7b.h>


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
void btnm0_cb();
void btnm1_cb();
void btnm2_cb();
void btnenable_cb();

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
CircleButton btnm0(85, 171, 0);
CircleButton btnm1(188, 171, 0);
CircleButton btnm2(291, 171, 0);
CircleButton btnenable(394, 171, 0);
CircleButton *widgets_CircleButton[] = {&btnm0, &btnm1, &btnm2, &btnenable};

const int pinM0 = 16;
const int pinM1 = 4;
const int pinM2 = 5;
const int pinEnable = 6;
const int pinStep = 15;
const int pinDir = 21;
const int delayStepUs = 10;

TaskHandle_t taskStepperHandle;

void taskStepper(void *parameter){
    (void)parameter;
    while(true){
        digitalWrite(pinStep, HIGH);
        delayMicroseconds(10);
        digitalWrite(pinStep, LOW);
        delayMicroseconds(delayStepUs);
    }
}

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

    pinMode(pinM0, OUTPUT);
    pinMode(pinM1, OUTPUT);
    pinMode(pinM2, OUTPUT);
    pinMode(pinEnable, OUTPUT);
    pinMode(pinStep, OUTPUT);
    pinMode(pinDir, OUTPUT);

    digitalWrite(pinEnable, HIGH);
    digitalWrite(pinDir, LOW);
    digitalWrite(pinM0, LOW);
    digitalWrite(pinM1, LOW);
    digitalWrite(pinM2, LOW);

    xTaskCreatePinnedToCore(taskStepper, "taskStepper", 10000, NULL, 1, &taskStepperHandle, 0);
    myDisplay.createTask(false, 3); // Start touch after the stepper task and pins are ready.
}

void loop(){

}

void screen0() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(20, 85, 440, 198, 12, CFK_GREY2);
    myDisplay.printText("M0", 85, 249, C_BASELINE, CFK_COLOR038, CFK_GREY2, &RobotoBold12pt7b, {68, 226, 35, 29}, true);
    myDisplay.printText("M1", 188, 249, C_BASELINE, CFK_COLOR074, CFK_GREY2, &RobotoBold12pt7b, {171, 226, 35, 29}, true);
    myDisplay.printText("M2", 291, 249, C_BASELINE, CFK_COLOR014, CFK_GREY2, &RobotoBold12pt7b, {274, 226, 35, 29}, true);
    myDisplay.printText("Enable", 394, 249, C_BASELINE, CFK_COLOR057, CFK_GREY2, &RobotoBold12pt7b, {358, 226, 73, 29}, true);
    myDisplay.printText("MOTION LAB", 24, 72, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {24, 35, 232, 47}, true);
    myDisplay.printText("DISPLAYWX   /   WIDGET LAB", 24, 27, L_BASELINE, CFK_COLOR038, CFK_GREY1, &RobotoBold7pt7b, {24, 14, 184, 17}, true);
    myDisplay.printText("CIRCLEBUTTON / Microstep mode and enable", 24, 314, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold7pt7b, {24, 301, 289, 17}, true);
    tft->fillRoundRect(24, 76, 58, 4, 2, CFK_COLOR038);
    tft->fillRoundRect(61, 254, 48, 4, 2, CFK_COLOR038);
    tft->fillRoundRect(164, 254, 48, 4, 2, CFK_COLOR074);
    tft->fillRoundRect(267, 254, 48, 4, 2, CFK_COLOR014);
    tft->fillRoundRect(370, 254, 48, 4, 2, CFK_COLOR057);
    myDisplay.printText("MICROSTEP CONFIGURATION", 44, 121, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoBold8pt7b, {44, 106, 218, 20}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

// Configure each widgtes to be used
void loadWidgets() {
    {
        CircleButtonConfig config{};
        config.callback = btnm0_cb;
        config.pressedColor = CFK_COLOR038;
        config.radius = 33;
        btnm0.setup(config);
    }
    {
        CircleButtonConfig config{};
        config.callback = btnm1_cb;
        config.pressedColor = CFK_COLOR074;
        config.radius = 33;
        btnm1.setup(config);
    }
    {
        CircleButtonConfig config{};
        config.callback = btnm2_cb;
        config.pressedColor = CFK_COLOR014;
        config.radius = 33;
        btnm2.setup(config);
    }
    {
        CircleButtonConfig config{};
        config.callback = btnenable_cb;
        config.pressedColor = CFK_COLOR057;
        config.radius = 33;
        btnenable.setup(config);
    }
    myDisplay.setCircleButton(widgets_CircleButton, 4);
    btnm0.setStatus(false);
    btnm1.setStatus(true);
    btnm2.setStatus(true);
    btnenable.setStatus(true);
}

// This function is a callback of this element btnm0.
// You dont need call it. Make sure it is as short and quick as possible.
void btnm0_cb(){

    bool myValue = btnm0.getStatus();
    Serial.print("New value for circlebutton is: ");Serial.println(myValue);
    digitalWrite(pinM0, myValue ? HIGH : LOW);
}
// This function is a callback of this element btnm1.
// You dont need call it. Make sure it is as short and quick as possible.
void btnm1_cb(){

    bool myValue = btnm1.getStatus();
    Serial.print("New value for circlebutton is: ");Serial.println(myValue);
    digitalWrite(pinM1, myValue ? HIGH : LOW);
}
// This function is a callback of this element btnm2.
// You dont need call it. Make sure it is as short and quick as possible.
void btnm2_cb(){

    bool myValue = btnm2.getStatus();
    Serial.print("New value for circlebutton is: ");Serial.println(myValue);
    digitalWrite(pinM2, myValue ? HIGH : LOW);
}
// This function is a callback of this element btnenable.
// You dont need call it. Make sure it is as short and quick as possible.
void btnenable_cb(){

    bool myValue = btnenable.getStatus();
    Serial.print("New value for circlebutton is: ");Serial.println(myValue);
    digitalWrite(pinEnable, myValue ? HIGH : LOW);
    if(myValue){
        vTaskResume(taskStepperHandle);
    }else{
        vTaskSuspend(taskStepperHandle);
    }
}
