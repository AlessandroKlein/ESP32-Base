#include "core/storage/HistoryStore.hpp"

#include <ArduinoJson.h>
#include <SD.h>
#include <LittleFS.h>
#include <map>

namespace base {

namespace {

bool parseMeasurement(const String& line, Measurement& m) {
  DynamicJsonDocument doc(256);
  if (deserializeJson(doc, line)) {
    return false;
  }
  m.timestamp = doc["ts"] | 0;
  m.sensorId = doc["sensor"] | "";
  m.channelId = doc["channel"] | "";
  m.measurement = doc["measurement"] | "";
  m.value = doc["value"] | 0.0f;
  m.unit = doc["unit"] | "";
  m.quality = parseQuality(doc["quality"] | "VALID");
  m.sequence = doc["seq"] | 0;
  return true;
}

}  // namespace

bool HistoryStore::begin(const char* path) {
  path_ = path;
  aggPath_ = String(path) + ".agg";
  count_ = 0;
  
  // Inicializar LittleFS si no se ha hecho
  if (backend_ == Backend::LittleFS || backend_ == Backend::Flash) {
    // LittleFS ya debería estar montado por ConfigManager
    countEntries();
  }
  return true;
}

void HistoryStore::countEntries() {
  if (backend_ == Backend::SD) {
    if (!sdEnabled_) return;
    File f = SD.open(path_, "r");
    if (f) {
      while (f.available()) {
        f.readStringUntil('\n');
        ++count_;
      }
      f.close();
    }
  } else {
    // LittleFS/Flash
    File f = LittleFS.open(path_, "r");
    if (f) {
      while (f.available()) {
        f.readStringUntil('\n');
        ++count_;
      }
      f.close();
    }
  }
}

bool HistoryStore::enableSd(uint8_t csPin) {
  // SD.begin(cs) usa el bus SPI por defecto (VSPI/FSPI) con su chip-select.
  sdEnabled_ = SD.begin(csPin);
  if (sdEnabled_) {
    backend_ = Backend::SD;
    // Cuenta las entradas ya existentes (una línea JSON por medición).
    count_ = 0;
    File f = SD.open(path_, "r");
    if (f) {
      while (f.available()) {
        f.readStringUntil('\n');
        ++count_;
      }
      f.close();
    }
  }
  return sdEnabled_;
}

bool HistoryStore::rotate() {
  if (!hasStorage()) {
    return false;
  }
  // D-0057: conserva la mitad más reciente y reescribe el archivo.
  std::deque<String> lines;
  File f;
  if (backend_ == Backend::SD) {
    f = SD.open(path_, "r");
  } else {
    f = LittleFS.open(path_, "r");
  }
  if (f) {
    while (f.available()) {
      String line = f.readStringUntil('\n');
      line.trim();
      if (line.length() > 0) {
        lines.push_back(line);
      }
    }
    f.close();
  }

  const size_t keep = lines.size() / 2;
  if (keep == lines.size()) {
    return true;  // nada que rotar
  }
  const size_t skip = lines.size() - keep;

  if (backend_ == Backend::SD) {
    f = SD.open(path_, "w");
  } else {
    f = LittleFS.open(path_, "w");
  }
  if (!f) {
    return false;
  }
  size_t idx = 0;
  for (const String& line : lines) {
    if (idx++ < skip) {
      continue;
    }
    f.println(line);
  }
  f.close();

  count_ = keep;
  return true;
}

bool HistoryStore::append(const Measurement& m) {
  // Verificar si hay almacenamiento disponible
  if (!hasStorage()) {
    return false;  // sin almacenamiento → no se guarda histórico
  }
  if (count_ >= maxEntries_) {
    if (!rotate()) {
      return false;
    }
  }

  DynamicJsonDocument doc(256);
  doc["ts"] = m.timestamp;
  doc["sensor"] = m.sensorId;
  doc["channel"] = m.channelId;
  doc["measurement"] = m.measurement;
  doc["value"] = m.value;
  doc["unit"] = m.unit;
  doc["quality"] = qualityName(m.quality);
  doc["seq"] = m.sequence;

  String line;
  serializeJson(doc, line);

  File f;
  if (backend_ == Backend::SD) {
    f = SD.open(path_, "a");
  } else {
    f = LittleFS.open(path_, "a");
  }
  
  if (!f) {
    return false;
  }
  f.println(line);
  f.close();

  ++count_;
  return true;
}

bool HistoryStore::prune(uint32_t nowEpoch) {
  if (!hasStorage() || retentionSeconds_ == 0) {
    return true;
  }
  const uint32_t cutoff = nowEpoch - retentionSeconds_;
  std::deque<String> keep;
  File f;
  if (backend_ == Backend::SD) {
    f = SD.open(path_, "r");
  } else {
    f = LittleFS.open(path_, "r");
  }
  if (f) {
    while (f.available()) {
      String line = f.readStringUntil('\n');
      line.trim();
      if (line.length() == 0) {
        continue;
      }
      Measurement m;
      if (parseMeasurement(line, m) && m.timestamp >= cutoff) {
        keep.push_back(line);
      }
    }
    f.close();
  }

  if (backend_ == Backend::SD) {
    f = SD.open(path_, "w");
  } else {
    f = LittleFS.open(path_, "w");
  }
  if (!f) {
    return false;
  }
  for (const String& line : keep) {
    f.println(line);
  }
  f.close();
  count_ = keep.size();
  return true;
}

bool HistoryStore::readRecent(std::deque<Measurement>& out, size_t maxCount) {
  out.clear();
  if (!hasStorage()) {
    return false;  // sin almacenamiento → sin histórico
  }

  File f;
  if (backend_ == Backend::SD) {
    f = SD.open(path_, "r");
  } else {
    f = LittleFS.open(path_, "r");
  }
  if (!f) {
    return false;
  }

  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) {
      continue;
    }
    Measurement m;
    if (parseMeasurement(line, m)) {
      out.push_back(m);
      if (out.size() > maxCount) {
        out.pop_front();
      }
    }
  }
  f.close();
  return true;
}

