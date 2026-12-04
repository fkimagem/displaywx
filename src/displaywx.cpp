#include "displaywx.h"
#include <new>
#include "extras/dwx_safe.h"
#include "touch/share_i2c.h"
#include "freertos_stats.h"
#include <memory>
#if defined(DFK_SD)
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#endif
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
#include <esp_cache.h>
#include <esp_heap_caps.h>
#include <driver/ppa.h>
#include "hal/ppa_ll.h"
#include <stdio.h>
#endif

#define MIN_LOOPTASK_TIME_LOG 20
#ifndef DFK_CALLBACK_BUDGET_US
#define DFK_CALLBACK_BUDGET_US 2000U
#endif

static constexpr uint32_t DFK_UI_STACK_BYTES = 8192;
static constexpr uint32_t DFK_UI_STACK_CAMERA_BYTES = 12288;
static constexpr uint32_t DFK_UI_STACK_WARN_BYTES = 512;
static constexpr uint32_t DFK_UI_STACK_LOG_PERIOD_MS = 5000;

#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
static constexpr uint32_t kUiTaskStackBytes = DFK_UI_STACK_CAMERA_BYTES;
#else
static constexpr uint32_t kUiTaskStackBytes = DFK_UI_STACK_BYTES;
#endif

static_assert(sizeof(StackType_t) == 1, "IDF stack depth is in bytes because StackType_t is 1 byte");

alignas(16) static StackType_t s_uiTaskStack[kUiTaskStackBytes];
static StaticTask_t s_uiTaskTcb;
#if defined(DFK_LOGGING)
alignas(16) static StackType_t s_logTaskStack[4096];
static StaticTask_t s_logTaskTcb;
#endif

#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
static constexpr uint32_t kCameraFramePeriodMs = 33;
alignas(16) static StackType_t s_cameraTaskStack[DFK_UI_STACK_CAMERA_BYTES];
static StaticTask_t s_cameraTaskTcb;
#endif

namespace {
class LifecycleGuard {
public:
    explicit LifecycleGuard(std::atomic_flag &busy) : m_busy(busy), m_locked(!busy.test_and_set()) {}
    ~LifecycleGuard() { if (m_locked) m_busy.clear(); }
    explicit operator bool() const { return m_locked; }
private:
    std::atomic_flag &m_busy;
    bool m_locked;
};
}
static portMUX_TYPE s_instanceMux = portMUX_INITIALIZER_UNLOCKED;
DisplayWX *DisplayWX::instance = nullptr;
bool DisplayWX::sdcardOK = false;
QueueHandle_t DisplayWX::xFilaLog;
logMessage_t DisplayWX::bufferLog[LOG_LENGTH];
uint8_t DisplayWX::logIndex = 0;
uint16_t DisplayWX::logFileCount = 1;
StringPool DisplayWX::stringPool;
const char *DisplayWX::TAG = "DisplayWX";
int DisplayWX::offsetSwipe = 50;

#ifdef DFK_SD

#endif

void DisplayWX::logHeapPorTipo(const char *nome, uint32_t capacidades)
{
    multi_heap_info_t info = {};
    heap_caps_get_info(&info, capacidades);

    const size_t total = heap_caps_get_total_size(capacidades);

    Serial.printf(
        "[MEM] %s | total=%zu B | livre=%zu B | maior bloco=%zu B\n",
        nome,
        total,
        info.total_free_bytes,
        info.largest_free_block
    );
}

void DisplayWX::logMemoriaSistema()
{
    logHeapPorTipo(
        "RAM interna",
        MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT
    );

    logHeapPorTipo(
        "PSRAM",
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT
    );

    logHeapPorTipo(
        "PSRAM + DMA",
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT | MALLOC_CAP_DMA
    );
}



/**
 * @brief Registers/unregisters the UI task without changing global watchdog policy.
 */
void DisplayWX::changeWTD()
{
    WidgetStateGuard state;
    if (m_ending.load()) return;
    if (!m_ownsInstance || !m_hndTaskEventoTouch) return;
    if (m_enableWTD) {
        esp_err_t status = esp_task_wdt_status(m_hndTaskEventoTouch);
        if (status != ESP_OK) status = esp_task_wdt_add(m_hndTaskEventoTouch);
        m_watchdogInitialized.store(status == ESP_OK);
        if (status != ESP_OK) ESP_LOGW(TAG, "UI watchdog registration failed; configure TWDT in the application");
    } else if (m_watchdogInitialized.exchange(false)) {
        esp_task_wdt_delete(m_hndTaskEventoTouch);
    }
}

#ifdef DFK_SD

/**
 * @brief Generates a unique log filename in storage owned by this DisplayWX.
 * @return Pointer valid until the next name is generated or cleanup runs.
 */
const char *DisplayWX::generateNameFile() const
{
    char randomString[33];
    for (int i = 0; i < 32; ++i)
    {
        randomString[i] = static_cast<char>(random(65, 90));
    }
    randomString[32] = '\0';

    const int written = snprintf(m_logNameStorage, sizeof(m_logNameStorage), "/%u-%s.txt", logFileCount, randomString);
    if (written < 0 || static_cast<size_t>(written) >= sizeof(m_logNameStorage))
    {
        ESP_LOGE(TAG, "Failed to format filename");
        m_logNameStorage[0] = '\0';
        m_nameLogFile = nullptr;
        return nullptr;
    }

    ++logFileCount;
    m_nameLogFile = m_logNameStorage;
    ESP_LOGD(TAG, "Generated filename: %s", m_nameLogFile);
    return m_nameLogFile;
}

/**
 * @brief Returns the current log filename
 * @return Current log filename
 */
const char *DisplayWX::getLogFileName() const
{
    return m_nameLogFile;
}

#endif

#ifdef DFK_CHECKBOX

/**
 * @brief Configures the checkbox array
 * @param array Pointer to the checkbox array
 * @param amount Number of checkboxes in the array
 */
void DisplayWX::setCheckbox(CheckBox *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_checkboxConfigured)
    {
        ESP_LOGW(TAG, "Checkbox already configured");
        return;
    }

    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid checkbox array configuration");
        return;
    }

    m_checkboxConfigured = true;
    arrayCheckbox = array;
    qtdCheckbox = amount;
    ESP_LOGD(TAG, "Checkbox array configured with %d elements", amount);
}

#endif

#ifdef DFK_CIRCLEBTN

/**
 * @brief Configures the circle button array
 * @param array Pointer to the circle button array
 * @param amount Number of buttons in the array
 */
void DisplayWX::setCircleButton(CircleButton *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_circleButtonConfigured)
    {
        ESP_LOGW(TAG, "CircleButton already configured");
        return;
    }

    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid circle button array configuration");
        return;
    }

    m_circleButtonConfigured = true;
    arrayCircleBtn = array;
    qtdCircleBtn = amount;
    ESP_LOGD(TAG, "Circle button array configured with %d elements", amount);
}

#endif

#ifdef DFK_GAUGE

/**
 * @brief Configures the gauge array
 * @param array Pointer to the gauge array
 * @param amount Number of gauges in the array
 */
void DisplayWX::setGauge(GaugeSuper *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_gaugeConfigured)
    {
        ESP_LOGW(TAG, "Gauge already configured");
        return;
    }

    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid gauge array configuration");
        return;
    }

    m_gaugeConfigured = (amount > 0 && array != nullptr);
    arrayGauge = array;
    qtdGauge = amount;
}

#endif

#ifdef DFK_CIRCULARBAR

/**
 * @brief Configures the circular bar array
 * @param array Pointer to the circular bar array
 * @param amount Number of bars in the array
 */
void DisplayWX::setCircularBar(CircularBar *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_circularBarConfigured)
    {
        ESP_LOGW(TAG, "CircularBar already configured");
        return;
    }

    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid circular bar array configuration");
        return;
    }

    m_circularBarConfigured = (amount > 0 && array != nullptr);
    arrayCircularBar = array;
    qtdCircularBar = amount;
}

#endif

#ifdef DFK_HSLIDER

/**
 * @brief Configures the horizontal slider array
 * @param array Pointer to the slider array
 * @param amount Number of sliders in the array
 */
void DisplayWX::setHSlider(HSlider *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_hSliderConfigured)
    {
        ESP_LOGW(TAG, "HSlider already configured");
        return;
    }

    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid horizontal slider array configuration");
        return;
    }

    m_hSliderConfigured = (amount > 0 && array != nullptr);
    arrayHSlider = array;
    qtdHSlider = amount;
}

#endif

#ifdef DFK_LABEL

/**
 * @brief Configures the label array
 * @param array Pointer to the label array
 * @param amount Number of labels in the array
 */
void DisplayWX::setLabel(Label *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_labelConfigured)
    {
        ESP_LOGW(TAG, "Label already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid label array configuration");
        return;
    }

    m_labelConfigured = (amount > 0 && array != nullptr);
    arrayLabel = array;
    qtdLabel = amount;
}
#endif

#ifdef DFK_LED

/**
 * @brief Configures the LED array
 * @param array Pointer to the LED array
 * @param amount Number of LEDs in the array
 */
void DisplayWX::setLed(Led *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_ledConfigured)
    {
        ESP_LOGW(TAG, "Led already configured");
        return;
    }

    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid LED array configuration");
        return;
    }

    m_ledConfigured = (amount > 0 && array != nullptr);
    arrayLed = array;
    qtdLed = amount;
}

#endif

#ifdef DFK_LINECHART

/**
 * @brief Configures the line chart array
 * @param array Pointer to the line chart array
 * @param amount Number of charts in the array
 */
void DisplayWX::setLineChart(LineChart *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_lineChartConfigured)
    {
        ESP_LOGW(TAG, "LineChart already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid line chart array configuration");
        return;
    }
    m_lineChartConfigured = (amount > 0 && array != nullptr);
    arrayLineChart = array;
    qtdLineChart = amount;
}

#endif

#ifdef DFK_NUMBERBOX
/**
 * @brief Configures the number box array
 * @param array Pointer to the number box array
 * @param amount Number of boxes in the array
 */
void DisplayWX::setNumberbox(NumberBox *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_numberboxConfigured)
    {
        ESP_LOGW(TAG, "Numberbox already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid number box array configuration");
        return;
    }
    m_numberboxConfigured = (amount > 0 && array != nullptr);
    arrayNumberbox = array;
    qtdNumberBox = amount;

    setupNumpad();
}

/**
 * @brief Pede a abertura do teclado numérico na tarefa de UI.
 * @param field Caixa que recebe o número digitado.
 */
void DisplayWX::openNumberBox(NumberBox *field)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (field == nullptr)
    {
        return;
    }
    m_pendingNumberBox.store(field, std::memory_order_release);
}

/**
 * @brief Sets up the numeric keypad
 */
void DisplayWX::setupNumpad()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    // m_pNumpad.setup();
    // DisplayWX::numpad = &m_pNumpad;
}

/**
 * @brief Inserts a character into the numeric keypad
 * @param c Character to be inserted
 */
void DisplayWX::insertCharNumpad(char c)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (DisplayWX::numpad)
    {
        DisplayWX::numpad->insertChar(c);
    }
    else
    {
        ESP_LOGE(TAG, "Numpad not configured");
    }
}
#endif

#ifdef DFK_RADIO

/**
 * @brief Configures the radio button group array
 * @param array Pointer to the radio group array
 * @param amount Number of groups in the array
 */
void DisplayWX::setRadioGroup(RadioGroup *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_radioGroupConfigured)
    {
        ESP_LOGW(TAG, "RadioGroup already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid radio group array configuration");
        return;
    }
    m_radioGroupConfigured = (amount > 0 && array != nullptr);
    arrayRadioGroup = array;
    qtdRadioGroup = amount;
}
#endif

#ifdef DFK_RECTBTN

/**
 * @brief Configures the rectangular button array
 * @param array Pointer to the button array
 * @param amount Number of buttons in the array
 */
void DisplayWX::setRectButton(RectButton *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_rectButtonConfigured)
    {
        ESP_LOGW(TAG, "RectButton already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid rect button array configuration");
        return;
    }
    m_rectButtonConfigured = (amount > 0 && array != nullptr);
    arrayRectBtn = array;
    qtdRectBtn = amount;
}
#endif

#ifdef DFK_TEXTBUTTON

/**
 * @brief Configures the text button array
 * @param array Pointer to the button array
 * @param amount Number of buttons in the array
 */
void DisplayWX::setTextButton(TextButton *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_textButtonConfigured)
    {
        ESP_LOGW(TAG, "TextButton already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid text button array configuration");
        return;
    }
    m_textButtonConfigured = (amount > 0 && array != nullptr);
    arrayTextButton = array;
    qtdTextButton = amount;
}
#endif

#ifdef DFK_SPINBOX

/**
 * @brief Configures the spin box array
 * @param array Pointer to the spin box array
 * @param amount Number of boxes in the array
 */
void DisplayWX::setSpinbox(SpinBox *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_spinboxConfigured)
    {
        ESP_LOGW(TAG, "SpinBox already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid spin box array configuration");
        return;
    }
    m_spinboxConfigured = (amount > 0 && array != nullptr);
    arraySpinbox = array;
    qtdSpinbox = amount;
}
#endif

#ifdef DFK_TEXTBOX

/**
 * @brief Configures the text box array
 * @param array Pointer to the text box array
 * @param amount Number of boxes in the array
 */
void DisplayWX::setTextbox(TextBox *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_textboxConfigured)
    {
        ESP_LOGW(TAG, "Textbox already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid text box array configuration");
        return;
    }
    m_textboxConfigured = (amount > 0 && array != nullptr);
    arrayTextBox = array;
    qtdTextBox = amount;

    setupKeyboard();
}

/**
 * @brief Pede a abertura do teclado de letras na tarefa de UI.
 * @param field Caixa que recebe o texto digitado.
 */
void DisplayWX::openTextBox(TextBox *field)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (field == nullptr)
    {
        return;
    }
    m_pendingTextBox.store(field, std::memory_order_release);
}

/**
 * @brief Sets up the virtual keyboard
 */
void DisplayWX::setupKeyboard()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    // m_pKeyboard.setup();
    // DisplayWX::keyboard = &m_pKeyboard;
}

/**
 * @brief Inserts a character into the text box
 * @param c Character to be inserted
 */
void DisplayWX::insertCharTextbox(char c)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (DisplayWX::keyboard)
    {
        keyboard->insertChar(c);
    }
    else
    {
        ESP_LOGE(TAG, "Keyboard not configured");
    }
}
#endif

#ifdef DFK_THERMOMETER

/**
 * @brief Configures the thermometer array
 * @param array Pointer to the thermometer array
 * @param amount Number of thermometers in the array
 */
void DisplayWX::setThermometer(Thermometer *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_thermometerConfigured)
    {
        ESP_LOGW(TAG, "Thermometer already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid thermometer array configuration");
        return;
    }
    m_thermometerConfigured = (amount > 0 && array != nullptr);
    arrayThermometer = array;
    qtdThermometer = amount;
}
#endif

#ifdef DFK_TOGGLE

/**
 * @brief Configures the toggle button array
 * @param array Pointer to the button array
 * @param amount Number of buttons in the array
 */
void DisplayWX::setToggle(ToggleButton *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_toggleConfigured)
    {
        ESP_LOGW(TAG, "Toggle already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid toggle button array configuration");
        return;
    }
    m_toggleConfigured = (amount > 0 && array != nullptr);
    arrayToggleBtn = array;
    qtdToggle = amount;
}
#endif

#if defined(DFK_TOUCHAREA)

/**
 * @brief Configures the touch area array
 * @param array Pointer to the touch area array
 * @param amount Number of areas in the array
 */
void DisplayWX::setTouchArea(TouchArea *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_touchAreaConfigured)
    {
        ESP_LOGW(TAG, "TouchArea already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid touch area array configuration");
        return;
    }
    m_touchAreaConfigured = (amount > 0 && array != nullptr);
    arrayTouchArea = array;
    qtdTouchArea = amount;
}
#endif

#ifdef DFK_VANALOG

/**
 * @brief Configures the analog viewer array
 * @param array Pointer to the viewer array
 * @param amount Number of viewers in the array
 */
void DisplayWX::setVAnalog(VAnalog *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_vAnalogConfigured)
    {
        ESP_LOGW(TAG, "VAnalog already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid analog viewer array configuration");
        return;
    }
    m_vAnalogConfigured = (amount > 0 && array != nullptr);
    arrayVAnalog = array;
    qtdVAnalog = amount;
}
#endif

#ifdef DFK_VBAR

/**
 * @brief Configures the vertical bar array
 * @param array Pointer to the bar array
 * @param amount Number of bars in the array
 */
void DisplayWX::setVBar(VBar *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_vBarConfigured)
    {
        ESP_LOGW(TAG, "VBar already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid vertical bar array configuration");
        return;
    }
    m_vBarConfigured = (amount > 0 && array != nullptr);
    arrayVBar = array;
    qtdVBar = amount;
}
#endif

#ifdef DFK_IMAGE

/**
 * @brief Configures the image array
 * @param array Pointer to the image array
 * @param amount Number of images in the array
 */
void DisplayWX::setImage(Image *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_imageConfigured)
    {
        ESP_LOGW(TAG, "Image already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid image array configuration");
        return;
    }
    m_imageConfigured = (amount > 0 && array != nullptr);
    arrayImage = array;
    qtdImage = amount;
    ESP_LOGD(TAG, "Configuring image: %i", amount);
}
#endif

#ifdef DFK_CAMERA_MIPI

void DisplayWX::setCameraMipi(CameraMipi *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_cameraMipiConfigured)
    {
        ESP_LOGW(TAG, "CameraMipi already configured");
        return;
    }
    // Robust input validation
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid camera mipi array configuration");
        return;
    }
    m_cameraMipiConfigured = (amount > 0 && array != nullptr);
    arrayCameraMipi = array;
    qtdCameraMipi = amount;
}

#endif

#ifdef DFK_SD

namespace {

bool managedCard(fs::FS *filesystem)
{
    return filesystem == &SD;
}

bool lockMountedCard(displaywx::storage::SdGuard &guard)
{
    if (!guard.ownsLock())
    {
        ESP_LOGE("DisplayWX", "SD lock timeout");
        return false;
    }
    if (!displaywx::storage::SdSession::shared().isMounted())
    {
        ESP_LOGE("DisplayWX", "SD not configured");
        return false;
    }
    return true;
}

} // namespace

void DisplayWX::syncSdFlag()
{
    displaywx::storage::SdSession &session = displaywx::storage::SdSession::shared();
    if (session.owner() == this)
    {
        sdcardOK = session.isMounted();
        return;
    }
    if (!session.isMounted())
    {
        sdcardOK = false;
    }
}

bool DisplayWX::startSD(const SDConfig &config)
{
    displaywx::storage::SdGuard guard;
    if (!guard.ownsLock())
    {
        ESP_LOGE(TAG, "startSD lock timeout");
        return false;
    }
    if (!m_ownsInstance || m_ending.load()) return false;
    displaywx::storage::SdSession &session = displaywx::storage::SdSession::shared();
    const bool mounted = session.mount(config, this);
    syncSdFlag();
    if (mounted)
    {
        fs::File root = session.filesystem()->open("/", FILE_READ);
        if (!root || !root.isDirectory())
        {
            Serial.println("SD: falha ao abrir a raiz para listagem");
            root.close();
            return mounted;
        }

        Serial.println("SD: conteudo da raiz /");
        fs::File file = root.openNextFile();
        while (file)
        {
            if (file.isDirectory())
            {
                Serial.printf("[PASTA] %s\n", file.name());
            }
            else
            {
                Serial.printf("[ARQUIVO] %s - %zu bytes\n", file.name(), file.size());
            }
            file.close();
            file = root.openNextFile();
        }
        root.close();
    }
    return mounted;
}

bool DisplayWX::startSD(uint8_t pinCS, SPIClass *spiShared)
{
    return startSD(pinCS, spiShared, 0);
}

bool DisplayWX::startSD(uint8_t pinCS, SPIClass *spiShared, int hz)
{
    return startSDSafe(pinCS, spiShared, hz);
}

bool DisplayWX::startSDSafe(uint8_t pinCS, SPIClass *spiShared, int hz)
{
    if (hz < 0)
    {
        ESP_LOGE(TAG, "SD frequency rejected: %d Hz", hz);
        return false;
    }
    if (pinCS > 63 || !digitalPinCanOutput(pinCS))
    {
        ESP_LOGE(TAG, "Invalid CS pin: %u", pinCS);
        return false;
    }

    SDConfig config;
    config.cs = static_cast<int8_t>(pinCS);
    config.sck = -1;
    config.miso = -1;
    config.mosi = -1;
    config.spi = spiShared;
    config.initializeSPI = false;
    config.frequencyHz = (hz == 0) ? displaywx::storage::kSdDefaultFrequencyHz : static_cast<uint32_t>(hz);
    return startSD(config);
}

bool DisplayWX::isSDReady() const
{
    displaywx::storage::SdGuard guard;
    if (!guard.ownsLock())
    {
        return false;
    }
    return displaywx::storage::SdSession::shared().isMounted();
}

bool DisplayWX::endSdWaiting(uint32_t timeoutMs)
{
    displaywx::storage::SdGuard guard(timeoutMs);
    if (!guard.ownsLock())
    {
        ESP_LOGE(TAG, "endSD lock timeout; session unchanged");
        return false;
    }
    displaywx::storage::SdSession &session = displaywx::storage::SdSession::shared();
    if (session.isMounted() && session.owner() != this)
    {
        ESP_LOGE(TAG, "This DisplayWX does not own the SD session");
        return false;
    }
    const bool ended = session.unmount(this);
    if (ended)
    {
        sdcardOK = false;
    }
    return ended;
}

bool DisplayWX::endSD()
{
    return endSdWaiting(displaywx::storage::kSdLockTimeoutMs);
}

fs::FS *DisplayWX::getSD()
{
    displaywx::storage::SdGuard guard;
    if (!guard.ownsLock())
    {
        return nullptr;
    }
    return displaywx::storage::SdSession::shared().filesystem();
}

bool DisplayWX::readSDFile(const char *path, String &out, size_t maxBytes)
{
    out = "";
    displaywx::storage::SdGuard guard;
    if (!lockMountedCard(guard))
    {
        return false;
    }
    return displaywx::storage::readText(*displaywx::storage::SdSession::shared().filesystem(), path, out, maxBytes);
}

bool DisplayWX::readSDFile(const char *path, uint8_t *buffer, size_t capacity, size_t &bytesRead, size_t offset)
{
    bytesRead = 0;
    displaywx::storage::SdGuard guard;
    if (!lockMountedCard(guard))
    {
        return false;
    }
    return displaywx::storage::readBinary(*displaywx::storage::SdSession::shared().filesystem(), path, buffer, capacity, bytesRead, offset);
}

bool DisplayWX::writeSDFile(const char *path, const char *text)
{
    if (text == nullptr)
    {
        ESP_LOGE(TAG, "writeSDFile null text");
        return false;
    }
    return writeSDFile(path, reinterpret_cast<const uint8_t *>(text), strlen(text));
}

bool DisplayWX::writeSDFile(const char *path, const uint8_t *data, size_t length)
{
    displaywx::storage::SdGuard guard;
    if (!lockMountedCard(guard))
    {
        return false;
    }
    return displaywx::storage::writeBytes(*displaywx::storage::SdSession::shared().filesystem(), path, data, length, false);
}

