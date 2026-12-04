# Expansores na DisplayWX: contrato para sketches e geradores de código

Este documento descreve a API implementada. O sketch cria o expansor, escolhe o barramento e os pinos, inicializa o dispositivo e compartilha a mesma instância entre SD, display, touch e outras saídas da placa.

O driver incluído é `CH422GExpander`. A interface `GpioExpander` permite acrescentar drivers de outros chips sem alterar a configuração do SD. A biblioteca não detecta automaticamente placa, expansor, pinos ou polaridades.

## 1. Arquivos e responsabilidades

| Include / API | Responsabilidade |
| --- | --- |
| `#include <io/gpio_expander.h>` | Interface `GpioExpander`, enum `GpioType` e descritor `GpioPin` |
| `#include <io/ch422g.h>` | Driver de saídas do CH422G configurado pelo sketch |
| `#include <displaywx.h>` | DisplayWX, SDConfig quando SD habilitado e o touch selecionado |
| `GpioPin` | Configurar/escrever uma saída nativa ou do expansor |
| `DisplayWX::startSD(const SDConfig &)` | Montar SD SPI com CS nativo ou expandido |
| `DisplayWX::startTouchGT911AfterReset(...)` | Inicializar GT911 cujo reset e barramento já foram preparados |

Gere uma instância por chip físico e referências a essa instância. Não crie um objeto para o SD e outro para o backlight quando ambos pertencem ao mesmo chip. Cada objeto mantém o estado das saídas; objetos duplicados podem sobrescrever os bits uns dos outros.

## 2. Inicialização do CH422G

```cpp
#include <io/ch422g.h>

CH422GExpander expander; // Global; deve sobreviver a todos os consumidores.

// Dentro do setup, antes de iniciar tarefas:
bool ok = expander.begin(Wire, 8, 9, 400000, 0x0FDB);
```

Assinaturas reais:

```cpp
bool begin(TwoWire &wire, int sda, int scl,
           uint32_t frequencyHz = 400000,
           uint16_t initialOutputs = 0x0FFF);
bool beginOnBus(TwoWire &wire, uint16_t initialOutputs = 0x0FFF);
bool isReady() const;
bool canOutput(uint8_t pin) const;
bool configureOutput(uint8_t pin, bool initialHigh);
bool digitalWrite(uint8_t pin, bool high);
```

- `begin` chama `wire.begin(sda, scl, frequencyHz)`. Use quando o barramento ainda não estiver iniciado. O core Arduino não remapeia um `TwoWire` ativo: passar novos pinos não garante que serão aplicados.
- Para barramento já preparado pelo sketch ou outro componente, use `beginOnBus`. Ele não reinicia I²C, não altera frequência e não troca pinos.
- A inicialização configura somente o chip. Não pulsa reset nem inicializa LCD/touch/SD.
- Retorna `false` em configuração inválida ou falha de comunicação. `isReady()` só fica verdadeiro após todas as escritas de inicialização terem sucesso.
- Reinicialização após sucesso é recusada. Não reinicialize o chip com consumidores ativos. Uma inicialização que falhou pode ser tentada novamente antes de iniciar consumidores.
- A biblioteca não chama `wire.end()` nem destrói o `TwoWire`.

Barramento compartilhado já iniciado:

```cpp
if (!Wire.begin(8, 9, 400000)) return;
if (!expander.beginOnBus(Wire, 0x0FDB)) return;
```

O sketch também pode fornecer `Wire1` ou sua instância `TwoWire`, conforme os controladores disponíveis no ESP32 escolhido. Dispositivos ligados fisicamente ao mesmo barramento devem usar a mesma instância.

### Numeração, níveis e limites do CH422G

| Índice na API | Saída física |
| --- | --- |
| 0 a 7 | IO0 a IO7 |
| 8 a 11 | OC0 a OC3 |

O bit `n` de `initialOutputs` define o nível inicial da saída `n`. A máscara deve estar entre `0x0000` e `0x0FFF`. `true` significa HIGH e `false` LOW, sem inversão automática. O driver carrega os bancos de saída e habilita a configuração de saídas; atualizações posteriores preservam os demais bits do banco.

Esta implementação mantém IO0–IO7 como saídas e OC0–OC3 em push-pull. A direção de IO0–IO7 é compartilhada no chip. Esta API não oferece entradas, leitura, interrupção do expansor, open-drain ou PWM. Não gere esses usos como se fossem suportados.

