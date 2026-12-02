#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <displaywx.h>
#include <fonts/RobotoBold/RobotoBold20pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular8pt7b.h>
#include <fonts/RobotoBold/RobotoBold9pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular6pt7b.h>
#include <fonts/RobotoBold/RobotoBold11pt7b.h>
#include <fonts/RobotoBold/RobotoBold12pt7b.h>
#include <fonts/RobotoRegular/RobotoRegular7pt7b.h>
#include <fonts/RobotoBold/RobotoBold8pt7b.h>
#include <fonts/RobotoBold/RobotoBold10pt7b.h>
#include <ESP_Video.h>

#define FORMAT_SPIFFS_IF_FAILED false
const int DISPLAY_W = 1280;
const int DISPLAY_H = 800;
const int TOUCH_MAP_X0 = 0;
const int TOUCH_MAP_X1 = 800;
const int TOUCH_MAP_Y0 = 0;
const int TOUCH_MAP_Y1 = 1280;
const bool TOUCH_SWAP_XY = false;
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = false;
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
const int TOUCH_INT = 21;
const int TOUCH_RST = 22;
const uint8_t rotationScreen = 1;
const bool isIPS = true;

void loadWidgets();
void Linha_de_Producao();
void w_3_ModoAutomatico_cb();
void w_4_PausarLinha_cb();
void w_63_AjustarCamera_cb();
void w_64_LoteAtual_cb();
void w_67_MotorHabilitado0_cb();
void w_70_VelocidadeMotor0_cb();
void w_76_MotorHabilitado1_cb();
void w_79_VelocidadeMotor1_cb();
void w_85_MotorHabilitado2_cb();
void w_88_VelocidadeMotor2_cb();

#define DISP_LED 23
Arduino_ESP32DSIPanel *bus = nullptr;
Arduino_DSI_Display *tft = nullptr;
DisplayWX myDisplay;
TextButton w_3_ModoAutomatico(873, 28, 0);
TextButton w_4_PausarLinha(1053, 28, 0);
VBar w_34_AvancoEsteira0(62, 381, 0);
Led w_37_MotorStatus0(249, 446, 0);
VBar w_44_AvancoEsteira1(316, 381, 0);
Led w_47_MotorStatus1(503, 446, 0);
VBar w_54_AvancoEsteira2(570, 381, 0);
Led w_57_MotorStatus2(757, 446, 0);
CameraMipi w_61_CameraInspecao(844, 277, 0);
TextButton w_63_AjustarCamera(844, 543, 0);
TextButton w_64_LoteAtual(1094, 543, 0);
ToggleButton w_67_MotorHabilitado0(200, 523, 0);
int w_70_VelocidadeMotor0_value{};
HSlider w_70_VelocidadeMotor0(42, 633, 0);
VBar w_72_CargaMotor0(42, 707, 0);
ToggleButton w_76_MotorHabilitado1(464, 523, 0);
int w_79_VelocidadeMotor1_value{};
HSlider w_79_VelocidadeMotor1(306, 633, 0);
VBar w_81_CargaMotor1(306, 707, 0);
ToggleButton w_85_MotorHabilitado2(728, 523, 0);
int w_88_VelocidadeMotor2_value{};
HSlider w_88_VelocidadeMotor2(570, 633, 0);
VBar w_90_CargaMotor2(570, 707, 0);
LineChart w_94_GraficoProducao(844, 663, 0);
Led w_99_CameraIndicador(1214, 473, 0);
static uint16_t w_94_GraficoProducao_colors[] = {CFK_COLOR038, CFK_COLOR050};
static Label *w_94_GraficoProducao_subtitles[] = {nullptr, nullptr};
HSlider *widgets_HSlider[] = {&w_70_VelocidadeMotor0, &w_79_VelocidadeMotor1, &w_88_VelocidadeMotor2};
Led *widgets_Led[] = {&w_37_MotorStatus0, &w_47_MotorStatus1, &w_57_MotorStatus2, &w_99_CameraIndicador};
LineChart *widgets_LineChart[] = {&w_94_GraficoProducao};
TextButton *widgets_TextButton[] = {&w_3_ModoAutomatico, &w_4_PausarLinha, &w_63_AjustarCamera, &w_64_LoteAtual};
ToggleButton *widgets_ToggleButton[] = {&w_67_MotorHabilitado0, &w_76_MotorHabilitado1, &w_85_MotorHabilitado2};
VBar *widgets_VBar[] = {&w_34_AvancoEsteira0, &w_44_AvancoEsteira1, &w_54_AvancoEsteira2, &w_72_CargaMotor0, &w_81_CargaMotor1, &w_90_CargaMotor2};
CameraMipi *widgets_CameraMipi[] = {&w_61_CameraInspecao};

