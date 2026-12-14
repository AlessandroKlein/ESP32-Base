#pragma once

#include <Arduino.h>
#include <cstdint>
#include <vector>

#include "core/storage/Storage.hpp"

// =============================================================================
// ESP32-Base — ConfigManager (configuración transaccional, schema=1)
// =============================================================================
// D-0042 / D-0023 / D-0024. Configuración jerárquica versionada, persistida en
// NVS a través del Storage API. Aplica con validación previa y rollback.

namespace base {

struct StationConfig {
  String id;
  String name;
};

struct NetworkConfig {
  String mode;      // "STA" | "AP"
  String ssid;
  String password;
  String hostname;
  bool mdns;
  String ip;        // IP estática (vacío = DHCP)
  String gateway;
  String subnet;
  String dns;
};

struct WeatherConfig {
  float altitude = 0.0f;            // metros (para QNH y altitud barométrica)
  float windNorthOffset = 0.0f;     // grados (fine-tune del norte de la veleta)
  uint8_t windDirectionPin = 0;     // ADC de la veleta WH-SP-WD (0 = sin veleta)
  float windRpull = 10000.0f;       // pull-up de la veleta (Ω)
  // Red de 8 resistencias de la veleta, en orden del datasheet:
  // N, NE, E, SE, S, SO, O, NO. Las 16 posiciones son 8 directas + 8 en paralelo.
  float windResistors[8] = {33000.0f, 8200.0f, 1000.0f, 2200.0f,
                            3900.0f, 16000.0f, 120000.0f, 64900.0f};
};

struct SystemConfig {
  String timezone;
  String ntpServer = "pool.ntp.org";
  String logLevel;
  String units = "metric";          // "metric" | "imperial"
  String lang = "es";               // "es" | "en" (idioma de la web)
  String updateChannel = "stable";  // "stable" | "beta" | "alpha"
  WeatherConfig weather;            // configuración específica de dominio
};

struct StorageConfig {
  String backend;   // "littlefs" | "flash" | "sd"
  uint32_t retentionDays;
  bool sdEnabled = false;   // microSD (SPI): guarda el histórico para las gráficas
  uint8_t sdCsPin = 4;      // chip-select de la microSD (BASE_PIN_SD_CS)
};

// Roles RBAC para control de acceso a APIs
enum class ApiRole : uint8_t {
  None = 0,
  Viewer = 1,      // solo lectura: GET /api/v1/*
  Operator = 2,    // lectura + POST/PUT de configuración no crítica
  Admin = 3,       // acceso completo incluyendo OTA, restart, security
  CentralServer = 4 // rol especial para Servidor Central
};

inline const char* apiRoleName(ApiRole r) {
  switch (r) {
    case ApiRole::Viewer: return "viewer";
    case ApiRole::Operator: return "operator";
    case ApiRole::Admin: return "admin";
    case ApiRole::CentralServer: return "central_server";
    default: return "none";
  }
}

struct SecurityConfig {
  String apiKey;     // clave de la web local (D-0048); vacía = sin autenticación
  String serverKey;  // Central Server key (high-risk config, via API)
  String username;   // usuario del login web (vacío = "admin")
  String password;   // contraseña del login web (vacío = sin login)
  String extraKeys;  // JSON: {"nombre":"clave", ...} — claves API adicionales (revocables)
  String roles;      // JSON: {"clave":"role", ...} — roles para claves API (viewer/operator/admin/central_server)
  // OTA signing (D-0046): verificación de firma del firmware
  String otaPubKey;      // clave pública PEM para verificación de firma ECDSA/P-256
  String otaSignAlgo;    // algoritmo: "ecdsa_p256" | "rsa_pss"
};

struct EnergyConfig {
  uint8_t rainPin = 0;  // GPIO del pluviómetro (D-0022); 0 = deshabilitado
};

struct PublishersConfig {
  String webhookUrl;   // vacío = deshabilitado
  String mqttHost;     // vacío = deshabilitado
  uint16_t mqttPort = 1883;
  String mqttTopic = "sema/measurement";
  String mqttUser;     // vacío = sin autenticación
  String mqttPass;
};

// Especificación de una regla de alarma (D-0059): configurable.
struct RuleSpec {
  String name;
  String sensorId;   // "" = cualquier sensor
  String channelId;  // magnitud a vigilar
  String op;         // "gt" | "lt" | "ge" | "le"
  float value = 0.0f;
};

// Especificación de calibración por canal (D-0055): configurable.
struct CalibrationSpec {
  String sensorId;
  String channelId;
  float gain = 1.0f;
  float offset = 0.0f;
  bool hasRange = false;
  float min = 0.0f;
  float max = 0.0f;
};

// Especificación de un sensor (D-0042): el catálogo se define por configuración.
struct SensorSpec {
  String id;
  String model;      // "BME280" | "SHT40" | "DS18B20" | "BH1750" | "AHT20" | "ADC" | …
  bool enabled = false;  // false = sensor apagado (seguridad: se habilita al configurar)
  uint8_t address = 0;   // dirección I²C (0 = default del driver; p. ej. 0x76/0x77)
  String rom;            // dirección ROM 1-Wire del DS18B20 (16 hex; vacío = autodetección)
  uint8_t sda = 21;
  uint8_t scl = 22;
  uint8_t bus = 0;     // I²C: 0 = nativo; != 0 = CS del SC18IS602B (expansor I²C por SPI)
  uint8_t uart = 0;    // UART: 0 = GPIO nativo; != 0 = CS del MAX14830 (expansor UART por SPI)
  uint8_t uartPort = 0;  // puerto UART del MAX14830 (0..3)
  uint8_t pin = 0;
  uint8_t rxPin = 0;  // para sensores UART (p. ej. PMS5003)
  uint8_t txPin = 0;
  String channel;    // para sensores analógicos (p. ej. "voltage")
  String unit;       // unidad (p. ej. "V")
  float scale = 1.0f;
  float offset = 0.0f;
  // Filtros y configuración de señal
  uint32_t debounceUs = 1000;  // debounce para PCNT (pulsos lluvia/viento) en microsegundos
  uint8_t samples = 16;        // número de muestras para promedio ADC
  // Configuración de filtro por tipo de sensor (JSON opcional)
  String filterConfig;         // JSON: {"type":"moving_average","window":5} etc.
};

// Especificación de un pin GPIO standalone (entradas/salidas digitales).
struct GpioSpec {
  String id;
  uint8_t pin = 0;
  String mode;      // "output" | "input" | "input_pullup" | "input_pulldown"
  uint8_t initial = 0;
  uint8_t expanderAddr = 0;  // 0 = pin nativo; != 0 = MCP23017 en esa dirección I²C
};

// =============================================================================
// RTC (Reloj Tiempo Real) — SPI e I²C
// =============================================================================

// Tipo de RTC
enum class RtcType : uint8_t {
  NONE = 0,
  DS3234_SPI = 1,      // DS3234 SPI
  PCF2129_SPI = 2,     // PCF2129/PCF2127 SPI
  DS1305_SPI = 3,      // DS1305/DS1306 SPI
  DS1302_SPI = 4,      // DS1302 SPI (3-wire)
  DS3231_I2C = 5,      // DS3231 I²C
};

// Configuración RTC
struct RtcConfig {
  RtcType type = RtcType::NONE;
  bool enabled = false;
  