bool DisplayWX::appendSDFile(const char *path, const char *text)
{
    if (text == nullptr)
    {
        ESP_LOGE(TAG, "appendSDFile null text");
        return false;
    }
    return appendSDFile(path, reinterpret_cast<const uint8_t *>(text), strlen(text));
}

bool DisplayWX::appendSDFile(const char *path, const uint8_t *data, size_t length)
{
    displaywx::storage::SdGuard guard;
    if (!lockMountedCard(guard))
    {
        return false;
    }
    return displaywx::storage::writeBytes(*displaywx::storage::SdSession::shared().filesystem(), path, data, length, true);
}

bool DisplayWX::existsSDFile(const char *path)
{
    displaywx::storage::SdGuard guard;
    if (!lockMountedCard(guard))
    {
        return false;
    }
    return displaywx::storage::existsRegularFile(*displaywx::storage::SdSession::shared().filesystem(), path);
}

bool DisplayWX::createSDDir(const char *path)
{
    displaywx::storage::SdGuard guard;
    if (!lockMountedCard(guard))
    {
        return false;
    }
    return displaywx::storage::createOneDirectory(*displaywx::storage::SdSession::shared().filesystem(), path);
}

void DisplayWX::listFiles(fs::FS *fs, const char *dirname, uint8_t levels)
{
    if (managedCard(fs))
    {
        displaywx::storage::SdGuard guard;
        if (!lockMountedCard(guard))
        {
            return;
        }
        displaywx::storage::legacyList(fs, dirname, levels);
        return;
    }
    displaywx::storage::legacyList(fs, dirname, levels);
}

void DisplayWX::createDir(fs::FS *fs, const char *path)
{
    if (managedCard(fs))
    {
        displaywx::storage::SdGuard guard;
        if (!lockMountedCard(guard))
        {
            return;
        }
        displaywx::storage::legacyCreateDir(fs, path);
        return;
    }
    displaywx::storage::legacyCreateDir(fs, path);
}

void DisplayWX::readFile(fs::FS *fs, const char *path)
{
    if (managedCard(fs))
    {
        displaywx::storage::SdGuard guard;
        if (!lockMountedCard(guard))
        {
            return;
        }
        displaywx::storage::legacyReadToSerial(fs, path);
        return;
    }
    displaywx::storage::legacyReadToSerial(fs, path);
}

void DisplayWX::appendFile(fs::FS *fs, const char *path, const char *message)
{
    if (managedCard(fs))
    {
        displaywx::storage::SdGuard guard;
        if (!lockMountedCard(guard))
        {
            return;
        }
        displaywx::storage::legacyAppendLine(fs, path, message);
        return;
    }
    displaywx::storage::legacyAppendLine(fs, path, message);
}

void DisplayWX::writeFile(fs::FS *fs, const char *path, const char *message)
{
    if (managedCard(fs))
    {
        displaywx::storage::SdGuard guard;
        if (!lockMountedCard(guard))
        {
            return;
        }
        displaywx::storage::legacyWriteText(fs, path, message);
        return;
    }
    displaywx::storage::legacyWriteText(fs, path, message);
}

bool DisplayWX::appendLog(fs::FS *fs, const char *path, const logMessage_t *lines, uint8_t amount, bool createNewFile)
{
    if (managedCard(fs)) {
        displaywx::storage::SdGuard guard;
        if (!lockMountedCard(guard)) return false;
        return appendLogUnlocked(fs, path, lines, amount, createNewFile) == amount;
    }
    return appendLogUnlocked(fs, path, lines, amount, createNewFile) == amount;
}

uint8_t DisplayWX::appendLogUnlocked(fs::FS *fs, const char *path, const logMessage_t *lines, uint8_t amount, bool createNewFile)
{
    if (fs == nullptr || path == nullptr || lines == nullptr)
    {
        ESP_LOGE(TAG, "appendLog invalid arguments");
        return 0;
    }
    if (amount == 0)
    {
        return 0;
    }

    fs::File file = fs->open(path, FILE_APPEND);
    if (!file)
    {
        ESP_LOGE(TAG, "appendLog failed to open %s", path);
        return 0;
    }
    if (file.isDirectory())
    {
        ESP_LOGE(TAG, "appendLog path is a directory: %s", path);
        file.close();
        return 0;
    }

    if (file.size() > LOG_MAX_SIZE)
    {
        ESP_LOGE(TAG, "Log too large");
        file.close();
        if (!createNewFile)
        {
            return 0;
        }
        if (generateNameFile() == nullptr)
        {
            ESP_LOGE(TAG, "Failed to rotate log file name");
            return 0;
        }
        const char header[] = "Start Log";
        if (!displaywx::storage::writeBytes(*fs, m_nameLogFile, reinterpret_cast<const uint8_t *>(header), strlen(header), false))
        {
            return 0;
        }
        file = fs->open(m_nameLogFile, FILE_APPEND);
        if (!file)
        {
            ESP_LOGE(TAG, "appendLog failed to open rotated file");
            return 0;
        }
    }

    uint8_t success = 0;
    for (uint8_t i = 0; i < amount; ++i) {
        const size_t length = strnlen(lines[i].line, sizeof(lines[i].line));
        if (length == sizeof(lines[i].line) ||
            file.write(reinterpret_cast<const uint8_t*>(lines[i].line), length) != length ||
            file.write(reinterpret_cast<const uint8_t*>("\r\n"), 2) != 2) break;
        ++success;
    }
    file.flush();
    if (file.getWriteError()) success = 0;
    file.close();
    return success;
}

#endif

/**
 * @brief Generates a random hexadecimal character
 * @return Random hexadecimal character
 */
char DisplayWX::randomHexChar()
{
    const char hexDigits[] = "0123456789abcdef";
    int indice = random(0, 16);
    return hexDigits[indice];
}

/**
 * @brief Adds a message to the log queue
 * @param data Message to be added
 */
void DisplayWX::addLog(const char *data)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load() || !data) return;
    logMessage_t message = {};
    const size_t length = strnlen(data, sizeof(message.line));
    if (length >= sizeof(message.line) || !xFilaLog) { ++m_droppedLogs; return; }
    memcpy(message.line, data, length + 1);
    message.line_length = static_cast<uint8_t>(length + 1);
    if (xQueueSend(xFilaLog, &message, 0) != pdPASS) ++m_droppedLogs;
}

#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
CameraController &DisplayWX::getCamera()
{
    return m_camera;
}

void DisplayWX::setRotationCamera(uint8_t rotation, bool mirrorX, bool mirrorY)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (rotation > 3)
    {
        ESP_LOGE(TAG, "Camera rotation must be 0..3");
        return;
    }
    m_cameraRotation = rotation;
    m_cameraMirrorX = mirrorX;
    m_cameraMirrorY = mirrorY;
}

bool DisplayWX::startCamera(int sccbPort, int8_t sclPin, int8_t sdaPin, uint32_t i2cFreq, int8_t resetPin, int8_t pwdnPin, uint16_t sensorWidth, uint16_t sensorHeight)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load() || m_hndTaskCamera) return false;
    return m_camera.begin(sccbPort, sclPin, sdaPin, i2cFreq, resetPin, pwdnPin, sensorWidth, sensorHeight);
}

bool DisplayWX::isCameraReady() const
{
    WidgetStateGuard state;
    return m_camera.isReady();
}

void DisplayWX::setCameraPreviewFps(uint8_t fps)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (fps < 5 || fps > 24)
    {
        ESP_LOGW(TAG, "camera preview fps %u clamped to 5..24", (unsigned)fps);
    }
    if (fps < 5)
    {
        fps = 5;
    }
    if (fps > 24)
    {
        fps = 24;
    }
    m_cameraPreviewFps = fps;
}

uint8_t DisplayWX::cameraPreviewFps() const
{
    WidgetStateGuard state;
    return m_cameraPreviewFps;
}
#endif

/**
 * @brief Constructor of the DisplayWX class
 */
DisplayWX::DisplayWX()
    : m_hndTaskEventoTouch(nullptr), m_configs(), m_intervalMs(0), m_xAutoClick(0), m_yAutoClick(0), m_debugTouch(false), m_x0(0), m_y0(0), m_x1(0), m_y1(0), m_invertXAxis(false), m_invertYAxis(false), m_swapAxis(false), m_widthScreen(0), m_heightScreen(0), m_rotationScreen(0), m_timeoutWTD(0), m_enableWTD(false), m_watchdogInitialized(false), m_loopSemaphore(nullptr), m_transactionSemaphore(nullptr), m_lastTouchState(TouchEventType::NONE), m_lastTouchSwipeDirection(TouchSwipeDirection::NONE)
{
    // Set instance pointer (must be done first)
    portENTER_CRITICAL(&s_instanceMux);
    if (DisplayWX::instance == nullptr) {
        DisplayWX::instance = this;
        m_ownsInstance = true;
    }
    portEXIT_CRITICAL(&s_instanceMux);
    if (!m_ownsInstance) {
        ESP_LOGE(TAG, "Only one live DisplayWX instance is supported");
        return;
    }
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    m_cameraRotation = 0;
    m_cameraMirrorX = false;
    m_cameraMirrorY = false;
#if defined(CONFIG_IDF_TARGET_ESP32P4)
    m_cameraDsiDisplay = nullptr;
#endif
    m_cameraPreviewFb = nullptr;
    m_cameraPreviewFbBytes = 0;
#endif

    pressPoint.x = 0;
    pressPoint.y = 0;
    releasePoint.x = 0;
    releasePoint.y = 0;

#ifdef ENABLE_ON_RELEASE
    // Initialize touch tracking
    m_touchedWidgetsCount = 0;
    m_trackingTouch = false;
    for (uint8_t i = 0; i < 5; i++)
    {
        m_touchedWidgets[i] = nullptr;
    }
#endif

// Initialize fonts (static members)
#if defined(USING_GRAPHIC_LIB)
    WidgetBase::fontBold = const_cast<GFXfont *>(&RobotoBold5pt7b);
    WidgetBase::fontNormal = const_cast<GFXfont *>(&RobotoBold5pt7b);
#endif

    // Create critical resources with exception safety
    if (!createSemaphoreSafe())
    {
        ESP_LOGE(TAG, "Failed to create loop semaphore safely");
        // Continue anyway, but mark as failed
    }

    // Initialize all widget configuration flags to false
    initializeWidgetFlags();

    // Validate initialization
    if (!validateInitialization())
    {
        ESP_LOGE(TAG, "Constructor initialization failed");
    }

    ESP_LOGD(TAG, "DisplayWX constructor completed");
}

/**
 * @brief Initialize all widget configuration flags to false
 */
void DisplayWX::initializeWidgetFlags()
{
// Initialize widget configuration flags based on compile-time defines
#if defined(DFK_TOUCHAREA)
    m_touchAreaConfigured = false;
    arrayTouchArea = nullptr;
    qtdTouchArea = 0;
#endif

#ifdef DFK_CHECKBOX
    m_checkboxConfigured = false;
    arrayCheckbox = nullptr;
    qtdCheckbox = 0;
#endif

#ifdef DFK_CIRCLEBTN
    m_circleButtonConfigured = false;
    arrayCircleBtn = nullptr;
    qtdCircleBtn = 0;
#endif

#ifdef DFK_GAUGE
    m_gaugeConfigured = false;
    arrayGauge = nullptr;
    qtdGauge = 0;
#endif

#ifdef DFK_CIRCULARBAR
    m_circularBarConfigured = false;
    arrayCircularBar = nullptr;
    qtdCircularBar = 0;
#endif

#ifdef DFK_HSLIDER
    m_hSliderConfigured = false;
    arrayHSlider = nullptr;
    qtdHSlider = 0;
#endif

#ifdef DFK_LABEL
    m_labelConfigured = false;
    arrayLabel = nullptr;
    qtdLabel = 0;
#endif

#ifdef DFK_LED
    m_ledConfigured = false;
    arrayLed = nullptr;
    qtdLed = 0;
#endif

#ifdef DFK_LINECHART
    m_lineChartConfigured = false;
    arrayLineChart = nullptr;
    qtdLineChart = 0;
#endif

#ifdef DFK_RADIO
    m_radioGroupConfigured = false;
    arrayRadioGroup = nullptr;
    qtdRadioGroup = 0;
#endif

#ifdef DFK_RECTBTN
    m_rectButtonConfigured = false;
    arrayRectBtn = nullptr;
    qtdRectBtn = 0;
#endif

#ifdef DFK_TOGGLE
    m_toggleConfigured = false;
    arrayToggleBtn = nullptr;
    qtdToggle = 0;
#endif

#ifdef DFK_VBAR
    m_vBarConfigured = false;
    arrayVBar = nullptr;
    qtdVBar = 0;
#endif

#ifdef DFK_VANALOG
    m_vAnalogConfigured = false;
    arrayVAnalog = nullptr;
    qtdVAnalog = 0;
#endif

#ifdef DFK_TEXTBOX
    m_textboxConfigured = false;
    arrayTextBox = nullptr;
    qtdTextBox = 0;
#endif

#ifdef DFK_NUMBERBOX
    m_numberboxConfigured = false;
    arrayNumberbox = nullptr;
    qtdNumberBox = 0;
#endif

#ifdef DFK_IMAGE
    m_imageConfigured = false;
    arrayImage = nullptr;
    qtdImage = 0;
#endif

#ifdef DFK_TEXTBUTTON
    m_textButtonConfigured = false;
    arrayTextButton = nullptr;
    qtdTextButton = 0;
#endif

#ifdef DFK_SPINBOX
    m_spinboxConfigured = false;
    arraySpinbox = nullptr;
    qtdSpinbox = 0;
#endif

#ifdef DFK_THERMOMETER
    m_thermometerConfigured = false;
    arrayThermometer = nullptr;
    qtdThermometer = 0;
#endif

#ifdef DFK_EXTERNALINPUT
    m_inputExternalConfigured = false;
#endif

    ESP_LOGD(TAG, "Widget flags initialized");
}

/**
 * @brief Validate that the constructor completed successfully
 * @return true if initialization was successful, false otherwise
 */
bool DisplayWX::validateInitialization() const
{
    // Check critical resources
    if (!m_loopSemaphore)
    {
        ESP_LOGE(TAG, "Loop semaphore not initialized");
        return false;
    }

    // Check instance pointer
    if (DisplayWX::instance != this)
    {
        ESP_LOGE(TAG, "Instance pointer not set correctly");
        return false;
    }

    ESP_LOGD(TAG, "Initialization validation passed");
    return true;
}

static bool workerHasStopped(TaskHandle_t handle, bool acknowledged)
{
    if (!handle) return true;
    if (!acknowledged || eTaskGetState(handle) != eSuspended) return false;
    // A remote core can mark itself suspended just before switching stacks.
    // Do not recycle its static TCB/stack until it has actually switched out.
    for (BaseType_t core = 0; core < portNUM_PROCESSORS; ++core)
        if (xTaskGetCurrentTaskHandleForCore(core) == handle) return false;
    return true;
}

bool DisplayWX::waitForUiTaskToStop(uint32_t timeoutMs)
{
    m_stopTask.store(true);
    const TaskHandle_t caller = xTaskGetCurrentTaskHandle();
    if (caller == m_hndTaskEventoTouch) return false;
#if defined(DFK_LOGGING)
    if (caller == m_hndTaskLog) return false;
    if (m_hndTaskLog) xTaskNotifyGive(m_hndTaskLog);
#endif
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    if (caller == m_hndTaskCamera) return false;
#endif
    if (m_hndTaskEventoTouch) xTaskNotifyGive(m_hndTaskEventoTouch);
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    if (m_hndTaskCamera) xTaskNotifyGive(m_hndTaskCamera);
#endif
    const uint32_t started = millis();
    for (;;) {
        const bool uiDone = workerHasStopped(m_hndTaskEventoTouch, m_taskStopped.load());
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
        const bool cameraDone = workerHasStopped(m_hndTaskCamera, m_cameraTaskStopped.load());
#else
        const bool cameraDone = true;
#endif
#if defined(DFK_LOGGING)
        const bool logDone = workerHasStopped(m_hndTaskLog, m_logTaskStopped.load());
#else
        const bool logDone = true;
#endif
        if (uiDone && cameraDone && logDone && m_loopWaiters.load() == 0) break;
        if (timeoutMs != UINT32_MAX && millis() - started >= timeoutMs) return false;
        vTaskDelay(1);
    }
    const uint32_t elapsed = millis() - started;
    const TickType_t lockWait = timeoutMs == UINT32_MAX ? portMAX_DELAY :
        pdMS_TO_TICKS(elapsed >= timeoutMs ? 0 : timeoutMs - elapsed);
    WidgetStateGuard state(lockWait);
    if (!state) return false;
#if defined(DFK_LOGGING)
    if (m_hndTaskLog) { vTaskDelete(m_hndTaskLog); m_hndTaskLog = nullptr; }
#endif
    // Suspended workers no longer touch this object. Deletion completes before
    // reusing the static stacks/TCBs; workers never delete themselves.
    if (m_hndTaskEventoTouch) {
        vTaskDelete(m_hndTaskEventoTouch);
        m_hndTaskEventoTouch = nullptr;
    }
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    if (m_hndTaskCamera) {
        vTaskDelete(m_hndTaskCamera);
        m_hndTaskCamera = nullptr;
    }
#endif
    return true;
}

void DisplayWX::stopUiTaskAndDelete()
{
#if defined(HAS_TOUCH)
    {
        WidgetStateGuard state;
        if (touchExterno) touchExterno->disarmInterruptNotify();
    }
#endif
    if (m_watchdogInitialized.exchange(false)) esp_task_wdt_delete(nullptr);
    m_taskStopped.store(true);
    // The owner observes eSuspended and deletes this task. No more object access.
    for (;;) vTaskSuspend(nullptr);
}

void DisplayWX::cleanupFreeRTOSResources()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_hndTaskEventoTouch || m_loopWaiters.load()) return;
    ESP_LOGD(TAG, "Cleaning up FreeRTOS resources");

    m_autoClickActive = false;

    // Delete loop semaphore
    if (m_loopSemaphore != nullptr)
    {
        vSemaphoreDelete(m_loopSemaphore);
        m_loopSemaphore = nullptr;
        ESP_LOGD(TAG, "Loop semaphore deleted");
    }

    // Delete transaction semaphore
    if (m_transactionSemaphore != nullptr)
    {
        m_transactionSemaphore = nullptr; // Shared static widget mutex remains alive.
        ESP_LOGD(TAG, "Transaction semaphore deleted");
    }

    // Delete log queue
    if (xFilaLog != nullptr)
    {
        vQueueDelete(xFilaLog);
        xFilaLog = nullptr;
        ESP_LOGD(TAG, "Log queue deleted");
    }

    if (WidgetBase::xFilaCallback != nullptr)
    {
        vQueueDelete(WidgetBase::xFilaCallback);
        WidgetBase::xFilaCallback = nullptr;
        ESP_LOGD(TAG, "Callback queue deleted");
    }

    ESP_LOGD(TAG, "FreeRTOS resources cleanup completed");
}

/**
 * @brief Clean up dynamic memory allocations
 */
void DisplayWX::cleanupDynamicMemory()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_hndTaskEventoTouch || m_loopWaiters.load()) return;
    ESP_LOGD(TAG, "Cleaning up dynamic memory");

#ifdef DFK_SD
    m_logNameStorage[0] = '\0';
    m_nameLogFile = nullptr;
#endif

#ifdef DFK_EXTERNALINPUT
    // Clean up external keyboard (owned by this class)
    if (externalKeyboard != nullptr)
    {
        delete externalKeyboard;
        externalKeyboard = nullptr;
        ESP_LOGD(TAG, "External keyboard memory freed");
    }
#endif

    ESP_LOGD(TAG, "Dynamic memory cleanup completed");
}

/**
 * @brief Clean up widget resources
 */
void DisplayWX::cleanupWidgets()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_hndTaskEventoTouch || m_loopWaiters.load()) return;
    ESP_LOGD(TAG, "Cleaning up widget resources");

// Clean up smart pointers (automatic cleanup)
#if defined(HAS_TOUCH)
    if (touchExterno)
    {
        touchExterno.reset();
        ESP_LOGD(TAG, "Touch screen smart pointer reset");
    }
#endif

#ifdef DFK_TEXTBOX
    if (keyboard)
    {
        keyboard.reset();
        ESP_LOGD(TAG, "Keyboard smart pointer reset");
    }
#endif

#ifdef DFK_NUMBERBOX
    if (numpad)
    {
        numpad.reset();
        ESP_LOGD(TAG, "Numpad smart pointer reset");
    }
#endif

    // Reset all widget arrays and flags
    initializeWidgetFlags();

    ESP_LOGD(TAG, "Widget resources cleanup completed");
}

/**
 * @brief Validate that cleanup was successful
 * @return true if cleanup was successful, false otherwise
 */
bool DisplayWX::validateCleanup() const
{
    ESP_LOGD(TAG, "Validating cleanup");

    // Check FreeRTOS resources
    if (m_autoClickActive)
    {
        ESP_LOGE(TAG, "Timer not properly cleaned up");
        return false;
    }

    if (m_loopSemaphore != nullptr)
    {
        ESP_LOGE(TAG, "Loop semaphore not properly cleaned up");
        return false;
    }

    if (xFilaLog != nullptr)
    {
        ESP_LOGE(TAG, "Log queue not properly cleaned up");
        return false;
    }

// Check dynamic memory
#ifdef DFK_SD
    if (m_nameLogFile != nullptr)
    {
        ESP_LOGE(TAG, "Log filename not properly cleaned up");
        return false;
    }
#endif

#ifdef DFK_EXTERNALINPUT
    if (externalKeyboard != nullptr)
    {
        ESP_LOGE(TAG, "External keyboard not properly cleaned up");
        return false;
    }
#endif

// Check smart pointers
#if defined(HAS_TOUCH)
    if (touchExterno)
    {
        ESP_LOGE(TAG, "Touch screen smart pointer not properly cleaned up");
        return false;
    }
#endif

#ifdef DFK_TEXTBOX
    if (keyboard)
    {
        ESP_LOGE(TAG, "Keyboard smart pointer not properly cleaned up");
        return false;
    }
#endif

#ifdef DFK_NUMBERBOX
    if (numpad)
    {
        ESP_LOGE(TAG, "Numpad smart pointer not properly cleaned up");
        return false;
    }
#endif

    // Check StringPool allocations
    uint32_t activeAllocations, totalAllocations, totalDeallocations;
    stringPool.getStats(activeAllocations, totalAllocations, totalDeallocations);

    if (activeAllocations > 0)
    {
        ESP_LOGE(TAG, "StringPool has %u active allocations not cleaned up", activeAllocations);
        return false;
    }

    ESP_LOGD(TAG, "Cleanup validation passed");
    return true;
}

/**
 * @brief Manual cleanup function for external use
 */
void DisplayWX::cleanup()
{
    if (!end()) ESP_LOGW(TAG, "Cleanup pending: stop callers and retry end() before destroying DisplayWX");
}

