#include "core/ConfigManager.hpp"

#include <ArduinoJson.h>
#include <LittleFS.h>

#include "base/board_config.h"

namespace base {

static const char* kConfigKey = "config";
static const char* kConfigFile = "/config.json";  // LittleFS: la config supera el límite de 4 KB de una entrada NVS

// Si BASE_PINS_FROM_FILE, fija los pines desde HwProfile.hpp (PCB) e ignora
// los que vengan de la web.
static void applyHwProfile(Config& c) {
#if BASE_PINS_FROM_FILE
  c.can.txPin = BASE_PIN_CAN_TX;
  c.can.rxPin = BASE_PIN_CAN_RX;

  c.modbus.rxPin = BASE_PIN_MODBUS_RX;
  c.modbus.txPin = BASE_PIN_MODBUS_TX;
  c.modbus.deRePin = BASE_PIN_MODBUS_DERE;

  c.zigbee.rxPin = BASE_PIN_ZIGBEE_RX;
  c.zigbee.txPin = BASE_PIN_ZIGBEE_TX;

  c.lora.csPin = BASE_CS_LORA;
  c.lora.rstPin = BASE_PIN_LORA_RST;
  c.lora.dio1Pin = BASE_PIN_LORA_DIO1;
  c.lora.busyPin = BASE_PIN_LORA_BUSY;

  c.ethernet.mdcPin = BASE_PIN_ETH_MDC;
  c.ethernet.mdioPin = BASE_PIN_ETH_MDIO;
  c.ethernet.phyAddr = BASE_PIN_ETH_PHY_ADDR;
  c.ethernet.powerPin = BASE_PIN_ETH_POWER;
  c.ethernet.csPin = BASE_CS_ETHERNET_W5500;
  c.ethernet.rstPin = BASE_PIN_ETH_W5500_RST;
  c.ethernet.irqPin = BASE_PIN_ETH_W5500_IRQ;
  c.ethernet.sckPin = BASE_ETH_SPI_SCK;
  c.ethernet.misoPin = BASE_ETH_SPI_MISO;
  c.ethernet.mosiPin = BASE_ETH_SPI_MOSI;
#endif
}

ConfigManager::ConfigManager(KeyValueStore& store) : store_(store) {}

bool ConfigManager::load() {
  String raw;
  // 1) LittleFS (D-0046): la config JSON puede superar los ~4 KB de una entrada
  //    NVS, por lo que se persiste en archivo.
  if (LittleFS.begin(true)) {
    File f = LittleFS.open(kConfigFile, "r");
    if (f) {
      raw = f.readString();
      f.close();
      if (raw.length() > 0 && deserialize(raw) && validate(config_)) {
        // Intentar migrar si la schema version es antigua
        migrate();
        valid_ = true;
        return true;
      }
    }
  }
  // 2) Backward-compat: config previa en NVS (se migra al guardar).
  if (store_.getString(kConfigKey, raw) && raw.length() > 0) {
    if (deserialize(raw) && validate(config_)) {
      // Intentar migrar si la schema version es antigua
      migrate();
      valid_ = true;
      return true;
    }
  }

  // Defaults (schema=1).
  config_ = Config{};
  config_.schemaVersion = 1;
  config_.station.id = "base-001";
  config_.station.name = "Base Station";
  config_.network.mode = "STA";
  config_.network.hostname = "base-001";
  config_.network.mdns = true;
  config_.system.timezone = "America/Argentina/Buenos_Aires";
  config_.system.logLevel = "INFO";
  config_.storage.backend = "littlefs";
  config_.storage.retentionDays = 30;

  valid_ = validate(config_);
  return valid_;
}

bool ConfigManager::save() {
  String raw;
  if (!serialize(raw)) {
    Serial.println("[cfg] serialize failed");
    return false;
  }
  // Persiste en LittleFS (D-0046): el JSON serializado puede superar los ~4 KB
  // que admite una entrada NVS (nvs_set_str falla → todos los formularios de
  // guardado daban error). No se usa NVS para no limitar el tamaño de la config.
  if (!LittleFS.begin(true)) {
    Serial.println("[cfg] LittleFS no disponible");
    return false;
  }
  File f = LittleFS.open(kConfigFile, "w");
  if (!f) {
    Serial.println("[cfg] no se pudo abrir /config.json");
    return false;
  }
  const size_t n = f.print(raw);
  f.close();
  if (n != raw.length()) {
    Serial.println("[cfg] escritura incompleta de /config.json");
    return false;
  }
  return true;
}

bool ConfigManager::apply(const Config& next) {
  if (!validate(next)) {
    return false;
  }
  backup_ = config_;
  config_ = next;
  if (!save()) {
    config_ = backup_;  // rollback
    return false;
  }
  valid_ = true;
  return true;
}

bool ConfigManager::validate(const Config& c, String* errorOut) const {
  if (c.schemaVersion != 1) {
    if (errorOut) *errorOut = "Schema version mismatch: expected 1, got " + String(c.schemaVersion) + ". Config discarded. Use /api/v1/config with correct schema.";
    return false;
  }
  if (c.station.id.length() == 0) {
    if (errorOut) *errorOut = "Station ID required";
    return false;
  }
  if (c.network.mode != "STA" && c.network.mode != "AP") {
    if (errorOut) *errorOut = "Invalid network mode: must be STA or AP";
    return false;
  }
  if (c.storage.backend != "littlefs" && c.storage.backend != "flash" &&
      c.storage.backend != "sd") {
    if (errorOut) *errorOut = "Invalid storage backend: must be littlefs, flash, or sd";
    return false;
  }
  
  // Validar RTC: solo uno habilitado
  int rtcCount = 0;
  if (c.rtc.enabled && c.rtc.type != base::RtcType::NONE) rtcCount++;
  if (rtcCount > 1) {
    if (errorOut) *errorOut = "Only one RTC can be enabled at a time";
    return false;
  }
  
  // Validar ADC SPI: solo uno habilitado
  if (c.adcSpi.enabled && c.adcSpi.type != base::AdcSpiType::NONE) {
    if (c.adcSpi.csPin == 0) {
      if (errorOut) *errorOut = "ADC SPI enabled but no CS pin configured";
      return false;
    }
  }
  
  return true;
}

bool ConfigManager::validate(const Config& c) const {
  return validate(c, nullptr);
}

bool ConfigManager::serialize(String& out) const {
  DynamicJsonDocument doc(16384);
  doc["schema_version"] = config_.schemaVersion;
  doc["station"]["id"] = config_.station.id;
  doc["station"]["name"] = config_.station.name;
  doc["network"]["mode"] = config_.network.mode;
  doc["network"]["ssid"] = config_.network.ssid;
  doc["network"]["password"] = config_.network.password;
  doc["network"]["hostname"] = config_.network.hostname;
  doc["network"]["mdns"] = config_.network.mdns;
  doc["network"]["ip"] = config_.network.ip;
  doc["network"]["gateway"] = config_.network.gateway;
  doc["network"]["subnet"] = config_.network.subnet;
  doc["network"]["dns"] = config_.network.dns;
  doc["system"]["timezone"] = config_.system.timezone;
  doc["system"]["ntp_server"] = config_.system.ntpServer;
  doc["system"]["log_level"] = config_.system.logLevel;
  doc["system"]["units"] = config_.system.units;
  doc["system"]["lang"] = config_.system.lang;
  doc["system"]["update_channel"] = config_.system.updateChannel;
  doc["system"]["altitude"] = config_.system.weather.altitude;
  doc["system"]["wind_north_offset"] = config_.system.weather.windNorthOffset;
  doc["system"]["wind_direction_pin"] = config_.system.weather.windDirectionPin;
  doc["system"]["wind_rpull"] = config_.system.weather.windRpull;
  JsonArray wr = doc["system"].createNestedArray("wind_resistors");
  for (uint8_t i = 0; i < 8; ++i) {
    wr.add(config_.system.weather.windResistors[i]);
  }

  doc["storage"]["backend"] = config_.storage.backend;
  doc["storage"]["retention_days"] = config_.storage.retentionDays;
  doc["storage"]["sd_enabled"] = config_.storage.sdEnabled;
  doc["storage"]["sd_cs"] = config_.storage.sdCsPin;
  doc["security"]["api_key"] = config_.security.apiKey;
  doc["security"]["server_key"] = config_.security.serverKey;
  doc["security"]["username"] = config_.security.username;
  doc["security"]["password"] = config_.security.password;
  doc["security"]["extra_keys"] = config_.security.extraKeys;
  doc["energy"]["rain_pin"] = config_.energy.rainPin;
  doc["publishers"]["webhook_url"] = config_.publishers.webhookUrl;
  doc["publishers"]["mqtt_host"] = config_.publishers.mqttHost;
  doc["publishers"]["mqtt_port"] = config_.publishers.mqttPort;
  doc["publishers"]["mqtt_topic"] = config_.publishers.mqttTopic;
  doc["publishers"]["mqtt_user"] = config_.publishers.mqttUser;
  doc["publishers"]["mqtt_pass"] = config_.publishers.mqttPass;
  JsonArray rules = doc.createNestedArray("rules");
  for (const RuleSpec& r : config_.rules) {
    JsonObject o = rules.createNestedObject();
    o["name"] = r.name;
    o["sensor_id"] = r.sensorId;
    o["channel_id"] = r.channelId;
    o["op"] = r.op;
    o["value"] = r.value;
  }
  JsonArray calibrations = doc.createNestedArray("calibrations");
  for (const CalibrationSpec& c : config_.calibrations) {
    JsonObject o = calibrations.createNestedObject();
    o["sensor_id"] = c.sensorId;
    o["channel_id"] = c.channelId;
    o["gain"] = c.gain;
    o["offset"] = c.offset;
    o["has_range"] = c.hasRange;
    o["min"] = c.min;
    o["max"] = c.max;
  }
  JsonArray sensors = doc.createNestedArray("sensors");
  for (const SensorSpec& s : config_.sensors) {
    JsonObject o = sensors.createNestedObject();
    o["id"] = s.id;
    o["model"] = s.model;
    o["enabled"] = s.enabled;
    o["address"] = s.address;
    o["rom"] = s.rom;
    o["sda"] = s.sda;
    o["scl"] = s.scl;
    o["bus"] = s.bus;
    o["uart"] = s.uart;
    o["uart_port"] = s.uartPort;
    o["pin"] = s.pin;
    o["rx"] = s.rxPin;
    o["tx"] = s.txPin;
    o["channel"] = s.channel;
    o["unit"] = s.unit;
    o["scale"] = s.scale;
    o["offset"] = s.offset;
    o["debounce_us"] = s.debounceUs;
    o["samples"] = s.samples;
    o["filter_config"] = s.filterConfig;
  }
  JsonArray gpio = doc.createNestedArray("gpio");
  for (const GpioSpec& g : config_.gpio) {
    JsonObject o = gpio.createNestedObject();
    o["id"] = g.id;
    o["pin"] = g.pin;
    o["mode"] = g.mode;
    o["initial"] = g.initial;
    o["expander_addr"] = g.expanderAddr;
  }
  doc["mcp23s17_cs"] = config_.mcp23s17.csPin;
  JsonArray mp = doc.createNestedArray("mcp23s17_pins");
  for (int i = 0; i < 16; ++i) {
    mp.add(config_.mcp23s17.pinModes[i]);
  }
  
  // MCP23S17 extended
  doc["mcp23s17_inta_pin"] = config_.mcp23s17.intAPin;
  doc["mcp23s17_intb_pin"] = config_.mcp23s17.intBPin;
  doc["mcp23s17_int_mirror"] = config_.mcp23s17.intMirror;
  doc["mcp23s17_int_open_drain"] = config_.mcp23s17.intOpenDrain;
  doc["mcp23s17_int_active_low"] = config_.mcp23s17.intActiveLow;
  JsonArray mcspi = doc.createNestedArray("mcp23s17_spi_addresses");
  for (int i = 0; i < 8; ++i) {
    mcspi.add(config_.mcp23s17.spiAddresses[i]);
  }
  doc["mcp23s17_chip_count"] = config_.mcp23s17.chipCount;
  
  // RTC
  doc["rtc"]["enabled"] = config_.rtc.enabled;
  doc["rtc"]["type"] = static_cast<uint8_t>(config_.rtc.type);
  doc["rtc"]["cs_pin"] = config_.rtc.csPin;
  doc["rtc"]["spi_mode"] = config_.rtc.spiMode;
  doc["rtc"]["spi_clock"] = config_.rtc.spiClock;
  doc["rtc"]["i2c_address"] = config_.rtc.i2cAddress;
  doc["rtc"]["rst_pin"] = config_.rtc.rstPin;
  doc["rtc"]["clk_pin"] = config_.rtc.clkPin;
  doc["rtc"]["dat_pin"] = config_.rtc.datPin;
  doc["rtc"]["use_temp_comp"] = config_.rtc.useTemperatureComp;
  doc["rtc"]["use_trickle_charge"] = config_.rtc.useTrickleCharge;
  doc["rtc"]["enable_alarm"] = config_.rtc.enableAlarm;
  doc["rtc"]["alarm_pin"] = config_.rtc.alarmPin;
  
  // ADC SPI
  doc["adc_spi"]["enabled"] = config_.adcSpi.enabled;
  doc["adc_spi"]["type"] = static_cast<uint8_t>(config_.adcSpi.type);
  doc["adc_spi"]["cs_pin"] = config_.adcSpi.csPin;
  doc["adc_spi"]["spi_clock"] = config_.adcSpi.spiClock;
  JsonArray adc_ch = doc["adc_spi"].createNestedArray("channels");
  for (int i = 0; i < 8; ++i) {
    adc_ch.add(config_.adcSpi.channels[i]);
  }
  doc["adc_spi"]["vref"] = config_.adcSpi.vref;
  
  doc["pca9685_addr"] = config_.pca9685.address;
  doc["pca9685_freq"] = config_.pca9685.frequency;
  JsonArray pc = doc.createNestedArray("pca9685_channels");
  for (int i = 0; i < 16; ++i) {
    pc.add(config_.pca9685.channels[i]);
  }
  doc["pcf8574_addr"] = config_.pcf8574.address;
  doc["pcf8574_type"] = config_.pcf8574.type;
  JsonArray pf = doc.createNestedArray("pcf8574_pins");
  for (int i = 0; i < 16; ++i) {
    pf.add(config_.pcf8574.pinModes[i]);
  }
  doc["sc16is752_addr"] = config_.sc16is752.address;
  doc["sc16is752_baud"] = config_.sc16is752.baudrate;
  doc["sc18is602b_addr"] = config_.sc18is602b.address;
  doc["sc18is602b_spi_clock"] = config_.sc18is602b.spiClock;
  doc["sc18is602b_spi_mode"] = config_.sc18is602b.spiMode;
  doc["tca9548a_addr"] = config_.tca9548a.address;
  doc["tca9548a_channel"] = config_.tca9548a.activeChannel;
  doc["ads1115_addr"] = config_.ads1115.address;
  JsonArray ad = doc.createNestedArray("ads1115_channels");
  for (int i = 0; i < 4; ++i) {
    ad.add(config_.ads1115.channels[i]);
  }
  JsonArray sr = doc.createNestedArray("shift_registers");
  for (const ShiftRegisterConfig& s : config_.shiftRegisters) {
    JsonObject o = sr.createNestedObject();
    o["type"] = s.type;
    o["latch_pin"] = s.latchPin;
    o["cascade_count"] = s.cascadeCount;
    JsonArray pm = o.createNestedArray("pins");
    for (int i = 0; i < 8; ++i) {
      pm.add(s.pinModes[i]);
    }
  }
  JsonArray se = doc.createNestedArray("spi_expanders");
  for (const SpiExpanderConfig& x : config_.spiExpanders) {
    JsonObject o = se.createNestedObject();
    o["type"] = x.type;
    o["cs"] = x.csPin;
  }
  doc["modbus"]["enabled"] = config_.modbus.enabled;
  doc["modbus"]["rx"] = config_.modbus.rxPin;
  doc["modbus"]["tx"] = config_.modbus.txPin;
  doc["modbus"]["de_re"] = config_.modbus.deRePin;
  doc["modbus"]["uart"] = config_.modbus.uart;
  doc["modbus"]["uart_port"] = config_.modbus.uartPort;
  doc["modbus"]["baud"] = config_.modbus.baud;
  doc["modbus"]["slave_id"] = config_.modbus.slaveId;
  doc["modbus"]["register"] = config_.modbus.registerAddr;
  doc["modbus"]["count"] = config_.modbus.registerCount;
  doc["modbus"]["transceiver"] = static_cast<uint8_t>(config_.modbus.transceiver);
  doc["can"]["enabled"] = config_.can.enabled;
  doc["can"]["tx"] = config_.can.txPin;
  doc["can"]["rx"] = config_.can.rxPin;
  doc["can"]["speed"] = config_.can.speed;
  doc["can"]["transceiver"] = static_cast<uint8_t>(config_.can.transceiver);
  doc["can"]["rs"] = config_.can.rsPin;
  doc["modbus_tcp"]["enabled"] = config_.modbusTcp.enabled;
  doc["modbus_tcp"]["port"] = config_.modbusTcp.port;
  doc["modbus_tcp"]["unit_id"] = config_.modbusTcp.unitId;
  doc["bacnet"]["enabled"] = config_.bacnet.enabled;
  doc["bacnet"]["device_instance"] = config_.bacnet.deviceInstance;
  doc["bacnet"]["network_number"] = config_.bacnet.networkNumber;
  doc["bacnet"]["udp_port"] = config_.bacnet.udpPort;
  doc["mesh"]["enabled"] = config_.mesh.enabled;
  doc["mesh"]["role"] = config_.mesh.role;
  doc["mesh"]["channel"] = config_.mesh.channel;
  doc["mesh"]["send_interval"] = config_.mesh.sendIntervalSec;
  JsonArray meshPeers = doc["mesh"].createNestedArray("peer_macs");
  for (uint8_t i = 0; i < config_.mesh.peerCount && i < 16; ++i) {
    meshPeers.add(config_.mesh.peerMacs[i]);
  }
  doc["lora"]["enabled"] = config_.lora.enabled;
  doc["lora"]["cs"] = config_.lora.csPin;
  doc["lora"]["rst"] = config_.lora.rstPin;
  doc["lora"]["dio1"] = config_.lora.dio1Pin;
  doc["lora"]["busy"] = config_.lora.busyPin;
  doc["lora"]["frequency"] = config_.lora.frequency;
  doc["lora"]["bandwidth"] = config_.lora.bandwidth;
  doc["lora"]["spreading"] = config_.lora.spreading;
  doc["lora"]["coding_rate"] = config_.lora.codingRate;
  doc["lora"]["tx_power"] = config_.lora.txPower;
  doc["zigbee"]["enabled"] = config_.zigbee.enabled;
  doc["zigbee"]["rx"] = config_.zigbee.rxPin;
  doc["zigbee"]["tx"] = config_.zigbee.txPin;
  doc["zigbee"]["uart"] = config_.zigbee.uart;
  doc["zigbee"]["uart_port"] = config_.zigbee.uartPort;
  doc["zigbee"]["baud"] = config_.zigbee.baud;
  doc["ethernet"]["enabled"] = config_.ethernet.enabled;
  doc["ethernet"]["mdc"] = config_.ethernet.mdcPin;
  doc["ethernet"]["mdio"] = config_.ethernet.mdioPin;
  doc["ethernet"]["phy_addr"] = config_.ethernet.phyAddr;
  doc["ethernet"]["power"] = config_.ethernet.powerPin;
  doc["ethernet"]["cs"] = config_.ethernet.csPin;
  doc["ethernet"]["rst"] = config_.ethernet.rstPin;
  doc["ethernet"]["irq"] = config_.ethernet.irqPin;
  doc["ethernet"]["sck"] = config_.ethernet.sckPin;
  doc["ethernet"]["miso"] = config_.ethernet.misoPin;
  doc["ethernet"]["mosi"] = config_.ethernet.mosiPin;
  doc["i2c_sda"] = config_.i2cSda;
  doc["i2c_scl"] = config_.i2cScl;
  serializeJson(doc, out);
  return true;
}

bool ConfigManager::parseInto(const String& in, Config& c) {
  DynamicJsonDocument doc(16384);
  const DeserializationError err = deserializeJson(doc, in);
  if (err) {
    return false;
  }
  c.schemaVersion = doc["schema_version"] | 1;
  c.station.id = doc["station"]["id"] | "base-001";
  c.station.name = doc["station"]["name"] | "Base Station";
  c.network.mode = doc["network"]["mode"] | "STA";
  c.network.ssid = doc["network"]["ssid"] | "";
  c.network.password = doc["network"]["password"] | "";
  c.network.hostname = doc["network"]["hostname"] | "base-001";
  c.network.mdns = doc["network"]["mdns"] | true;
  c.network.ip = doc["network"]["ip"] | "";
  c.network.gateway = doc["network"]["gateway"] | "";
  c.network.subnet = doc["network"]["subnet"] | "";
  c.network.dns = doc["network"]["dns"] | "";
  c.system.timezone = doc["system"]["timezone"] | "America/Argentina/Buenos_Aires";
  c.system.ntpServer = doc["system"]["ntp_server"] | "pool.ntp.org";
  c.system.logLevel = doc["system"]["log_level"] | "INFO";
  c.system.units = doc["system"]["units"] | "metric";
  c.system.lang = doc["system"]["lang"] | "es";
  c.system.updateChannel = doc["system"]["update_channel"] | "stable";
  c.system.weather.altitude = doc["system"]["altitude"] | 0.0f;
  c.system.weather.windNorthOffset = doc["system"]["wind_north_offset"] | 0.0f;
  c.system.weather.windDirectionPin = doc["system"]["wind_direction_pin"] | 0;
  c.system.weather.windRpull = doc["system"]["wind_rpull"] | 10000.0f;
  JsonArray wr = doc["system"]["wind_resistors"].as<JsonArray>();
  for (uint8_t i = 0; i < 8 && i < wr.size(); ++i) {
    c.system.weather.windResistors[i] = wr[i] | 0.0f;
  }

  c.storage.backend = doc["storage"]["backend"] | "littlefs";
  c.storage.retentionDays = doc["storage"]["retention_days"] | 30;
  c.storage.sdEnabled = doc["storage"]["sd_enabled"] | false;
  c.storage.sdCsPin = doc["storage"]["sd_cs"] | 4;
  c.security.apiKey = doc["security"]["api_key"] | "";
  c.security.serverKey = doc["security"]["server_key"] | "";
  c.security.username = doc["security"]["username"] | "";
  c.security.password = doc["security"]["password"] | "";
  c.security.extraKeys = doc["security"]["extra_keys"] | "";
  c.energy.rainPin = doc["energy"]["rain_pin"] | 0;
  c.publishers.webhookUrl = doc["publishers"]["webhook_url"] | "";
  c.publishers.mqttHost = doc["publishers"]["mqtt_host"] | "";
  c.publishers.mqttPort = doc["publishers"]["mqtt_port"] | 1883;
  c.publishers.mqttTopic = doc["publishers"]["mqtt_topic"] | "sema/measurement";
  c.publishers.mqttUser = doc["publishers"]["mqtt_user"] | "";
  c.publishers.mqttPass = doc["publishers"]["mqtt_pass"] | "";
  c.rules.clear();
  for (JsonObject o : doc["rules"].as<JsonArray>()) {
    RuleSpec r;
    r.name = o["name"] | "";
    r.sensorId = o["sensor_id"] | "";
    r.channelId = o["channel_id"] | "";
    r.op = o["op"] | "gt";
    r.value = o["value"] | 0.0f;
    c.rules.push_back(r);
  }
  c.calibrations.clear();
  for (JsonObject o : doc["calibrations"].as<JsonArray>()) {
    CalibrationSpec cal;
    cal.sensorId = o["sensor_id"] | "";
    cal.channelId = o["channel_id"] | "";
    cal.gain = o["gain"] | 1.0f;
    cal.offset = o["offset"] | 0.0f;
    cal.hasRange = o["has_range"] | false;
    cal.min = o["min"] | 0.0f;
    cal.max = o["max"] | 0.0f;
    c.calibrations.push_back(cal);
  }
  c.sensors.clear();
  for (JsonObject o : doc["sensors"].as<JsonArray>()) {
    SensorSpec s;
    s.id = o["id"] | "";
    s.model = o["model"] | "";
    s.enabled = o["enabled"] | false;
    s.address = o["address"] | 0;
    s.rom = o["rom"] | "";
    s.sda = o["sda"] | 21;
    s.scl = o["scl"] | 22;
    s.bus = o["bus"] | 0;
    s.uart = o["uart"] | 0;
    s.uartPort = o["uart_port"] | 0;
    s.pin = o["pin"] | 0;
    s.rxPin = o["rx"] | 0;
    s.txPin = o["tx"] | 0;
    s.channel = o["channel"] | "";
    s.unit = o["unit"] | "";
    s.scale = o["scale"] | 1.0f;
    s.offset = o["offset"] | 0.0f;
    s.debounceUs = o["debounce_us"] | 1000;
    s.samples = o["samples"] | 16;
    s.filterConfig = o["filter_config"] | "";
    c.sensors.push_back(s);
  }
  c.gpio.clear();
  for (JsonObject o : doc["gpio"].as<JsonArray>()) {
    GpioSpec g;
    g.id = o["id"] | "";
    g.pin = o["pin"] | 0;
    g.mode = o["mode"] | "input";
    g.initial = o["initial"] | 0;
    g.expanderAddr = o["expander_addr"] | 0;
    c.gpio.push_back(g);
  }
  c.mcp23s17.csPin = doc["mcp23s17_cs"] | 0;
#if BASE_DEMO
  // Demo: el MCP23S17 aparece conectado (CS=5) con sus 16 pines como salidas.
  if (c.mcp23s17.csPin == 0) {
    c.mcp23s17.csPin = 5;
    for (int i = 0; i < 16; ++i) c.mcp23s17.pinModes[i] = 1;
  }
#endif
  JsonArray mp = doc["mcp23s17_pins"].as<JsonArray>();
  for (int i = 0; i < 16 && i < static_cast<int>(mp.size()); ++i) {
    c.mcp23s17.pinModes[i] = mp[i] | 0;
  }
  
  // MCP23S17 extended
  c.mcp23s17.intAPin = doc["mcp23s17_inta_pin"] | 0;
  c.mcp23s17.intBPin = doc["mcp23s17_intb_pin"] | 0;
  c.mcp23s17.intMirror = doc["mcp23s17_int_mirror"] | true;
  c.mcp23s17.intOpenDrain = doc["mcp23s17_int_open_drain"] | false;
  c.mcp23s17.intActiveLow = doc["mcp23s17_int_active_low"] | true;
  JsonArray mcspi = doc["mcp23s17_spi_addresses"].as<JsonArray>();
  for (int i = 0; i < 8 && i < static_cast<int>(mcspi.size()); ++i) {
    c.mcp23s17.spiAddresses[i] = mcspi[i] | 0;
  }
  c.mcp23s17.chipCount = doc["mcp23s17_chip_count"] | 1;
  
  c.pca9685.address = doc["pca9685_addr"] | 0;
  c.pca9685.frequency = doc["pca9685_freq"] | 50;
  JsonArray pc = doc["pca9685_channels"].as<JsonArray>();
  for (int i = 0; i < 16 && i < static_cast<int>(pc.size()); ++i) {
    c.pca9685.channels[i] = pc[i] | 0;
  }
  c.pcf8574.address = doc["pcf8574_addr"] | 0;
  c.pcf8574.type = doc["pcf8574_type"] | "PCF8574";
  JsonArray pf = doc["pcf8574_pins"].as<JsonArray>();
  for (int i = 0; i < 16 && i < static_cast<int>(pf.size()); ++i) {
    c.pcf8574.pinModes[i] = pf[i] | 0;
  }
  c.sc16is752.address = doc["sc16is752_addr"] | 0;
  c.sc16is752.baudrate = doc["sc16is752_baud"] | 9600;
  c.sc18is602b.address = doc["sc18is602b_addr"] | 0;
  c.sc18is602b.spiClock = doc["sc18is602b_spi_clock"] | 100000;
  c.sc18is602b.spiMode = doc["sc18is602b_spi_mode"] | 0;
  c.tca9548a.address = doc["tca9548a_addr"] | 0;
  c.tca9548a.activeChannel = doc["tca9548a_channel"] | 0;
  c.ads1115.address = doc["ads1115_addr"] | 0;
  JsonArray ad = doc["ads1115_channels"].as<JsonArray>();
  for (int i = 0; i < 4 && i < static_cast<int>(ad.size()); ++i) {
    c.ads1115.channels[i] = ad[i] | 0;
  }
  
  // RTC
  c.rtc.enabled = doc["rtc"]["enabled"] | false;
  c.rtc.type = static_cast<base::RtcType>(doc["rtc"]["type"] | 0);
  c.rtc.csPin = doc["rtc"]["cs_pin"] | 0;
  c.rtc.spiMode = doc["rtc"]["spi_mode"] | 0;
  c.rtc.spiClock = doc["rtc"]["spi_clock"] | 1000000;
  c.rtc.i2cAddress = doc["rtc"]["i2c_address"] | 0x68;
  c.rtc.rstPin = doc["rtc"]["rst_pin"] | 0;
  c.rtc.clkPin = doc["rtc"]["clk_pin"] | 0;
  c.rtc.datPin = doc["rtc"]["dat_pin"] | 0;
  c.rtc.useTemperatureComp = doc["rtc"]["use_temp_comp"] | false;
  c.rtc.useTrickleCharge = doc["rtc"]["use_trickle_charge"] | false;
  c.rtc.enableAlarm = doc["rtc"]["enable_alarm"] | false;
  c.rtc.alarmPin = doc["rtc"]["alarm_pin"] | 0;
  
  // ADC SPI
  c.adcSpi.enabled = doc["adc_spi"]["enabled"] | false;
  c.adcSpi.type = static_cast<base::AdcSpiType>(doc["adc_spi"]["type"] | 0);
  c.adcSpi.csPin = doc["adc_spi"]["cs_pin"] | 0;
  c.adcSpi.spiClock = doc["adc_spi"]["spi_clock"] | 1000000;
  JsonArray adc_ch = doc["adc_spi"]["channels"].as<JsonArray>();
  for (int i = 0; i < 8 && i < static_cast<int>(adc_ch.size()); ++i) {
    c.adcSpi.channels[i] = adc_ch[i] | 0;
  }
  c.adcSpi.vref = doc["adc_spi"]["vref"] | 3.3f;
  
  c.shiftRegisters.clear();
  JsonArray sr = doc["shift_registers"].as<JsonArray>();
  for (JsonObject o : sr) {
    ShiftRegisterConfig s;
    s.type = o["type"] | "74HC595";
    s.latchPin = o["latch_pin"] | 0;
    s.cascadeCount = o["cascade_count"] | 1;
    JsonArray pm = o["pins"].as<JsonArray>();
    for (int i = 0; i < 8 && i < static_cast<int>(pm.size()); ++i) {
      s.pinModes[i] = pm[i] | 0;
    }
    c.shiftRegisters.push_back(s);
  }
  c.spiExpanders.clear();
  JsonArray se = doc["spi_expanders"].as<JsonArray>();
  for (JsonObject o : se) {
    SpiExpanderConfig x;
    x.type = o["type"] | "";
    x.csPin = o["cs"] | 0;
    c.spiExpanders.push_back(x);
  }
  c.modbus.enabled = doc["modbus"]["enabled"] | false;
  c.modbus.rxPin = doc["modbus"]["rx"] | 16;
  c.modbus.txPin = doc["modbus"]["tx"] | 17;
  c.modbus.deRePin = doc["modbus"]["de_re"] | 0;
  c.modbus.uart = doc["modbus"]["uart"] | 0;
  c.modbus.uartPort = doc["modbus"]["uart_port"] | 0;
  c.modbus.baud = doc["modbus"]["baud"] | 9600;
  c.modbus.slaveId = doc["modbus"]["slave_id"] | 1;
  c.modbus.registerAddr = doc["modbus"]["register"] | 0;
  c.modbus.registerCount = doc["modbus"]["count"] | 4;
  c.modbus.transceiver = static_cast<ModbusTransceiver>(doc["modbus"]["transceiver"] | 1);
  c.can.enabled = doc["can"]["enabled"] | false;
  c.can.txPin = doc["can"]["tx"] | 5;
  c.can.rxPin = doc["can"]["rx"] | 4;
  c.can.speed = doc["can"]["speed"] | 500000;
  c.can.transceiver = static_cast<CanTransceiver>(doc["can"]["transceiver"] | 1);
  c.can.rsPin = doc["can"]["rs"] | 0;
  c.modbusTcp.enabled = doc["modbus_tcp"]["enabled"] | false;
  c.modbusTcp.port = doc["modbus_tcp"]["port"] | 502;
  c.modbusTcp.unitId = doc["modbus_tcp"]["unit_id"] | 1;
  c.bacnet.enabled = doc["bacnet"]["enabled"] | false;
  c.bacnet.deviceInstance = doc["bacnet"]["device_instance"] | 1000;
  c.bacnet.networkNumber = doc["bacnet"]["network_number"] | 0;
  c.bacnet.udpPort = doc["bacnet"]["udp_port"] | 47808;
  c.mesh.enabled = doc["mesh"]["enabled"] | false;
  c.mesh.role = doc["mesh"]["role"] | 0;
  c.mesh.channel = doc["mesh"]["channel"] | 1;
  c.mesh.sendIntervalSec = doc["mesh"]["send_interval"] | 10;
  c.mesh.peerCount = 0;
  if (doc["mesh"].containsKey("peer_macs")) {
    JsonArray arr = doc["mesh"]["peer_macs"].as<JsonArray>();
    for (JsonVariant v : arr) {
      if (c.mesh.peerCount >= 16) break;
      c.mesh.peerMacs[c.mesh.peerCount++] = v.as<const char*>();
    }
  }
  c.lora.enabled = doc["lora"]["enabled"] | false;
  c.lora.csPin = doc["lora"]["cs"] | 10;
  c.lora.rstPin = doc["lora"]["rst"] | 32;
  c.lora.dio1Pin = doc["lora"]["dio1"] | 26;
  c.lora.busyPin = doc["lora"]["busy"] | 27;
  c.lora.frequency = doc["lora"]["frequency"] | 915.0f;
  c.lora.bandwidth = doc["lora"]["bandwidth"] | 125.0f;
  c.lora.spreading = doc["lora"]["spreading"] | 7;
  c.lora.codingRate = doc["lora"]["coding_rate"] | 5;
  c.lora.txPower = doc["lora"]["tx_power"] | 14;
  c.zigbee.enabled = doc["zigbee"]["enabled"] | false;
  c.zigbee.rxPin = doc["zigbee"]["rx"] | 18;
  c.zigbee.txPin = doc["zigbee"]["tx"] | 19;
  c.zigbee.uart = doc["zigbee"]["uart"] | 0;
  c.zigbee.uartPort = doc["zigbee"]["uart_port"] | 0;
  c.zigbee.baud = doc["zigbee"]["baud"] | 115200;
  c.ethernet.enabled = doc["ethernet"]["enabled"] | false;
  c.ethernet.mdcPin = doc["ethernet"]["mdc"] | 23;
  c.ethernet.mdioPin = doc["ethernet"]["mdio"] | 18;
  c.ethernet.phyAddr = doc["ethernet"]["phy_addr"] | 1;
  c.ethernet.powerPin = doc["ethernet"]["power"] | -1;
  c.ethernet.csPin = doc["ethernet"]["cs"] | 5;
  c.ethernet.rstPin = doc["ethernet"]["rst"] | -1;
  c.ethernet.irqPin = doc["ethernet"]["irq"] | 4;
  c.ethernet.sckPin = doc["ethernet"]["sck"] | 18;
  c.ethernet.misoPin = doc["ethernet"]["miso"] | 19;
  c.ethernet.mosiPin = doc["ethernet"]["mosi"] | 21;
  c.i2cSda = doc["i2c_sda"] | 21;
  c.i2cScl = doc["i2c_scl"] | 22;
  applyHwProfile(c);
  return true;
}

bool ConfigManager::deserialize(const String& in) {
  return parseInto(in, config_);
}

bool ConfigManager::applyJson(const String& json) {
  Config next;
  if (!parseInto(json, next)) {
    return false;
  }
  return apply(next);
}

bool ConfigManager::applyJson(const String& json, String* errorOut) {
  Config next;
  if (!parseInto(json, next)) {
    if (errorOut) *errorOut = "JSON parse error";
    return false;
  }
  if (!validate(next, errorOut)) {
    return false;
  }
  return apply(next);
}

bool ConfigManager::migrate() {
  // If config is already at current schema, nothing to do
  if (config_.schemaVersion == BASE_CONFIG_SCHEMA_VERSION) {
    return true;
  }
  
  Config migrated = config_;
  if (!migrateConfig(migrated, config_.schemaVersion, BASE_CONFIG_SCHEMA_VERSION)) {
    return false;
  }
  
  // Apply migrated config (validates + saves + rollback on failure)
  return apply(migrated);
}

bool ConfigManager::migrateConfig(Config& c, uint32_t fromSchema, uint32_t toSchema) {
  // Step-by-step migration per version
  // Currently only schema 1, but prepared for future versions
  
  if (fromSchema == 0) {
    // Legacy config without schema version (pre-v1)
    c.schemaVersion = 1;
    // Set defaults for new fields
    if (c.storage.backend.length() == 0) c.storage.backend = "littlefs";
    if (c.storage.retentionDays == 0) c.storage.retentionDays = 30;
    if (c.system.timezone.length() == 0) c.system.timezone = "America/Argentina/Buenos_Aires";
    if (c.system.units.length() == 0) c.system.units = "metric";
    if (c.system.lang.length() == 0) c.system.lang = "es";
    if (c.network.hostname.length() == 0) c.network.hostname = "base-001";
    if (c.network.mode.length() == 0) c.network.mode = "STA";
    if (c.station.id.length() == 0) c.station.id = "base-001";
  }
  
  // Aquí se añadirían migraciones para schema 2, 3, etc.
  // Ejemplo para schema 2:
  // if (c.schemaVersion < 2 && toSchema >= 2) {
  //   // Migración específica v1 -> v2
  //   c.schemaVersion = 2;
  // }
  
  c.schemaVersion = toSchema;
  return true;
}

}  // namespace base