void setup() {
    Serial.begin(115200);
    myDisplay.setRotationCamera(rotationScreen, CAM_MIRROR_X, CAM_MIRROR_Y);
    if(myDisplay.startCamera(CAM_I2C_PORT, CAM_SCL, CAM_SDA, CAM_FREQUENCY_SCCB, CAM_RST, CAM_INT, CAM_WIDTH, CAM_HEIGHT)){
        myDisplay.getCamera().startPpa();
    }else{
        Serial.println("Camera not started");
    }
    bus = new Arduino_ESP32DSIPanel(
        20 /* hsync_pulse_width */, 20 /* hsync_back_porch */, 40 /* hsync_front_porch */,
        4 /* vsync_pulse_width */, 8 /*vsync_back_porch  */, 20 /* vsync_front_porch */,
        60000000 /* prefer_speed */);
    tft = new Arduino_DSI_Display(
        800 /* width default */, 1280 /* height default */, bus, rotationScreen, true,
        DISP_RST, jd9365_init_operations, sizeof(jd9365_init_operations) / sizeof(lcd_init_cmd_t));
    tft->begin();
    #if defined(DISP_LED)
    pinMode(DISP_LED, OUTPUT);
    digitalWrite(DISP_LED, HIGH);
    #endif
    myDisplay.setDrawObject(tft);
    myDisplay.setTouchCorners(TOUCH_MAP_Y0, TOUCH_MAP_Y1, TOUCH_MAP_X0, TOUCH_MAP_X1);
    myDisplay.setInvertAxis(TOUCH_INVERT_X, TOUCH_INVERT_Y);
    myDisplay.setSwapAxis(TOUCH_SWAP_XY);
    myDisplay.startTouchGSL3680(DISPLAY_W, DISPLAY_H, rotationScreen, TOUCH_SDA, TOUCH_SCL, TOUCH_INT, TOUCH_RST);
    //myDisplay.enableTouchLog();
    loadWidgets();
    myDisplay.loadScreen(Linha_de_Producao);
    myDisplay.createTask(false, 3);
}

void loop() {
    myDisplay.startCustomDraw();
    w_34_AvancoEsteira0.setValue(random(0, 100));
    w_37_MotorStatus0.setState((millis() / 1000) % 2);
    w_44_AvancoEsteira1.setValue(random(0, 100));
    w_47_MotorStatus1.setState((millis() / 1000) % 2);
    w_54_AvancoEsteira2.setValue(random(0, 100));
    w_57_MotorStatus2.setState((millis() / 1000) % 2);
    w_72_CargaMotor0.setValue(random(0, 100));
    w_81_CargaMotor1.setValue(random(0, 100));
    w_90_CargaMotor2.setValue(random(0, 100));
    w_94_GraficoProducao.push(0, random(0, 220));
    w_94_GraficoProducao.push(1, random(0, 220));
    w_99_CameraIndicador.setState((millis() / 1000) % 2);
    myDisplay.finishCustomDraw();
    delay(1000);
    delay(100);
}