bool DisplayWX::end(uint32_t timeoutMs)
{
    LifecycleGuard lifecycle(m_lifecycleBusy);
    if (!lifecycle) return false;
    if (!m_ownsInstance) return false;
    bool expected = false;
    if (!m_ending.compare_exchange_strong(expected, true)) return false;
    const uint32_t shutdownStarted = millis();
    const auto remaining = [&]() -> uint32_t {
        if (timeoutMs == UINT32_MAX) return UINT32_MAX;
        const uint32_t elapsed = millis() - shutdownStarted;
        return elapsed >= timeoutMs ? 0 : timeoutMs - elapsed;
    };
    if (!waitForUiTaskToStop(remaining())) {
        m_ending.store(false);
        return false;
    }
    {
        const uint32_t left = remaining();
        WidgetStateGuard state(left == UINT32_MAX ? portMAX_DELAY : pdMS_TO_TICKS(left));
        if (!state) { m_ending.store(false); return false; }
#if defined(HAS_CAMERA_MIPI) || defined(TOUCH_GSL3680)
        struct ShutdownBusGuard {
            bool held;
            explicit ShutdownBusGuard(uint32_t timeout) : held(TouchI2c.lock(timeout)) {}
            ~ShutdownBusGuard() { if (held) TouchI2c.unlock(); }
        } bus(remaining());
        if (!bus.held) { m_ending.store(false); return false; }
#endif
#ifdef DFK_SD
        if (!endSdWaiting(remaining())) {
            m_ending.store(false);
            return false;
        }
#endif
        m_autoClickActive = false;
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
        m_camera.end();
        releaseCameraFrameCopy();
        m_pendingCameraConfig = nullptr;
        heap_caps_free(m_cameraPreviewFb);
        m_cameraPreviewFb = nullptr;
        m_cameraPreviewFbBytes = 0;
        m_cameraRoi.reset();
        m_cameraRoiActive = false;
#endif
        m_droppedLogs.fetch_add(logIndex + (xFilaLog ? uxQueueMessagesWaiting(xFilaLog) : 0));
        logIndex = 0;
        cleanupFreeRTOSResources();
        cleanupDynamicMemory();
        cleanupWidgets();
        cleanupStringPool();
#if defined(HAS_CAMERA_MIPI) || defined(TOUCH_GSL3680)
        if (!TouchI2c.end()) { m_ending.store(false); return false; }
#endif
        WidgetBase::usingKeyboard = false;
        WidgetBase::loadScreen.store(nullptr);
        logIndex = 0;
        logFileCount = 1;
        m_ended = true;
    }
    m_ending.store(false);
    return true;
}

/**
 * @brief Blocks the main loop task
 */
void DisplayWX::blockLoopTask()
{
    SemaphoreHandle_t semaphore = nullptr;
    {
        WidgetStateGuard state;
        if (!m_ownsInstance || m_ending.load() || m_ended.load() ||
            !m_loopSemaphore || WidgetBase::usingKeyboard) return;
        semaphore = m_loopSemaphore;
        m_loopWaiters.fetch_add(1);
    }
    while (!m_stopTask.load()) {
        if (xSemaphoreTake(semaphore, pdMS_TO_TICKS(30)) == pdTRUE) break;
    }
    m_loopWaiters.fetch_sub(1); // Last object access: end() can now release it.
}

/**
 * @brief Unblocks the main loop task
 */
void DisplayWX::freeLoopTask()
{
    WidgetStateGuard state;
    if (m_ownsInstance && !m_ending.load() && m_loopSemaphore && !WidgetBase::usingKeyboard)
        xSemaphoreGive(m_loopSemaphore);
}

void DisplayWX::startKeyboards()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (!m_ownsInstance || !startKeyboardsSafe()) ESP_LOGE(TAG, "Keyboard initialization failed");
}

/**
 * @brief Destructor of the DisplayWX class
 */
DisplayWX::~DisplayWX()
{
    if (!m_ownsInstance) return;
    // Returning from a destructor cannot preserve the object's lifetime.
    // Destruction from the object's own worker/callback is a programming error.
    if (!end(UINT32_MAX)) {
        ESP_LOGE(TAG, "DisplayWX must be destroyed by its owner after end(), never from its callback");
        abort();
    }
    portENTER_CRITICAL(&s_instanceMux);
    if (DisplayWX::instance == this) DisplayWX::instance = nullptr;
    portEXIT_CRITICAL(&s_instanceMux);
}

/**
 * @brief Sets up the display
 */
void DisplayWX::setup()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (!createSemaphoreSafe()) return;
    bool newLogQueue = false;
#if defined(DFK_LOGGING)
    newLogQueue = xFilaLog == nullptr;
    if (newLogQueue) xFilaLog = xQueueCreate(LOG_LENGTH, sizeof(logMessage_t));
    if (!xFilaLog) return;
#endif
    if (!WidgetBase::xFilaCallback) WidgetBase::xFilaCallback = xQueueCreate(16, sizeof(functionCB_t));
    if (!WidgetBase::xFilaCallback) {
        if (newLogQueue) { vQueueDelete(xFilaLog); xFilaLog = nullptr; }
        return;
    }
    m_ended = false;
}

/**
 * @brief Starts a drawing transaction
 */
bool DisplayWX::startCustomDraw(uint32_t timeoutMs)
{
    if (!m_ownsInstance) return false;
    const TickType_t wait = timeoutMs == UINT32_MAX ? portMAX_DELAY : pdMS_TO_TICKS(timeoutMs);
    SemaphoreHandle_t mutex = dwx_widget_mutex(); // Static lifetime; shutdown cannot invalidate it.
    if (xSemaphoreTakeRecursive(mutex, wait) != pdTRUE) return false;
    if (m_ending.load() || m_ended.load()) {
        xSemaphoreGiveRecursive(mutex);
        return false;
    }
    return true;
}

/**
 * @brief Finishes a drawing transaction
 */
void DisplayWX::finishCustomDraw()
{
    SemaphoreHandle_t mutex = dwx_widget_mutex();
    if (m_ownsInstance && xSemaphoreGetMutexHolder(mutex) == xTaskGetCurrentTaskHandle())
        xSemaphoreGiveRecursive(mutex);
}

#if defined(USING_GRAPHIC_LIB)
/**
 * @brief Sets the normal font for widgets
 * @param _font Pointer to the font
 */
void DisplayWX::setFontNormal(const GFXfont *_font)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    WidgetBase::fontNormal = _font;
}

/**
 * @brief Sets the bold font for widgets
 * @param _font Pointer to the font
 */
void DisplayWX::setFontBold(const GFXfont *_font)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    WidgetBase::fontBold = _font;
}
#endif

#if defined(HAS_TOUCH) && defined(DISP_DEFAULT)

/**
 * @brief Initializes the touch system
 * @param w Screen width
 * @param h Screen height
 * @param _rotation Screen rotation
 * @param _sharedSPI Pointer to the shared SPI interface
 */
void DisplayWX::startTouch(uint16_t w, uint16_t h, uint8_t _rotation, SPIClass *_sharedSPI = nullptr)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    ESP_LOGE(TAG, "startTouch not implemented.");
    /*touchExterno = new (std::nothrow) TouchScreen();

    if (touchExterno)
    {
        touchExterno->setDimension(w, h, _rotation);
    }*/
}

void DisplayWX::setTouchCorners(int x0, int x1, int y0, int y1)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_x0 = x0;
    m_x1 = x1;
    m_y0 = y0;
    m_y1 = y1;

    // Serial.print("X0: "); Serial.print(m_x0); Serial.print(" X1: "); Serial.println(m_x1);
    // Serial.print("Y0: "); Serial.print(m_y0); Serial.print(" Y1: "); Serial.println(m_y1);
}

void DisplayWX::setInvertAxis(bool invertX, bool invertY)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_invertXAxis = invertX;
    m_invertYAxis = invertY;
}

void DisplayWX::setSwapAxis(bool swap)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_swapAxis = swap;
}

#if defined(DFK_TOUCH_XPT2046)
void DisplayWX::startTouchXPT2046(uint16_t w, uint16_t h, uint8_t _rotation, int8_t pinCS, SPIClass *_sharedSPI, Arduino_GFX *_objTFT, int touchFrequency, int displayFrequency, int displayPinCS)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    // Robust input validation
    if (!validateDimensions(w, h))
    {
        ESP_LOGE(TAG, "Invalid touch screen dimensions: %dx%d", w, h);
        return;
    }

    if (!validatePinNumber(pinCS))
    {
        ESP_LOGE(TAG, "Invalid CS pin: %d", pinCS);
        return;
    }

    if (!validateFrequency(touchFrequency))
    {
        ESP_LOGE(TAG, "Invalid touch frequency: %d Hz", touchFrequency);
        return;
    }

    /*if (!validateFrequency(displayFrequency)) {
        ESP_LOGE(TAG, "Invalid display frequency: %d Hz", displayFrequency);
        return;
    }*/

    if (!_sharedSPI)
    {
        ESP_LOGE(TAG, "SPI interface not provided");
        return;
    }

    if (!_objTFT)
    {
        ESP_LOGE(TAG, "TFT object not provided");
        return;
    }

    m_widthScreen = w;
    m_rotationScreen = _rotation;
    m_heightScreen = h;
    if (!touchExterno) touchExterno.reset(new (std::nothrow) TouchScreen());
    if (!touchExterno) { ESP_LOGE(TAG, "Failed to allocate memory for TouchScreen"); return; }
    touchExterno->setTouchCorners(m_x0, m_x1, m_y0, m_y1);
    touchExterno->setInvertAxis(m_invertXAxis, m_invertYAxis);
    touchExterno->setSwapAxis(m_swapAxis);
    touchExterno->startAsXPT2046(w, h, _rotation, -1, -1, -1, pinCS, _sharedSPI, _objTFT, touchFrequency, displayFrequency, displayPinCS);
    if (m_hndTaskEventoTouch) touchExterno->armInterruptNotify(m_hndTaskEventoTouch);
}
void DisplayWX::startTouchXPT2046(uint16_t w, uint16_t h, uint8_t _rotation, int8_t pinSclk, int8_t pinMosi, int8_t pinMiso, int8_t pinCS, Arduino_GFX *_objTFT, int touchFrequency, int displayFrequency, int displayPinCS)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_widthScreen = w;
    m_rotationScreen = _rotation;
    m_heightScreen = h;
    if (!touchExterno) touchExterno.reset(new (std::nothrow) TouchScreen());
    if (!touchExterno) { ESP_LOGE(TAG, "Failed to allocate memory for TouchScreen"); return; }
    touchExterno->setTouchCorners(m_x0, m_x1, m_y0, m_y1);
    touchExterno->setInvertAxis(m_invertXAxis, m_invertYAxis);
    touchExterno->setSwapAxis(m_swapAxis);
    touchExterno->startAsXPT2046(w, h, _rotation, pinSclk, pinMosi, pinMiso, pinCS, nullptr, _objTFT, touchFrequency, displayFrequency, displayPinCS);
    if (m_hndTaskEventoTouch) touchExterno->armInterruptNotify(m_hndTaskEventoTouch);
}
#elif defined(TOUCH_FT6236U)
void DisplayWX::startTouchFT6236U(uint16_t w, uint16_t h, uint8_t _rotation, int8_t pinSDA, int8_t pinSCL, uint8_t pinINT, int8_t pinRST)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_widthScreen = w;
    m_rotationScreen = _rotation;
    m_heightScreen = h;
    if (!touchExterno) touchExterno.reset(new (std::nothrow) TouchScreen());
    if (!touchExterno) { ESP_LOGE(TAG, "Failed to allocate memory for TouchScreen"); return; }
    touchExterno->setTouchCorners(m_x0, m_x1, m_y0, m_y1);
    touchExterno->setInvertAxis(m_invertXAxis, m_invertYAxis);
    touchExterno->setSwapAxis(m_swapAxis);
    touchExterno->startAsFT6236U(w, h, _rotation, pinSDA, pinSCL, pinINT, pinRST);
    if (m_hndTaskEventoTouch) touchExterno->armInterruptNotify(m_hndTaskEventoTouch);
}
#elif defined(TOUCH_FT6336)
void DisplayWX::startTouchFT6336(uint16_t w, uint16_t h, uint8_t _rotation, int8_t pinSDA, int8_t pinSCL, int8_t pinINT, int8_t pinRST)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_widthScreen = w;
    m_rotationScreen = _rotation;
    m_heightScreen = h;
    if (!touchExterno) touchExterno.reset(new (std::nothrow) TouchScreen());
    if (!touchExterno) { ESP_LOGE(TAG, "Failed to allocate memory for TouchScreen"); return; }
    touchExterno->setTouchCorners(m_x0, m_x1, m_y0, m_y1);
    touchExterno->setInvertAxis(m_invertXAxis, m_invertYAxis);
    touchExterno->setSwapAxis(m_swapAxis);
    touchExterno->startAsFT6336(w, h, _rotation, pinSDA, pinSCL, pinINT, pinRST);
    if (m_hndTaskEventoTouch) touchExterno->armInterruptNotify(m_hndTaskEventoTouch);
}
#elif defined(TOUCH_CST816)
void DisplayWX::startTouchCST816(uint16_t w, uint16_t h, uint8_t _rotation, int8_t pinSDA, int8_t pinSCL, int8_t pinINT, int8_t pinRST)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_widthScreen = w;
    m_rotationScreen = _rotation;
    m_heightScreen = h;
    if (!touchExterno) touchExterno.reset(new (std::nothrow) TouchScreen());
    if (!touchExterno) { ESP_LOGE(TAG, "Failed to allocate memory for TouchScreen"); return; }
    touchExterno->setTouchCorners(m_x0, m_x1, m_y0, m_y1);
    touchExterno->setInvertAxis(m_invertXAxis, m_invertYAxis);
    touchExterno->setSwapAxis(m_swapAxis);
    touchExterno->startAsCST816(w, h, _rotation, pinSDA, pinSCL, pinINT, pinRST);
    if (m_hndTaskEventoTouch) touchExterno->armInterruptNotify(m_hndTaskEventoTouch);
}
#elif defined(TOUCH_GT911)
void DisplayWX::startTouchGT911(uint16_t w, uint16_t h, uint8_t _rotation, int8_t pinSDA, int8_t pinSCL, int8_t pinINT, int8_t pinRST)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_widthScreen = w;
    m_rotationScreen = _rotation;
    m_heightScreen = h;
    if (!touchExterno) touchExterno.reset(new (std::nothrow) TouchScreen());
    if (!touchExterno) { ESP_LOGE(TAG, "Failed to allocate memory for TouchScreen"); return; }
    touchExterno->setTouchCorners(m_x0, m_x1, m_y0, m_y1);
    touchExterno->setInvertAxis(m_invertXAxis, m_invertYAxis);
    touchExterno->setSwapAxis(m_swapAxis);
    touchExterno->startAsGT911(w, h, _rotation, pinSDA, pinSCL, pinINT, pinRST);
    if (m_hndTaskEventoTouch) touchExterno->armInterruptNotify(m_hndTaskEventoTouch);
}
bool DisplayWX::startTouchGT911AfterReset(uint16_t w, uint16_t h, uint8_t _rotation, int8_t pinINT, uint8_t address, TwoWire *wire)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return false;
    m_widthScreen = w;
    m_rotationScreen = _rotation;
    m_heightScreen = h;
    if (!touchExterno) touchExterno.reset(new (std::nothrow) TouchScreen());
    if (!touchExterno) { ESP_LOGE(TAG, "Failed to allocate memory for TouchScreen"); return false; }
    touchExterno->setTouchCorners(m_x0, m_x1, m_y0, m_y1);
    touchExterno->setInvertAxis(m_invertXAxis, m_invertYAxis);
    touchExterno->setSwapAxis(m_swapAxis);
    if (!touchExterno->startAsGT911AfterReset(w, h, _rotation, pinINT, address, wire)) return false;
    if (m_hndTaskEventoTouch) touchExterno->armInterruptNotify(m_hndTaskEventoTouch);
    return true;
}
#elif defined(TOUCH_GT911_WAVESHARE)
void DisplayWX::startTouchGT911Waveshare(uint16_t w, uint16_t h, uint8_t _rotation, int8_t pinSDA, int8_t pinSCL)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_widthScreen = w;
    m_rotationScreen = _rotation;
    m_heightScreen = h;
    if (!touchExterno) touchExterno.reset(new (std::nothrow) TouchScreen());
    if (!touchExterno) { ESP_LOGE(TAG, "Failed to allocate memory for TouchScreen"); return; }
    touchExterno->setTouchCorners(m_x0, m_x1, m_y0, m_y1);
    touchExterno->setInvertAxis(m_invertXAxis, m_invertYAxis);
    touchExterno->setSwapAxis(m_swapAxis);
    touchExterno->startAsGT911Waveshare(w, h, _rotation, pinSDA, pinSCL);
    if (m_hndTaskEventoTouch) touchExterno->armInterruptNotify(m_hndTaskEventoTouch);
}
#elif defined(TOUCH_GSL3680)
void DisplayWX::startTouchGSL3680(uint16_t w, uint16_t h, uint8_t _rotation, int8_t pinSDA, int8_t pinSCL, int8_t pinINT, int8_t pinRST)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_widthScreen = w;
    m_rotationScreen = _rotation;
    m_heightScreen = h;
    if (!touchExterno) touchExterno.reset(new (std::nothrow) TouchScreen());
    if (!touchExterno) { ESP_LOGE(TAG, "Failed to allocate memory for TouchScreen"); return; }
    touchExterno->setTouchCorners(m_x0, m_x1, m_y0, m_y1);
    touchExterno->setInvertAxis(m_invertXAxis, m_invertYAxis);
    touchExterno->setSwapAxis(m_swapAxis);
    touchExterno->startAsGSL3680(w, h, _rotation, pinSDA, pinSCL, pinINT, pinRST);
    if (m_hndTaskEventoTouch) touchExterno->armInterruptNotify(m_hndTaskEventoTouch);
}
#elif defined(TOUCH_CST820)
void DisplayWX::startTouchCST820(uint16_t w, uint16_t h, uint8_t _rotation, int8_t pinSDA, int8_t pinSCL, int8_t pinINT, int8_t pinRST)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_widthScreen = w;
    m_rotationScreen = _rotation;
    m_heightScreen = h;
    if (!touchExterno) touchExterno.reset(new (std::nothrow) TouchScreen());
    if (!touchExterno) { ESP_LOGE(TAG, "Failed to allocate memory for TouchScreen"); return; }
    touchExterno->setTouchCorners(m_x0, m_x1, m_y0, m_y1);
    touchExterno->setInvertAxis(m_invertXAxis, m_invertYAxis);
    touchExterno->setSwapAxis(m_swapAxis);
    touchExterno->startAsCST820(w, h, _rotation, pinSDA, pinSCL, pinINT, pinRST);
    if (m_hndTaskEventoTouch) touchExterno->armInterruptNotify(m_hndTaskEventoTouch);
}
#endif

#endif

/**
 * @brief Draws widgets on the current screen
 * @param currentScreenIndex Current screen index
 */
void DisplayWX::drawWidgetsOnScreen(const uint8_t currentScreenIndex)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    CHECK_TFT_VOID
    uint32_t startMillis = millis();

    WidgetBase::currentScreen = currentScreenIndex;
    ESP_LOGD(TAG, "Drawing widgets of screen:%i", WidgetBase::currentScreen.load());

#if defined(DFK_TOUCHAREA)
    if (m_touchAreaConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdTouchArea); indice++)
        {
            arrayTouchArea[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of TouchArea not configured");
    }
#endif

#ifdef DFK_CHECKBOX
    if (m_checkboxConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdCheckbox); indice++)
        {
            arrayCheckbox[indice]->forceUpdate();
            arrayCheckbox[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Checkbox not configured");
    }
#endif
#ifdef DFK_CIRCLEBTN
    if (m_circleButtonConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdCircleBtn); indice++)
        {
            arrayCircleBtn[indice]->forceUpdate();
            arrayCircleBtn[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of CircleButton not configured");
    }
#endif
#ifdef DFK_SPINBOX
    if (m_spinboxConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdSpinbox); indice++)
        {
            arraySpinbox[indice]->drawBackground();
            arraySpinbox[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Spinbox not configured");
    }
#endif
#ifdef DFK_GAUGE
    if (m_gaugeConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdGauge); indice++)
        {
            arrayGauge[indice]->forceUpdate();
            arrayGauge[indice]->drawBackground();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Gauge not configured");
    }

#endif

#ifdef DFK_CIRCULARBAR
    if (m_circularBarConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdCircularBar); indice++)
        {
            arrayCircularBar[indice]->forceUpdate();
            arrayCircularBar[indice]->drawBackground();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of CircularBar not configured");
    }
#endif

#ifdef DFK_HSLIDER
    if (m_hSliderConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdHSlider); indice++)
        {
            arrayHSlider[indice]->forceUpdate();
            arrayHSlider[indice]->drawBackground();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of HSlider not configured");
    }
#endif
#ifdef DFK_LABEL
    if (m_labelConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdLabel); indice++)
        {
            arrayLabel[indice]->invalidateBackground();
            arrayLabel[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Label not configured");
    }
#endif
#ifdef DFK_LED
    if (m_ledConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdLed); indice++)
        {
            arrayLed[indice]->forceUpdate();
            arrayLed[indice]->drawBackground();
            arrayLed[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Led not configured");
    }
#endif
#ifdef DFK_LINECHART
    if (m_lineChartConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdLineChart); indice++)
        {
            arrayLineChart[indice]->forceUpdate();
            arrayLineChart[indice]->drawBackground();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of LineChart not configured");
    }
#endif
#ifdef DFK_RADIO
    if (m_radioGroupConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdRadioGroup); indice++)
        {
            arrayRadioGroup[indice]->forceUpdate();
            arrayRadioGroup[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of RadioGroup not configured");
    }
#endif
#ifdef DFK_RECTBTN
    if (m_rectButtonConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdRectBtn); indice++)
        {
            arrayRectBtn[indice]->forceUpdate();
            arrayRectBtn[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of RectButton not configured");
    }
#endif
#ifdef DFK_TOGGLE
    if (m_toggleConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdToggle); indice++)
        {
            arrayToggleBtn[indice]->forceUpdate();
            arrayToggleBtn[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Toggle not configured");
    }
#endif

#ifdef DFK_TEXTBUTTON
    if (m_textButtonConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdTextButton); indice++)
        {
            arrayTextButton[indice]->forceUpdate();
            arrayTextButton[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of TextButton not configured");
    }
#endif

#ifdef DFK_VBAR
    if (m_vBarConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdVBar); indice++)
        {
            arrayVBar[indice]->forceUpdate();
            arrayVBar[indice]->drawBackground();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of VBar not configured");
    }
#endif

#ifdef DFK_THERMOMETER
    if (m_thermometerConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdThermometer); indice++)
        {
            arrayThermometer[indice]->forceUpdate();
            arrayThermometer[indice]->drawBackground();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Thermometer not configured");
    }
#endif

#ifdef DFK_VANALOG
    if (m_vAnalogConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdVAnalog); indice++)
        {
            arrayVAnalog[indice]->forceUpdate();
            arrayVAnalog[indice]->drawBackground();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of VAnalog not configured");
    }
