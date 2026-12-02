// Visual layout regenerated with EDGEwx MCP; application logic preserved.
/*

--- English ---

This project is a WiFi connection screen: two TextBox widgets for SSID and password, a "Connect" TextButton,
and a Label that shows "Connected" or "Disconnected". The TextBox callbacks (tbssid_cb, tbpass_cb) store
the current text with getValue() into tb0_val and tb1_val. When the user taps "Connect", the callback
(textbutton1_cb) should set connectWiFi to true so that the loop runs WiFi.begin(tb0_val, tb1_val) and
waits up to timeOutConnectWiFi for the connection. The loop then checks WiFi.status(), sets
isWiFiConnected, and updates the Label (text3) with setText("Connected") or setText("Disconnected") inside
startCustomDraw and finishCustomDraw. The screen title is "Connect WiFi"; labels "SSID" and "Pass" appear
beside the text boxes. For the connection to start, the Connect button callback must set connectWiFi = true
(if it only prints to Serial, the connection will never be triggered).

The TextBox widget is a text input field; when the user touches it, the library opens an on-screen
keyboard (WKeyboard). After the user finishes editing, the callback is called and the program can read
the current text with getValue(). Here the two TextBoxes store SSID and password in tb0_val and tb1_val.
The TextButton widget is a button with a text label; when the user taps it, its callback runs (here it
should set connectWiFi = true to trigger WiFi.begin in the loop). The Label widget displays text; the
program updates it in the loop with setText() to show "Connected" or "Disconnected" according to
WiFi.status().

Display: ST7796, FT6336U, ESP32S3. Uses the WiFi library; loop ends with delay(2000).

--- Português ---

Este projeto é uma tela de conexão WiFi: dois widgets TextBox para SSID e senha, um TextButton "Connect"
e um Label que exibe "Connected" ou "Disconnected". Os callbacks dos TextBox (tbssid_cb, tbpass_cb)
armazenam o texto atual com getValue() em tb0_val e tb1_val. Quando o usuário toca em "Connect", o
callback (textbutton1_cb) deve definir connectWiFi como true para que o loop execute WiFi.begin(tb0_val,
tb1_val) e espere até timeOutConnectWiFi pela conexão. O loop verifica WiFi.status(), define
isWiFiConnected e atualiza o Label (text3) com setText("Connected") ou setText("Disconnected") entre
startCustomDraw e finishCustomDraw. O título da tela é "Connect WiFi"; as etiquetas "SSID" e "Pass"
aparecem ao lado das caixas de texto. Para a conexão iniciar, o callback do botão Connect deve definir
connectWiFi = true (se apenas imprimir na Serial, a conexão nunca será disparada).

O widget TextBox é um campo de entrada de texto; quando o usuário toca nele, a biblioteca abre um
teclado na tela (WKeyboard). Após o usuário terminar de editar, o callback é chamado e o programa
pode ler o texto atual com getValue(). Aqui os dois TextBoxes armazenam SSID e senha em tb0_val e
tb1_val. O widget TextButton é um botão com rótulo de texto; quando o usuário toca, seu callback é
executado (aqui deve definir connectWiFi = true para disparar WiFi.begin no loop). O widget Label
exibe texto; o programa o atualiza no loop com setText() para mostrar "Connected" ou "Disconnected"
conforme WiFi.status().

Display: ST7796, FT6336U, ESP32S3. Usa a biblioteca WiFi; o loop termina com delay(2000).

*/

// Include for plugins of chip 0
#if CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32S3
#define VSPI FSPI
#endif
// Include external libraries and files
#include <SPI.h>
#include <WiFi.h>
#include <Arduino_GFX_Library.h>
// In DisplayWX/user_setup.h, enable DISP_DEFAULT and TOUCH_FT6336.
// Enable only the FT6336 touch driver for this hardware configuration.
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold10pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular10pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular9pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular12pt7b.h>
#include <fonts/RobotoBold/RobotoBold12pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular8pt7b.h>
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
void tbssid_cb();
void tbpass_cb();
void textbutton1_cb();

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
TextBox tbssid(155, 105, 0);
TextBox tbpass(155, 155, 0);
TextButton textbutton1(155, 210, 0);
Label text3(45, 275, 0);
Label *widgets_Label[] = {&text3};
TextBox *widgets_TextBox[] = {&tbssid, &tbpass};
TextButton *widgets_TextButton[] = {&textbutton1};