Os endereços de comando do CH422G são fixos: `0x38`, `0x23` e `0x24` para bancos de saída e configuração. Este driver não aceita endereço arbitrário. Dois CH422G no mesmo barramento exigem uma solução física de isolamento/multiplexação; dois objetos não resolvem a colisão.

**A máscara inicial pertence ao perfil da placa.** `0x0FDB` coloca IO2 e IO5 em LOW e os outros bits em HIGH. No exemplo Waveshare, mantém backlight apagado, USB_SEL LOW para USB, resets liberados e SD desmarcado. Não copie essa máscara para outra placa sem verificar todas as saídas, incluindo sinais auxiliares e saídas não usadas pelo sketch.

## 3. Display e outras saídas

```cpp
CH422GExpander expander;
const GpioPin lcdReset = GpioPin::expanded(expander, 3);
const GpioPin backlight = GpioPin::expanded(expander, 2);
const GpioPin enableAux = GpioPin::gpio(15); // Exemplo: deve vir do perfil.
```

Depois de inicializar o expansor, o mesmo código de controle atende os dois tipos:

```cpp
if (!backlight.output(false)) return;
if (!lcdReset.output(false)) return;
delay(10);                           // Tempo definido pelo perfil do painel.
if (!lcdReset.write(true)) return;
delay(100);
// Inicialize o driver do LCD aqui; depois:
if (!backlight.write(true)) return;
```

Métodos reais de `GpioPin`:

```cpp
static GpioPin gpio(int16_t pin);
static GpioPin expanded(GpioExpander &device, uint8_t pin);
bool validOutput() const;
bool output(bool initialHigh) const;
bool write(bool high) const;
```

`output` configura a saída com nível inicial; `write` altera o nível. O descritor não possui o expansor. Pode ser global e construído antes de `setup`, mas as operações só são válidas após a inicialização. Tipo/pino inválido, expansor nulo/não inicializado ou saída não suportada resultam em `false`.

Reset, enable, backlight e seleções auxiliares podem usar `GpioPin`. Polaridade e tempos pertencem ao perfil: um enable ativo em LOW recebe `write(false)` para ativar.

**Drivers externos:** não passe o índice IO do expansor a um parâmetro de GPIO do Arduino_GFX ou de outro driver. Para reset externo, execute a sequência pelo `GpioPin` e selecione a opção documentada de ausência de reset GPIO do driver (normalmente `-1`, quando suportada). Um driver que sempre executa seu próprio reset precisa de adaptação específica. A API não intercepta `digitalWrite` globalmente.

O CS de um display SPI controlado internamente pelo Arduino_GFX também requer suporte específico nesse driver. O controle automático de CS por expansor implementado aqui é o do **SD**. Pinos RGB, SCK, MOSI, MISO e sinais de alta frequência continuam no controlador nativo; não devem ser enviados pelo CH422G.

## 4. SD SPI

Campos reais de `SDConfig`:

| Campo | Tipo / padrão | Uso |
| --- | --- | --- |
| `cs` | `int8_t`, `-1` | GPIO nativo ou índice no expansor; obrigatório e não negativo |
| `sck`, `miso`, `mosi` | `int8_t`, `-1` | GPIOs nativos, exigidos se `initializeSPI=true` |
| `spi` | `SPIClass *`, `&SPI` | Instância pertencente ao sketch |
| `frequencyHz` | `uint32_t`, `4000000` | Operação entre 100 kHz e 20 MHz |
| `initializeSPI` | `bool`, `true` | `false` reutiliza um SPI já iniciado |
| `csType` | `GpioType`, `GPIO_DEFAULT` | `GPIO_DEFAULT` ou `GPIO_EXPANDER` |
| `expander` | `GpioExpander *`, `nullptr` | Obrigatório em expansor; nulo em GPIO nativo |

### CS no expansor

```cpp
SDConfig sd;
sd.spi = &SPI;
sd.sck = 12;
sd.miso = 13;
sd.mosi = 11;
sd.frequencyHz = 4000000;
sd.initializeSPI = true;
sd.csType = GPIO_EXPANDER;
sd.cs = 4;               // IO4, não GPIO4 do ESP32.
sd.expander = &expander; // Mesma instância dos outros controles.

if (!myDisplay.startSD(sd)) {
    if (!myDisplay.endSD()) {
        // Resolver a falha I2C e repetir endSD antes de reutilizar o SPI.
    }
    return;
}
```