#endif
#ifdef DFK_TEXTBOX
    if (m_textboxConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdTextBox); indice++)
        {
            arrayTextBox[indice]->forceUpdate();
            arrayTextBox[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Textbox not configured");
    }
#endif
#ifdef DFK_NUMBERBOX
    if (m_numberboxConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdNumberBox); indice++)
        {
            arrayNumberbox[indice]->forceUpdate();
            arrayNumberbox[indice]->redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Numberbox not configured");
    }
#endif
#ifdef DFK_IMAGE
    if (m_imageConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdImage); indice++)
        {
            arrayImage[indice]->forceUpdate();
            arrayImage[indice]->drawBackground();
            arrayImage[indice]->draw();
            // arrayImage[indice].redraw();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Image not configured");
    }
#endif

#ifdef DFK_CAMERA_MIPI
    if (m_cameraMipiConfigured)
    {
        for (uint32_t indice = 0; indice < (qtdCameraMipi); indice++)
        {
            arrayCameraMipi[indice]->forceUpdate();
            arrayCameraMipi[indice]->drawBackground();
        }
    }
    else
    {
        ESP_LOGW(TAG, "Array of Camera not configured");
    }

#endif

    startMillis = millis() - startMillis;
    Serial.printf("drawWidgetsOnScreen: %lu ms\n", startMillis);
}

/**
 * @brief Creates the event processing task.
 *        enableWatchdog registers only the UI task with the existing task WDT.
 *        The application owns global WDT configuration; timeout_s is retained for compatibility.
 */
void DisplayWX::createTask(bool enableWatchdog, uint16_t timeout_s)
{
    LifecycleGuard lifecycle(m_lifecycleBusy);
    if (!lifecycle) return;
    WidgetStateGuard state;
    if (m_hndTaskEventoTouch != nullptr)
    {
        ESP_LOGW(TAG, "UI task already exists, skipping createTask");
        return;
    }

    ESP_LOGD(TAG, "Creating task");

    m_timeoutWTD = timeout_s;
    m_enableWTD = enableWatchdog;

    if (!m_ownsInstance || m_ending.load()) return;
    this->setup();
    if (!WidgetBase::xFilaCallback || !m_transactionSemaphore || !startKeyboardsSafe()) return;
#if defined(DFK_LOGGING)
    if (!xFilaLog) return;
#endif
    m_stopTask.store(false);
    m_taskStopped.store(false);

    /*
    ESP_ARDUINO_VERSION;

    ESP_ARDUINO_VERSION_MAJOR;

    ESP_ARDUINO_VERSION_MINOR;

    ESP_ARDUINO_VERSION_PATCH;

    ESP_ARDUINO_VERSION_VAL(1,2,3);
    */

    /*#if defined(ESP_ARDUINO_VERSION)
    Serial.printf("ESP_ARDUINO_VERSION: %i\n", ESP_ARDUINO_VERSION);
    #endif
    #if defined(ESP_ARDUINO_VERSION_MAJOR)
    Serial.printf("ESP_ARDUINO_VERSION_MAJOR: %i\n", ESP_ARDUINO_VERSION_MAJOR);
    #if ESP_ARDUINO_VERSION_MAJOR == 3
    #pragma message "ESP_ARDUINO_VERSION_MAJOR is 3.x"
    #elif ESP_ARDUINO_VERSION_MAJOR == 2
    #pragma message "ESP_ARDUINO_VERSION_MAJOR is 2.x"
    #else
    #pragma message "ESP_ARDUINO_VERSION_MAJOR is unknown"
    #error "ESP_ARDUINO_VERSION_MAJOR is unknown"
    #endif

    #endif
    #if defined(ESP_ARDUINO_VERSION_MINOR)
    Serial.printf("ESP_ARDUINO_VERSION_MINOR: %i\n", ESP_ARDUINO_VERSION_MINOR);
    #endif
    #if defined(ESP_ARDUINO_VERSION_PATCH)
    Serial.printf("ESP_ARDUINO_VERSION_PATCH: %i\n", ESP_ARDUINO_VERSION_PATCH);
    #endif*/

    const UBaseType_t kUiTaskPriority = 1;
    BaseType_t kUiTaskCore = tskNO_AFFINITY;
    if (portNUM_PROCESSORS > 1)
    {
        kUiTaskCore = (ARDUINO_RUNNING_CORE == 0) ? static_cast<BaseType_t>(1) : static_cast<BaseType_t>(0);
    }

    m_hndTaskEventoTouch = xTaskCreateStaticPinnedToCore(DisplayWX::TaskEventoTouch, "TaskEventoTouch", kUiTaskStackBytes, this, kUiTaskPriority, s_uiTaskStack, &s_uiTaskTcb, kUiTaskCore);
    if (m_hndTaskEventoTouch == nullptr)
    {
        ESP_LOGE(TAG, "Cant create task to read touch or draw widgets");
        m_taskStopped.store(true);
        return;
    }

#if defined(DFK_LOGGING)
    if (!m_hndTaskLog) {
        m_logTaskStopped.store(false);
        m_hndTaskLog = xTaskCreateStatic(DisplayWX::TaskLog, "DisplayWXLog", sizeof(s_logTaskStack), this, 1, s_logTaskStack, &s_logTaskTcb);
        if (!m_hndTaskLog) { m_logTaskStopped.store(true); ESP_LOGE(TAG, "Log worker creation failed"); }
    }
#endif
    if (portNUM_PROCESSORS > 1)
    {
        ESP_LOGD(TAG, "UI task pinned to core %d with priority %u, stack %u bytes", static_cast<int>(kUiTaskCore), static_cast<unsigned>(kUiTaskPriority), static_cast<unsigned>(kUiTaskStackBytes));
    }
    else
    {
        ESP_LOGD(TAG, "UI task created with no core affinity, priority %u, stack %u bytes", static_cast<unsigned>(kUiTaskPriority), static_cast<unsigned>(kUiTaskStackBytes));
    }

#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    if (m_camera.isReady())
    {
        const UBaseType_t kCameraTaskPriority = 2;
        BaseType_t kCameraTaskCore = tskNO_AFFINITY;
        if (portNUM_PROCESSORS > 1)
        {
            kCameraTaskCore = static_cast<BaseType_t>(1);
        }
        m_cameraTaskStopped.store(false);
        m_hndTaskCamera = xTaskCreateStaticPinnedToCore(
            DisplayWX::TaskCamera, "TaskCamera", DFK_UI_STACK_CAMERA_BYTES, this,
            kCameraTaskPriority, s_cameraTaskStack, &s_cameraTaskTcb, kCameraTaskCore);
        if (m_hndTaskCamera == nullptr)
        {
            m_cameraTaskStopped.store(true);
            ESP_LOGE(TAG, "Cant create camera task");
        }
        else
        {
            ESP_LOGD(TAG, "Camera task pinned to core %d with priority %u, stack %u bytes", static_cast<int>(kCameraTaskCore), static_cast<unsigned>(kCameraTaskPriority), static_cast<unsigned>(DFK_UI_STACK_CAMERA_BYTES));
        }
    }
    else
    {
        m_cameraTaskStopped.store(true);
        ESP_LOGW(TAG, "Camera not ready, camera task skipped");
    }
#endif

    changeWTD();
}

/**
 * @brief Draws a PNG image on the screen
 * @param _x Initial X position
 * @param _y Initial Y position
 * @param _colors Color array
 * @param _mask Image mask
 * @param _w Image width
 * @param _h Image height
 */
void DisplayWX::drawPng(uint16_t _x, uint16_t _y, const uint16_t _colors[], const uint8_t _mask[], uint16_t _w, uint16_t _h)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    for (auto i = 0; i < _w; ++i)
    {
        for (auto j = 0; j < _h; ++j)
        {
            auto posX = _x + i;
            auto posY = _y + j;
            uint8_t _bit = _mask[(i * _w) + j];
            uint16_t _cor = _colors[(i * _w) + j];
            if (_bit)
            {
#if defined(USING_GRAPHIC_LIB)
                WidgetBase::objTFT->drawPixel(posX, posY, _cor);
#elif defined(DISP_U8G2)
                WidgetBase::objTFT->drawPixel(posX, posY);
#endif
            }
        }
    }
}

/**
 * @brief Processes the callback queue
 */
void DisplayWX::processCallback()
{
    const uint32_t started = micros();
    for (uint8_t ran = 0; ran < 8 && !m_stopTask.load(); ++ran) {
        functionCB_t callback = nullptr;
        {
            WidgetStateGuard state;
            if (!WidgetBase::xFilaCallback || xQueueReceive(WidgetBase::xFilaCallback, &callback, 0) != pdPASS) return;
        }
        if (callback) callback();
        if (micros() - started >= DFK_CALLBACK_BUDGET_US) break;
    }
}

/**
 * @brief Processes the log queue
 */
void DisplayWX::processLogQueue()
{
    if (!xFilaLog) return;
    // A full pending batch is retried even when no further messages arrive.
    if (logIndex && millis() - m_logLastFlushMs >= 1000) processLogBuffer();
    while (logIndex < LOG_LENGTH &&
           xQueueReceive(xFilaLog, &bufferLog[logIndex], 0) == pdPASS) ++logIndex;
    if (logIndex && millis() - m_logLastFlushMs >= 1000) processLogBuffer();
}

/**
 * @brief Processes the log buffer
 */
bool DisplayWX::processLogBuffer()
{
    m_logLastFlushMs = millis();
    if (!logIndex) return true;
#ifdef DFK_SD
    displaywx::storage::SdGuard guard;
    if (!lockMountedCard(guard)) return false;
    if (!m_nameLogFile && !generateNameFile()) return false;
    const uint8_t written = appendLogUnlocked(displaywx::storage::SdSession::shared().filesystem(),
                                              m_nameLogFile, bufferLog, logIndex, true);
    if (written) {
        logIndex -= written;
        memmove(bufferLog, bufferLog + written, logIndex * sizeof(bufferLog[0]));
    }
    return logIndex == 0;
#else
    return false;
#endif
}

/**
 * @brief Processes touch events
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param zPressure Touch pressure
 * @param gesture Detected gesture
 */
void DisplayWX::processTouchEvent(uint16_t xTouch, uint16_t yTouch, int zPressure, uint8_t gesture)
{
    UNUSED(gesture);
    UNUSED(zPressure);

#if defined(USING_GRAPHIC_LIB)

    if (m_debugTouch)
    {
        Serial.printf("Touch pressed at [%i, %i]\n", xTouch, yTouch);
        CHECK_TFT_VOID
        WidgetBase::objTFT->fillCircle(xTouch, yTouch, 2, CFK_FUCHSIA);
    }

#endif

    if (WidgetBase::usingKeyboard)
        return;

#ifdef ENABLE_ON_RELEASE
    // When ENABLE_ON_RELEASE is enabled, widgets are already processed in processTouchStatus()
    // during TOUCH_DOWN state, so we don't need to process again here
    // This prevents double processing
#else
    // Process other touchable widgets (only when ENABLE_ON_RELEASE is disabled)
    processTouchableWidgets(xTouch, yTouch);
#endif
}

void DisplayWX::processTouchStatus(bool hasTouch, uint16_t xTouch, uint16_t yTouch)
{
    if (hasTouch && (m_lastTouchState == TouchEventType::NONE || m_lastTouchState == TouchEventType::TOUCH_UP))
    {
        m_lastTouchState = TouchEventType::TOUCH_DOWN;
    }
    else if (hasTouch && m_lastTouchState == TouchEventType::TOUCH_DOWN)
    {
        m_lastTouchState = TouchEventType::TOUCH_HOLD;
    }
    else if (!hasTouch && (m_lastTouchState == TouchEventType::TOUCH_DOWN || m_lastTouchState == TouchEventType::TOUCH_HOLD))
    {
        m_lastTouchState = TouchEventType::TOUCH_UP;
    }
    else if (!hasTouch && m_lastTouchState == TouchEventType::TOUCH_UP)
    {
        m_lastTouchState = TouchEventType::NONE;

#ifdef ENABLE_ON_RELEASE
        // Ensure array is cleared when no touch
        if (m_touchedWidgetsCount > 0)
        {
            clearTouchedWidgets(false); // Don't call onRelease, just clear
        }
#endif
    }

    if (m_debugTouch && hasTouch)
    {
        Serial.printf("Touch pressed at [%i, %i]\n", xTouch, yTouch);
        CHECK_TFT_VOID
#if defined(USING_GRAPHIC_LIB)
        WidgetBase::objTFT->fillCircle(xTouch, yTouch, 2, CFK_FUCHSIA);
#endif
    }

    if (m_lastTouchState == TouchEventType::TOUCH_DOWN)
    {
        Serial.println("---------------------- APERTEI");
        pressPoint.x = xTouch;
        pressPoint.y = yTouch;
        releasePoint.x = xTouch;
        releasePoint.y = yTouch;

#ifdef ENABLE_ON_RELEASE
        // Clear previous touched widgets and start tracking
        clearTouchedWidgets(true); // Call onRelease for previous widgets
        m_trackingTouch = true;
        // Process widgets in collect mode to populate array
        processTouchableWidgets(xTouch, yTouch, true); // collectMode = true
#else
        // Comportamento antigo: processar sem modo de coleta
        processTouchableWidgets(xTouch, yTouch, false);
#endif
    }
    else if (m_lastTouchState == TouchEventType::TOUCH_UP)
    {
        Serial.println("---------------------- SOLTEI");
        // calculate diff between pressPoint and releasePoint for two coords, calculate abs value for this diff, check if is greatter than offsetSwipe,f
        int absX = abs((int)releasePoint.x - (int)pressPoint.x);
        int absY = abs((int)releasePoint.y - (int)pressPoint.y);

        if (absX > offsetSwipe)
        {
            if (releasePoint.x > pressPoint.x)
            {
                m_lastTouchSwipeDirection = TouchSwipeDirection::RIGHT;
            }
            else
            {
                m_lastTouchSwipeDirection = TouchSwipeDirection::LEFT;
            }
        }
        else if (absY > offsetSwipe)
        {
            if (releasePoint.y > pressPoint.y)
            {
                m_lastTouchSwipeDirection = TouchSwipeDirection::DOWN;
            }
            else
            {
                m_lastTouchSwipeDirection = TouchSwipeDirection::UP;
            }
        }
        else
        {
            m_lastTouchSwipeDirection = TouchSwipeDirection::NONE;
        }
        Serial.printf("Swipe direction: %i\n", (int)m_lastTouchSwipeDirection);

#ifdef ENABLE_ON_RELEASE
        // Call onRelease for all tracked widgets and clear array
        if (m_trackingTouch)
        {
            clearTouchedWidgets(true); // Call onRelease for all widgets
        }
#endif
    }
    else if (m_lastTouchState == TouchEventType::TOUCH_HOLD)
    {
        releasePoint.x = xTouch;
        releasePoint.y = yTouch;
        processTouchableWidgets(xTouch, yTouch, false);
        // Serial.printf("---------------------- APERTANDO (%d, %d)\n", xTouch, yTouch);

#ifdef ENABLE_ON_RELEASE
        // Check if widgets are still being touched
        if (m_trackingTouch && m_touchedWidgetsCount > 0)
        {
            checkWidgetsStillTouched(xTouch, yTouch);
        }
#endif
    }
}

/**
 * @brief Processes touchable widgets
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processTouchableWidgets(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
    if (WidgetBase::usingKeyboard)
    {
        return;
    }

    ESP_LOGD(TAG, "Processing touchable widgets (collectMode: %s)", collectMode ? "true" : "false");
    if (collectMode)
    {
        if (processTouchOnCameraFullScreen())
        {
            return;
        }
    }
    processCheckboxTouch(xTouch, yTouch, collectMode);
    processCircleButtonTouch(xTouch, yTouch, collectMode);
    processHSliderTouch(xTouch, yTouch, collectMode);
    processRadioGroupTouch(xTouch, yTouch, collectMode);
    processRectButtonTouch(xTouch, yTouch, collectMode);
    processImageTouch(xTouch, yTouch, collectMode);
    processSpinboxTouch(xTouch, yTouch, collectMode);
    processToggleTouch(xTouch, yTouch, collectMode);
    processTextButtonTouch(xTouch, yTouch, collectMode);
    processTextBoxTouch(xTouch, yTouch, collectMode);
    processNumberBoxTouch(xTouch, yTouch, collectMode);
    processEmptyAreaTouch(xTouch, yTouch, collectMode);
    processCameraMipiTouch(xTouch, yTouch, collectMode);
}

bool DisplayWX::processTouchOnCameraFullScreen()
{
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    if (!m_camera.isReady() || !CameraMipi::hasFullScreen())
    {
        return false;
    }
    exitCameraFullScreen();
    return true;
#else
    return false;
#endif
}

void DisplayWX::exitCameraFullScreen()
{
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    CameraMipi::exitFullScreen();
    if (arrayCameraMipi)
    {
        for (uint32_t indice = 0; indice < qtdCameraMipi; indice++)
        {
            arrayCameraMipi[indice]->leaveFullScreen();
        }
    }
    refreshScreen();
#endif
}

/**
 * @brief Processes touch in empty area
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processEmptyAreaTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#if defined(DFK_TOUCHAREA)
    if (!m_touchAreaConfigured || !arrayTouchArea)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdTouchArea; indice++)
    {
        if (arrayTouchArea[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arrayTouchArea[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayTouchArea[indice]);
            }
#endif

            if (!collectMode)
            {
                return;
            }
        }
    }
#endif
}

#ifdef ENABLE_ON_RELEASE
/**
 * @brief Adds a widget to the touched widgets array
 * @param widget Pointer to the widget to add
 * @details Only adds if widget is not already in array and array has space
 */
void DisplayWX::addTouchedWidget(WidgetBase *widget)
{
    if (!widget)
        return;

    // Check if widget is already in array
    if (isWidgetInTouchedArray(widget))
        return;

    // Check if array has space
    if (m_touchedWidgetsCount >= 5)
    {
        ESP_LOGW(TAG, "Touched widgets array is full, cannot add more widgets");
        return;
    }

    // Add widget to array
    m_touchedWidgets[m_touchedWidgetsCount] = widget;
    m_touchedWidgetsCount++;
    ESP_LOGD(TAG, "Added widget to touched array, count: %u", m_touchedWidgetsCount);
}

/**
 * @brief Removes a widget from the touched widgets array
 * @param widget Pointer to the widget to remove
 * @details Calls onRelease() before removing, which sets m_isPressed = false
 *          and m_shouldRedraw = true (if widget overrides onRelease)
 */
void DisplayWX::removeTouchedWidget(WidgetBase *widget)
{
    if (!widget)
        return;

    // Find widget in array
    for (uint8_t i = 0; i < m_touchedWidgetsCount; i++)
    {
        if (m_touchedWidgets[i] == widget)
        {
            // Call onRelease before removing
            // This will set m_isPressed = false and m_shouldRedraw = true
            widget->onRelease();

            // Shift remaining widgets left
            for (uint8_t j = i; j < m_touchedWidgetsCount - 1; j++)
            {
                m_touchedWidgets[j] = m_touchedWidgets[j + 1];
            }

            // Clear last position and decrement count
            m_touchedWidgets[m_touchedWidgetsCount - 1] = nullptr;
            m_touchedWidgetsCount--;

            ESP_LOGD(TAG, "Removed widget from touched array, count: %u", m_touchedWidgetsCount);
            return;
        }
    }
}

/**
 * @brief Checks if a widget is in the touched widgets array
 * @param widget Pointer to the widget to check
 * @return true if widget is in array, false otherwise
 */
bool DisplayWX::isWidgetInTouchedArray(WidgetBase *widget) const
{
    if (!widget)
        return false;

    for (uint8_t i = 0; i < m_touchedWidgetsCount; i++)
    {
        if (m_touchedWidgets[i] == widget)
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Checks if widgets in array are still being touched
 * @param xTouch Current touch X coordinate
 * @param yTouch Current touch Y coordinate
 * @details Removes widgets from array if touch is no longer within their bounds
 */
void DisplayWX::checkWidgetsStillTouched(uint16_t xTouch, uint16_t yTouch)
{
    // Create a temporary array to avoid modifying while iterating
    WidgetBase *widgetsToCheck[5];
    uint8_t count = m_touchedWidgetsCount;

    // Copy current array
    for (uint8_t i = 0; i < count; i++)
    {
        widgetsToCheck[i] = m_touchedWidgets[i];
    }

    // Check each widget
    for (uint8_t i = 0; i < count; i++)
    {
        WidgetBase *widget = widgetsToCheck[i];
        if (!widget)
            continue;

        // Check if widget is still valid
        if (!widget->showingMyScreen() || !widget->isEnabled())
        {
            removeTouchedWidget(widget);
            continue;
        }

        // Check if touch is still within widget bounds
        // Use detectTouch to check bounds (simplified approach)
        uint16_t testX = xTouch;
        uint16_t testY = yTouch;

        bool stillTouched = widget->detectTouch(&testX, &testY);

        if (!stillTouched)
        {
            removeTouchedWidget(widget);
        }
    }
}

/**
 * @brief Clears all widgets from touched array
 * @param callOnRelease If true, calls onRelease() for each widget before clearing
 * @details When callOnRelease is true, onRelease() is called for each widget,
 *          which sets m_isPressed = false and m_shouldRedraw = true (if overridden)
 */
void DisplayWX::clearTouchedWidgets(bool callOnRelease)
{
    if (callOnRelease)
    {
        // Call onRelease for all widgets
        // This will set m_isPressed = false and m_shouldRedraw = true for each
        for (uint8_t i = 0; i < m_touchedWidgetsCount; i++)
        {
            if (m_touchedWidgets[i])
            {
                m_touchedWidgets[i]->onRelease();
            }
        }
    }

    // Clear array
    for (uint8_t i = 0; i < m_touchedWidgetsCount; i++)
    {
        m_touchedWidgets[i] = nullptr;
    }

    m_touchedWidgetsCount = 0;
    m_trackingTouch = false;
    ESP_LOGD(TAG, "Cleared touched widgets array");
}
#endif

void DisplayWX::processCameraMipiTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    if (!m_camera.isReady() || !m_cameraMipiConfigured || !arrayCameraMipi)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdCameraMipi; indice++)
    {
        if (arrayCameraMipi[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arrayCameraMipi[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayCameraMipi[indice]);
            }
#endif

            if (!collectMode)
            {
                return;
            }
        }
    }
#endif
}

