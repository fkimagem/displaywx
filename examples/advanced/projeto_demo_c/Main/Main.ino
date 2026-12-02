#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular8pt7b.h>
#include <fonts/RobotoBold/RobotoBold9pt7b.h>
#include <fonts/RobotoBold/RobotoBold11pt7b.h>
#include <fonts/RobotoBold/RobotoBold7pt7b.h>
#include <fonts/RobotoBold/RobotoBold8pt7b.h>
#include <fonts/RobotoBold/RobotoBold10pt7b.h>
#include <fonts/RobotoBold/RobotoBold15pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular7pt7b.h>
#include <fonts/RobotoBold/RobotoBold14pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular6pt7b.h>
#include <ESP_Video.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 1024;
const int DISPLAY_H = 600;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 1024;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 600;
const bool TOUCH_SWAP_XY = false;
const bool TOUCH_INVERT_X = true;
const bool TOUCH_INVERT_Y = true;
const int CAM_SDA = 7;
const int CAM_SCL = 8;
const int CAM_FREQUENCY_SCCB = 400000;
const int CAM_INT = -1;
const int CAM_RST = -1;
const int CAM_WIDTH = 1920;
const int CAM_HEIGHT = 1080;
const int CAM_I2C_PORT = 0;
const bool CAM_MIRROR_X = false;
const bool CAM_MIRROR_Y = false;
const int DISP_RST = 27;
const int TOUCH_SCL = 8;
const int TOUCH_SDA = 7;
const int TOUCH_INT = -1;
const int TOUCH_RST = -1;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void Quarto_do_Bebe();
void w_7_AjustarCamera_cb();
void w_32_LuzHabilitada_cb();
void w_33_IntensidadeLuz_cb();
void w_37_SomHabilitado_cb();
void w_38_VolumeAmbiente_cb();
void w_39_CancaoNinar_cb();
void w_40_RuidoBranco_cb();
void w_44_CenaSono_cb();
void w_46_CenaAcordar_cb();
void w_48_CenaCuidados_cb();

#define DISP_LED 26
Arduino_ESP32DSIPanel *bus = nullptr;
Arduino_DSI_Display *tft = nullptr;
DisplayWX myDisplay;
TextButton w_7_AjustarCamera(358, 126, 0);
CameraMipi w_8_CameraQuarto(42, 156, 0);
Led w_11_CameraIndicador(454, 373, 0);
CircularBar w_14_KpiMedidor0(551, 178, 0);
CircularBar w_19_KpiMedidor1(717, 178, 0);
CircularBar w_24_KpiMedidor2(883, 178, 0);
bool w_32_LuzHabilitada_value{};
ToggleButton w_32_LuzHabilitada(918, 295, 0);
int w_33_IntensidadeLuz_value{};
HSlider w_33_IntensidadeLuz(538, 329, 0);
bool w_37_SomHabilitado_value{};
ToggleButton w_37_SomHabilitado(918, 400, 0);
int w_38_VolumeAmbiente_value{};
HSlider w_38_VolumeAmbiente(538, 434, 0);
TextButton w_39_CancaoNinar(538, 496, 0);
TextButton w_40_RuidoBranco(765, 496, 0);
TextButton w_44_CenaSono(44, 487, 0);
TextButton w_46_CenaAcordar(190, 487, 0);
TextButton w_48_CenaCuidados(336, 487, 0);
HSlider *widgets_HSlider[] = {&w_33_IntensidadeLuz, &w_38_VolumeAmbiente};
Led *widgets_Led[] = {&w_11_CameraIndicador};
TextButton *widgets_TextButton[] = {&w_7_AjustarCamera, &w_39_CancaoNinar, &w_40_RuidoBranco, &w_44_CenaSono, &w_46_CenaAcordar, &w_48_CenaCuidados};
ToggleButton *widgets_ToggleButton[] = {&w_32_LuzHabilitada, &w_37_SomHabilitado};
CircularBar *widgets_CircularBar[] = {&w_14_KpiMedidor0, &w_19_KpiMedidor1, &w_24_KpiMedidor2};
CameraMipi *widgets_CameraMipi[] = {&w_8_CameraQuarto};