bool HistoryStore::aggregate(uint32_t bucketSeconds, uint32_t cutoffEpoch) {
  if (!hasStorage() || bucketSeconds == 0) {
    return false;
  }

  struct Agg {
    double sum = 0.0;
    uint32_t count = 0;
    uint32_t ts = 0;
  };
  std::map<String, Agg> buckets;
  std::deque<String> keep;

  File f;
  if (backend_ == Backend::SD) {
    f = SD.open(path_, "r");
  } else {
    f = LittleFS.open(path_, "r");
  }
  if (f) {
    while (f.available()) {
      String line = f.readStringUntil('\n');
      line.trim();
      if (line.length() == 0) {
        continue;
      }
      Measurement m;
      if (!parseMeasurement(line, m)) {
        continue;
      }
      if (m.timestamp >= cutoffEpoch) {
        keep.push_back(line);  // reciente: se conserva en alta resolución
      } else {
        const uint32_t bucket = (m.timestamp / bucketSeconds) * bucketSeconds;
        const String key = String(m.sensorId) + "|" + m.measurement + "|" + String(bucket);
        Agg& a = buckets[key];
        a.sum += m.value;
        ++a.count;
        a.ts = bucket;
      }
    }
    f.close();
  }

  // Reescribe el raw solo con lo reciente (reduce almacenamiento).
  if (backend_ == Backend::SD) {
    f = SD.open(path_, "w");
  } else {
    f = LittleFS.open(path_, "w");
  }
  if (!f) {
    return false;
  }
  for (const String& line : keep) {
    f.println(line);
  }
  f.close();
  count_ = keep.size();

  if (buckets.empty()) {
    return true;
  }

  // Appends los promedios al archivo de agregados (baja resolución).
  if (backend_ == Backend::SD) {
    f = SD.open(aggPath_, "a");
  } else {
    f = LittleFS.open(aggPath_, "a");
  }
  if (!f) {
    return false;
  }
  for (const auto& kv : buckets) {
    const Agg& ag = kv.second;
    const String& key = kv.first;
    const int p1 = key.indexOf('|');
    const int p2 = key.indexOf('|', p1 + 1);
    DynamicJsonDocument doc(256);
    doc["ts"] = ag.ts;
    doc["sensor"] = key.substring(0, p1);
    doc["channel"] = "";
    doc["measurement"] = key.substring(p1 + 1, p2);
    doc["value"] = ag.sum / static_cast<double>(ag.count);
    doc["unit"] = "";
    doc["quality"] = "VALID";
    doc["seq"] = 0;
    String line;
    serializeJson(doc, line);
    f.println(line);
  }
  f.close();
  return true;
}

bool HistoryStore::readAggregated(std::deque<Measurement>& out, size_t maxCount) {
  out.clear();
  if (!hasStorage()) {
    return false;
  }

  File f;
  if (backend_ == Backend::SD) {
    f = SD.open(aggPath_, "r");
  } else {
    f = LittleFS.open(aggPath_, "r");
  }
  if (!f) {
    return false;
  }

  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) {
      continue;
    }
    Measurement m;
    if (parseMeasurement(line, m)) {
      out.push_back(m);
      if (out.size() > maxCount) {
        out.pop_front();
      }
    }
  }
  f.close();
  return true;
}

}  // namespace base