/**
 * @brief Processes touch in checkbox (optimized for current screen)
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processCheckboxTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_CHECKBOX
    if (!m_checkboxConfigured || !arrayCheckbox)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdCheckbox; indice++)
    {
        // Skip widgets not on current screen
        if (!arrayCheckbox[indice]->showingMyScreen())
            continue;

        if (arrayCheckbox[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arrayCheckbox[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            // Add to touched widgets array if in collect mode
            if (collectMode)
            {
                addTouchedWidget(arrayCheckbox[indice]);
            }
#endif

            // Return early only if not in collect mode
            if (!collectMode)
            {
                return;
            }
            // In collect mode, continue to find other widgets
        }
    }
#endif
}

/**
 * @brief Processes touch in circle button
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processCircleButtonTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_CIRCLEBTN
    if (!m_circleButtonConfigured || !arrayCircleBtn)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdCircleBtn; indice++)
    {
        if (!arrayCircleBtn[indice]->showingMyScreen())
            continue;

        if (arrayCircleBtn[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arrayCircleBtn[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayCircleBtn[indice]);
            }
#endif

            if (!collectMode)
            {
                return;
            }
        }
    }
#endif
}

/**
 * @brief Processes touch in horizontal slider (optimized for current screen)
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processHSliderTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_HSLIDER
    if (!m_hSliderConfigured || !arrayHSlider)
    {
        return;
    }

    // Serial.println("processHSliderTouch");

    for (uint32_t indice = 0; indice < qtdHSlider; indice++)
    {
        // Skip widgets not on current screen
        if (!arrayHSlider[indice]->showingMyScreen())
            continue;

        if (arrayHSlider[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arrayHSlider[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayHSlider[indice]);
            }
#endif

            if (!collectMode)
            {
                return;
            }
        }
    }
#endif
}

/**
 * @brief Processes touch in radio button group
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processRadioGroupTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_RADIO
    if (!m_radioGroupConfigured || !arrayRadioGroup)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdRadioGroup; indice++)
    {
        if (arrayRadioGroup[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arrayRadioGroup[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayRadioGroup[indice]);
            }
#endif

            if (!collectMode)
            {
                return;
            }
        }
    }
#endif
}

/**
 * @brief Processes touch in rectangular button
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processRectButtonTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_RECTBTN
    if (!m_rectButtonConfigured || !arrayRectBtn)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdRectBtn; indice++)
    {
        if (!arrayRectBtn[indice]->showingMyScreen())
            continue;

        if (arrayRectBtn[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arrayRectBtn[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayRectBtn[indice]);
            }
#endif

            if (!collectMode)
            {
                return;
            }
        }
    }
#endif
}

/**
 * @brief Processes touch in image
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processImageTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_IMAGE
    if (!m_imageConfigured || !arrayImage)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdImage; indice++)
    {
        if (arrayImage[indice] == nullptr)
        {
            ESP_LOGE(TAG, "Image pointer is null");
            continue;
        }

        if (!arrayImage[indice]->showingMyScreen())
            continue;

        if (arrayImage[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arrayImage[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayImage[indice]);
            }
#endif

            if (!collectMode)
            {
                return;
            }
        }
    }
#endif
}

/**
 * @brief Processes touch in spin box
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processSpinboxTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_SPINBOX
    if (!m_spinboxConfigured || !arraySpinbox)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdSpinbox; indice++)
    {
        if (!arraySpinbox[indice]->showingMyScreen())
            continue;

        if (arraySpinbox[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arraySpinbox[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arraySpinbox[indice]);
            }
#endif

            if (!collectMode)
            {
                return;
            }
        }
    }

#endif
}

/**
 * @brief Processes touch in toggle button (optimized for current screen)
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processToggleTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_TOGGLE
    if (!m_toggleConfigured || !arrayToggleBtn)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdToggle; indice++)
    {
        // Skip widgets not on current screen
        if (!arrayToggleBtn[indice]->showingMyScreen())
            continue;

        if (arrayToggleBtn[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arrayToggleBtn[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayToggleBtn[indice]);
            }
#endif

            if (!collectMode)
            {
                return;
            }
        }
    }
#endif
}

/**
 * @brief Processes touch in text button
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processTextButtonTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_TEXTBUTTON
    if (!m_textButtonConfigured || !arrayTextButton)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdTextButton; indice++)
    {
        if (!arrayTextButton[indice]->showingMyScreen())
            continue;

        if (arrayTextButton[indice]->detectTouch(&xTouch, &yTouch))
        {
            functionCB_t cb = arrayTextButton[indice]->getCallbackFunc();
            WidgetBase::addCallback(cb, WidgetBase::CallbackOrigin::TOUCH);

#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayTextButton[indice]);
            }
#endif

            // Note: This function doesn't return early by design
            // Continue processing even if not in collect mode
        }
    }
#endif
}

/**
 * @brief Processes touch in text box
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processTextBoxTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_TEXTBOX
    if (!m_textboxConfigured || !arrayTextBox || !keyboard)
    {
        return;
    }
    if (!touchExterno)
    {
        return;
    }
    for (uint32_t indice = 0; indice < qtdTextBox; indice++)
    {
        if (arrayTextBox[indice] == nullptr)
        {
            ESP_LOGE(TAG, "TextBox pointer is null");
            continue;
        }

        if (!arrayTextBox[indice]->showingMyScreen())
            continue;

        if (arrayTextBox[indice]->detectTouch(&xTouch, &yTouch))
        {
#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayTextBox[indice]);
            }
#endif
            keyboard->open(arrayTextBox[indice]);
            m_ignoreOpeningTouch = true;
#if defined(DFK_NUMBERBOX)
            m_numpadActive = false;
#endif
            return;
        }
    }
#endif
}

void DisplayWX::serviceKeyboard(bool hasTouch, uint16_t xTouch, uint16_t yTouch)
{
#ifdef DFK_TEXTBOX
    if (m_stopTask.load() || !WidgetBase::usingKeyboard || !keyboard)
    {
        return;
    }
#if defined(DFK_NUMBERBOX)
    if (m_numpadActive)
    {
        return;
    }
#endif
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    if (m_cameraRoiActive)
    {
        return;
    }
#endif
    if (m_ignoreOpeningTouch)
    {
        if (!hasTouch)
        {
            m_ignoreOpeningTouch = false;
        }
        return;
    }
    if (!hasTouch)
    {
        return;
    }

    PressedKeyType pressedKey = PressedKeyType::NONE;
    if (!keyboard->detectTouch(&xTouch, &yTouch, &pressedKey))
    {
        return;
    }
    if (pressedKey != PressedKeyType::RETURN && pressedKey != PressedKeyType::ESC)
    {
        return;
    }

    TextBox *field = keyboard->m_field;
    if (field != nullptr && field->parentScreen != nullptr)
    {
        WidgetBase::loadScreen = field->parentScreen;
    }
    keyboard->close();
    if (pressedKey == PressedKeyType::RETURN && field != nullptr)
    {
        WidgetBase::addCallback(field->getCallbackFunc(), WidgetBase::CallbackOrigin::TOUCH);
    }
#else
    UNUSED(hasTouch);
    UNUSED(xTouch);
    UNUSED(yTouch);
#endif
}

/**
 * @brief Processes touch in number box
 * @param xTouch Touch X position
 * @param yTouch Touch Y position
 * @param collectMode If true, collects all widgets without early return
 */
void DisplayWX::processNumberBoxTouch(uint16_t xTouch, uint16_t yTouch, bool collectMode)
{
#ifdef DFK_NUMBERBOX
    if (!m_numberboxConfigured || !arrayNumberbox || !numpad)
    {
        return;
    }
    if (!touchExterno)
    {
        return;
    }

    for (uint32_t indice = 0; indice < qtdNumberBox; indice++)
    {
        if (arrayNumberbox[indice] == nullptr)
        {
            ESP_LOGE(TAG, "NumberBox pointer is null");
            continue;
        }

        if (!arrayNumberbox[indice]->showingMyScreen())
            continue;

        if (arrayNumberbox[indice]->detectTouch(&xTouch, &yTouch))
        {
#ifdef ENABLE_ON_RELEASE
            if (collectMode)
            {
                addTouchedWidget(arrayNumberbox[indice]);
            }
#endif
            numpad->open(arrayNumberbox[indice]);
            m_ignoreOpeningTouch = true;
            m_numpadActive = true;
            m_numpadTouchWasDown = true;
            return;
        }
    }
#endif
}

void DisplayWX::serviceNumpad(bool hasTouch, uint16_t xTouch, uint16_t yTouch)
{
#ifdef DFK_NUMBERBOX
    if (m_stopTask.load() || !WidgetBase::usingKeyboard || !m_numpadActive || !numpad)
    {
        return;
    }
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    if (m_cameraRoiActive)
    {
        return;
    }
#endif
    if (m_ignoreOpeningTouch)
    {
        if (!hasTouch)
        {
            m_ignoreOpeningTouch = false;
            m_numpadTouchWasDown = false;
        }
        return;
    }

    if (m_numpadTouchWasDown && !hasTouch)
    {
        numpad->releaseKey();
    }

    if (hasTouch)
    {
        if (numpad->isKeyPressed())
        {
            const Numpad::KeyState &heldKey = numpad->getPressedKey();
            if (!numpad->isPointInKey(xTouch, yTouch, heldKey))
            {
                numpad->releaseKey();
            }
        }

        PressedKeyType pressedKey = PressedKeyType::NONE;
        if (numpad->detectTouch(&xTouch, &yTouch, &pressedKey))
        {
            if (pressedKey == PressedKeyType::RETURN || pressedKey == PressedKeyType::ESC)
            {
                NumberBox *field = numpad->m_field;
                if (field != nullptr && field->parentScreen != nullptr)
                {
                    WidgetBase::loadScreen = field->parentScreen;
                }
                numpad->close();
                m_numpadActive = false;
                m_numpadTouchWasDown = false;
                if (pressedKey == PressedKeyType::RETURN && field != nullptr)
                {
                    WidgetBase::addCallback(field->getCallbackFunc(), WidgetBase::CallbackOrigin::TOUCH);
                }
                return;
            }
        }
    }

    m_numpadTouchWasDown = hasTouch;
#else
    UNUSED(hasTouch);
    UNUSED(xTouch);
    UNUSED(yTouch);
#endif
}

/**
 * @brief Updates screen widgets (optimized for current screen only)
 */
void DisplayWX::updateWidgets()
{

    #if defined(DFK_CAMERA_MIPI) && defined(HAS_CAMERA_MIPI)
    if(CameraMipi::hasFullScreen())
    {
        return;
    }

    #endif

    // Only process widgets from current screen
    updateCircularBar();
    updateGauge();
    updateLabel();
    updateLed();
    updateLineChart();
    updateVBar();
    updateVAnalog();
    updateCheckbox();
    updateCircleButton();
    updateHSlider();
    updateRadioGroup();
    updateRectButton();
    updateToggle();
    updateImage();
    updateTextButton();
    updateSpinbox();
    updateNumberBox();
    updateTextBox();
    updateThermometer();
    //updateCameraMipi();
}

void DisplayWX::refreshScreen()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    if (m_lastScreen)
    {
        Serial.println("Reloading screen");
        WidgetBase::loadScreen = m_lastScreen;
    }
}

void DisplayWX::loadScreen(functionLoadScreen_t screen)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    WidgetBase::loadScreen = screen;
}

#if defined(DISP_DEFAULT)
void DisplayWX::setDrawObject(Arduino_GFX *objTFT)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    WidgetBase::objTFT = objTFT;
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI) && defined(CONFIG_IDF_TARGET_ESP32P4)
    m_cameraDsiDisplay = nullptr;
#endif
}

#if defined(CONFIG_IDF_TARGET_ESP32P4)
void DisplayWX::setDrawObject(Arduino_DSI_Display *objTFT)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    WidgetBase::objTFT = objTFT;
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    m_cameraDsiDisplay = objTFT;
#endif
}
#endif
#elif defined(DISP_PCD8544)
void DisplayWX::setDrawObject(Adafruit_PCD8544 *objTFT)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    WidgetBase::objTFT = objTFT;
}
#elif defined(DISP_SSD1306)
void DisplayWX::setDrawObject(Adafruit_SSD1306 *objTFT)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    WidgetBase::objTFT = objTFT;
}
#elif defined(DISP_ST7565)
void DisplayWX::setDrawObject(ST7565_LCD *objTFT)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    WidgetBase::objTFT = objTFT;
}
#elif defined(DISP_U8G2)
void DisplayWX::setDrawObject(U8G2 *objTFT)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    WidgetBase::objTFT = objTFT;
}
#endif

void DisplayWX::setBackgroundColor(uint16_t color)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    WidgetBase::backgroundColor = color;
    if (!WidgetBase::objTFT)
    {
        return;
    }
#if defined(USING_GRAPHIC_LIB)
    WidgetBase::objTFT->fillScreen(color);
#elif defined(DISP_U8G2)
    const uint8_t previousColor = WidgetBase::objTFT->getDrawColor();
    WidgetBase::objTFT->setDrawColor(color != 0 ? 1 : 0);
    WidgetBase::objTFT->drawBox(0, 0, WidgetBase::objTFT->getDisplayWidth(), WidgetBase::objTFT->getDisplayHeight());
    WidgetBase::objTFT->setDrawColor(previousColor);
#endif
}

void DisplayWX::cameraTask()
{
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    if (!m_camera.isReady() || m_stopTask.load() || WidgetBase::usingKeyboard)
    {
        return;
    }

    {
        WidgetStateGuard state(0);
        if (!state || !m_cameraMipiConfigured || qtdCameraMipi == 0) return;
    }

    if (!m_camera.isOpened() || !m_camera.isCaptureStarted())
    {
        return;
    }

    if (!m_camera.captureFrame())
    {
        return;
    }

    ESPVideoBufferClass *buffer = m_camera.buffer();
    if (!buffer)
    {
        m_camera.releaseFrame();
        return;
    }

    if (buffer->data() != nullptr)
    {
        publishCameraFrameCopy((const uint16_t *)buffer->data(), buffer->getWidth(), buffer->getHeight());
    }
    const bool configOpen = WidgetBase::usingKeyboard;
    if (!configOpen && m_transactionSemaphore != nullptr && xSemaphoreTakeRecursive(m_transactionSemaphore, 0) == pdTRUE)
    {
        if (!WidgetBase::usingKeyboard)
        {
            updateCameraMipi(buffer);
        }
        xSemaphoreGiveRecursive(m_transactionSemaphore);
    }
    m_camera.releaseFrame();
#endif
}

/**
 * @brief Abre teclado pedido por onClick na tarefa de UI.
 */
void DisplayWX::serviceRequestedInputs()
{
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    serviceCameraConfig();
#endif
    if (WidgetBase::usingKeyboard)
    {
#if defined(DFK_NUMBERBOX)
        m_pendingNumberBox.store(nullptr, std::memory_order_release);
#endif
#if defined(DFK_TEXTBOX)
        m_pendingTextBox.store(nullptr, std::memory_order_release);
#endif
        return;
    }

#if defined(DFK_NUMBERBOX)
    NumberBox *numberField = m_pendingNumberBox.exchange(nullptr, std::memory_order_acq_rel);
    if (numberField != nullptr && numpad)
    {
        numpad->open(numberField);
        m_ignoreOpeningTouch = true;
        m_numpadActive = true;
        m_numpadTouchWasDown = false;
        return;
    }
#endif

#if defined(DFK_TEXTBOX)
    TextBox *textField = m_pendingTextBox.exchange(nullptr, std::memory_order_acq_rel);
    if (textField != nullptr && keyboard)
    {
        keyboard->open(textField);
        m_ignoreOpeningTouch = true;
#if defined(DFK_NUMBERBOX)
        m_numpadActive = false;
#endif
    }
#endif
}

/**
 * @brief Main task loop
 */
void DisplayWX::displaywxTask()
{
    if (m_stopTask.load())
    {
        return;
    }

    // ESP_LOGD(TAG, "Loop task started");

    uint32_t startTime = millis();

    if (!m_transactionSemaphore)
    {
        ESP_LOGE(TAG, "Transaction semaphore not initialized in displaywxTask");
        vTaskDelay(pdMS_TO_TICKS(1));
        return;
    }

    // Callbacks stay outside the draw mutex so they can call startCustomDraw().
    processCallback();
    if (m_stopTask.load()) return;
    WidgetStateGuard state(0);
    if (!state) return;

    // Process touch events
#if defined(HAS_TOUCH)
    uint16_t xTouch = 0, yTouch = 0;
    int zPressure;
    bool hasTouch = false;
    uint8_t gesture = 0;
    UNUSED(gesture)

#if defined(DISP_DEFAULT)
    if (touchExterno)
    {
        hasTouch = touchExterno && (touchExterno->getTouch(&xTouch, &yTouch, &zPressure));
        gesture = hasTouch ? touchExterno->getGesture() : 0;
    }
#else
    hasTouch = false;
    gesture = 0;
#endif

    if (m_autoClickActive && millis() - m_autoClickStartedMs >= m_intervalMs)
    {
        m_autoClickActive = false;
        hasTouch = true;
        xTouch = m_xAutoClick;
        yTouch = m_yAutoClick;
        gesture = 0;
        Serial.printf("Simulating click at (%i, %i)\n", xTouch, yTouch);
    }

    serviceRequestedInputs();
    processTouchStatus(hasTouch, xTouch, yTouch);
    serviceKeyboard(hasTouch, xTouch, yTouch);
    serviceNumpad(hasTouch, xTouch, yTouch);
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
    serviceCameraRoi(hasTouch, xTouch, yTouch);
#endif

    if (hasTouch)
    {

        // processTouchEvent(xTouch, yTouch, zPressure, gesture);
    }
    else
    {
        // ESP_LOGD(TAG, "No touch detected");
    }
#endif

    if (!WidgetBase::usingKeyboard)
    {
        if (xSemaphoreTakeRecursive(m_transactionSemaphore, 0) != pdTRUE)
        {
            return;
        }

        if (functionLoadScreen_t requested = WidgetBase::loadScreen.exchange(nullptr)) {
            m_lastScreen = requested;
            requested();
        }

        updateWidgets();

#if defined(DFK_MONO_ADAFRUIT)
        if (WidgetBase::objTFT)
        {
            WidgetBase::objTFT->display();
        }
#endif

        xSemaphoreGiveRecursive(m_transactionSemaphore);
    }

    // Calculate and log execution time
    startTime = millis() - startTime;

    if (startTime >= MIN_LOOPTASK_TIME_LOG)
    {
        ESP_LOGD(TAG, "displaywxTask finished: %lu ms\n", startTime);
    }

    // vTaskDelay(pdMS_TO_TICKS(1));
}

/**
 * @brief Touch event task callback function
 * @param pvParameters Task parameters
 */
void DisplayWX::TaskEventoTouch(void *pvParameters)
{
    auto *self = static_cast<DisplayWX*>(pvParameters);
    if (!self) { vTaskDelete(nullptr); return; }
    //(void)pvParameters;

    // vTaskDelay(pdMS_TO_TICKS(3000));
    ESP_LOGD(TAG, "TaskEventoTouch created");

#if defined(HAS_TOUCH)
    {
        WidgetStateGuard state;
        if (self->touchExterno) self->touchExterno->armInterruptNotify(xTaskGetCurrentTaskHandle());
    }
#endif

    for (;;)
    {
        if (self && self->m_stopTask.load())
        {
            self->stopUiTaskAndDelete();
        }

        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(30));

        if (self && self->m_stopTask.load())
        {
            self->stopUiTaskAndDelete();
        }

        if (self)
        {
            self->displaywxTask();
        }

#if defined(DFK_ENABLE_DIAGNOSTICS)
        static uint32_t lastStackCheckMs = 0;
        static bool warnedLowStack = false;
        const uint32_t nowMs = millis();
        if ((nowMs - lastStackCheckMs) >= DFK_UI_STACK_LOG_PERIOD_MS)
        {
            lastStackCheckMs = nowMs;
            const UBaseType_t freeBytes = uxTaskGetStackHighWaterMark(nullptr);
            ESP_LOGD(TAG, "UI task stack high water mark: %u bytes free", static_cast<unsigned>(freeBytes));
            if (!warnedLowStack && freeBytes < DFK_UI_STACK_WARN_BYTES)
            {
                warnedLowStack = true;
                ESP_LOGW(TAG, "UI task stack margin is %u bytes", static_cast<unsigned>(freeBytes));
            }
             // Memoria disponivel para novas alocacoes.
            logMemoriaSistema();

            // Estatisticas de execucao e de pilha das tarefas.
            printRunningTasks(Serial);
        }
#endif
        if (self->m_watchdogInitialized.load()) esp_task_wdt_reset();
    }
}



/**
 * @brief Returns the touch event task handle
 * @return Task handle
 */
#if defined(HAS_CAMERA_MIPI) && defined(DFK_CAMERA_MIPI)
void DisplayWX::stopCameraTaskAndDelete()
{
    m_camera.releaseFrame();
    m_cameraTaskStopped.store(true);
    for (;;) vTaskSuspend(nullptr);
}

void DisplayWX::TaskCamera(void *pvParameters)
{
    auto *self = static_cast<DisplayWX*>(pvParameters);
    if (!self) { vTaskDelete(nullptr); return; }
    for (;;) {
        if (self->m_stopTask.load()) self->stopCameraTaskAndDelete();
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(self->cameraPreviewWaitMs()));
        if (self->m_stopTask.load()) self->stopCameraTaskAndDelete();
        self->cameraTask();
    }
}
#endif

TaskHandle_t DisplayWX::getTaskHandle() const
{
    WidgetStateGuard state;
    return m_hndTaskEventoTouch;
}

/** @brief Enables touch log */
void DisplayWX::enableTouchLog()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_debugTouch = true;
#if defined(HAS_TOUCH)
    if (touchExterno)
    {
        touchExterno->setLogMessages(true);
    }
#endif
}

/** @brief Disables touch log */
void DisplayWX::disableTouchLog()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    m_debugTouch = false;
#if defined(HAS_TOUCH)
    if (touchExterno)
    {
        touchExterno->setLogMessages(false);
    }
#endif
}

#if defined(DFK_TOUCH_XPT2046) && defined(HAS_TOUCH)

/**
 * @brief Checks and performs touch calibration
 */