void setup() {
    Serial.begin(115200);
    myDisplay.setRotationCamera(rotationScreen, CAM_MIRROR_X, CAM_MIRROR_Y);
    if(myDisplay.startCamera(CAM_I2C_PORT, CAM_SCL, CAM_SDA, CAM_FREQUENCY_SCCB, CAM_RST, CAM_INT, CAM_WIDTH, CAM_HEIGHT)){
        myDisplay.getCamera().startPpa();
    }else{
        Serial.println("Camera not started");
    }
    bus = new Arduino_ESP32DSIPanel(
        10, 160,160 ,
        1, 23, 12,
        52000000);
    tft = new Arduino_DSI_Display(
        1024 /* width default */, 600 /* height default */, bus, rotationScreen, true,
        DISP_RST, ek79007_init_operations, sizeof(ek79007_init_operations) / sizeof(lcd_init_cmd_t));
    tft->begin();
    #if defined(DISP_LED)
    pinMode(DISP_LED, OUTPUT);
    digitalWrite(DISP_LED, HIGH);
    #endif
    myDisplay.setDrawObject(tft);
    myDisplay.setTouchCorners(TOUCH_MAP_X0, TOUCH_MAP_X1, TOUCH_MAP_Y0, TOUCH_MAP_Y1);
    myDisplay.setInvertAxis(TOUCH_INVERT_X, TOUCH_INVERT_Y);
    myDisplay.setSwapAxis(TOUCH_SWAP_XY);
    myDisplay.startTouchGT911(DISPLAY_W, DISPLAY_H, rotationScreen, TOUCH_SDA, TOUCH_SCL, TOUCH_INT, TOUCH_RST);
    //myDisplay.enableTouchLog();
    loadWidgets();
    myDisplay.loadScreen(Quarto_do_Bebe);
    myDisplay.createTask(false, 3);
}

void loop() {
    myDisplay.startCustomDraw();
    w_11_CameraIndicador.setState((millis() / 1000) % 2);
    w_14_KpiMedidor0.setValue(random(0, 40));
    w_19_KpiMedidor1.setValue(random(0, 100));
    w_24_KpiMedidor2.setValue(random(0, 80));
    myDisplay.finishCustomDraw();
    delay(1000);
    delay(100);
}