void Linha_de_Producao() {
    myDisplay.setBackgroundColor(CFK_GREY1);
    tft->fillRoundRect(24, 24, 5, 44, 2, CFK_COLOR038);
    myDisplay.printText("FLOW / CONTROL", 43, 55, L_BASELINE, CFK_WHITE, CFK_GREY1, &RobotoBold20pt7b, {43, 18, 313, 47}, true);
    myDisplay.printText("LINHA 04  /  EMBALAGEM E EXPEDICAO", 44, 77, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoRegular8pt7b, {44, 62, 290, 20}, true);
    tft->fillRoundRect(24, 102, 296, 98, 16, CFK_GREY2);
    tft->fillRoundRect(40, 122, 4, 55, 2, CFK_COLOR038);
    myDisplay.printText("EFICIENCIA OEE", 56, 130, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {56, 115, 116, 20}, true);
    myDisplay.printText("94.8 %", 56, 173, L_BASELINE, CFK_COLOR038, CFK_GREY2, &RobotoBold20pt7b, {56, 136, 117, 47}, true);
    myDisplay.printText("META  >  92%", 56, 189, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular6pt7b, {56, 178, 73, 15}, true);
    tft->fillRoundRect(336, 102, 296, 98, 16, CFK_GREY2);
    tft->fillRoundRect(352, 122, 4, 55, 2, CFK_COLOR050);
    myDisplay.printText("PRODUCAO / TURNO", 368, 130, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {368, 115, 150, 20}, true);
    myDisplay.printText("12 480", 368, 173, L_BASELINE, CFK_COLOR050, CFK_GREY2, &RobotoBold20pt7b, {368, 136, 122, 47}, true);
    myDisplay.printText("PECAS CONCLUIDAS", 368, 189, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular6pt7b, {368, 178, 113, 15}, true);
    tft->fillRoundRect(648, 102, 296, 98, 16, CFK_GREY2);
    tft->fillRoundRect(664, 122, 4, 55, 2, CFK_COLOR014);
    myDisplay.printText("CADENCIA", 680, 130, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {680, 115, 78, 20}, true);
    myDisplay.printText("186 /min", 680, 173, L_BASELINE, CFK_COLOR014, CFK_GREY2, &RobotoBold20pt7b, {680, 136, 158, 47}, true);
    myDisplay.printText("FLUXO SINCRONIZADO", 680, 189, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular6pt7b, {680, 178, 125, 15}, true);
    tft->fillRoundRect(960, 102, 296, 98, 16, CFK_GREY2);
    tft->fillRoundRect(976, 122, 4, 55, 2, CFK_COLOR057);
    myDisplay.printText("QUALIDADE", 992, 130, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {992, 115, 85, 20}, true);
    myDisplay.printText("99.6 %", 992, 173, L_BASELINE, CFK_COLOR057, CFK_GREY2, &RobotoBold20pt7b, {992, 136, 117, 47}, true);
    myDisplay.printText("48 PECAS REJEITADAS", 992, 189, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular6pt7b, {992, 178, 125, 15}, true);
    tft->fillRoundRect(24, 220, 776, 268, 16, CFK_GREY2);
    myDisplay.printText("FLUXO DA LINHA", 44, 259, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold11pt7b, {44, 238, 172, 27}, true);
    myDisplay.printText("SENTIDO  >>>", 780, 257, R_BASELINE, CFK_COLOR038, CFK_GREY2, &RobotoRegular8pt7b, {681, 242, 99, 20}, true);
    tft->fillRoundRect(42, 278, 232, 188, 12, CFK_GREY3);
    myDisplay.printText("01  ALIMENTACAO", 56, 311, L_BASELINE, CFK_COLOR038, CFK_GREY3, &RobotoBold9pt7b, {56, 294, 154, 22}, true);
    tft->fillRoundRect(66, 334, 42, 36, 5, CFK_COLOR054);
    tft->fillRoundRect(128, 326, 42, 44, 5, CFK_COLOR038);
    tft->fillRoundRect(190, 334, 42, 36, 5, CFK_COLOR054);
    tft->fillRoundRect(56, 376, 204, 17, 8, CFK_GREY4);
    myDisplay.printText("42.0 m/min", 57, 434, L_BASELINE, CFK_WHITE, CFK_GREY3, &RobotoBold12pt7b, {57, 411, 125, 29}, true);
    myDisplay.printText("EM OPERACAO", 57, 455, L_BASELINE, CFK_GREY10, CFK_GREY3, &RobotoRegular7pt7b, {57, 442, 96, 17}, true);
    tft->fillRoundRect(296, 278, 232, 188, 12, CFK_GREY3);
    myDisplay.printText("02  INSPECAO", 310, 311, L_BASELINE, CFK_COLOR050, CFK_GREY3, &RobotoBold9pt7b, {310, 294, 117, 22}, true);
    tft->fillRoundRect(320, 334, 42, 36, 5, CFK_COLOR054);
    tft->fillRoundRect(382, 326, 42, 44, 5, CFK_COLOR050);
    tft->fillRoundRect(444, 334, 42, 36, 5, CFK_COLOR054);
    tft->fillRoundRect(310, 376, 204, 17, 8, CFK_GREY4);
    myDisplay.printText("38.5 m/min", 311, 434, L_BASELINE, CFK_WHITE, CFK_GREY3, &RobotoBold12pt7b, {311, 411, 125, 29}, true);
    myDisplay.printText("EM OPERACAO", 311, 455, L_BASELINE, CFK_GREY10, CFK_GREY3, &RobotoRegular7pt7b, {311, 442, 96, 17}, true);
    tft->fillRoundRect(550, 278, 232, 188, 12, CFK_GREY3);
    myDisplay.printText("03  EXPEDICAO", 564, 311, L_BASELINE, CFK_COLOR014, CFK_GREY3, &RobotoBold9pt7b, {564, 294, 126, 22}, true);
    tft->fillRoundRect(574, 334, 42, 36, 5, CFK_COLOR054);
    tft->fillRoundRect(636, 326, 42, 44, 5, CFK_COLOR014);
    tft->fillRoundRect(698, 334, 42, 36, 5, CFK_COLOR054);
    tft->fillRoundRect(564, 376, 204, 17, 8, CFK_GREY4);
    myDisplay.printText("45.0 m/min", 565, 434, L_BASELINE, CFK_WHITE, CFK_GREY3, &RobotoBold12pt7b, {565, 411, 125, 29}, true);
    myDisplay.printText("EM OPERACAO", 565, 455, L_BASELINE, CFK_GREY10, CFK_GREY3, &RobotoRegular7pt7b, {565, 442, 96, 17}, true);
    tft->fillRoundRect(824, 220, 432, 372, 16, CFK_GREY2);
    myDisplay.printText("VISAO DA LINHA", 844, 259, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold11pt7b, {844, 238, 169, 27}, true);
    myDisplay.printText("MIPI / CAM 01", 1236, 255, R_BASELINE, CFK_COLOR038, CFK_GREY2, &RobotoRegular7pt7b, {1145, 242, 91, 17}, true);
    myDisplay.printText("ZONA DE INSPECAO  /  ESTEIRA 02", 844, 528, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {844, 513, 253, 20}, true);
    tft->fillRoundRect(24, 508, 248, 248, 16, CFK_GREY2);
    myDisplay.printText("ESTEIRA 01", 42, 547, L_BASELINE, CFK_COLOR038, CFK_GREY2, &RobotoBold11pt7b, {42, 526, 118, 27}, true);
    myDisplay.printText("VELOCIDADE / m/min", 42, 580, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {42, 565, 156, 20}, true);
    myDisplay.printText("42.0", 42, 622, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold20pt7b, {42, 585, 79, 47}, true);
    myDisplay.printText("CARGA MOTOR    68%", 42, 696, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {42, 681, 157, 20}, true);
    myDisplay.printText("36.8 C  /  NORMAL", 42, 748, L_BASELINE, CFK_COLOR038, CFK_GREY2, &RobotoRegular7pt7b, {42, 735, 117, 17}, true);
    tft->fillRoundRect(288, 508, 248, 248, 16, CFK_GREY2);
    myDisplay.printText("ESTEIRA 02", 306, 547, L_BASELINE, CFK_COLOR050, CFK_GREY2, &RobotoBold11pt7b, {306, 526, 118, 27}, true);
    myDisplay.printText("VELOCIDADE / m/min", 306, 580, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {306, 565, 156, 20}, true);
    myDisplay.printText("38.5", 306, 622, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold20pt7b, {306, 585, 79, 47}, true);
    myDisplay.printText("CARGA MOTOR    54%", 306, 696, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {306, 681, 157, 20}, true);
    myDisplay.printText("34.2 C  /  NORMAL", 306, 748, L_BASELINE, CFK_COLOR050, CFK_GREY2, &RobotoRegular7pt7b, {306, 735, 117, 17}, true);
    tft->fillRoundRect(552, 508, 248, 248, 16, CFK_GREY2);
    myDisplay.printText("ESTEIRA 03", 570, 547, L_BASELINE, CFK_COLOR014, CFK_GREY2, &RobotoBold11pt7b, {570, 526, 118, 27}, true);
    myDisplay.printText("VELOCIDADE / m/min", 570, 580, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {570, 565, 156, 20}, true);
    myDisplay.printText("45.0", 570, 622, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold20pt7b, {570, 585, 79, 47}, true);
    myDisplay.printText("CARGA MOTOR    72%", 570, 696, L_BASELINE, CFK_GREY10, CFK_GREY2, &RobotoRegular8pt7b, {570, 681, 157, 20}, true);
    myDisplay.printText("38.1 C  /  NORMAL", 570, 748, L_BASELINE, CFK_COLOR014, CFK_GREY2, &RobotoRegular7pt7b, {570, 735, 117, 17}, true);
    tft->fillRoundRect(824, 612, 432, 144, 16, CFK_GREY2);
    myDisplay.printText("RITMO DE PRODUCAO", 844, 649, L_BASELINE, CFK_WHITE, CFK_GREY2, &RobotoBold10pt7b, {844, 630, 202, 24}, true);
    myDisplay.printText("EDGEwx  /  INDUSTRIAL AUTOMATION", 24, 788, L_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoRegular7pt7b, {24, 775, 241, 17}, true);
    myDisplay.printText("DADOS DEMONSTRATIVOS  /  TURNO A", 1256, 788, R_BASELINE, CFK_GREY10, CFK_GREY1, &RobotoRegular7pt7b, {1008, 775, 248, 17}, true);
    tft->fillRect(844, 447, 392, 50, CFK_GREY3);
    myDisplay.printText("CAM 01  /  AREA DE INSPECAO", 862, 480, L_BASELINE, CFK_COLOR051, CFK_GREY3, &RobotoBold8pt7b, {862, 465, 225, 20}, true);
    myDisplay.drawWidgetsOnScreen(0);
}