void DisplayWX::checkCalibration()
{
#if CALIBRATE_POINTS == 9
    checkCalibrationNinePoints();
#else
#if defined(HAS_TOUCH)
    if (!WidgetBase::objTFT)
    {
        Serial.println("Define WidgetBase::objTFT before use this function");
        return;
    }
    else
    {
        Serial.println("Continuing calibration check");
    }
    if (!touchExterno)
    {
        Serial.println("Touch externo not defined");
        return;
    }

    const uint8_t lengthCalibrationPoints = 4;
    const uint8_t raioDoMarcador = 20;
    const uint32_t corDoFundo = CFK_WHITE;
    const uint32_t corDoMarcador = CFK_RED;
    CalibrationPoint_t dados[lengthCalibrationPoints];
    memset(dados, 0, sizeof(dados));

    m_configs.begin("iniciais", false);                         // Abre o namespace 'iniciais' para leitura e gravação
    bool jaCalibrado = m_configs.getBool("jaCalibrado", false); // carrega a flag de calibração prévia
    uint8_t savedRotation = m_configs.getUChar("rotation", 255);
    /*if (savedRotation != touchExterno->getRotation())
    {
        jaCalibrado = false;
    }*/

    Serial.printf("saved rotation: %i\n", savedRotation);

    if (m_configs.isKey("CALIB"))
    {
        m_configs.getBytes("CALIB", dados, sizeof(dados));
    }

    // Define a mensagem
    WidgetBase::objTFT->fillScreen(corDoFundo);
    // WidgetBase::objTFT->setTextDatum(CC_DATUM);
    WidgetBase::objTFT->setTextColor(corDoMarcador, corDoFundo);
    if (!jaCalibrado)
    {
        // WidgetBase::objTFT->setRotation(0);
        WidgetBase::objTFT->setRotation(m_rotationScreen);
        uint16_t widthScreen = m_widthScreen;   // WidgetBase::objTFT->width();
        uint16_t heightScreen = m_heightScreen; // WidgetBase::objTFT->height();
        Serial.printf("Dimensao da tela: %i x %i\n", widthScreen, heightScreen);

        Serial.println("recalibrando");

        // uint16_t widthScreen = touchExterno ? touchExterno->getWidthScreen() : WidgetBase::objTFT->width();
        // uint16_t heightScreen = touchExterno ? touchExterno->getHeightScreen() : WidgetBase::objTFT->height();

        const char *msg = "Starting calibration";

        TextBound_t retorno;
        WidgetBase::objTFT->getTextBounds(msg, 0, 0, &retorno.x, &retorno.y, &retorno.width, &retorno.height);

        WidgetBase::objTFT->setCursor(widthScreen / 2 - retorno.width / 2, heightScreen / 4 - retorno.height / 2);
        WidgetBase::objTFT->print(msg);
        // Dimensao da tela
        Serial.printf("Dimensao da tela: %i x %i\n", widthScreen, heightScreen);

        Rect_t rectScreen = {0, 0, widthScreen, heightScreen};

        // Executar calibração e teste de tela, reportar valores de calibração na tela
        // touchExterno->calibrateTouch(dadosDeCalibracao, corDaLinha, corFundoDaCaixa, tamanhoDaCaixa);

        touchExterno->calibrateTouchStruct(dados, lengthCalibrationPoints, &rectScreen, corDoMarcador, corDoFundo, raioDoMarcador);
        m_configs.putBool("jaCalibrado", true); // Salva a flag de calibração prévia
        // configs.putBytes("calib", dados, sizeof(dados));
        Serial.printf("Total size struct: %u bytes\n", sizeof(CalibrationPoint_t));
        Serial.printf("Total size calibration data: %u bytes\n", sizeof(dados));
        if (dados)
        {
            uint8_t bytesCalib[sizeof(dados)];
            memcpy(bytesCalib, dados, 4 * sizeof(CalibrationPoint_t));
            m_configs.putBytes("CALIB", bytesCalib, sizeof(dados));
            m_configs.putUChar("rotation", touchExterno->getRotation());
            for (uint8_t i = 0; i < 4; i++)
            {
                Serial.printf("Calibrado Tela: %i x %i = Touch: %i x %i\n", dados[i].xScreen, dados[i].yScreen, dados[i].xTouch, dados[i].yTouch);
            }
        }
        // WidgetBase::objTFT->setCursor(widthScreen / 2 - retorno.width / 2, heightScreen / 4 - retorno.height / 2);
        // WidgetBase::objTFT->print("Calibrated");
    }
    else
    {
        Serial.println("ja calibrado");
        for (uint8_t i = 0; i < 4; i++)
        {
            Serial.printf("Calibrado Tela: %i x %i = Touch: %i x %i\n", dados[i].xScreen, dados[i].yScreen, dados[i].xTouch, dados[i].yTouch);
        }
    }
    m_configs.end();
    // Ajustar os valores de calibração da tela
    touchExterno->setCalibration(dados);
    Serial.println("Calibration OK");

    // WidgetBase::objTFT->setTouch(dadosDeCalibracao);
    WidgetBase::objTFT->fillScreen(0xffff);
    const char *msg2 = "Calibration done";

    TextBound_t boundsMsg2;
    WidgetBase::objTFT->getTextBounds(msg2, 0, 0, &boundsMsg2.x, &boundsMsg2.y, &boundsMsg2.width, &boundsMsg2.height);

    WidgetBase::objTFT->setCursor(m_widthScreen / 2 - boundsMsg2.width / 2, m_heightScreen / 2 - boundsMsg2.height / 2);
    WidgetBase::objTFT->print(msg2);
    vTaskDelay(pdMS_TO_TICKS(1000));
    WidgetBase::objTFT->fillScreen(CFK_BLACK);
    WidgetBase::objTFT->setRotation(touchExterno->getRotation());
#else
    ESP_LOGW(TAG, "TOUCH_CS wasnt defined on TFT_eSPI library.");
#endif
#endif
}

#if CALIBRATE_POINTS == 9
void DisplayWX::checkCalibrationNinePoints()
{
    if (!WidgetBase::objTFT)
    {
        Serial.println("Define WidgetBase::objTFT before use this function");
        return;
    }
    if (!touchExterno)
    {
        Serial.println("Touch externo not defined");
        return;
    }
    if (m_widthScreen <= 0 || m_heightScreen <= 0)
    {
        Serial.println("Screen size not defined");
        return;
    }

    CalibrationPoint_t dados[9];
    memset(dados, 0, sizeof(dados));

    m_configs.begin("iniciais", false);
    bool alreadyCalibrated = m_configs.getBool("jaCalibrado9", false);
    if (m_configs.isKey("CALIB9"))
    {
        m_configs.getBytes("CALIB9", dados, sizeof(dados));
    }

    WidgetBase::objTFT->fillScreen(CFK_WHITE);
    WidgetBase::objTFT->setTextColor(CFK_RED, CFK_WHITE);
    if (!alreadyCalibrated)
    {
        WidgetBase::objTFT->setRotation(m_rotationScreen);
        uint16_t widthScreen = (uint16_t)m_widthScreen;
        uint16_t heightScreen = (uint16_t)m_heightScreen;
        Serial.printf("Dimensao da tela: %u x %u\n", widthScreen, heightScreen);
        Serial.println("recalibrando 9 pontos");
        bool calibrated = touchExterno->calibrateTouchNine(dados, widthScreen, heightScreen, CFK_RED, CFK_WHITE);
        if (!calibrated)
        {
            m_configs.end();
            WidgetBase::objTFT->fillScreen(CFK_WHITE);
            WidgetBase::objTFT->setTextColor(CFK_RED, CFK_WHITE);
            WidgetBase::objTFT->setCursor(0, m_heightScreen / 2);
            WidgetBase::objTFT->print("Calibration failed");
            vTaskDelay(pdMS_TO_TICKS(1500));
            WidgetBase::objTFT->fillScreen(CFK_BLACK);
            WidgetBase::objTFT->setRotation(touchExterno->getRotation());
            return;
        }
        m_configs.putBytes("CALIB9", dados, sizeof(dados));
        m_configs.putUChar("rotation9", touchExterno->getRotation());
        m_configs.putBool("jaCalibrado9", true);
        for (uint8_t index = 0; index < 9; index++)
        {
            Serial.printf("Calibrado9 Tela: %u x %u = Touch: %d x %d\n", dados[index].xScreen, dados[index].yScreen, dados[index].xTouch, dados[index].yTouch);
        }
    }
    else
    {
        Serial.println("ja calibrado (9)");
        for (uint8_t index = 0; index < 9; index++)
        {
            Serial.printf("Calibrado9 Tela: %u x %u = Touch: %d x %d\n", dados[index].xScreen, dados[index].yScreen, dados[index].xTouch, dados[index].yTouch);
        }
    }
    m_configs.end();
    touchExterno->setCalibration(dados);
    Serial.println("Calibration OK");
    WidgetBase::objTFT->fillScreen(0xffff);
    const char *doneMessage = "Calibration done";
    TextBound_t bounds;
    WidgetBase::objTFT->getTextBounds(doneMessage, 0, 0, &bounds.x, &bounds.y, &bounds.width, &bounds.height);
    WidgetBase::objTFT->setCursor(m_widthScreen / 2 - bounds.width / 2, m_heightScreen / 2 - bounds.height / 2);
    WidgetBase::objTFT->setTextColor(CFK_RED, CFK_WHITE);
    WidgetBase::objTFT->print(doneMessage);
    vTaskDelay(pdMS_TO_TICKS(1000));
    WidgetBase::objTFT->fillScreen(CFK_BLACK);
    WidgetBase::objTFT->setRotation(touchExterno->getRotation());
}
#endif

/**
 * @brief Forces a new touch calibration
 */
void DisplayWX::recalibrate()
{
    m_configs.begin("iniciais", false);
#if CALIBRATE_POINTS == 9
    m_configs.putBool("jaCalibrado9", false);
#else
    // bool jaCalibrado = configs.getBool("jaCalibrado", false);
    m_configs.putBool("jaCalibrado", false);
#endif
    m_configs.end();
    // ESP.restart();
}
#endif

#if defined(USING_GRAPHIC_LIB)
void DisplayWX::printText(const char *_texto, uint16_t _x, uint16_t _y, uint8_t _datum, uint16_t _colorText, uint16_t _colorPadding, const GFXfont *_font)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    printText(_texto, _x, _y, _datum, _colorText, _colorPadding, _font, {0, 0, 0, 0});
}

void DisplayWX::printText(const char *_texto, uint16_t _x, uint16_t _y, uint8_t _datum, uint16_t _colorText, uint16_t _colorPadding, const GFXfont *_font, const TextBound_t &_background, bool _fillBackground)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return;
    CHECK_TFT_VOID
    if (!_texto) return;
    if (_font)
    {
        WidgetBase::objTFT->setFont(_font);
    }
    else
    {
        WidgetBase::setFontNull();
    }

    WidgetBase::objTFT->setTextWrap(false);
    WidgetBase::recalculateTextPosition(_texto, &_x, &_y, _datum);
    if (_fillBackground) {
        TextBound_t area = _background;
        if (!area.width || !area.height)
            WidgetBase::objTFT->getTextBounds(_texto, _x, _y, &area.x, &area.y, &area.width, &area.height);
        WidgetBase::objTFT->fillRect(area.x, area.y, area.width, area.height, _colorPadding);
    }
    // GFX custom fonts do not consistently support the two-color print API.
    // Fill once above, then draw only the glyphs without backend-specific padding.
    WidgetBase::objTFT->setTextColor(_colorText);
    WidgetBase::objTFT->setCursor(_x, _y);
    WidgetBase::objTFT->print(_texto);
    WidgetBase::setFontNull();
}
#endif
/**
 * @brief Updates circular bars (optimized for current screen)
 */
void DisplayWX::updateCircularBar()
{
#ifdef DFK_CIRCULARBAR
    if (!m_circularBarConfigured)
        return;

    for (uint32_t indice = 0; indice < qtdCircularBar; indice++)
    {
        // Skip widgets not on current screen
        if (!arrayCircularBar[indice]->showingMyScreen())
            continue;

        arrayCircularBar[indice]->redraw();
    }
#endif
}

/**
 * @brief Updates gauges (optimized for current screen)
 */
void DisplayWX::updateGauge()
{
#ifdef DFK_GAUGE
    if (!m_gaugeConfigured)
        return;

    for (uint32_t indice = 0; indice < qtdGauge; indice++)
    {
        // Skip widgets not on current screen
        if (!arrayGauge[indice]->showingMyScreen())
            continue;

        arrayGauge[indice]->redraw();
    }
#endif
}

/**
 * @brief Updates labels (optimized for current screen)
 */
void DisplayWX::updateLabel()
{
#ifdef DFK_LABEL
    if (!m_labelConfigured)
        return;

    for (uint32_t indice = 0; indice < qtdLabel; indice++)
    {
        // Skip widgets not on current screen
        if (!arrayLabel[indice]->showingMyScreen())
            continue;

        arrayLabel[indice]->redraw();
    }
#endif
}

/**
 * @brief Updates LEDs (optimized for current screen)
 */
void DisplayWX::updateLed()
{
#ifdef DFK_LED
    if (!m_ledConfigured)
        return;

    for (uint32_t indice = 0; indice < qtdLed; indice++)
    {
        // Skip widgets not on current screen
        if (!arrayLed[indice]->showingMyScreen())
            continue;

        arrayLed[indice]->redraw();
    }
#endif
}

/**
 * @brief Updates line charts
 */
void DisplayWX::updateLineChart()
{
#ifdef DFK_LINECHART
    if (m_lineChartConfigured)
    {
        for (uint32_t indice = 0; indice < qtdLineChart; indice++)
        {
            if (!arrayLineChart[indice]->showingMyScreen())
                continue;
            arrayLineChart[indice]->redraw();
        }
    }
#endif
}

/**
 * @brief Updates vertical bars
 */
void DisplayWX::updateVBar()
{
#ifdef DFK_VBAR
    if (m_vBarConfigured)
    {
        for (uint32_t indice = 0; indice < qtdVBar; indice++)
        {
            if (!arrayVBar[indice]->showingMyScreen())
                continue;
            arrayVBar[indice]->redraw();
        }
    }
#endif
}

#if defined(DFK_CAMERA_MIPI) && defined(HAS_CAMERA_MIPI)
static ppa_srm_rotation_angle_t cameraPpaAngle(uint8_t rotation)
{
    if (rotation == 1)
    {
        return PPA_SRM_ROTATION_ANGLE_270;
    }
    if (rotation == 2)
    {
        return PPA_SRM_ROTATION_ANGLE_180;
    }
    if (rotation == 3)
    {
        return PPA_SRM_ROTATION_ANGLE_90;
    }
    return PPA_SRM_ROTATION_ANGLE_0;
}

static void applyCameraMirrors(ppa_srm_oper_config_t *op, bool mirrorX, bool mirrorY)
{
    op->mirror_x = mirrorX;
    op->mirror_y = mirrorY;
}

struct CameraRoiMeasure {
    bool valid;
    bool centerMoved;
    int16_t centerX;
    int16_t centerY;
    uint32_t cropX;
    uint32_t cropY;
    uint32_t cropW;
    uint32_t cropH;
    uint32_t scaleNum;
    uint8_t zoomUsed;
};

struct CameraFit {
    bool valid;
    uint32_t scaleNum;
    uint32_t outW;
    uint32_t outH;
    int destX;
    int destY;
};

static uint32_t ppaScaleDenom()
{
    return PPA_LL_SRM_SCALING_FRAG_MAX;
}

static uint32_t ppaScaleNumMax()
{
    const uint32_t frag = ppaScaleDenom();
    const uint32_t integerMax = PPA_LL_SRM_SCALING_INT_MAX - 1u;
    return integerMax * frag + (frag - 1u);
}

static uint32_t ppaScaledPixels(uint32_t in_pixels, uint32_t scale_num)
{
    return (in_pixels * scale_num) / ppaScaleDenom();
}

static uint32_t evenDown(uint32_t value)
{
    return value & ~1u;
}

#if defined(CONFIG_IDF_TARGET_ESP32P4)
static bool cameraBlitUsesNativeFb(Arduino_DSI_Display *dsi)
{
    return dsi != nullptr && dsi->getFramebuffer() != nullptr;
}
#else
static bool cameraBlitUsesNativeFb(void *dsi)
{
    (void)dsi;
    return false;
}
#endif

static void zoomedAspectLimit(uint32_t frameW, uint32_t frameH, uint32_t destW, uint32_t destH, uint8_t zoom, uint32_t *limitW, uint32_t *limitH)
{
    uint32_t maxW = evenDown(frameW);
    uint32_t maxH = evenDown(frameH);
    if (destW < 2 || destH < 2)
    {
        *limitW = maxW < 2 ? 2 : maxW;
        *limitH = maxH < 2 ? 2 : maxH;
        return;
    }
    if ((uint64_t)maxW * destH > (uint64_t)maxH * destW)
    {
        maxW = evenDown((uint32_t)(((uint64_t)maxH * destW) / destH));
    }
    else
    {
        maxH = evenDown((uint32_t)(((uint64_t)maxW * destH) / destW));
    }
    if (maxW < 2)
    {
        maxW = 2;
    }
    if (maxH < 2)
    {
        maxH = 2;
    }
    if (zoom < 1)
    {
        zoom = 1;
    }
    uint32_t cropW = evenDown(maxW / zoom);
    uint32_t cropH = evenDown(maxH / zoom);
    if (cropW < 2)
    {
        cropW = 2;
    }
    if (cropH < 2)
    {
        cropH = 2;
    }
    if (cropW > maxW)
    {
        cropW = maxW;
    }
    if (cropH > maxH)
    {
        cropH = maxH;
    }
    *limitW = cropW;
    *limitH = cropH;
}

static bool exactScaledCrop(uint32_t limitW, uint32_t limitH, uint32_t destW, uint32_t destH, uint32_t scaleMax, uint32_t *cropW, uint32_t *cropH, uint32_t *scaleNum)
{
    const uint32_t frag = ppaScaleDenom();
    if (limitW < 2 || limitH < 2 || destW < 2 || destH < 2 || frag == 0)
    {
        return false;
    }
    const uint32_t productW = destW * frag;
    const uint32_t productH = destH * frag;
    uint32_t nMinW = (productW + limitW - 1u) / limitW;
    uint32_t nMinH = (productH + limitH - 1u) / limitH;
    uint32_t n = (nMinW > nMinH) ? nMinW : nMinH;
    if (n == 0)
    {
        n = 1;
    }
    uint32_t nMax = scaleMax;
    const uint32_t nMaxW = productW / 2u;
    const uint32_t nMaxH = productH / 2u;
    if (nMaxW < nMax)
    {
        nMax = nMaxW;
    }
    if (nMaxH < nMax)
    {
        nMax = nMaxH;
    }
    while (n <= nMax)
    {
        const bool divides = (productW % n) == 0 && (productH % n) == 0;
        const uint32_t cw = divides ? (productW / n) : 0;
        const uint32_t ch = divides ? (productH / n) : 0;
        const bool exact = divides && (cw % 2u) == 0 && (ch % 2u) == 0 && cw <= limitW && ch <= limitH && cw >= 2 && ch >= 2 && ppaScaledPixels(cw, n) == destW && ppaScaledPixels(ch, n) == destH;
        if (exact)
        {
            *cropW = cw;
            *cropH = ch;
            *scaleNum = n;
            return true;
        }
        n++;
    }
    return false;
}

static CameraRoiMeasure measureCameraRoi(uint32_t frameW, uint32_t frameH, uint32_t destW, uint32_t destH, int16_t centerX, int16_t centerY, uint8_t zoom, uint8_t rotation, bool nativeOriented)
{
    CameraRoiMeasure result = {};
    result.centerX = centerX;
    result.centerY = centerY;
    destW = evenDown(destW);
    destH = evenDown(destH);
    if (frameW < 2 || frameH < 2 || destW < 2 || destH < 2)
    {
        return result;
    }
    uint32_t targetW = destW;
    uint32_t targetH = destH;
    // SPI preview: buffer is logical, so odd rotation needs swapped target before PPA rotate.
    // DSI native FB: PPA rotates into panel orientation; target stays logical dest size.
    if ((rotation % 2u) != 0u && !nativeOriented)
    {
        targetW = destH;
        targetH = destW;
    }
    if (zoom < 1)
    {
        zoom = 1;
    }
    const uint32_t scaleMax = ppaScaleNumMax();
    uint8_t used = zoom;
    while (true)
    {
        uint32_t limitW = 0;
        uint32_t limitH = 0;
        uint32_t cropW = 0;
        uint32_t cropH = 0;
        uint32_t scaleNum = 0;
        zoomedAspectLimit(frameW, frameH, targetW, targetH, used, &limitW, &limitH);
        if (exactScaledCrop(limitW, limitH, targetW, targetH, scaleMax, &cropW, &cropH, &scaleNum))
        {
            const bool unresolved = centerX < 0 || centerY < 0;
            int32_t cx = unresolved && centerX < 0 ? (int32_t)(frameW / 2u) : centerX;
            int32_t cy = unresolved && centerY < 0 ? (int32_t)(frameH / 2u) : centerY;
            if (centerX < 0)
            {
                cx = (int32_t)(frameW / 2u);
            }
            if (centerY < 0)
            {
                cy = (int32_t)(frameH / 2u);
            }
            int32_t x = cx - (int32_t)cropW / 2;
            int32_t y = cy - (int32_t)cropH / 2;
            bool clamped = x < 0 || y < 0 || x + (int32_t)cropW > (int32_t)frameW || y + (int32_t)cropH > (int32_t)frameH;
            if (x < 0)
            {
                x = 0;
            }
            if (y < 0)
            {
                y = 0;
            }
            if (x + (int32_t)cropW > (int32_t)frameW)
            {
                x = (int32_t)frameW - (int32_t)cropW;
            }
            if (y + (int32_t)cropH > (int32_t)frameH)
            {
                y = (int32_t)frameH - (int32_t)cropH;
            }
            if (x < 0)
            {
                x = 0;
            }
            if (y < 0)
            {
                y = 0;
            }
            x = (int32_t)evenDown((uint32_t)x);
            y = (int32_t)evenDown((uint32_t)y);
            if (x + (int32_t)cropW > (int32_t)frameW && x >= 2)
            {
                x -= 2;
                clamped = true;
            }
            if (y + (int32_t)cropH > (int32_t)frameH && y >= 2)
            {
                y -= 2;
                clamped = true;
            }
            result.valid = true;
            result.cropX = (uint32_t)x;
            result.cropY = (uint32_t)y;
            result.cropW = cropW;
            result.cropH = cropH;
            result.scaleNum = scaleNum;
            result.zoomUsed = used;
            result.centerMoved = unresolved || clamped;
            if (result.centerMoved)
            {
                result.centerX = (int16_t)(x + (int32_t)cropW / 2);
                result.centerY = (int16_t)(y + (int32_t)cropH / 2);
            }
            return result;
        }
        if (used == 1)
        {
            return result;
        }
        used--;
    }
}

static CameraFit fitCameraView(uint32_t srcW, uint32_t srcH, uint8_t rotation, int areaX, int areaY, uint32_t areaW, uint32_t areaH, bool nativeOriented)
{
    CameraFit fit = {};
    uint32_t viewW = srcW;
    uint32_t viewH = srcH;
    if ((rotation % 2u) != 0u && !nativeOriented)
    {
        viewW = srcH;
        viewH = srcW;
    }
    if (viewW < 2 || viewH < 2 || areaW < 2 || areaH < 2)
    {
        return fit;
    }
    const uint32_t frag = ppaScaleDenom();
    const uint32_t scaleMax = ppaScaleNumMax();
    uint32_t nW = (areaW * frag) / viewW;
    uint32_t nH = (areaH * frag) / viewH;
    uint32_t n = nW < nH ? nW : nH;
    if (n > scaleMax)
    {
        n = scaleMax;
    }
    if (n == 0)
    {
        n = 1;
    }
    while (n > 0)
    {
        const uint32_t outW = (viewW * n) / frag;
        const uint32_t outH = (viewH * n) / frag;
        const bool fits = (outW % 2u) == 0 && (outH % 2u) == 0 && outW >= 2 && outH >= 2 && outW <= areaW && outH <= areaH && n <= scaleMax;
        if (fits)
        {
            fit.valid = true;
            fit.scaleNum = n;
            fit.outW = outW;
            fit.outH = outH;
            fit.destX = areaX + (int)((areaW - outW) / 2u);
            fit.destY = areaY + (int)((areaH - outH) / 2u);
            return fit;
        }
        if (n == 1)
        {
            return fit;
        }
        n--;
    }
    return fit;
}