  // SPI (DS3234, PCF2129, DS1305, DS1306)
  uint8_t csPin = 0;           // Chip select (0 = no usar)
  uint8_t spiMode = 0;         // Modo SPI (0 o 1 según datasheet)
  uint32_t spiClock = 1000000; // Reloj SPI Hz (máx 4MHz DS3234, 1MHz PCF2129)
  
  // I²C (DS3231)
  uint8_t i2cAddress = 0x68;   // Dirección I²C (default 0x68)
  
  // DS1302 específico (3-wire: RST, CLK, DAT)
  uint8_t rstPin = 0;          // Pin RST (CE)
  uint8_t clkPin = 0;          // Pin CLK (SCLK)
  uint8_t datPin = 0;          // Pin DAT (I/O)
  
  // Funciones avanzadas
  bool useTemperatureComp = false;  // DS3234/DS3231/PCF2129
  bool useTrickleCharge = false;    // DS1305/DS1306
  bool enableAlarm = false;         // Alarmas/interrupciones
  uint8_t alarmPin = 0;             // Pin INT/SQW del RTC
};

// =============================================================================
// ADC SPI (MCP3008 / MCP3208)
// =============================================================================

enum class AdcSpiType : uint8_t {
  NONE = 0,
  MCP3008 = 1,    // 10-bit, 8 canales
  MCP3208 = 2,    // 12-bit, 8 canales
};

struct AdcSpiConfig {
  AdcSpiType type = AdcSpiType::NONE;
  bool enabled = false;
  uint8_t csPin = 0;           // Chip select SPI (0 = no usar)
  uint32_t spiClock = 1000000; // Reloj SPI Hz (MCP3008: 3.6MHz, MCP3208: 3.6MHz)
  uint8_t channels[8] = {0};   // 0=no usado, 1=leer canal 0-7
  float vref = 3.3f;           // Referencia de voltaje (V)
};

// Shift register standalone (74HC595 salida / 74HC165 entrada).
// DAT (MOSI) y CLK (SCLK) son los pines SPI del bus, ya configurados; cada chip
// solo tiene su propio LATCH (RCLK / SH-LD). Se pueden encadenar varios.
struct ShiftRegisterConfig {
  String type = "74HC595";  // "74HC595" | "74HC165" | "74HC165_CASCADE"
  uint8_t latchPin = 0;     // RCLK (595) / SH-LD (165)
  uint8_t pinModes[8] = {0};
  