void loadWidgets() {
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.callback = w_3_ModoAutomatico_cb;
        config.fontFamily = &RobotoBold9pt7b;
        config.height = 42;
        config.radius = 10;
        config.text = "AUTOMATICO";
        config.textColor = CFK_COLOR038;
        config.width = 164;
        w_3_ModoAutomatico.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_COLOR011;
        config.callback = w_4_PausarLinha_cb;
        config.fontFamily = &RobotoBold9pt7b;
        config.height = 42;
        config.radius = 10;
        config.text = "PAUSAR LINHA";
        config.textColor = CFK_COLOR015;
        config.width = 203;
        w_4_PausarLinha.setup(config);
    }
    {
        VerticalBarConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.borderColor = CFK_GREY3;
        config.filledColor = CFK_COLOR038;
        config.height = 20;
        config.maxValue = 100;
        config.minValue = 0;
        config.orientation = Orientation::HORIZONTAL;
        config.round = 3;
        config.subtitle = nullptr;
        config.width = 192;
        w_34_AvancoEsteira0.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY2;
        config.colorOn = CFK_COLOR038;
        config.initialState = true;
        config.radius = 8;
        w_37_MotorStatus0.setup(config);
    }
    {
        VerticalBarConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.borderColor = CFK_GREY3;
        config.filledColor = CFK_COLOR050;
        config.height = 20;
        config.maxValue = 100;
        config.minValue = 0;
        config.orientation = Orientation::HORIZONTAL;
        config.round = 3;
        config.subtitle = nullptr;
        config.width = 192;
        w_44_AvancoEsteira1.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY3;
        config.colorOn = CFK_COLOR050;
        config.initialState = true;
        config.radius = 8;
        w_47_MotorStatus1.setup(config);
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
        config.round = 3;
        config.subtitle = nullptr;
        config.width = 192;
        w_54_AvancoEsteira2.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY3;
        config.colorOn = CFK_COLOR014;
        config.initialState = true;
        config.radius = 8;
        w_57_MotorStatus2.setup(config);
    }
    {
        CameraMipiConfig config{};
        config.fps = 5;
        config.height = 220;
        config.showFps = false;
        config.showZoomLevel = false;
        config.width = 392;
        w_61_CameraInspecao.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.callback = w_63_AjustarCamera_cb;
        config.fontFamily = &RobotoBold8pt7b;
        config.height = 31;
        config.radius = 10;
        config.text = "AJUSTAR CAMERA";
        config.textColor = CFK_COLOR050;
        config.width = 234;
        w_63_AjustarCamera.setup(config);
    }
    {
        TextButtonConfig config{};
        config.backgroundColor = CFK_GREY3;
        config.callback = w_64_LoteAtual_cb;
        config.fontFamily = &RobotoBold8pt7b;
        config.height = 31;
        config.radius = 10;
        config.text = "LOTE 0284";
        config.textColor = CFK_GREY12;
        config.width = 142;
        w_64_LoteAtual.setup(config);
    }
    {
        ToggleButtonConfig config{};
        config.callback = w_67_MotorHabilitado0_cb;
        config.height = 26;
        config.pressedColor = CFK_COLOR038;
        config.width = 53;
        w_67_MotorHabilitado0.setup(config);
    }
    {
        HSliderConfig config{};
        config.backgroundColor = CFK_GREY12;
        config.callback = w_70_VelocidadeMotor0_cb;
        config.maxValue = 60;
        config.minValue = 0;
        config.pressedColor = CFK_COLOR038;
        config.radius = 14;
        config.startValue = 42;
        config.subtitle = nullptr;
        config.width = 210;
        w_70_VelocidadeMotor0.setup(config);
    }
    {
        VerticalBarConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.borderColor = CFK_GREY4;
        config.filledColor = CFK_COLOR038;
        config.height = 20;
        config.maxValue = 100;
        config.minValue = 0;
        config.orientation = Orientation::HORIZONTAL;
        config.round = 4;
        config.subtitle = nullptr;
        config.width = 210;
        w_72_CargaMotor0.setup(config);
    }
    {
        ToggleButtonConfig config{};
        config.callback = w_76_MotorHabilitado1_cb;
        config.height = 26;
        config.pressedColor = CFK_COLOR050;
        config.width = 53;
        w_76_MotorHabilitado1.setup(config);
    }
    {
        HSliderConfig config{};
        config.backgroundColor = CFK_GREY12;
        config.callback = w_79_VelocidadeMotor1_cb;
        config.maxValue = 60;
        config.minValue = 0;
        config.pressedColor = CFK_COLOR050;
        config.radius = 14;
        config.startValue = 39;
        config.subtitle = nullptr;
        config.width = 210;
        w_79_VelocidadeMotor1.setup(config);
    }
    {
        VerticalBarConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.borderColor = CFK_GREY4;
        config.filledColor = CFK_COLOR050;
        config.height = 20;
        config.maxValue = 100;
        config.minValue = 0;
        config.orientation = Orientation::HORIZONTAL;
        config.round = 4;
        config.subtitle = nullptr;
        config.width = 210;
        w_81_CargaMotor1.setup(config);
    }
    {
        ToggleButtonConfig config{};
        config.callback = w_85_MotorHabilitado2_cb;
        config.height = 26;
        config.pressedColor = CFK_COLOR014;
        config.width = 53;
        w_85_MotorHabilitado2.setup(config);
    }
    {
        HSliderConfig config{};
        config.backgroundColor = CFK_GREY12;
        config.callback = w_88_VelocidadeMotor2_cb;
        config.maxValue = 60;
        config.minValue = 0;
        config.pressedColor = CFK_COLOR014;
        config.radius = 14;
        config.startValue = 45;
        config.subtitle = nullptr;
        config.width = 210;
        w_88_VelocidadeMotor2.setup(config);
    }
    {
        VerticalBarConfig config{};
        config.backgroundColor = CFK_GREY4;
        config.borderColor = CFK_GREY4;
        config.filledColor = CFK_COLOR014;
        config.height = 20;
        config.maxValue = 100;
        config.minValue = 0;
        config.orientation = Orientation::HORIZONTAL;
        config.round = 4;
        config.subtitle = nullptr;
        config.width = 210;
        w_90_CargaMotor2.setup(config);
    }
    {
        LineChartConfig config{};
        config.amountSeries = 2;
        config.backgroundColor = CFK_GREY2;
        config.boldLine = true;
        config.borderColor = CFK_GREY4;
        config.colorsSeries = w_94_GraficoProducao_colors;
        config.font = &RobotoRegular8pt7b;
        config.gridColor = CFK_GREY4;
        config.height = 74;
        config.maxPointsAmount = 120;
        config.maxValue = 220;
        config.minValue = 0;
        config.showDots = false;
        config.showZeroLine = false;
        config.subtitles = w_94_GraficoProducao_subtitles;
        config.textColor = CFK_GREY10;
        config.verticalDivision = 2;
        config.width = 392;
        config.workInBackground = false;
        w_94_GraficoProducao.setup(config);
    }
    {
        LedConfig config{};
        config.colorOff = CFK_GREY2;
        config.colorOn = CFK_COLOR038;
        config.initialState = true;
        config.radius = 8;
        w_99_CameraIndicador.setup(config);
    }
    myDisplay.setHSlider(widgets_HSlider, 3);
    myDisplay.setLed(widgets_Led, 4);
    myDisplay.setLineChart(widgets_LineChart, 1);
    myDisplay.setTextButton(widgets_TextButton, 4);
    myDisplay.setToggle(widgets_ToggleButton, 3);
    myDisplay.setVBar(widgets_VBar, 6);
    myDisplay.setCameraMipi(widgets_CameraMipi, 1);
    w_34_AvancoEsteira0.setValue(78);
    w_44_AvancoEsteira1.setValue(61);
    w_54_AvancoEsteira2.setValue(89);
    w_67_MotorHabilitado0.setStatus(true, false);
    w_72_CargaMotor0.setValue(68);
    w_76_MotorHabilitado1.setStatus(true, false);
    w_81_CargaMotor1.setValue(54);
    w_85_MotorHabilitado2.setStatus(true, false);
    w_90_CargaMotor2.setValue(72);
    w_70_VelocidadeMotor0_value = w_70_VelocidadeMotor0.getValue();
    w_79_VelocidadeMotor1_value = w_79_VelocidadeMotor1.getValue();
    w_88_VelocidadeMotor2_value = w_88_VelocidadeMotor2.getValue();
}