static void mapCapturePoint(int32_t x, int32_t y, uint32_t frameW, uint32_t frameH, uint8_t rotation, bool mirrorX, bool mirrorY, int32_t *outX, int32_t *outY)
{
    if (mirrorX)
    {
        x = (int32_t)frameW - 1 - x;
    }
    if (mirrorY)
    {
        y = (int32_t)frameH - 1 - y;
    }
    if (rotation == 1)
    {
        *outX = y;
        *outY = (int32_t)frameW - 1 - x;
        return;
    }
    if (rotation == 2)
    {
        *outX = (int32_t)frameW - 1 - x;
        *outY = (int32_t)frameH - 1 - y;
        return;
    }
    if (rotation == 3)
    {
        *outX = (int32_t)frameH - 1 - y;
        *outY = x;
        return;
    }
    *outX = x;
    *outY = y;
}

static void cameraNativeOffset(uint8_t rotation, int native_w, int native_h, int x, int y, uint32_t w, uint32_t h, uint32_t *native_x, uint32_t *native_y)
{
    // Mesmo mapa de Arduino_DSI_Display::writePixelPreclipped: (0,0) lógico = canto superior esquerdo.
    if (rotation == 1)
    {
        *native_x = (uint32_t)(native_w - y - (int)h);
        *native_y = (uint32_t)x;
        return;
    }
    if (rotation == 2)
    {
        *native_x = (uint32_t)(native_w - x - (int)w);
        *native_y = (uint32_t)(native_h - y - (int)h);
        return;
    }
    if (rotation == 3)
    {
        *native_x = (uint32_t)y;
        *native_y = (uint32_t)(native_h - x - (int)w);
        return;
    }
    *native_x = (uint32_t)x;
    *native_y = (uint32_t)y;
}

static void syncCameraFramebufferCache(uint16_t *fb, size_t fb_bytes)
{
    // Acquire DMA output; writing stale cache back would erase the image.
    esp_cache_msync(fb, fb_bytes, ESP_CACHE_MSYNC_FLAG_DIR_M2C);
}

bool DisplayWX::blitCameraDmaFullScreen(const uint16_t *src, uint32_t cam_w, uint32_t cam_h)
{
    if (!WidgetBase::objTFT) return false;
    return blitCameraDmaCropped(src, cam_w, cam_h, 0, 0,
        WidgetBase::objTFT->width(), WidgetBase::objTFT->height(),
        0, 0, cam_w & ~1u, cam_h & ~1u, ppaScaleDenom());
}

bool DisplayWX::ensureCameraPreview(uint32_t w, uint32_t h)
{
    size_t pixels = 0, bytes = 0, capacity = 0;
    if (!w || !h || !dwx_size_mul(w, h, &pixels) ||
        !dwx_size_mul(pixels, sizeof(uint16_t), &bytes) ||
        !dwx_align_up(bytes, 128, &capacity) || capacity > DFK_CAMERA_MAX_BYTES) return false;
    if (m_cameraPreviewFb && m_cameraPreviewFbBytes >= capacity) return true;
    uint16_t *replacement = (uint16_t *)heap_caps_aligned_alloc(128, capacity, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!replacement) replacement = (uint16_t *)heap_caps_aligned_alloc(128, capacity, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!replacement) return false;
    heap_caps_free(m_cameraPreviewFb);
    m_cameraPreviewFb = replacement;
    m_cameraPreviewFbBytes = capacity;
    return true;
}

void DisplayWX::drawCameraOverlay(CameraMipi *widget, bool fullScreen, bool showFps)
{
    if (!widget || !WidgetBase::objTFT)
    {
        return;
    }
    if (!showFps && !widget->showZoomLevel())
    {
        return;
    }
    const int16_t x = fullScreen ? 8 : (int16_t)(widget->getXPos() + 8);
    const int16_t y = fullScreen ? 8 : (int16_t)(widget->getYPos() + 8);
    WidgetBase::setFontNull();
    WidgetBase::objTFT->setTextSize(1);
    WidgetBase::objTFT->setTextColor(CFK_WHITE);
    int16_t textY = y;
    if (showFps)
    {
        char line[12];
        const unsigned fps = widget->fps();
        snprintf(line, sizeof(line), "%u fps", fps);
        WidgetBase::objTFT->setCursor(x, y);
        WidgetBase::objTFT->print(line);
        textY = (int16_t)(y + 12);
    }
    if (!widget->showZoomLevel())
    {
        return;
    }
    WidgetBase::objTFT->setCursor(x, textY);
    WidgetBase::objTFT->print(widget->zoomLabel());
}

bool DisplayWX::blitCameraDmaCropped(const uint16_t *src, uint32_t cam_w, uint32_t cam_h, int x, int y, uint32_t w, uint32_t h, uint32_t crop_x, uint32_t crop_y, uint32_t crop_w, uint32_t crop_h, uint32_t scale_num)
{
    ppa_client_handle_t ppa_srm = m_camera.ppaClient();
    if (!WidgetBase::objTFT || !ppa_srm || !src || cam_w == 0 || cam_h == 0)
    {
        return false;
    }
    if (w == 0 || h == 0)
    {
        return false;
    }

    uint32_t display_w = (uint32_t)WidgetBase::objTFT->width();
    uint32_t display_h = (uint32_t)WidgetBase::objTFT->height();
    uint32_t native_w = display_w;
    uint32_t native_h = display_h;
    if ((m_cameraRotation % 2) != 0)
    {
        native_w = display_h;
        native_h = display_w;
    }

    if (x < 0)
    {
        x = 0;
    }
    if (y < 0)
    {
        y = 0;
    }
    if (x >= (int)display_w || y >= (int)display_h)
    {
        return false;
    }

    uint32_t dest_w = w;
    uint32_t dest_h = h;
    if (x + (int)dest_w > (int)display_w)
    {
        dest_w = display_w - (uint32_t)x;
    }
    if (y + (int)dest_h > (int)display_h)
    {
        dest_h = display_h - (uint32_t)y;
    }
    dest_w &= ~1u;
    dest_h &= ~1u;
    if (dest_w == 0 || dest_h == 0)
    {
        return false;
    }

    if (scale_num == 0 || crop_w < 2 || crop_h < 2 || crop_w > cam_w || crop_h > cam_h || crop_x > cam_w - crop_w || crop_y > cam_h - crop_h)
    {
        return false;
    }
    const float scale = (float)scale_num / (float)ppaScaleDenom();
    float scale_x = scale;
    float scale_y = scale;

    uint16_t *fb = nullptr;
    uint32_t out_pic_w = native_w;
    uint32_t out_pic_h = native_h;
    uint32_t out_x = 0;
    uint32_t out_y = 0;
    size_t fb_bytes = 0;
    bool spi_preview = true;

#if defined(CONFIG_IDF_TARGET_ESP32P4)
    if (m_cameraDsiDisplay)
    {
        fb = m_cameraDsiDisplay->getFramebuffer();
        if (fb && ((uintptr_t)fb % 128u == 0) && (((size_t)native_w * native_h * 2u) % 128u == 0))
        {
            spi_preview = false;
            cameraNativeOffset(m_cameraRotation, (int)native_w, (int)native_h, x, y, dest_w, dest_h, &out_x, &out_y);
            fb_bytes = (size_t)native_w * native_h * sizeof(uint16_t);
        }
    }
#endif

    if (spi_preview)
    {
        if (!ensureCameraPreview(dest_w, dest_h))
        {
            return false;
        }
        fb = m_cameraPreviewFb;
        out_pic_w = dest_w;
        out_pic_h = dest_h;
        out_x = 0;
        out_y = 0;
        fb_bytes = m_cameraPreviewFbBytes;
    }

    // Source is already DMA-visible (capture DMA or snapshot flush).
    // Preserve CPU-written pixels outside this PPA rectangle.
    if (!spi_preview) esp_cache_msync(fb, fb_bytes, ESP_CACHE_MSYNC_FLAG_DIR_C2M);

    ppa_srm_oper_config_t op = {};
    op.in.buffer = src;
    op.in.pic_w = cam_w;
    op.in.pic_h = cam_h;
    op.in.block_w = crop_w;
    op.in.block_h = crop_h;
    op.in.block_offset_x = crop_x;
    op.in.block_offset_y = crop_y;
    op.in.srm_cm = PPA_SRM_COLOR_MODE_RGB565;
    op.out.buffer = fb;
    op.out.buffer_size = fb_bytes;
    op.out.pic_w = out_pic_w;
    op.out.pic_h = out_pic_h;
    op.out.block_offset_x = out_x;
    op.out.block_offset_y = out_y;
    op.out.srm_cm = PPA_SRM_COLOR_MODE_RGB565;
    op.rotation_angle = cameraPpaAngle(m_cameraRotation);
    applyCameraMirrors(&op, m_cameraMirrorX, m_cameraMirrorY);
    op.scale_x = scale_x;
    op.scale_y = scale_y;
    op.mode = PPA_TRANS_MODE_BLOCKING;

    if (ppa_do_scale_rotate_mirror(ppa_srm, &op) != ESP_OK)
    {
        return false;
    }

    if (spi_preview)
    {
        const uintptr_t cache_line = 128;
        uintptr_t start = (uintptr_t)fb & ~(cache_line - 1);
        uintptr_t end = ((uintptr_t)fb + fb_bytes + cache_line - 1) & ~(cache_line - 1);
        size_t aligned = (size_t)(end - start);
        esp_cache_msync((void *)start, aligned, ESP_CACHE_MSYNC_FLAG_DIR_M2C);
        WidgetBase::objTFT->draw16bitRGBBitmap(x, y, fb, (int16_t)dest_w, (int16_t)dest_h);
        return true;
    }

    syncCameraFramebufferCache(fb, fb_bytes);
    return true;
}

static void resolveCameraCenter(CameraMipi *widget, const CameraRoiMeasure &measured)
{
    if (widget != nullptr && measured.centerMoved)
    {
        widget->setCenterPoint(measured.centerX, measured.centerY);
    }
}

static void noteCameraZoom(CameraMipi *widget, const CameraRoiMeasure &measured)
{
    if (widget != nullptr && measured.valid)
    {
        widget->noteZoomClamped(measured.zoomUsed);
    }
}

void DisplayWX::updateCameraMipi(ESPVideoBufferClass *buffer)
{
    if (!m_camera.isReady() || !m_cameraMipiConfigured || !buffer || !buffer->data() || WidgetBase::objTFT == nullptr)
    {
        return;
    }

    const uint16_t *src = (const uint16_t *)buffer->data();
    const uint32_t cam_w = buffer->getWidth();
    const uint32_t cam_h = buffer->getHeight();
#if defined(CONFIG_IDF_TARGET_ESP32P4)
    const bool nativeFb = cameraBlitUsesNativeFb(m_cameraDsiDisplay);
#else
    const bool nativeFb = false;
#endif
    const bool onlyFullScreen = CameraMipi::hasFullScreen();
    if (onlyFullScreen && !m_seenCameraFullScreen)
    {
        m_fullScreenBarsPending = true;
        m_fullScreenFpsWindowMs = 0;
        m_fullScreenFpsCount = 0;
        m_fullScreenFpsShown = 0;
    }
    if (!onlyFullScreen)
    {
        m_seenCameraFullScreen = false;
    }

    for (uint32_t indice = 0; indice < qtdCameraMipi; indice++)
    {
        CameraMipi *widget = arrayCameraMipi[indice];
        if (!widget->showingMyScreen())
        {
            continue;
        }
        if (onlyFullScreen)
        {
            if (!widget->isFullScreen())
            {
                continue;
            }
            m_seenCameraFullScreen = true;
            const uint32_t displayW = evenDown((uint32_t)WidgetBase::objTFT->width());
            const uint32_t displayH = evenDown((uint32_t)WidgetBase::objTFT->height());
            if (!widget->keepZoomOnMaximized())
            {
                m_fullScreenBarsPending = false;
                const CameraRoiMeasure cover = measureCameraRoi(cam_w, cam_h, displayW, displayH, widget->centerPointX(), widget->centerPointY(), widget->getZoomLevel(), m_cameraRotation, nativeFb);
                resolveCameraCenter(widget, cover);
                noteCameraZoom(widget, cover);
                if (!cover.valid)
                {
                    return;
                }
                if (!blitCameraDmaCropped(src, cam_w, cam_h, 0, 0, displayW, displayH, cover.cropX, cover.cropY, cover.cropW, cover.cropH, cover.scaleNum))
                {
                    return;
                }
                drawCameraOverlay(widget, true, false);
                return;
            }
            if (m_fullScreenBarsPending)
            {
                WidgetBase::objTFT->fillScreen(CFK_BLACK);
                m_fullScreenBarsPending = false;
            }
            const CameraRoiMeasure roi = measureCameraRoi(cam_w, cam_h, widget->getWidthPlot(), widget->getHeightPlot(), widget->centerPointX(), widget->centerPointY(), widget->getZoomLevel(), m_cameraRotation, nativeFb);
            resolveCameraCenter(widget, roi);
            noteCameraZoom(widget, roi);
            if (!roi.valid)
            {
                return;
            }
            const CameraFit fit = fitCameraView(roi.cropW, roi.cropH, m_cameraRotation, 0, 0, displayW, displayH, nativeFb);
            if (!fit.valid)
            {
                return;
            }
            if (!blitCameraDmaCropped(src, cam_w, cam_h, fit.destX, fit.destY, fit.outW, fit.outH, roi.cropX, roi.cropY, roi.cropW, roi.cropH, fit.scaleNum))
            {
                return;
            }
            const uint32_t now = millis();
            if (m_fullScreenFpsWindowMs == 0)
            {
                m_fullScreenFpsWindowMs = now;
            }
            m_fullScreenFpsCount++;
            const uint32_t elapsed = now - m_fullScreenFpsWindowMs;
            if (elapsed >= 1000)
            {
                m_fullScreenFpsShown = (uint8_t)((m_fullScreenFpsCount * 1000UL) / elapsed);
                m_fullScreenFpsCount = 0;
                m_fullScreenFpsWindowMs = now;
            }
            drawCameraOverlay(widget, true, false);
            return;
        }
        const uint32_t nowMs = millis();
        if (!widget->isRedrawDue(nowMs))
        {
            continue;
        }
        const CameraRoiMeasure roi = measureCameraRoi(cam_w, cam_h, widget->getWidthPlot(), widget->getHeightPlot(), widget->centerPointX(), widget->centerPointY(), widget->getZoomLevel(), m_cameraRotation, nativeFb);
        resolveCameraCenter(widget, roi);
        noteCameraZoom(widget, roi);
        if (!roi.valid)
        {
            continue;
        }
        const uint32_t destW = evenDown(widget->getWidthPlot());
        const uint32_t destH = evenDown(widget->getHeightPlot());
        if (!blitCameraDmaCropped(src, cam_w, cam_h, widget->getXPlot(), widget->getYPlot(), destW, destH, roi.cropX, roi.cropY, roi.cropW, roi.cropH, roi.scaleNum))
        {
            continue;
        }
        widget->noteRedraw(nowMs);
        drawCameraOverlay(widget, false, widget->showFps());
    }
}

uint32_t DisplayWX::cameraPreviewWaitMs() const
{
    WidgetStateGuard state;
    if (CameraMipi::hasFullScreen())
    {
        return 1;
    }
    uint32_t fastestMs = 0;
    if (arrayCameraMipi != nullptr)
    {
        for (uint32_t indice = 0; indice < qtdCameraMipi; indice++)
        {
            CameraMipi *widget = arrayCameraMipi[indice];
            if (widget == nullptr || !widget->showingMyScreen())
            {
                continue;
            }
            const uint32_t periodMs = 1000u / widget->fps();
            if (fastestMs == 0 || periodMs < fastestMs)
            {
                fastestMs = periodMs;
            }
        }
    }
    if (fastestMs == 0)
    {
        fastestMs = 200;
    }
    return fastestMs;
}

void DisplayWX::releaseCameraFrameCopy()
{
    if (m_frameCopy != nullptr)
    {
        heap_caps_free(m_frameCopy);
        m_frameCopy = nullptr;
    }
    m_frameCopyBytes = 0;
    m_frameCopyW = 0;
    m_frameCopyH = 0;
    m_cameraCopyPhase.store(0);
}

bool DisplayWX::requestCameraFrameCopy()
{
    uint8_t expected = 0;
    if (!m_cameraCopyPhase.compare_exchange_strong(expected, uint8_t(1))) return false;
    m_cameraCopyStarted = millis();
    return true;
}

void DisplayWX::publishCameraFrameCopy(const uint16_t *src, uint32_t width, uint32_t height)
{
    uint8_t expected = 1;
    if (!m_cameraCopyPhase.compare_exchange_strong(expected, uint8_t(2))) return;
    size_t pixels = 0, bytes = 0, capacity = 0;
    if (!src || width < 2 || height < 2 ||
        !dwx_size_mul(width, height, &pixels) ||
        !dwx_size_mul(pixels, sizeof(uint16_t), &bytes) ||
        !dwx_align_up(bytes, 128, &capacity) || capacity > DFK_CAMERA_MAX_BYTES) {
        m_cameraCopyPhase.store(4);
        return;
    }
    if (m_frameCopyBytes < capacity) {
        uint16_t *replacement = (uint16_t *)heap_caps_aligned_alloc(128, capacity, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!replacement) { m_cameraCopyPhase.store(4); return; }
        heap_caps_free(m_frameCopy);
        m_frameCopy = replacement;
        m_frameCopyBytes = capacity;
    }
    // The producer exclusively owns this buffer in phase 2. Cancellation
    // never resets that phase; the UI acknowledges completion before reuse.
    memcpy(m_frameCopy, src, bytes);
    esp_cache_msync(m_frameCopy, m_frameCopyBytes, ESP_CACHE_MSYNC_FLAG_DIR_C2M);
    m_frameCopyW = width;
    m_frameCopyH = height;
    m_cameraCopyPhase.store(3, std::memory_order_release);
}

bool DisplayWX::clampCameraRoiCenter(uint32_t frameW, uint32_t frameH, uint32_t plotW, uint32_t plotH, int16_t *centerX, int16_t *centerY, uint8_t zoom, uint32_t *cropW, uint32_t *cropH) const
{
    if (centerX == nullptr || centerY == nullptr || cropW == nullptr || cropH == nullptr)
    {
        return false;
    }
#if defined(CONFIG_IDF_TARGET_ESP32P4)
    const bool nativeFb = cameraBlitUsesNativeFb(m_cameraDsiDisplay);
#else
    const bool nativeFb = false;
#endif
    const CameraRoiMeasure measured = measureCameraRoi(frameW, frameH, plotW, plotH, *centerX, *centerY, zoom, m_cameraRotation, nativeFb);
    if (!measured.valid)
    {
        return false;
    }
    *centerX = measured.centerX;
    *centerY = measured.centerY;
    *cropW = measured.cropW;
    *cropH = measured.cropH;
    return true;
}

bool DisplayWX::drawFrozenCamera(CameraMipi *widget, int16_t centerX, int16_t centerY, uint8_t zoom, int areaX, int areaY, int areaW, int areaH, CameraConfigView *view)
{
    if (view == nullptr || m_frameCopy == nullptr || WidgetBase::objTFT == nullptr || areaW < 2 || areaH < 2)
    {
        return false;
    }
    view->roiX = 0;
    view->roiY = 0;
    view->roiW = 0;
    view->roiH = 0;
    WidgetBase::objTFT->fillRect(areaX, areaY, areaW, areaH, CFK_BLACK);
    const uint32_t frameW = m_frameCopyW;
    const uint32_t frameH = m_frameCopyH;
    const uint32_t frameCropW = evenDown(frameW);
    const uint32_t frameCropH = evenDown(frameH);
#if defined(CONFIG_IDF_TARGET_ESP32P4)
    const bool nativeFb = cameraBlitUsesNativeFb(m_cameraDsiDisplay);
#else
    const bool nativeFb = false;
#endif
    const CameraFit fit = fitCameraView(frameCropW, frameCropH, m_cameraRotation, areaX, areaY, (uint32_t)areaW, (uint32_t)areaH, nativeFb);
    if (!fit.valid)
    {
        return false;
    }
    if (!blitCameraDmaCropped(m_frameCopy, frameW, frameH, fit.destX, fit.destY, fit.outW, fit.outH, 0, 0, frameCropW, frameCropH, fit.scaleNum))
    {
        return false;
    }
    uint32_t plotW = widget != nullptr ? widget->getWidthPlot() : 2;
    uint32_t plotH = widget != nullptr ? widget->getHeightPlot() : 2;
    if (plotW < 2 && widget != nullptr)
    {
        plotW = widget->getWidth();
    }
    if (plotH < 2 && widget != nullptr)
    {
        plotH = widget->getHeight();
    }
    const CameraRoiMeasure roi = measureCameraRoi(frameW, frameH, plotW, plotH, centerX, centerY, zoom, m_cameraRotation, nativeFb);
    if (!roi.valid || fit.outW == 0 || fit.outH == 0)
    {
        return true;
    }
    int32_t x0 = 0;
    int32_t y0 = 0;
    int32_t x1 = 0;
    int32_t y1 = 0;
    mapCapturePoint((int32_t)roi.cropX, (int32_t)roi.cropY, frameW, frameH, m_cameraRotation, m_cameraMirrorX, m_cameraMirrorY, &x0, &y0);
    mapCapturePoint((int32_t)(roi.cropX + roi.cropW - 1u), (int32_t)(roi.cropY + roi.cropH - 1u), frameW, frameH, m_cameraRotation, m_cameraMirrorX, m_cameraMirrorY, &x1, &y1);
    const int32_t left = x0 < x1 ? x0 : x1;
    const int32_t top = y0 < y1 ? y0 : y1;
    const int32_t right = x0 > x1 ? x0 : x1;
    const int32_t bottom = y0 > y1 ? y0 : y1;
    const uint32_t viewW = (m_cameraRotation % 2u) != 0u ? frameH : frameW;
    const uint32_t viewH = (m_cameraRotation % 2u) != 0u ? frameW : frameH;
    if (viewW == 0 || viewH == 0)
    {
        return true;
    }
    int32_t screenW = ((right - left + 1) * (int32_t)fit.outW) / (int32_t)viewW;
    int32_t screenH = ((bottom - top + 1) * (int32_t)fit.outH) / (int32_t)viewH;
    if (screenW < 2)
    {
        screenW = 2;
    }
    if (screenH < 2)
    {
        screenH = 2;
    }
    view->roiX = (int16_t)(fit.destX + (left * (int32_t)fit.outW) / (int32_t)viewW);
    view->roiY = (int16_t)(fit.destY + (top * (int32_t)fit.outH) / (int32_t)viewH);
    view->roiW = (uint16_t)screenW;
    view->roiH = (uint16_t)screenH;
    return true;
}

bool DisplayWX::beginCameraConfig(CameraMipi *widget)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load() || !widget || WidgetBase::usingKeyboard ||
        !m_hndTaskCamera || m_pendingCameraConfig) return false;
    if (CameraMipi::hasFullScreen()) exitCameraFullScreen();
    if (!requestCameraFrameCopy()) return false;
    m_pendingCameraConfig = widget;
    return true; // Accepted; the UI opens the editor when the copy is ready.
}

