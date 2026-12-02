#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular8pt7b.h>
#include <fonts/RobotoBold/RobotoBold9pt7b.h>
#include <fonts/RobotoBold/RobotoBold12pt7b.h>
#include <fonts/RobotoBold/RobotoBold15pt7b.h>
#include <fonts/RobotoBold/RobotoBold8pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular10pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular6pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular9pt7b.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 1024;
const int DISPLAY_H = 600;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 1024;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 600;
const bool TOUCH_SWAP_XY = false;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = false;
const int DISP_RST = 27;
const int TOUCH_SCL = 8;
const int TOUCH_SDA = 7;
const int TOUCH_INT = -1;
const int TOUCH_RST = 22;
const uint8_t rotationScreen = 0;
const bool isIPS = false;

void loadWidgets();
void Energia();
void w_46_HabilitarCircuito1_cb();
void w_53_HabilitarCircuito2_cb();
void w_60_HabilitarCircuito3_cb();

#define DISP_LED 23
Arduino_ESP32DSIPanel *bus = nullptr;
Arduino_DSI_Display *tft = nullptr;
DisplayWX myDisplay;
Led w_8_SinalPonto1(314, 145, 0);
CircularBar w_10_TensaoPonto1(122, 257, 0);
Led w_20_SinalPonto2(646, 145, 0);
CircularBar w_22_TensaoPonto2(454, 257, 0);
Led w_32_SinalPonto3(978, 145, 0);
CircularBar w_34_TensaoPonto3(786, 257, 0);
LineChart w_42_Tendencia1(44, 354, 0);
VBar w_45_Carga1(44, 460, 0);
ToggleButton w_46_HabilitarCircuito1(255, 457, 0);
LineChart w_49_Tendencia2(376, 354, 0);
VBar w_52_Carga2(376, 460, 0);
ToggleButton w_53_HabilitarCircuito2(587, 457, 0);
LineChart w_56_Tendencia3(708, 354, 0);
VBar w_59_Carga3(708, 460, 0);
ToggleButton w_60_HabilitarCircuito3(919, 457, 0);
static uint16_t w_42_Tendencia1_colors[] = {CFK_COLOR044, CFK_COLOR048};
static Label *w_42_Tendencia1_subtitles[] = {nullptr, nullptr};
static uint16_t w_49_Tendencia2_colors[] = {CFK_COLOR057, CFK_COLOR048};
static Label *w_49_Tendencia2_subtitles[] = {nullptr, nullptr};
static uint16_t w_56_Tendencia3_colors[] = {CFK_COLOR014, CFK_COLOR048};
static Label *w_56_Tendencia3_subtitles[] = {nullptr, nullptr};
Led *widgets_Led[] = {&w_8_SinalPonto1, &w_20_SinalPonto2, &w_32_SinalPonto3};
LineChart *widgets_LineChart[] = {&w_42_Tendencia1, &w_49_Tendencia2, &w_56_Tendencia3};
ToggleButton *widgets_ToggleButton[] = {&w_46_HabilitarCircuito1, &w_53_HabilitarCircuito2, &w_60_HabilitarCircuito3};
VBar *widgets_VBar[] = {&w_45_Carga1, &w_52_Carga2, &w_59_Carga3};
CircularBar *widgets_CircularBar[] = {&w_10_TensaoPonto1, &w_22_TensaoPonto2, &w_34_TensaoPonto3};

void setup() {
    Serial.begin(115200);
    bus = new Arduino_ESP32DSIPanel(
        40 /* hsync_pulse_width */, 160 /* hsync_back_porch */, 160 /* hsync_front_porch */,
        10 /* vsync_pulse_width */, 23 /*vsync_back_porch  */, 12 /* vsync_front_porch */,
        48000000 /* prefer_speed */);
    tft = new Arduino_DSI_Display(
        1024 /* width default */, 600 /* height default */, bus, rotationScreen, true,
        DISP_RST, jd9165_init_operations, sizeof(jd9165_init_operations) / sizeof(lcd_init_cmd_t));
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
    myDisplay.loadScreen(Energia);
    myDisplay.createTask(false, 3);
}