O SD usa CS ativo em LOW. A biblioteca controla HIGH/LOW em cada seleção/desmarcação e na inicialização do cartão, dentro da transação SPI. Não mantém o CS permanentemente LOW e não usa GPIO fictício, `SD.begin(-1)` ou substituições globais de GPIO.

### CS nativo

```cpp
SDConfig sd;
sd.spi = &SPI;
sd.sck = 12;
sd.miso = 13;
sd.mosi = 11;
sd.csType = GPIO_DEFAULT; // Também é o padrão.
sd.cs = 10;              // Exemplo; conferir o perfil.
sd.expander = nullptr;
bool ok = myDisplay.startSD(sd);
```

Esse caminho usa `SD.h` do Arduino-ESP32. As chamadas antigas `startSD(pinCS, spi)` e `startSD(pinCS, spi, hz)` continuam exclusivamente para GPIO nativo e SPI já iniciado. Não passe nelas o índice do expansor.

### Compartilhamento, arquivos e falhas

Para reutilizar um SPI preparado pelo sketch, passe a mesma instância e `initializeSPI=false`; SCK/MISO/MOSI podem ficar em `-1`. Todos os dispositivos devem ter CS independentes e inativos antes da montagem e respeitar as transações da mesma `SPIClass`. O modo com expansor desabilita CS automático de hardware nesse SPI; os outros dispositivos também precisam de seleção por software.

A DisplayWX não coordena drivers que acessam diretamente o host sem esse lock. A regra anterior permanece: `Arduino_HWSPI` usando o mesmo `SPIClass` pode compartilhar; backends como `Arduino_ESP32SPI` precisam de outro barramento ou integração própria. A biblioteca não controla os CS dos outros dispositivos: eles devem estar inativos antes de acessar o cartão.

Toda chamada bem-sucedida de `startSD()` lista automaticamente a raiz no `Serial`: nome e tamanho em bytes para arquivos, apenas nome para pastas, sem recursão. O comportamento vale para CS nativo e expandido, inclusive quando a mesma configuração já está montada. O sketch deve chamar `Serial.begin(...)` antes de `startSD()`; não é necessário habilitar logs de debug nem gerar outra listagem.

Leitura, escrita, imagens do SD e logs mantêm suas APIs e usam o filesystem ativo:

```cpp
String text;
if (myDisplay.readSDFile("/config.txt", text)) Serial.println(text);
```

Para acesso como `fs::FS`, use `myDisplay.getSD()`, confira o ponteiro e feche os arquivos antes de desmontar. Esse ponteiro não mantém a sessão travada; não concorra com `endSD()`.

No modo expansor, **o objeto global `SD` não representa a montagem**. Não use `SD.open`, `SD.end` ou `SD.cardType` para esse cartão. `WidgetBase::mySD` agora é `fs::FS *` para representar ambos os caminhos; código que dependia de métodos específicos de `fs::SDFS` nesse ponteiro precisa ser ajustado para a interface de filesystem.

Há uma única sessão SD da DisplayWX. Mantenha expansor e SPI vivos até `endSD()` retornar `true`. `startSD` com a mesma configuração é idempotente; mudar tipo, pino ou objeto exige desmontar antes. Outra instância de DisplayWX não assume a sessão da dona.

`endSD()` não encerra o SPI. Ao trocar a configuração de CS e reaproveitar esse barramento, use `initializeSPI=false`; a biblioteca recusa remapear uma instância SPI ativa com uma configuração diferente.

Falhas de I²C no CS fazem a operação de transporte falhar; novos acessos exigem desmontagem/remontagem. Uma escrita que falha pode ter gravado parte dos dados. Se o CS não puder ser desmarcado, `endSD()` retorna `false` e retém a referência para nova tentativa. Resolva a falha e libere o cartão antes de destruir o expansor ou usar outros dispositivos do SPI. Isso também pode ocorrer após uma montagem que falhou. `isSDReady()` informa a montagem conhecida, não é sensor físico nem substitui o retorno de cada operação.

## 5. GT911 com reset externo

O GT911 continua sendo um dispositivo I²C. Seu reset pode usar o expansor; endereço e GPIO INT são informações separadas.

Configuração de compilação:

```cpp
#define DISP_DEFAULT
#define TOUCH_GT911
```

A biblioteca inclui o `user_setup.h` da **raiz da biblioteca**. Um arquivo apenas ao lado do `.ino` não substitui automaticamente essa configuração. O gerador deve aplicar os defines pelo mecanismo efetivamente usado pelo projeto. Não use `TOUCH_GT911_WAVESHARE` para este perfil: essa macro seleciona outro driver.