void w_3_ModoAutomatico_cb() {
    Serial.println("w_3_ModoAutomatico");
}
void w_4_PausarLinha_cb() {
    Serial.println("w_4_PausarLinha");
}
void w_63_AjustarCamera_cb() {
    Serial.println("w_63_AjustarCamera");
    w_61_CameraInspecao.openConfig();
}
void w_64_LoteAtual_cb() {
    Serial.println("w_64_LoteAtual");
}
void w_67_MotorHabilitado0_cb() {
    Serial.println(w_67_MotorHabilitado0.getStatus());
}
void w_70_VelocidadeMotor0_cb() {
    w_70_VelocidadeMotor0_value = w_70_VelocidadeMotor0.getValue();
    Serial.println(w_70_VelocidadeMotor0.getValue());
}
void w_76_MotorHabilitado1_cb() {
    Serial.println(w_76_MotorHabilitado1.getStatus());
}
void w_79_VelocidadeMotor1_cb() {
    w_79_VelocidadeMotor1_value = w_79_VelocidadeMotor1.getValue();
    Serial.println(w_79_VelocidadeMotor1.getValue());
}
void w_85_MotorHabilitado2_cb() {
    Serial.println(w_85_MotorHabilitado2.getStatus());
}
void w_88_VelocidadeMotor2_cb() {
    w_88_VelocidadeMotor2_value = w_88_VelocidadeMotor2.getValue();
    Serial.println(w_88_VelocidadeMotor2.getValue());
}