void loop() {
    myDisplay.startCustomDraw();
    w_8_SinalPonto1.setState((millis() / 1000) % 2);
    w_10_TensaoPonto1.setValue(random(0, 260));
    w_20_SinalPonto2.setState((millis() / 1000) % 2);
    w_22_TensaoPonto2.setValue(random(0, 260));
    w_32_SinalPonto3.setState((millis() / 1000) % 2);
    w_34_TensaoPonto3.setValue(random(0, 260));
    w_42_Tendencia1.push(0, random(0, 260));
    w_42_Tendencia1.push(1, random(0, 260));
    w_45_Carga1.setValue(random(0, 100));
    w_49_Tendencia2.push(0, random(0, 260));
    w_49_Tendencia2.push(1, random(0, 260));
    w_52_Carga2.setValue(random(0, 100));
    w_56_Tendencia3.push(0, random(0, 260));
    w_56_Tendencia3.push(1, random(0, 260));
    w_59_Carga3.setValue(random(0, 100));
    myDisplay.finishCustomDraw();
    delay(1000);
    delay(100);
}

void Energia() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(24, 24, 5, 43, 2, CFK_COLOR038);
    myDisplay.printText("ENERGY / VISION", 42, 55, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {42, 18, 308, 47}, true);
    myDisplay.printText("REDE ELETRICA  /  COMPARATIVO DE 3 PONTOS", 43, 73, L_BASELINE, CFK_GREY9, CFK_GREY1, &RobotoRegular8pt7b, {43, 58, 348, 20}, true);
    tft->fillRoundRect(811, 28, 189, 34, 17, CFK_GREY2);
    myDisplay.printText("REDE ESTAVEL", 905, 51, C_BASELINE, CFK_COLOR038, CFK_GREY2, &RobotoBold9pt7b, {844, 34, 123, 22}, true);
    tft->fillRoundRect(24, 103, 312, 408, 18, CFK_GREY2);
    tft->fillRoundRect(42, 122, 4, 28, 2, CFK_COLOR044);
    myDisplay.printText("01  ENTRADA", 57, 144, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold12pt7b, {57, 121, 148, 29}, true);
    myDisplay.printText("QUADRO GERAL", 43, 170, L_BASELINE, CFK_GREY9, CFK_GREY2, &RobotoRegular8pt7b, {43, 155, 116, 20}, true);
    myDisplay.printText("221", 122, 258, C_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold20pt7b, {88, 221, 68, 47}, true);
    myDisplay.printText("VOLTS", 122, 284, C_BASELINE, CFK_COLOR044, CFK_GREY2, &RobotoBold8pt7b, {98, 269, 49, 20}, true);
    myDisplay.printText("CORRENTE", 211, 213, L_BASELINE, CFK_GREY9, CFK_GREY2, &RobotoRegular8pt7b, {211, 198, 81, 20}, true);
    myDisplay.printText("18.4 A", 211, 246, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold15pt7b, {211, 218, 86, 35}, true);
    myDisplay.printText("POTENCIA", 211, 276, L_BASELINE, CFK_GREY9, CFK_GREY2, &RobotoRegular8pt7b, {211, 261, 77, 20}, true);
    myDisplay.printText("4.07 kW", 211, 304, L_BASELINE, CFK_COLOR044, CFK_GREY2, &RobotoBold12pt7b, {211, 281, 89, 29}, true);
    tft->fillRoundRect(356, 103, 312, 408, 18, CFK_GREY2);
    tft->fillRoundRect(374, 122, 4, 28, 2, CFK_COLOR057);
    myDisplay.printText("02  PRODUCAO", 389, 144, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold12pt7b, {389, 121, 167, 29}, true);
    myDisplay.printText("LINHA INDUSTRIAL", 375, 170, L_BASELINE, CFK_GREY9, CFK_GREY2, &RobotoRegular8pt7b, {375, 155, 140, 20}, true);
    myDisplay.printText("219", 454, 258, C_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold20pt7b, {420, 221, 68, 47}, true);
    myDisplay.printText("VOLTS", 454, 284, C_BASELINE, CFK_COLOR057, CFK_GREY2, &RobotoBold8pt7b, {430, 269, 49, 20}, true);
    myDisplay.printText("CORRENTE", 543, 213, L_BASELINE, CFK_GREY9, CFK_GREY2, &RobotoRegular8pt7b, {543, 198, 81, 20}, true);
    myDisplay.printText("22.1 A", 543, 246, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold15pt7b, {543, 218, 86, 35}, true);
    myDisplay.printText("POTENCIA", 543, 276, L_BASELINE, CFK_GREY9, CFK_GREY2, &RobotoRegular8pt7b, {543, 261, 77, 20}, true);
    myDisplay.printText("4.84 kW", 543, 304, L_BASELINE, CFK_COLOR057, CFK_GREY2, &RobotoBold12pt7b, {543, 281, 89, 29}, true);
    tft->fillRoundRect(688, 103, 312, 408, 18, CFK_GREY2);
    tft->fillRoundRect(706, 122, 4, 28, 2, CFK_COLOR014);
    myDisplay.printText("03  UTILIDADES", 721, 144, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold12pt7b, {721, 121, 173, 29}, true);
    myDisplay.printText("SERVICOS AUXILIARES", 707, 170, L_BASELINE, CFK_GREY9, CFK_GREY2, &RobotoRegular8pt7b, {707, 155, 165, 20}, true);
    myDisplay.printText("223", 786, 258, C_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold20pt7b, {752, 221, 68, 47}, true);
    myDisplay.printText("VOLTS", 786, 284, C_BASELINE, CFK_COLOR014, CFK_GREY2, &RobotoBold8pt7b, {762, 269, 49, 20}, true);
    myDisplay.printText("CORRENTE", 875, 213, L_BASELINE, CFK_GREY9, CFK_GREY2, &RobotoRegular8pt7b, {875, 198, 81, 20}, true);
    myDisplay.printText("13.6 A", 875, 246, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold15pt7b, {875, 218, 86, 35}, true);
    myDisplay.printText("POTENCIA", 875, 276, L_BASELINE, CFK_GREY9, CFK_GREY2, &RobotoRegular8pt7b, {875, 261, 77, 20}, true);
    myDisplay.printText("3.03 kW", 875, 304, L_BASELINE, CFK_COLOR014, CFK_GREY2, &RobotoBold12pt7b, {875, 281, 89, 29}, true);
    myDisplay.printText("60.0 Hz      FP 0.98", 44, 339, L_BASELINE, CFK_GREY13, CFK_GREY2, &RobotoRegular10pt7b, {44, 320, 166, 24}, true);
    myDisplay.printText("CARGA  74%", 44, 447, L_BASELINE, CFK_COLOR044, CFK_GREY2, &RobotoRegular8pt7b, {44, 432, 90, 20}, true);
    myDisplay.printText("ATIVO", 283, 447, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {261, 432, 45, 20}, true);
    myDisplay.printText("TENSAO  /  ULTIMOS 60 s", 44, 497, L_BASELINE, CFK_COLOR042, CFK_GREY2, &RobotoRegular6pt7b, {44, 486, 137, 15}, true);
    myDisplay.printText("59.9 Hz      FP 0.97", 376, 339, L_BASELINE, CFK_GREY13, CFK_GREY2, &RobotoRegular10pt7b, {376, 320, 166, 24}, true);
    myDisplay.printText("CARGA  88%", 376, 447, L_BASELINE, CFK_COLOR057, CFK_GREY2, &RobotoRegular8pt7b, {376, 432, 90, 20}, true);
    myDisplay.printText("ATIVO", 615, 447, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {593, 432, 45, 20}, true);
    myDisplay.printText("TENSAO  /  ULTIMOS 60 s", 376, 497, L_BASELINE, CFK_COLOR042, CFK_GREY2, &RobotoRegular6pt7b, {376, 486, 137, 15}, true);
    myDisplay.printText("60.0 Hz      FP 0.99", 708, 339, L_BASELINE, CFK_GREY13, CFK_GREY2, &RobotoRegular10pt7b, {708, 320, 166, 24}, true);
    myDisplay.printText("CARGA  54%", 708, 447, L_BASELINE, CFK_COLOR014, CFK_GREY2, &RobotoRegular8pt7b, {708, 432, 90, 20}, true);
    myDisplay.printText("ATIVO", 947, 447, C_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {925, 432, 45, 20}, true);
    myDisplay.printText("TENSAO  /  ULTIMOS 60 s", 708, 497, L_BASELINE, CFK_COLOR042, CFK_GREY2, &RobotoRegular6pt7b, {708, 486, 137, 15}, true);
    tft->fillRoundRect(24, 531, 976, 47, 12, CFK_GREY2);
    myDisplay.printText("POTENCIA TOTAL", 43, 563, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {43, 548, 129, 20}, true);
    myDisplay.printText("11.94 kW", 200, 569, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold15pt7b, {200, 541, 123, 35}, true);
    myDisplay.printText("DISPONIBILIDADE  99.98%", 419, 565, L_BASELINE, CFK_COLOR038, CFK_GREY2, &RobotoRegular9pt7b, {419, 548, 212, 22}, true);
    myDisplay.printText("EDGEwx  /  DEMONSTRACAO", 972, 563, R_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {763, 548, 209, 20}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        LedConfig config{};
        config.colorOff = CFK_GREY3;
        config.colorOn = CFK_COLOR044;
        config.initialState = true;
        config.radius = 8;
        w_8_SinalPonto1.setup(config);
    }
    {
        CircularBarConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.backgroundText = CFK_GREY2;
        config.color = CFK_COLOR044;
        config.endAngle = 45;
        config.font = &RobotoBold15pt7b;
        config.inverted = false;
        config.maxValue = 260;
        config.minValue = 0;
        config.radius = 65;
        config.showValue = false;
        config.startAngle = 135;
        config.textColor = CFK_WHITE;
        config.thickness = 9;
        w_10_TensaoPonto1.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY3;
        config.colorOn = CFK_COLOR057;
        config.initialState = true;
        config.radius = 8;
        w_20_SinalPonto2.setup(config);
    }
    {
        CircularBarConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.backgroundText = CFK_GREY2;
        config.color = CFK_COLOR057;
        config.endAngle = 45;
        config.font = &RobotoBold15pt7b;
        config.inverted = false;
        config.maxValue = 260;
        config.minValue = 0;
        config.radius = 65;
        config.showValue = false;
        config.startAngle = 135;
        config.textColor = CFK_WHITE;
        config.thickness = 9;
        w_22_TensaoPonto2.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY3;
        config.colorOn = CFK_COLOR014;
        config.initialState = true;
        config.radius = 8;
        w_32_SinalPonto3.setup(config);
    }
    {
        CircularBarConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.backgroundText = CFK_GREY2;
        config.color = CFK_COLOR014;
        config.endAngle = 45;
        config.font = &RobotoBold15pt7b;
        config.inverted = false;
        config.maxValue = 260;
        config.minValue = 0;
        config.radius = 65;
        config.showValue = false;
        config.startAngle = 135;
        config.textColor = CFK_WHITE;
        config.thickness = 9;
        w_34_TensaoPonto3.setup(config);
    }
    {
        LineChartConfig config{};
        config.amountSeries = 2;
        config.backgroundColor = CFK_GREY2;
        config.boldLine = true;
        config.borderColor = CFK_GREY3;
        config.colorsSeries = w_42_Tendencia1_colors;
        config.font = &RobotoRegular8pt7b;
        config.gridColor = CFK_GREY3;
        config.height = 63;
        config.maxPointsAmount = 120;
        config.maxValue = 260;
        config.minValue = 0;
        config.showDots = false;
        config.showZeroLine = false;
        config.subtitles = w_42_Tendencia1_subtitles;
        config.textColor = CFK_GREY9;
        config.verticalDivision = 2;
        config.width = 272;
        config.workInBackground = false;
        w_42_Tendencia1.setup(config);
    }
    {
        VerticalBarConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.borderColor = CFK_GREY3;
        config.filledColor = CFK_COLOR044;
        config.height = 20;
        config.maxValue = 100;
        config.minValue = 0;
        config.orientation = Orientation::HORIZONTAL;
        config.round = 5;
        config.subtitle = nullptr;
        config.width = 182;
        w_45_Carga1.setup(config);
    }
    {
        ToggleButtonConfig config{};
        config.callback = w_46_HabilitarCircuito1_cb;
        config.height = 28;
        config.pressedColor = CFK_COLOR044;
        config.width = 60;
        w_46_HabilitarCircuito1.setup(config);
    }
    {
        LineChartConfig config{};
        config.amountSeries = 2;
        config.backgroundColor = CFK_GREY2;
        config.boldLine = true;
        config.borderColor = CFK_GREY3;
        config.colorsSeries = w_49_Tendencia2_colors;
        config.font = &RobotoRegular8pt7b;
        config.gridColor = CFK_GREY3;
        config.height = 63;
        config.maxPointsAmount = 120;
        config.maxValue = 260;
        config.minValue = 0;
        config.showDots = false;
        config.showZeroLine = false;
        config.subtitles = w_49_Tendencia2_subtitles;
        config.textColor = CFK_GREY9;
        config.verticalDivision = 2;
        config.width = 272;
        config.workInBackground = false;
        w_49_Tendencia2.setup(config);
    }
    {
        VerticalBarConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.borderColor = CFK_GREY3;
        config.filledColor = CFK_COLOR057;
        config.height = 20;
        config.maxValue = 100;
        config.minValue = 0;
        config.orientation = Orientation::HORIZONTAL;
        config.round = 5;
        config.subtitle = nullptr;
        config.width = 182;
        w_52_Carga2.setup(config);
    }
    {
        ToggleButtonConfig config{};
        config.callback = w_53_HabilitarCircuito2_cb;
        config.height = 28;
        config.pressedColor = CFK_COLOR057;
        config.width = 60;
        w_53_HabilitarCircuito2.setup(config);
    }
    {
        LineChartConfig config{};
        config.amountSeries = 2;
        config.backgroundColor = CFK_GREY2;
        config.boldLine = true;
        config.borderColor = CFK_GREY3;
        config.colorsSeries = w_56_Tendencia3_colors;
        config.font = &RobotoRegular8pt7b;
        config.gridColor = CFK_GREY3;
        config.height = 63;
        config.maxPointsAmount = 120;
        config.maxValue = 260;
        config.minValue = 0;
        config.showDots = false;
        config.showZeroLine = false;
        config.subtitles = w_56_Tendencia3_subtitles;
        config.textColor = CFK_GREY9;
        config.verticalDivision = 2;
        config.width = 272;
        config.workInBackground = false;
        w_56_Tendencia3.setup(config);
    }
    {
        VerticalBarConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.borderColor = CFK_GREY3;
        config.filledColor = CFK_COLOR014;
        config.height = 20;
        config.maxValue = 100;
        config.minValue = 0;
        config.orientation = Orientation::HORIZONTAL;
        config.round = 5;
        config.subtitle = nullptr;
        config.width = 182;
        w_59_Carga3.setup(config);
    }
    {
        ToggleButtonConfig config{};
        config.callback = w_60_HabilitarCircuito3_cb;
        config.height = 28;
        config.pressedColor = CFK_COLOR014;
        config.width = 60;
        w_60_HabilitarCircuito3.setup(config);
    }
    myDisplay.setLed(widgets_Led, 3);
    myDisplay.setLineChart(widgets_LineChart, 3);
    myDisplay.setToggle(widgets_ToggleButton, 3);
    myDisplay.setVBar(widgets_VBar, 3);
    myDisplay.setCircularBar(widgets_CircularBar, 3);
    w_10_TensaoPonto1.setValue(221);
    w_22_TensaoPonto2.setValue(219);
    w_34_TensaoPonto3.setValue(223);
    w_45_Carga1.setValue(74);
    w_46_HabilitarCircuito1.setStatus(true, false);
    w_52_Carga2.setValue(88);
    w_53_HabilitarCircuito2.setStatus(true, false);
    w_59_Carga3.setValue(54);
    w_60_HabilitarCircuito3.setStatus(true, false);
}

void w_46_HabilitarCircuito1_cb() {
    Serial.println(w_46_HabilitarCircuito1.getStatus());
}
void w_53_HabilitarCircuito2_cb() {
    Serial.println(w_53_HabilitarCircuito2.getStatus());
}
void w_60_HabilitarCircuito3_cb() {
    Serial.println(w_60_HabilitarCircuito3.getStatus());
}