API real:

```cpp
bool startTouchGT911AfterReset(
    uint16_t width, uint16_t height, uint8_t rotation,
    int8_t pinINT, uint8_t address = 0x5D, TwoWire *wire = nullptr);
```

O parâmetro opcional `wire` informa o barramento preparado pelo sketch. `nullptr` preserva a seleção anterior do driver: Wire ou TouchI2c nas configurações de câmera correspondentes. O objeto passado deve sobreviver ao touch.

Depois do reset físico e da seleção de endereço do perfil:

```cpp
if (!myDisplay.startTouchGT911AfterReset(800, 480, 0, 4, 0x5D, &Wire)) return;
```

Esse método não reinicia I²C nem executa outro reset físico. INT ainda é GPIO do ESP32; `-1` representa ausência de INT. Não passe um IO expandido como INT: interrupção de touch via expansor não está implementada.

Na Waveshare 4.3B, a sequência do exemplo é GPIO4/INT OUTPUT LOW, espera 10 ms, IO1/reset LOW por 100 ms, IO1 HIGH por 200 ms, GPIO4/INT INPUT e espera 50 ms, selecionando `0x5D`. Libere INT mesmo quando a escrita I²C falhar. Outras placas precisam de tempos e polaridades do próprio perfil.

## 6. Exemplos completos e ordem de inicialização

- [SD SPI com CH422G, sem inicializar LCD/touch](../examples/expander/ch422g_sd/ch422g_sd.ino).
- [Waveshare 4.3B: RGB, backlight, reset LCD, GT911 e SD no mesmo CH422G](../examples/expander/ch422g_rgb_touch_sd/ch422g_rgb_touch_sd.ino).

O segundo exemplo inclui os pinos RGB e toda a sequência. Ambos tentam ler `/config.txt`, sem gravar arquivos de teste. O `user_setup.h` junto ao exemplo combinado registra os defines esperados; a configuração efetiva da biblioteca precisa corresponder a eles.

Ordem para esse perfil:

1. Criar globalmente barramentos, expansor, descritores e DisplayWX; fornecedores vivem mais que consumidores.
2. Inicializar I²C/expansor com os níveis iniciais do perfil; SD CS começa HIGH.
3. Executar resets e seleções auxiliares, preservando outros bits.
4. Inicializar o display com reset GPIO desabilitado quando o reset foi externo.
5. Acender backlight quando o painel estiver pronto.
6. Inicializar touch após reset externo, com o barramento correto.
7. Montar SD com `SDConfig`.
8. Carregar recursos, criar widgets e iniciar as tarefas.

SD, LCD e touch são opcionais. Não condicione o expansor ou o SD à presença de touch. Se só um enable auxiliar usa o chip, gere somente esse controle.

## 7. Modelo de metadados sugerido ao gerador

Este JSON é uma sugestão para o cadastro do gerador; a biblioteca não executa um parser desse formato. As APIs C++ descritas acima são efetivas.

```json
{
  "expanders": [
    {
      "id": "boardIo", "driver": "CH422G", "wire": "Wire",
      "sda": 8, "scl": 9, "frequencyHz": 400000,
      "initializeWire": true, "initialOutputs": 4059
    }
  ],
  "signals": {
    "lcdReset": { "type": "GPIO_EXPANDER", "expander": "boardIo", "pin": 3, "activeLevel": 0 },
    "backlight": { "type": "GPIO_EXPANDER", "expander": "boardIo", "pin": 2, "activeLevel": 1 },
    "touchReset": { "type": "GPIO_EXPANDER", "expander": "boardIo", "pin": 1, "activeLevel": 0 },
    "touchInt": { "type": "GPIO_DEFAULT", "pin": 4 },
    "sdCs": { "type": "GPIO_EXPANDER", "expander": "boardIo", "pin": 4, "activeLevel": 0 },
    "usbSelect": { "type": "GPIO_EXPANDER", "expander": "boardIo", "pin": 5, "initialLevel": 0 }
  },
  "sd": { "enabled": true, "spi": "SPI", "sck": 12, "miso": 13, "mosi": 11, "frequencyHz": 4000000 },
  "touch": { "driver": "GT911", "wire": "Wire", "address": 93 }
}
```