void Quarto_do_Bebe() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(24, 25, 5, 45, 2, CFK_COLOR057);
    myDisplay.printText("NINHO / baby care", 43, 55, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {43, 18, 325, 47}, true);
    myDisplay.printText("CONFORTO, CUIDADO E TRANQUILIDADE", 44, 77, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoRegular8pt7b, {44, 62, 293, 20}, true);
    tft->fillRoundRect(788, 28, 212, 36, 18, CFK_GREY3);
    myDisplay.printText("ROTINA DE SONO", 894, 52, C_BASELINE, CFK_COLOR057, CFK_GREY3, &RobotoBold9pt7b, {822, 35, 144, 22}, true);
    tft->fillRoundRect(24, 110, 468, 308, 20, CFK_GREY2);
    myDisplay.printText("QUARTO DO BEBE", 44, 149, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold11pt7b, {44, 128, 180, 27}, true);
    tft->fillRect(42, 348, 432, 50, CFK_GREY3);
    myDisplay.printText("CAM 01  /  VIGILIA NOTURNA", 60, 382, L_BASELINE, CFK_COLOR057, CFK_GREY3, &RobotoBold8pt7b, {60, 367, 213, 20}, true);
    tft->fillRoundRect(516, 110, 152, 110, 20, CFK_GREY2);
    myDisplay.printText("TEMP.", 532, 141, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {532, 126, 45, 20}, true);
    myDisplay.printText("23.4", 587, 182, L_BASELINE, CFK_COLOR015, CFK_GREY2, &RobotoBold15pt7b, {587, 154, 59, 35}, true);
    myDisplay.printText("Celsius", 587, 203, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular7pt7b, {587, 190, 46, 17}, true);
    tft->fillRoundRect(682, 110, 152, 110, 20, CFK_GREY2);
    myDisplay.printText("UMIDADE", 698, 141, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {698, 126, 70, 20}, true);
    myDisplay.printText("54 %", 753, 182, L_BASELINE, CFK_COLOR039, CFK_GREY2, &RobotoBold15pt7b, {753, 154, 62, 35}, true);
    myDisplay.printText("relativa", 753, 203, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular7pt7b, {753, 190, 46, 17}, true);
    tft->fillRoundRect(848, 110, 152, 110, 20, CFK_GREY2);
    myDisplay.printText("SOM", 864, 141, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {864, 126, 35, 20}, true);
    myDisplay.printText("32", 919, 182, L_BASELINE, CFK_COLOR057, CFK_GREY2, &RobotoBold15pt7b, {919, 154, 34, 35}, true);
    myDisplay.printText("dB / suave", 919, 203, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular7pt7b, {919, 190, 66, 17}, true);
    tft->fillRoundRect(516, 240, 484, 314, 20, CFK_GREY2);
    myDisplay.printText("AMBIENTE", 538, 279, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold11pt7b, {538, 258, 109, 27}, true);
    myDisplay.printText("SEU CUIDADO, EM UM TOQUE", 977, 276, R_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular7pt7b, {791, 263, 186, 17}, true);
    myDisplay.printText("LUZ DO QUARTO", 538, 316, L_BASELINE, CFK_COLOR015, CFK_GREY2, &RobotoBold9pt7b, {538, 299, 136, 22}, true);
    myDisplay.printText("28 %", 889, 320, R_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold14pt7b, {831, 294, 58, 33}, true);
    myDisplay.printText("LUZ QUENTE  /  BRILHO SUAVE", 538, 382, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular7pt7b, {538, 369, 195, 17}, true);
    myDisplay.printText("SOM AMBIENTE", 538, 421, L_BASELINE, CFK_COLOR057, CFK_GREY2, &RobotoBold9pt7b, {538, 404, 133, 22}, true);
    myDisplay.printText("35 %", 889, 425, R_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold14pt7b, {831, 399, 58, 33}, true);
    tft->fillRoundRect(24, 438, 468, 116, 20, CFK_GREY2);
    myDisplay.printText("CENAS DO QUARTO", 44, 474, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold10pt7b, {44, 455, 180, 24}, true);
    myDisplay.printText("UM TOQUE DE CARINHO", 471, 471, R_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular6pt7b, {339, 460, 132, 15}, true);
    myDisplay.printText("luz suave", 110, 547, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular6pt7b, {85, 536, 50, 15}, true);
    myDisplay.printText("inicio do dia", 256, 547, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular6pt7b, {224, 536, 65, 15}, true);
    myDisplay.printText("luz de apoio", 402, 547, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular6pt7b, {370, 536, 65, 15}, true);
    myDisplay.printText("EDGEwx  /  NINHO CONNECT", 24, 590, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoRegular7pt7b, {24, 577, 183, 17}, true);
    myDisplay.printText("AMBIENTE DEMONSTRATIVO", 1000, 590, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoRegular7pt7b, {815, 577, 185, 17}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.callback = w_7_AjustarCamera_cb;
        config.fontFamily = &RobotoBold7pt7b;
        config.height = 25;
        config.radius = 12;
        config.text = "CAMERA";
        config.textColor = CFK_COLOR057;
        config.width = 116;
        w_7_AjustarCamera.setup(config);
    }
    {
        CameraMipiConfig config{};
        config.fps = 5;
        config.height = 242;
        config.showFps = false;
        config.showZoomLevel = false;
        config.width = 432;
        w_8_CameraQuarto.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY3;
        config.colorOn = CFK_COLOR039;
        config.initialState = true;
        config.radius = 8;
        w_11_CameraIndicador.setup(config);
    }
    {
        CircularBarConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.backgroundText = CFK_GREY2;
        config.color = CFK_COLOR015;
        config.endAngle = 45;
        config.font = &RobotoBold10pt7b;
        config.inverted = false;
        config.maxValue = 40;
        config.minValue = 0;
        config.radius = 24;
        config.showValue = false;
        config.startAngle = 135;
        config.textColor = CFK_WHITE;
        config.thickness = 5;
        w_14_KpiMedidor0.setup(config);
    }
    {
        CircularBarConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.backgroundText = CFK_GREY2;
        config.color = CFK_COLOR039;
        config.endAngle = 45;
        config.font = &RobotoBold10pt7b;
        config.inverted = false;
        config.maxValue = 100;
        config.minValue = 0;
        config.radius = 24;
        config.showValue = false;
        config.startAngle = 135;
        config.textColor = CFK_WHITE;
        config.thickness = 5;
        w_19_KpiMedidor1.setup(config);
    }
    {
        CircularBarConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.backgroundText = CFK_GREY2;
        config.color = CFK_COLOR057;
        config.endAngle = 45;
        config.font = &RobotoBold10pt7b;
        config.inverted = false;
        config.maxValue = 80;
        config.minValue = 0;
        config.radius = 24;
        config.showValue = false;
        config.startAngle = 135;
        config.textColor = CFK_WHITE;
        config.thickness = 5;
        w_24_KpiMedidor2.setup(config);
    }
    {
        ToggleButtonConfig config{};
        config.callback = w_32_LuzHabilitada_cb;
        config.height = 28;
        config.pressedColor = CFK_COLOR015;
        config.width = 58;
        w_32_LuzHabilitada.setup(config);
    }
    {
        HSliderConfig config{};
        config.backgroundColor = CFK_GREY12;
        config.callback = w_33_IntensidadeLuz_cb;
        config.maxValue = 100;
        config.minValue = 0;
        config.pressedColor = CFK_COLOR015;
        config.radius = 14;
        config.startValue = 28;
        config.subtitle = nullptr;
        config.width = 438;
        w_33_IntensidadeLuz.setup(config);
    }
    {
        ToggleButtonConfig config{};
        config.callback = w_37_SomHabilitado_cb;
        config.height = 28;
        config.pressedColor = CFK_COLOR057;
        config.width = 58;
        w_37_SomHabilitado.setup(config);
    }
    {
        HSliderConfig config{};
        config.backgroundColor = CFK_GREY12;
        config.callback = w_38_VolumeAmbiente_cb;
        config.maxValue = 100;
        config.minValue = 0;
        config.pressedColor = CFK_COLOR057;
        config.radius = 14;
        config.startValue = 35;
        config.subtitle = nullptr;
        config.width = 438;
        w_38_VolumeAmbiente.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_COLOR054;
        config.callback = w_39_CancaoNinar_cb;
        config.fontFamily = &RobotoBold8pt7b;
        config.height = 36;
        config.radius = 12;
        config.text = "CANCAO DE NINAR";
        config.textColor = CFK_GREY14;
        config.width = 211;
        w_39_CancaoNinar.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.callback = w_40_RuidoBranco_cb;
        config.fontFamily = &RobotoBold8pt7b;
        config.height = 36;
        config.radius = 12;
        config.text = "RUIDO BRANCO";
        config.textColor = CFK_GREY10;
        config.width = 211;
        w_40_RuidoBranco.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_COLOR054;
        config.callback = w_44_CenaSono_cb;
        config.fontFamily = &RobotoBold8pt7b;
        config.height = 34;
        config.radius = 12;
        config.text = "SONO";
        config.textColor = CFK_GREY14;
        config.width = 132;
        w_44_CenaSono.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.callback = w_46_CenaAcordar_cb;
        config.fontFamily = &RobotoBold8pt7b;
        config.height = 34;
        config.radius = 12;
        config.text = "ACORDAR";
        config.textColor = CFK_COLOR015;
        config.width = 132;
        w_46_CenaAcordar.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.callback = w_48_CenaCuidados_cb;
        config.fontFamily = &RobotoBold8pt7b;
        config.height = 34;
        config.radius = 12;
        config.text = "CUIDADOS";
        config.textColor = CFK_COLOR039;
        config.width = 132;
        w_48_CenaCuidados.setup(config);
    }
    myDisplay.setHSlider(widgets_HSlider, 2);
    myDisplay.setLed(widgets_Led, 1);
    myDisplay.setTextButton(widgets_TextButton, 6);
    myDisplay.setToggle(widgets_ToggleButton, 2);
    myDisplay.setCircularBar(widgets_CircularBar, 3);
    myDisplay.setCameraMipi(widgets_CameraMipi, 1);
    w_14_KpiMedidor0.setValue(23);
    w_19_KpiMedidor1.setValue(54);
    w_24_KpiMedidor2.setValue(32);
    w_32_LuzHabilitada.setStatus(true, false);
    w_37_SomHabilitado.setStatus(true, false);
    w_32_LuzHabilitada_value = w_32_LuzHabilitada.getStatus();
    w_33_IntensidadeLuz_value = w_33_IntensidadeLuz.getValue();
    w_37_SomHabilitado_value = w_37_SomHabilitado.getStatus();
    w_38_VolumeAmbiente_value = w_38_VolumeAmbiente.getValue();
}