  // NUEVO: Para cascada de 74HC165
  uint8_t cascadeCount = 1;  // Número de chips en cascada (1-8)
  // Nota: en cascada, el DOUT del último va a MISO del ESP32
};

// MCP23S17 — expansor GPIO por SPI (16 pines A0-A7, B0-B7). CS por chip.
struct Mcp23s17Config {
  uint8_t csPin = 0;           // chip select SPI (0 = no usar)
  uint8_t pinModes[16] = {0};  // 0=no usado, 1=salida, 2=entrada
  
  // NUEVO: Pines de interrupción INTA/INTB
  uint8_t intAPin = 0;         // Pin INTA (interrupciones puerto A) (0 = no usar)
  uint8_t intBPin = 0;         // Pin INTB (interrupciones puerto B) (0 = no usar)
  bool intMirror = true;       // true = INTA/INTB espejo, false = separados
  bool intOpenDrain = false;   // true = open-drain (necesita pull-up)
  bool intActiveLow = true;    // true = activo en LOW
  
  // NUEVO: Para múltiples MCP23S17 en cascada (mismo CS, diferente dirección SPI)
  // Dirección SPI: 0x00-0x07 (A2:A1:A0 pines hardware)
  uint8_t spiAddresses[8] = {0};  // 0 = no usar, 1-8 = dirección SPI 0x00-0x07
  uint8_t chipCount = 1;          // Número de chips (1-8)
};

// Expansor SPI genérico (UART o I²C). Solo requiere chip-select (CS).
struct SpiExpanderConfig {
  String type = "MAX14830";  // "MAX14830" (UART) | "SC18IS602B" (I²C)
  uint8_t csPin = 0;         // chip select SPI (0 = no usar)
};
// ponytail: MAX14830 (quad UART SPI) sin librería en registry — driver diferido; SpiExpanderConfig.type="MAX14830" es placeholder.

// PCA9685 — expansor PWM por I²C (16 canales) para válvulas/dimmers/servos.
struct Pca9685Config {
  uint8_t address = 0;           // dirección I²C (0 = no usar; típico 0x40)
  uint16_t frequency = 50;       // frecuencia PWM compartida (Hz)
  uint16_t channels[16] = {0};   // duty por canal (0..4095; 0 = apagado)
};

// PCF8574/PCF8575 — expansor GPIO por I²C (8/16 pines).
struct Pcf8574Config {
  uint8_t address = 0;           // dirección I²C (0 = no usar; típico 0x20)
  String type = "PCF8574";       // "PCF8574" (8 pines) | "PCF8575" (16 pines)
  uint8_t pinModes[16] = {0};    // 0=no usado, 1=salida, 2=entrada
};

// SC16IS752 — UART dual por I²C (2 puertos UART A/B).
struct Sc16is752Config {
  uint8_t address = 0;        // dirección I²C (0 = no usar; típico 0x48)
  uint32_t baudrate = 9600;   // baudios de los 2 UART
};

// SC18IS602B — puente I²C→SPI (SPI maestro a través del bus I²C).
struct Sc18is602bConfig {
  uint8_t address = 0;        // dirección I²C (0 = no usar; típico 0x28)
  uint32_t spiClock = 100000; // reloj SPI (Hz)
  uint8_t spiMode = 0;        // modo SPI 0..3
};

// TCA9548A — mux I²C de 8 canales.
struct Tca9548aConfig {
  uint8_t address = 0;        // dirección I²C (0 = no usar; típico 0x70)
  uint8_t activeChannel = 0;  // canal activo 0..7
};

// ADS1115 — ADC 16-bit de 4 canales por I²C (A0-A3).
struct Ads1115Config {
  uint8_t address = 0;           // dirección I²C (0 = no usar; típico 0x48)
  uint8_t channels[4] = {0};     // 0=no usado, 1=leer ese canal (A0-A3)
};

// Transceiver RS485 (Modbus RTU). Todos son half-duplex con DE/RE activo-alto
// (control idéntico vía BASE_PIN_MODBUS_DERE). La diferencia real entre modelos
// es el aislamiento galvánico: TD501D485H y ADM2483BRWZ aíslan; MAX3485ED y
// SN65HVD75DR no aíslan. La selección es informativa/configurable.
enum class ModbusTransceiver : uint8_t {
  NONE = 0,         // sin transceiver (RS232 directo / pruebas)
  AUTO = 1,         // selección automática (default)
  MAX3485ED = 2,    // 3.3V, sin aislar, hasta 250 kbps
  SN65HVD75DR = 3,  // 3.3V, sin aislar, slew-rate limitado (EMI baja)
  TD501D485H = 4,   // aislado, 3.3V, pin-compatible con ADM2483
  ADM2483BRWZ = 5   // aislado, half-duplex, hasta 500 kbps
};

// Transceiver CAN. RS = standby (HIGH=normal, LOW=standby); NO es slope-control
// (el slope-control es el SN65HVD230).
enum class CanTransceiver : uint8_t {
  NONE = 0,          // sin transceiver
  AUTO = 1,          // auto (RS sin usar, modo normal)
  SN65HVD233DR = 2,  // RS = standby, lógica 3.3V
  SN65HVD234DR = 3   // RS = standby, 3.3V, bus tolerante a 5V
};

// RS485 / Modbus RTU (maestro de un esclavo).
struct ModbusConfig {
  bool enabled = false;
  uint8_t rxPin = 16;
  uint8_t txPin = 17;
  uint8_t deRePin = 0;        // DE/RE del transceiver RS485 (0 = sin control)
  uint8_t uart = 0;           // 0 = GPIO nativo; != 0 = CS del MAX14830 (UART por SPI)
  uint8_t uartPort = 0;       // puerto UART del MAX14830 (0..3)
  uint32_t baud = 9600;
  uint8_t slaveId = 1;
  uint16_t registerAddr = 0;  // dirección del primer registro
  uint16_t registerCount = 4; // cantidad de registros a leer
  ModbusTransceiver transceiver = ModbusTransceiver::AUTO;
};

// CAN (TWAI, CAN 2.0).
struct CanConfig {
  bool enabled = false;
  uint8_t txPin = 5;
  uint8_t rxPin = 4;
  uint32_t speed = 500000;  // bps: 125000 | 250000 | 500000 | 1000000
  CanTransceiver transceiver = CanTransceiver::AUTO;
  uint8_t rsPin = 0;        // RS (standby) del transceiver; 0 = sin control
};

// Modbus TCP servidor (puente de protocolos, transporte-agnóstico). Escucha
// sobre la pila de red activa (WiFi, Ethernet o AP), sin atarse a ninguna.
struct ModbusTcpConfig {
  bool enabled = false;
  uint16_t port = 502;  // puerto TCP de escucha (502 estándar Modbus)
  uint8_t unitId = 1;   // Unit ID del servidor (Modbus TCP: casi siempre ignorado)
};

// BACnet/IP servidor (puente de protocolos, transporte-agnóstico). Expone un
// objeto Device + Analog Inputs (magnitudes) + Binary Inputs (alarmas/estados).
struct BacnetConfig {
  bool enabled = false;
  uint32_t deviceInstance = 1000;  // instancia BACnet del objeto Device (0..4194302)
  uint16_t networkNumber = 0;      // red BACnet local (BACnet/IP red única = 0;
                                   // solo importa con BBMD/routing, hoy informativo)
  uint16_t udpPort = 47808;        // puerto UDP de escucha (0xBAC0 estándar)
};

// ESP-NOW mesh (maestro/esclavo). Capa de malla de corto alcance sobre el radio
// WiFi (sin IP). El maestro agrega esclavos; los esclavos publican mediciones.
struct MeshConfig {
  bool enabled = false;
  uint8_t role = 0;              // 0=off, 1=maestro, 2=esclavo
  uint8_t channel = 1;           // canal WiFi 1..14 (0 = canal actual)
  uint8_t peerCount = 0;         // nº de peers configurados (0..16)
  String peerMacs[16];           // MACs "AA:BB:CC:DD:EE:FF"; FF:..=broadcast
  uint16_t sendIntervalSec = 10; // periodo heartbeat/announce (0 = solo a demanda)
};

// LoRa (SX1262, módulo Silicontra SX1262PATR8-GC).
struct LoraConfig {
  bool enabled = false;
  uint8_t csPin = 5;
  uint8_t rstPin = 14;
  uint8_t dio1Pin = 26;
  uint8_t busyPin = 27;
  float frequency = 915.0f;   // MHz
  float bandwidth = 125.0f;   // kHz
  uint8_t spreading = 7;      // 7..12
  uint8_t codingRate = 5;     // 5..8
  int8_t txPower = 14;        // dBm
};

// Zigbee (RF-BM-2652P2 / CC2652P2, ZNP por UART).
struct ZigbeeConfig {
  bool enabled = false;
  uint8_t rxPin = 16;
  uint8_t txPin = 17;
  uint8_t uart = 0;           // 0 = GPIO nativo; != 0 = CS del MAX14830 (UART por SPI)
  uint8_t uartPort = 0;       // puerto UART del MAX14830 (0..3)
  uint32_t baud = 115200;
};

// Ethernet: nativo (LAN8720A por RMII) o SPI (W5500), según la board.
struct EthernetConfig {
  bool enabled = false;
  // LAN8720A (RMII) — board con MAC Ethernet nativa
  uint8_t mdcPin = 23;
  uint8_t mdioPin = 18;
  uint8_t phyAddr = 1;
  int powerPin = -1;   // -1 = sin control de alimentación de la PHY
  // W5500 (SPI) — board sin MAC nativa (driver ESP-IDF)
  uint8_t csPin = 5;
  int rstPin = -1;     // -1 = sin pin de reset
  int irqPin = 4;      // -1 = sin IRQ (modo polling)
  uint8_t sckPin = 18;
  uint8_t misoPin = 19;
  uint8_t mosiPin = 21;
};

// Configuración completa (schema=1).
struct Config {
  uint32_t schemaVersion = 1;
  StationConfig station;
  NetworkConfig network;
  SystemConfig system;
  StorageConfig storage;
  SecurityConfig security;
  EnergyConfig energy;
  PublishersConfig publishers;
  std::vector<SensorSpec> sensors;          // vacío = usar catálogo por defecto
  std::vector<RuleSpec> rules;              // vacío = usar regla por defecto
  std::vector<CalibrationSpec> calibrations; // vacío = usar calibración por defecto
  std::vector<GpioSpec> gpio;              // GPIO standalone (opcional)
  RtcConfig rtc;                           // RTC (opcional)
  AdcSpiConfig adcSpi;                     // ADC SPI MCP3008/MCP3208 (opcional)
  Mcp23s17Config mcp23s17;                 // expansor GPIO SPI MCP23S17 (opcional)
  std::vector<ShiftRegisterConfig> shiftRegisters;  // shift registers (encadenables)
  std::vector<SpiExpanderConfig> spiExpanders;       // expansores SPI (MAX14830/SC18IS602B)
  Pca9685Config pca9685;                   // expansor PWM PCA9685 (opcional)
  Pcf8574Config pcf8574;                   // expansor GPIO PCF8574/8575 (opcional)
  Sc16is752Config sc16is752;               // UART dual I²C SC16IS752 (opcional)
  Sc18is602bConfig sc18is602b;             // puente I²C→SPI SC18IS602B (opcional)
  Tca9548aConfig tca9548a;                 // mux I²C TCA9548A (opcional)
  Ads1115Config ads1115;                   // ADC I²C ADS1115 (opcional)
  ModbusConfig modbus;                     // RS485/Modbus (opcional)
  CanConfig can;                           // CAN/TWAI (opcional)
  ModbusTcpConfig modbusTcp;               // Modbus TCP servidor (opcional)
  BacnetConfig bacnet;                     // BACnet/IP servidor (opcional)
  MeshConfig mesh;                         // ESP-NOW mesh maestro/esclavo (opcional)
  LoraConfig lora;                         // LoRa/SX1262 (opcional)
  ZigbeeConfig zigbee;                     // Zigbee/CC2652P2 (opcional)
  EthernetConfig ethernet;                 // Ethernet LAN8720A/W5500 (opcional)
  uint8_t i2cSda = 21;                     // bus I²C compartido (SDA)
  uint8_t i2cScl = 22;                     // bus I²C compartido (SCL)
};

class ConfigManager {
public:
  explicit ConfigManager(KeyValueStore& store);

  bool load();                    // carga desde NVS o aplica defaults
  bool save();                    // persiste el estado actual
  bool apply(const Config& next); // valida + aplica + persiste + rollback

  const Config& get() const { return config_; }
  bool valid() const { return valid_; }
  bool toJson(String& out) const { return serialize(out); }
  bool applyJson(const String& json);  // parsea y aplica transaccionalmente
  bool applyJson(const String& json, String* errorOut);  // con mensaje de error
  bool migrate();  // migra config de schema anterior al actual

private:
  bool validate(const Config& c, String* errorOut) const;
  bool validate(const Config& c) const;
  bool serialize(String& out) const;
  bool parseInto(const String& in, Config& c);
  bool deserialize(const String& in);
  bool migrateConfig(Config& c, uint32_t fromSchema, uint32_t toSchema);

  KeyValueStore& store_;
  Config config_;
  Config backup_;
  bool valid_ = false;
};

}  // namespace base