`4059` é `0x0FDB`; `93` é `0x5D`. Pinos, polaridades, níveis iniciais e tempos de reset vêm do cadastro da placa. Não inferir esses valores pelo nome do expansor.

Regras de geração:

1. Resolver cada expansor por ID e gerar uma instância por chip físico.
2. Gerar `CH422GExpander nome;` para CH422G. Outros chips exigem um driver `GpioExpander` próprio; não substituí-los por CH422G.
3. Inicializar cada barramento uma vez; dispositivos seguintes no mesmo barramento usam `beginOnBus`.
4. Identificar pinos por **tipo + proprietário + número**. GPIO4, IO4 do expansor A e IO4 do expansor B são diferentes. Usos incompatíveis do mesmo pino físico são erro.
5. Validar índices: no CH422G, OC0 é 8, não 0.
6. Preencher `csType`, `cs` e `expander` juntos. GPIO nativo exige ponteiro nulo; expansor exige referência ao objeto correto. `cs=-1` não é modo de expansão.
7. Não reutilizar um IO de CS para reset/backlight/enable. Durante a montagem, somente a camada SD controla aquele CS.
8. Manter SPI e INT GT911 em GPIOs nativos. Não converter parâmetros inteiros de outros drivers em pinos expandidos.
9. Definir níveis iniciais de todas as saídas do CH422G pelo perfil, incluindo sinais auxiliares.
10. Verificar retornos; não iniciar tarefas dependentes após falha.
11. Emitir somente componentes necessários, sem exigir touch para usar SD ou expansor.
12. Para alterar uma saída, usar `write`/`digitalWrite` do objeto existente; não chamar `begin` novamente.

## 8. Novos drivers, concorrência e compatibilidade

Um novo driver deriva de `GpioExpander` e implementa:

```cpp
bool isReady() const override;
bool canOutput(uint8_t pin) const override;
bool configureOutput(uint8_t pin, bool initialHigh) override;
bool digitalWrite(uint8_t pin, bool high) override;
```

Seu construtor/`begin` pode aceitar endereço e configuração específicos. Esses argumentos pertencem ao sketch/perfil, não à interface genérica. As escritas devem preservar os demais bits, serializar acessos e retornar `false` em erro. Não devem desenhar nem chamar SD de volta: são invocadas enquanto o SD segura uma transação SPI.

As operações CH422G são para setup/tarefas, não ISR. O mutex protege atualizações da mesma instância; Wire sincroniza suas transações. Backlight não deve regravar a máscara inicial nem desmarcar o cartão. I²C acrescenta latência à seleção; não há promessa de desempenho igual a GPIO direto.

`WaveshareRgbCh422g` permanece com `begin(bool)` e `setBacklight(bool)` e agora usa o driver genérico. Também pode ser passado em `sd.expander = &boardControls`. Seu perfil é fixo em SDA8/SCL9 e preserva a máscara antiga `0x0FFB`; para outros pinos/níveis/barramentos, use a API genérica. Não crie o helper antigo e um CH422GExpander para o mesmo chip.

O transporte de SD expandido está na DisplayWX, adaptado do Arduino-ESP32 3.3.12. Não modifica o pacote Arduino nem depende de outra biblioteca de expansores. Consulte [origem e licença](../src/storage/EXPANDER_SD_NOTICE.md).

## 9. Validação

`tests/run_host_tests.ps1` cobre preservação das saídas, falhas de I²C, concorrência, outro TwoWire, regressão do helper antigo, montagem/desmontagem, propriedade da sessão, CS nativo/expandido e leitura/escrita de setor com dispositivo SPI simulado.

Na raiz da biblioteca, os testes podem ser executados com `./tests/run_host_tests.ps1`. Para compilar/linkar o exemplo combinado no ambiente Arduino portátil local, após configurar `TOUCH_GT911`:

```powershell
./tests/run_arduino_build.ps1 -CompactFonts -BuildName expander-rgb-sd `
  -SketchPath "$PWD/examples/expander/ch422g_rgb_touch_sd/ch422g_rgb_touch_sd.ino"
```

`-CompactFonts` reduz apenas as famílias de fontes incluídas durante a verificação. Não desativa display, touch, SD ou expansor. O script não faz upload.

Compilação e simulação não substituem teste físico. Antes de distribuir um perfil, verificar resets, cores, touch, USB/seleções auxiliares, backlight, SD, reinicialização e coexistência dos consumidores. Não há detecção automática de remoção do cartão ou de alterações físicas do expansor.