void w_7_AjustarCamera_cb() {
    Serial.println("w_7_AjustarCamera");
    w_8_CameraQuarto.openConfig();
}
void w_32_LuzHabilitada_cb() {
    w_32_LuzHabilitada_value = w_32_LuzHabilitada.getStatus();
    Serial.println(w_32_LuzHabilitada.getStatus());
}
void w_33_IntensidadeLuz_cb() {
    w_33_IntensidadeLuz_value = w_33_IntensidadeLuz.getValue();
    Serial.println(w_33_IntensidadeLuz.getValue());
}
void w_37_SomHabilitado_cb() {
    w_37_SomHabilitado_value = w_37_SomHabilitado.getStatus();
    Serial.println(w_37_SomHabilitado.getStatus());
}
void w_38_VolumeAmbiente_cb() {
    w_38_VolumeAmbiente_value = w_38_VolumeAmbiente.getValue();
    Serial.println(w_38_VolumeAmbiente.getValue());
}
void w_39_CancaoNinar_cb() {
    Serial.println("w_39_CancaoNinar");
}
void w_40_RuidoBranco_cb() {
    Serial.println("w_40_RuidoBranco");
}
void w_44_CenaSono_cb() {
    Serial.println("w_44_CenaSono");
}
void w_46_CenaAcordar_cb() {
    Serial.println("w_46_CenaAcordar");
}
void w_48_CenaCuidados_cb() {
    Serial.println("w_48_CenaCuidados");
}