void DisplayWX::serviceCameraConfig()
{
    const uint8_t phase = m_cameraCopyPhase.load(std::memory_order_acquire);
    if (!m_pendingCameraConfig) {
        if (m_cameraRoiActive) return;
        if (phase == 3 || phase == 4) m_cameraCopyPhase.store(0);
        return;
    }
    if (phase == 3) {
        CameraMipi *widget = m_pendingCameraConfig;
        m_pendingCameraConfig = nullptr;
        if (!WidgetBase::usingKeyboard && openCameraConfigReady(widget)) return;
        m_cameraCopyPhase.store(0);
        return;
    }
    if (phase == 4 || millis() - m_cameraCopyStarted >= 500u) {
        m_pendingCameraConfig = nullptr;
        uint8_t requested = 1;
        m_cameraCopyPhase.compare_exchange_strong(requested, uint8_t(0));
        if (phase == 4) m_cameraCopyPhase.store(0);
        ESP_LOGW(TAG, "Camera editor request failed or timed out");
    }
}

bool DisplayWX::openCameraConfigReady(CameraMipi *widget)
{
    if (widget->centerPointX() < 0 || widget->centerPointY() < 0)
    {
        int16_t centerX = widget->centerPointX();
        int16_t centerY = widget->centerPointY();
        if (centerX < 0)
        {
            centerX = (int16_t)(m_frameCopyW / 2u);
        }
        if (centerY < 0)
        {
            centerY = (int16_t)(m_frameCopyH / 2u);
        }
        widget->setCenterPoint(centerX, centerY);
    }
    if (!m_cameraRoi)
    {
        m_cameraRoi = std::unique_ptr<CameraRoi>(new (std::nothrow) CameraRoi());
    }
    if (!m_cameraRoi)
    {
        releaseCameraFrameCopy();
        return false;
    }
    const bool locked = m_transactionSemaphore != nullptr && xSemaphoreTakeRecursive(m_transactionSemaphore, pdMS_TO_TICKS(200)) == pdTRUE;
    WidgetBase::usingKeyboard = true;
    m_cameraRoiActive = true;
    m_ignoreOpeningTouch = true;
    m_cameraRoiTouchWasDown = false;
    m_cameraRoi->open(widget, m_frameCopyW, m_frameCopyH);
    if (locked)
    {
        xSemaphoreGiveRecursive(m_transactionSemaphore);
    }
    return true;
}

void DisplayWX::finishCameraConfig(bool apply)
{
    CameraMipi *widget = m_cameraRoi ? m_cameraRoi->widget() : nullptr;
    if (apply && widget != nullptr && m_cameraRoi)
    {
        widget->setCenterPoint(m_cameraRoi->centerX(), m_cameraRoi->centerY());
        widget->setZoomLevel(m_cameraRoi->zoom());
        widget->setKeepZoomOnMaximized(m_cameraRoi->keepZoom());
    }
    if (m_cameraRoi)
    {
        m_cameraRoi->close();
    }
    WidgetBase::usingKeyboard = false;
    m_cameraRoiActive = false;
    m_ignoreOpeningTouch = false;
    m_cameraRoiTouchWasDown = false;
    m_cameraCopyPhase.store(0);
    refreshScreen();
}

void DisplayWX::serviceCameraRoi(bool hasTouch, uint16_t xTouch, uint16_t yTouch)
{
    if (m_stopTask.load() || !WidgetBase::usingKeyboard || !m_cameraRoiActive || !m_cameraRoi)
    {
        return;
    }
    if (m_ignoreOpeningTouch)
    {
        if (!hasTouch)
        {
            m_ignoreOpeningTouch = false;
            m_cameraRoiTouchWasDown = false;
        }
        return;
    }
    const bool wasDown = m_cameraRoiTouchWasDown;
    m_cameraRoiTouchWasDown = hasTouch;
    if (!hasTouch || wasDown)
    {
        return;
    }
    const CameraRoiAction action = m_cameraRoi->handlePress(xTouch, yTouch);
    if (action == CameraRoiAction::Confirm)
    {
        finishCameraConfig(true);
    }
    else if (action == CameraRoiAction::Cancel)
    {
        finishCameraConfig(false);
    }
}

bool CameraMipi::openConfig()
{
    if (DisplayWX::instance == nullptr)
    {
        ESP_LOGW(CameraMipi::TAG, "DisplayWX instance missing");
        return false;
    }
    return DisplayWX::instance->beginCameraConfig(this);
}
#else
void DisplayWX::updateCameraMipi(){
    
}
#endif

/**
 * @brief Updates vertical bars
 */
void DisplayWX::updateThermometer()
{
#ifdef DFK_THERMOMETER
    if (m_thermometerConfigured)
    {
        for (uint32_t indice = 0; indice < qtdThermometer; indice++)
        {
            if (!arrayThermometer[indice]->showingMyScreen())
                continue;
            arrayThermometer[indice]->redraw();
        }
    }
#endif
}

/**
 * @brief Updates analog viewers
 */
void DisplayWX::updateVAnalog()
{
#ifdef DFK_VANALOG
    if (m_vAnalogConfigured)
    {
        for (uint32_t indice = 0; indice < qtdVAnalog; indice++)
        {
            if (!arrayVAnalog[indice]->showingMyScreen())
                continue;
            arrayVAnalog[indice]->redraw();
        }
    }
#endif
}

/**
 * @brief Updates checkboxes (optimized for current screen)
 */
void DisplayWX::updateCheckbox()
{
#ifdef DFK_CHECKBOX
    if (!m_checkboxConfigured)
        return;

    for (uint32_t indice = 0; indice < qtdCheckbox; indice++)
    {
        // Skip widgets not on current screen
        if (!arrayCheckbox[indice]->showingMyScreen())
            continue;

        arrayCheckbox[indice]->redraw();
    }
#endif
}

/**
 * @brief Updates circle buttons
 */
void DisplayWX::updateCircleButton()
{
#ifdef DFK_CIRCLEBTN
    if (m_circleButtonConfigured)
    {
        for (uint32_t indice = 0; indice < qtdCircleBtn; indice++)
        {
            if (!arrayCircleBtn[indice]->showingMyScreen())
                continue;
            arrayCircleBtn[indice]->redraw();
        }
    }
#endif
}

/**
 * @brief Updates horizontal sliders (optimized for current screen)
 */
void DisplayWX::updateHSlider()
{
#ifdef DFK_HSLIDER
    if (!m_hSliderConfigured)
        return;

    for (uint32_t indice = 0; indice < qtdHSlider; indice++)
    {
        // Skip widgets not on current screen
        if (!arrayHSlider[indice]->showingMyScreen())
            continue;

        arrayHSlider[indice]->redraw();
    }
#endif
}

/**
 * @brief Updates radio groups
 */
void DisplayWX::updateRadioGroup()
{
#ifdef DFK_RADIO
    if (m_radioGroupConfigured)
    {
        for (uint32_t indice = 0; indice < qtdRadioGroup; indice++)
        {
            if (!arrayRadioGroup[indice]->showingMyScreen())
                continue;
            arrayRadioGroup[indice]->redraw();
        }
    }
#endif
}

/**
 * @brief Updates rect buttons
 */
void DisplayWX::updateRectButton()
{
#ifdef DFK_RECTBTN
    if (m_rectButtonConfigured)
    {
        for (uint32_t indice = 0; indice < qtdRectBtn; indice++)
        {
            if (!arrayRectBtn[indice]->showingMyScreen())
                continue;
            arrayRectBtn[indice]->redraw();
        }
    }
#endif
}

/**
 * @brief Updates toggles (optimized for current screen)
 */
void DisplayWX::updateToggle()
{
#ifdef DFK_TOGGLE
    if (!m_toggleConfigured)
        return;

    for (uint32_t indice = 0; indice < qtdToggle; indice++)
    {
        // Skip widgets not on current screen
        if (!arrayToggleBtn[indice]->showingMyScreen())
            continue;

        arrayToggleBtn[indice]->redraw();
    }
#endif
}

/**
 * @brief Updates images
 */
void DisplayWX::updateImage()
{
#ifdef DFK_IMAGE
    if (m_imageConfigured)
    {
        for (uint32_t indice = 0; indice < qtdImage; indice++)
        {
            if (!arrayImage[indice]->showingMyScreen())
                continue;
            arrayImage[indice]->drawBackground();
        }
        for (uint32_t indice = 0; indice < qtdImage; indice++)
        {
            if (!arrayImage[indice]->showingMyScreen())
                continue;
            arrayImage[indice]->draw();
        }
    }
#endif
}

/**
 * @brief Updates text buttons
 */
void DisplayWX::updateTextButton()
{
#ifdef DFK_TEXTBUTTON
    if (m_textButtonConfigured)
    {
        for (uint32_t indice = 0; indice < qtdTextButton; indice++)
        {
            if (!arrayTextButton[indice]->showingMyScreen())
                continue;
            arrayTextButton[indice]->redraw();
        }
    }
#endif
}

/**
 * @brief Updates spinboxes
 */
void DisplayWX::updateSpinbox()
{
#ifdef DFK_SPINBOX
    if (m_spinboxConfigured)
    {
        for (uint32_t indice = 0; indice < qtdSpinbox; indice++)
        {
            if (!arraySpinbox[indice]->showingMyScreen())
                continue;
            arraySpinbox[indice]->redraw();
        }
    }
#endif
}

/**
 * @brief Updates text boxes
 */
void DisplayWX::updateTextBox()
{
#ifdef DFK_TEXTBOX
    if (m_textboxConfigured)
    {
        for (uint32_t indice = 0; indice < qtdTextBox; indice++)
        {
            if (!arrayTextBox[indice]->showingMyScreen())
                continue;
            arrayTextBox[indice]->redraw();
        }
    }
#endif
}

void DisplayWX::updateNumberBox()
{
#ifdef DFK_NUMBERBOX
    if (m_numberboxConfigured)
    {
        for (uint32_t indice = 0; indice < qtdNumberBox; indice++)
        {
            if (!arrayNumberbox[indice]->showingMyScreen())
                continue;
            arrayNumberbox[indice]->redraw();
        }
    }
#endif
}

void DisplayWX::setupAutoClick(uint32_t intervalMs, uint16_t x, uint16_t y)
{
    WidgetStateGuard state;
    if (!m_ownsInstance) return;
    m_autoClickActive = false;
    m_intervalMs = constrain(intervalMs, 10u, 86400000u);
    m_xAutoClick = x;
    m_yAutoClick = y;
}

void DisplayWX::startAutoClick()
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load() || !createTimerSafe()) return;
    m_autoClickStartedMs = millis();
    m_autoClickActive = true;
}

void DisplayWX::stopAutoClick()
{
    WidgetStateGuard state;
    m_autoClickActive = false;
}



bool DisplayWX::isRunningAutoClick() const
{
    WidgetStateGuard state;
    return m_autoClickActive;
}

/**
 * @brief Frees a string from the string pool
 * @param str Pointer to the string to free
 */
void DisplayWX::freeStringFromPool(const char *str)
{
    if (str)
    {
        stringPool.deallocate(const_cast<char *>(str));
    }
}

/**
 * @brief Prints StringPool allocation statistics
 */
void DisplayWX::printStringPoolStats() const
{
    uint32_t activeAllocations, totalAllocations, totalDeallocations;
    stringPool.getStats(activeAllocations, totalAllocations, totalDeallocations);

    ESP_LOGI(TAG, "StringPool Stats:");
    ESP_LOGI(TAG, "  Active allocations: %u", activeAllocations);
    ESP_LOGI(TAG, "  Total allocations: %u", totalAllocations);
    ESP_LOGI(TAG, "  Total deallocations: %u", totalDeallocations);

    if (activeAllocations > 0)
    {
        ESP_LOGW(TAG, "  WARNING: %u active allocations detected", activeAllocations);
#if (CORE_DEBUG_LEVEL >= 4)
        const StringAllocation_t *allocations = stringPool.getActiveAllocations();
        uint8_t count = stringPool.getActiveCount();

        for (uint8_t i = 0; i < count; i++)
        {

            const StringAllocation_t *alloc = &allocations[i];
            ESP_LOGD(TAG, "    Allocation %u: ptr=%p, caller=%s, timestamp=%u", i, alloc->ptr, alloc->caller ? alloc->caller : "unknown", alloc->timestamp);
        }

#endif
    }
}

/**
 * @brief Cleans up all StringPool allocations
 */
void DisplayWX::cleanupStringPool() const
{
    ESP_LOGD(TAG, "Cleaning up StringPool allocations");
    stringPool.cleanup();

    uint32_t activeAllocations, totalAllocations, totalDeallocations;
    stringPool.getStats(activeAllocations, totalAllocations, totalDeallocations);

    if (activeAllocations == 0)
    {
        ESP_LOGD(TAG, "StringPool cleanup successful");
    }
    else
    {
        ESP_LOGW(TAG, "StringPool cleanup incomplete: %u allocations remaining", activeAllocations);
    }
}

/**
 * @brief Safe keyboard initialization without exceptions
 * @return true if successful, false otherwise
 */
bool DisplayWX::startKeyboardsSafe()
{
    bool success = true;

#ifdef DFK_TEXTBOX
    if (!keyboard)
    {
        // Use nothrow allocation
        keyboard = std::unique_ptr<WKeyboard>(new (std::nothrow) WKeyboard());
        if (!keyboard)
        {
            ESP_LOGE(TAG, "Memory allocation failed for keyboard");
            success = false;
        }
        else
        {
            // Safe setup with validation
            if (keyboard->setup())
            {
                ESP_LOGD(TAG, "Keyboard initialized safely");
            }
            else
            {
                ESP_LOGW(TAG, "Keyboard setup failed");
                success = false;
            }
        }
    }
#endif

#ifdef DFK_NUMBERBOX
    if (!numpad)
    {
        // Use nothrow allocation
        numpad = std::unique_ptr<Numpad>(new (std::nothrow) Numpad());
        if (!numpad)
        {
            ESP_LOGE(TAG, "Memory allocation failed for numpad");
            success = false;
        }
        else
        {
            // Safe setup with validation
            if (numpad->setup())
            {
                ESP_LOGD(TAG, "Numpad initialized safely");
            }
            else
            {
                ESP_LOGW(TAG, "Numpad setup failed");
                success = false;
            }
        }
    }
#endif

    // Rollback on failure
    if (!success)
    {
        ESP_LOGE(TAG, "Keyboard initialization failed, cleaning up");
#if defined(DFK_TEXTBOX)
        keyboard.reset();
#endif
#if defined(DFK_NUMBERBOX)
        numpad.reset();
#endif
    }

    return success;
}

/**
 * @brief Safe timer creation without exceptions
 * @return true if successful, false otherwise
 */
bool DisplayWX::createTimerSafe()
{
    // Compatibility API: auto-click no longer allocates a FreeRTOS timer.
    return m_ownsInstance && m_intervalMs >= 10 && m_intervalMs <= 86400000u;
}

/**
 * @brief Safe semaphore creation without exceptions
 * @return true if successful, false otherwise
 */
bool DisplayWX::createSemaphoreSafe()
{
    if (!m_ownsInstance) return false;
    if (!m_loopSemaphore) m_loopSemaphore = xSemaphoreCreateBinaryStatic(&m_loopSemaphoreStorage);
    m_transactionSemaphore = dwx_widget_mutex();
    return m_loopSemaphore && m_transactionSemaphore;
}

/**
 * @brief Safe checkbox configuration without exceptions
 * @param array CheckBox array pointer
 * @param amount Number of checkboxes
 * @return true if successful, false otherwise
 */
#if defined(DFK_CHECKBOX)
bool DisplayWX::setCheckboxSafe(CheckBox *array[], uint8_t amount)
{
    WidgetStateGuard state;
    if (!m_ownsInstance || m_ending.load()) return false;
    if (m_checkboxConfigured)
    {
        ESP_LOGW(TAG, "Checkbox already configured");
        return false;
    }

    // Validate input parameters
    if (!validateArray(array, amount))
    {
        ESP_LOGE(TAG, "Invalid checkbox array configuration");
        return false;
    }

    // Store original state for rollback
    bool originalConfigured = m_checkboxConfigured;
    CheckBox **originalArray = arrayCheckbox;
    uint8_t originalAmount = qtdCheckbox;

    // Configure with validation
    m_checkboxConfigured = true;
    arrayCheckbox = array;
    qtdCheckbox = amount;

    // Validate configuration was successful
    if (m_checkboxConfigured && arrayCheckbox == array && qtdCheckbox == amount)
    {
        ESP_LOGD(TAG, "Checkbox array configured safely with %d elements", amount);
        return true;
    }
    else
    {
        ESP_LOGE(TAG, "Checkbox configuration failed, rolling back");
        // Rollback on failure
        m_checkboxConfigured = originalConfigured;
        arrayCheckbox = originalArray;
        qtdCheckbox = originalAmount;
        return false;
    }
}
#endif

/**
 * @brief Safe string allocation without exceptions
 * @param caller Function name for logging
 * @return Allocated string or nullptr
 */
char *DisplayWX::allocateStringSafe(const char *caller)
{
    // Validate caller parameter
    if (!caller)
    {
        ESP_LOGW(TAG, "Null caller parameter for string allocation");
    }

    // Attempt allocation with validation
    char *result = stringPool.allocate(caller);
    if (!result)
    {
        ESP_LOGW(TAG, "StringPool exhausted for %s", caller ? caller : "unknown");
        return nullptr;
    }

    // Validate allocated string
    if (result && strlen(result) < STRING_POOL_SIZE)
    {
        ESP_LOGD(TAG, "String allocated safely for %s", caller ? caller : "unknown");
        return result;
    }
    else
    {
        ESP_LOGE(TAG, "Invalid string allocation result");
        if (result)
        {
            stringPool.deallocate(result);
        }
        return nullptr;
    }
}

/**
 * @brief Safe string deallocation without exceptions
 * @param str String to deallocate
 */
void DisplayWX::deallocateStringSafe(char *str)
{
    if (!str)
    {
        ESP_LOGW(TAG, "Attempting to deallocate null string");
        return;
    }

    // Validate string before deallocation
    if (strlen(str) >= STRING_POOL_SIZE)
    {
        ESP_LOGE(TAG, "Invalid string length for deallocation: %zu", strlen(str));
        return;
    }

    // Safe deallocation
    stringPool.deallocate(str);
    ESP_LOGD(TAG, "String deallocated safely");
}

/**
 * @brief Validates input string for length and content
 * @param input String to validate
 * @param maxLength Maximum allowed length
 * @return true if valid, false otherwise
 */
bool DisplayWX::validateInput(const char *input, size_t maxLength) const
{
    if (!input)
    {
        ESP_LOGE(TAG, "Input string is null");
        return false;
    }

    size_t length = strlen(input);
    if (length == 0)
    {
        ESP_LOGE(TAG, "Input string is empty");
        return false;
    }

    if (length > maxLength)
    {
        ESP_LOGE(TAG, "Input string too long: %d > %d", length, maxLength);
        return false;
    }

    // Check for null characters in the middle of the string
    for (size_t i = 0; i < length; i++)
    {
        if (input[i] == '\0' && i < length - 1)
        {
            ESP_LOGE(TAG, "Null character found in middle of string at position %d", i);
            return false;
        }
    }

    return true;
}

/**
 * @brief Validates pin number for ESP32
 * @param pin Pin number to validate
 * @return true if valid, false otherwise
 */
bool DisplayWX::validatePinNumber(int8_t pin) const
{
    if (pin < 0)
    {
        ESP_LOGE(TAG, "Invalid pin number: %d (negative)", pin);
        return false;
    }

    if (pin > 39)
    {
        ESP_LOGE(TAG, "Invalid pin number: %d (max 39 for ESP32)", pin);
        return false;
    }

    // Check for reserved pins on ESP32
    if (pin == 6 || pin == 7 || pin == 8 || pin == 9 || pin == 10 || pin == 11)
    {
        ESP_LOGW(TAG, "Pin %d is reserved for flash/PSRAM on ESP32", pin);
        return false;
    }

    return true;
}

/**
 * @brief Validates frequency for SPI/I2C communication
 * @param frequency Frequency in Hz
 * @return true if valid, false otherwise
 */
bool DisplayWX::validateFrequency(int frequency) const
{
    if (frequency <= 0)
    {
        ESP_LOGE(TAG, "Invalid frequency: %d Hz (must be positive)", frequency);
        return false;
    }

    if (frequency > 20000000)
    { // 20MHz max for ESP32
        ESP_LOGW(TAG, "Frequency too high: %d Hz (max 20MHz), limiting to 20MHz", frequency);
        return false;
    }

    if (frequency < 100000)
    { // 100kHz min for reliable communication
        ESP_LOGW(TAG, "Frequency too low: %d Hz (min 100kHz), setting to 100kHz", frequency);
        return false;
    }

    return true;
}

/**
 * @brief Validates screen dimensions
 * @param width Screen width
 * @param height Screen height
 * @return true if valid, false otherwise
 */
bool DisplayWX::validateDimensions(uint16_t width, uint16_t height) const
{
    if (width == 0 || height == 0)
    {
        ESP_LOGE(TAG, "Invalid dimensions: %dx%d (zero dimension)", width, height);
        return false;
    }

    if (width > 4096 || height > 4096)
    {
        ESP_LOGE(TAG, "Dimensions too large: %dx%d (max 4096x4096)", width, height);
        return false;
    }

    if (width < 32 || height < 32)
    {
        ESP_LOGW(TAG, "Dimensions very small: %dx%d (min recommended 32x32)", width, height);
    }

    return true;
}

/**
 * @brief Validates array pointer and count
 * @param array Pointer to array
 * @param count Number of elements
 * @return true if valid, false otherwise
 */
bool DisplayWX::validateArray(const void *array, uint8_t count) const
{
    if (!array)
    {
        ESP_LOGE(TAG, "Array pointer is null");
        return false;
    }

    if (count == 0)
    {
        ESP_LOGE(TAG, "Array count is zero");
        return false;
    }

    /*if (count > 255) {
        ESP_LOGE(TAG, "Array count too large: %d (max 255)", count);
        return false;
    }*/

    // Validate all pointers in the array
    for (uint8_t i = 0; i < count; i++)
    {
        if (!((const void **)array)[i])
        {
            ESP_LOGE(TAG, "Null pointer in array pointer at index %d", i);
            return false;
        }
    }

    return true;
}

/**
 * @brief Validates string with specific length constraints
 * @param str String to validate
 * @param maxLength Maximum allowed length
 * @return true if valid, false otherwise
 */
bool DisplayWX::validateString(const char *str, size_t maxLength) const
{
    if (!str)
    {
        ESP_LOGE(TAG, "String pointer is null");
        return false;
    }

    size_t length = strlen(str);
    if (length > maxLength)
    {
        ESP_LOGE(TAG, "String too long: %d > %d", length, maxLength);
        return false;
    }

    // Check for valid characters (printable ASCII)
    for (size_t i = 0; i < length; i++)
    {
        if (str[i] < 32 || str[i] > 126)
        {
            ESP_LOGE(TAG, "Invalid character at position %d: 0x%02X", i, str[i]);
            return false;
        }
    }

    return true;
}

#if defined(DFK_LOGGING)
void DisplayWX::TaskLog(void *context)
{
    auto *self = static_cast<DisplayWX*>(context);
    for (;;) {
        self->processLogQueue();
        if (self->m_stopTask.load()) {
            self->processLogBuffer(); // One best-effort flush; end(timeout) preserves resources if storage stalls.
            self->m_logTaskStopped.store(true);
            for (;;) vTaskSuspend(nullptr);
        }
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
    }
}
#endif