const char* tb0_val = ""; // Global variable that stores the value of the widget tbssid
const char* tb1_val = ""; // Global variable that stores the value of the widget tbpass
bool connectWiFi = false;
uint32_t timeOutConnectWiFi = 10000;
bool isWiFiConnected = false;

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

    if(connectWiFi){
        connectWiFi = false;
        WiFi.begin(tb0_val, tb1_val);
        uint32_t startTime = millis();
        while(WiFi.status() != WL_CONNECTED && millis() - startTime < timeOutConnectWiFi){
            delay(1000);
        }
    }

    if(WiFi.status() == WL_CONNECTED){
        Serial.println("WiFi connected");
        isWiFiConnected = true;
    }else{
        Serial.println("WiFi connection failed");
        isWiFiConnected = false;
    }

    myDisplay.startCustomDraw();
    text3.setText(isWiFiConnected ? "Connected" : "Disconnected");
    myDisplay.finishCustomDraw();
    delay(2000);
}

void screen0() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(20, 85, 440, 198, 12, CFK_GREY2);
    myDisplay.printText("SSID", 45, 130, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular9pt7b, {45, 113, 39, 22}, true);
    myDisplay.printText("PASSWORD", 45, 180, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular9pt7b, {45, 163, 95, 22}, true);
    myDisplay.printText("CONNECT TO WIFI", 24, 72, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {24, 35, 325, 47}, true);
    myDisplay.printText("DISPLAYWX   /   WIDGET LAB", 24, 27, L_BASELINE, CFK_COLOR074, CFK_GREY1, &RobotoBold7pt7b, {24, 14, 184, 17}, true);
    myDisplay.printText("TEXTBOX / Enter your network credentials", 24, 314, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoBold7pt7b, {24, 301, 266, 17}, true);
    tft->fillRoundRect(24, 76, 58, 4, 2, CFK_COLOR074);
    myDisplay.drawWidgetsOnScreen(0);
}

// Configure each widgtes to be used
void loadWidgets() {
    {
        TextBoxConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.cb = tbssid_cb;
        config.font = &RobotoRegular12pt7b;
        config.funcPtr = screen0;
        config.height = 31;
        config.letterColor = CFK_WHITE;
        config.startValue = "ssdi";
        config.width = 265;
        tbssid.setup(config);
    }
    {
        TextBoxConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.cb = tbpass_cb;
        config.font = &RobotoRegular12pt7b;
        config.funcPtr = screen0;
        config.height = 31;
        config.letterColor = CFK_WHITE;
        config.startValue = "pass";
        config.width = 265;
        tbpass.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_COLOR038;
        config.callback = textbutton1_cb;
        config.fontFamily = &RobotoBold12pt7b;
        config.height = 43;
        config.radius = 10;
        config.text = "CONNECT";
        config.textColor = CFK_GREY1;
        config.width = 265;
        textbutton1.setup(config);
    }
    {
        LabelConfig config{};
        config.backgroundAnchorX = 45.000000f;
        config.backgroundAnchorY = 260.000000f;
        config.backgroundColor = CFK_GREY2;
        config.backgroundDatum = TL_DATUM;
        config.datum = L_BASELINE;
        config.fillBackground = true;
        config.fontColor = CFK_COLOR074;
        config.fontFamily = &RobotoRegular8pt7b;
        config.prefix = "";
        config.suffix = "";
        config.text = "Status";
        config.textMetrics = &edgewx_text_RobotoRegular8;
        text3.setup(config);
        text3.setSuffix("");
        text3.setPrefix("Status: ");
    }
    myDisplay.setLabel(widgets_Label, 1);
    myDisplay.setTextbox(widgets_TextBox, 2);
    myDisplay.setTextButton(widgets_TextButton, 1);
}

// This function is a callback of this element tbssid.
// You dont need call it. Make sure it is as short and quick as possible.
void tbssid_cb(){

    tb0_val = tbssid.getValue();
}
// This function is a callback of this element tbpass.
// You dont need call it. Make sure it is as short and quick as possible.
void tbpass_cb(){

    tb1_val = tbpass.getValue();
}
// This function is a callback of this element textbutton1.
// You dont need call it. Make sure it is as short and quick as possible.
void textbutton1_cb(){
    connectWiFi = true;
    Serial.print("Clicked on: ");Serial.println("textbutton1_cb");
}
