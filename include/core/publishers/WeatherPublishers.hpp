#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>

#include "core/publishers/Publisher.hpp"
#include "core/Measurement.hpp"
#include "hw/HwProfile.hpp"

namespace sema {

// =============================================================================
// Base class for weather service publishers
// =============================================================================
class WeatherPublisherBase : public Publisher {
public:
  WeatherPublisherBase(const char* id) : id_(id), enabled_(false) {}
  virtual ~WeatherPublisherBase() = default;

  const char* id() const override { return id_; }
  bool enabled() const override { return enabled_; }
  void setEnabled(bool e) { enabled_ = e; }

  virtual bool configure(const JsonObject& config) = 0;

  bool publish(const Measurement& m) override {
    if (!enabled_) return false;
    return doPublish(m);
  }

protected:
  virtual bool doPublish(const Measurement& m) = 0;

  const char* id_;
  bool enabled_;
};


// =============================================================================
// 1. Weather Underground (Wunderground) - Personal Weather Station
// =============================================================================
#if SEMA_USE_WUNDERGROUND
class WundergroundPublisher : public WeatherPublisherBase {
public:
  WundergroundPublisher() : WeatherPublisherBase("wunderground") {}

  bool configure(const JsonObject& config) override {
    stationId_ = config["station_id"] | "";
    stationKey_ = config["station_key"] | "";
    enabled_ = (stationId_.length() > 0 && stationKey_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String stationId_;
  String stationKey_;
};
#endif


// =============================================================================
// 2. Windy Stations
// =============================================================================
#if SEMA_USE_WINDY
class WindyPublisher : public WeatherPublisherBase {
public:
  WindyPublisher() : WeatherPublisherBase("windy") {}

  bool configure(const JsonObject& config) override {
    apiKey_ = config["api_key"] | "";
    enabled_ = (apiKey_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String apiKey_;
};
#endif


// =============================================================================
// 3. Weathercloud
// =============================================================================
#if SEMA_USE_WEATHERCLOUD
class WeathercloudPublisher : public WeatherPublisherBase {
public:
  WeathercloudPublisher() : WeatherPublisherBase("weathercloud") {}

  bool configure(const JsonObject& config) override {
    apiKey_ = config["api_key"] | "";
    enabled_ = (apiKey_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String apiKey_;
};
#endif


// =============================================================================
// 4. OpenWeatherMap Stations API
// =============================================================================
#if SEMA_USE_OPENWEATHERMAP
class OpenWeatherMapPublisher : public WeatherPublisherBase {
public:
  OpenWeatherMapPublisher() : WeatherPublisherBase("openweathermap") {}

  bool configure(const JsonObject& config) override {
    apiKey_ = config["api_key"] | "";
    stationId_ = config["station_id"] | "";
    enabled_ = (apiKey_.length() > 0 && stationId_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String apiKey_;
  String stationId_;
};
#endif


// =============================================================================
// 5. ThingSpeak
// =============================================================================
#if SEMA_USE_THINGSPEAK
class ThingSpeakPublisher : public WeatherPublisherBase {
public:
  ThingSpeakPublisher() : WeatherPublisherBase("thingspeak") {}

  bool configure(const JsonObject& config) override {
    writeApiKey_ = config["write_api_key"] | "";
    channelId_ = config["channel_id"] | "";
    enabled_ = (writeApiKey_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String writeApiKey_;
  String channelId_;
};
#endif


// =============================================================================
// 6. Blynk / Arduino IoT Cloud
// =============================================================================
#if SEMA_USE_BLYNK
class BlynkPublisher : public WeatherPublisherBase {
public:
  BlynkPublisher() : WeatherPublisherBase("blynk") {}

  bool configure(const JsonObject& config) override {
    authToken_ = config["auth_token"] | "";
    deviceId_ = config["device_id"] | "";
    enabled_ = (authToken_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String authToken_;
  String deviceId_;
};
#endif


// =============================================================================
// 7. InfluxDB (v1.x / v2.x) + Grafana
// =============================================================================
#if SEMA_USE_INFLUXDB
class InfluxDbPublisher : public WeatherPublisherBase {
public:
  InfluxDbPublisher() : WeatherPublisherBase("influxdb") {}

  bool configure(const JsonObject& config) override {
    url_ = config["url"] | "";
    token_ = config["token"] | "";
    org_ = config["org"] | "";
    bucket_ = config["bucket"] | "";
    database_ = config["database"] | "";
    useV2_ = config["v2"] | false;
    enabled_ = (url_.length() > 0 && ((useV2_ && token_.length() > 0 && bucket_.length() > 0) ||
                                        (!useV2_ && database_.length() > 0)));
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override {
    if (!enabled_) return false;

    WiFiClient client;
    HTTPClient http;
    http.setTimeout(2000);

    String writeUrl = url_;
    if (useV2_) {
      writeUrl += "/api/v2/write?org=" + urlEncode(org_) + "&bucket=" + urlEncode(bucket_) + "&precision=s";
      http.begin(client, writeUrl);
      http.addHeader("Authorization", "Token " + token_);
    } else {
      writeUrl += "/write?db=" + urlEncode(database_) + "&precision=s";
      http.begin(client, writeUrl);
      if (token_.length() > 0) {
        http.setAuthorization(token_.c_str());
      }
    }
    http.addHeader("Content-Type", "text/plain");

    String line = "weather,station=" + m.stationId + ",sensor=" + m.sensorId + " ";
    line += m.measurement + "=" + String(m.value, 2);
    line += " " + String(m.timestamp);

    int code = http.POST(line);
    http.end();
    return code > 0 && code < 400;
  }

private:
  String urlEncode(const String& str) {
    String encoded;
    encoded.reserve(str.length() * 3);
    for (size_t i = 0; i < str.length(); i++) {
      char c = str[i];
      if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
        encoded += c;
      } else {
        encoded += '%';
        char hex[3];
        sprintf(hex, "%02X", (unsigned char)c);
        encoded += hex;
      }
    }
    return encoded;
  }

  String url_;
  String token_;
  String org_;
  String bucket_;
  String database_;
  bool useV2_ = false;
};
#endif


// =============================================================================
// 1. Weather Underground (Wunderground) - Personal Weather Station
// =============================================================================
class WundergroundPublisher : public WeatherPublisherBase {
public:
  WundergroundPublisher() : WeatherPublisherBase("wunderground") {}

  bool configure(const JsonObject& config) override {
    stationId_ = config["station_id"] | "";
    stationKey_ = config["station_key"] | "";
    enabled_ = (stationId_.length() > 0 && stationKey_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String stationId_;
  String stationKey_;
};


// =============================================================================
// 2. Windy Stations
// =============================================================================
class WindyPublisher : public WeatherPublisherBase {
public:
  WindyPublisher() : WeatherPublisherBase("windy") {}

  bool configure(const JsonObject& config) override {
    apiKey_ = config["api_key"] | "";
    enabled_ = (apiKey_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String apiKey_;
};


// =============================================================================
// 3. Weathercloud
// =============================================================================
class WeathercloudPublisher : public WeatherPublisherBase {
public:
  WeathercloudPublisher() : WeatherPublisherBase("weathercloud") {}

  bool configure(const JsonObject& config) override {
    apiKey_ = config["api_key"] | "";
    enabled_ = (apiKey_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String apiKey_;
};


// =============================================================================
// 4. OpenWeatherMap Stations API
// =============================================================================
class OpenWeatherMapPublisher : public WeatherPublisherBase {
public:
  OpenWeatherMapPublisher() : WeatherPublisherBase("openweathermap") {}

  bool configure(const JsonObject& config) override {
    apiKey_ = config["api_key"] | "";
    stationId_ = config["station_id"] | "";
    enabled_ = (apiKey_.length() > 0 && stationId_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String apiKey_;
  String stationId_;
};


// =============================================================================
// 5. ThingSpeak
// =============================================================================
class ThingSpeakPublisher : public WeatherPublisherBase {
public:
  ThingSpeakPublisher() : WeatherPublisherBase("thingspeak") {}

  bool configure(const JsonObject& config) override {
    writeApiKey_ = config["write_api_key"] | "";
    channelId_ = config["channel_id"] | "";
    enabled_ = (writeApiKey_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String writeApiKey_;
  String channelId_;
};


// =============================================================================
// 6. Blynk / Arduino IoT Cloud
// =============================================================================
class BlynkPublisher : public WeatherPublisherBase {
public:
  BlynkPublisher() : WeatherPublisherBase("blynk") {}

  bool configure(const JsonObject& config) override {
    authToken_ = config["auth_token"] | "";
    deviceId_ = config["device_id"] | "";
    enabled_ = (authToken_.length() > 0);
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override { return false; }

private:
  String authToken_;
  String deviceId_;
};


// =============================================================================
// 7. InfluxDB (v1.x / v2.x) + Grafana
// =============================================================================
class InfluxDbPublisher : public WeatherPublisherBase {
public:
  InfluxDbPublisher() : WeatherPublisherBase("influxdb") {}

  bool configure(const JsonObject& config) override {
    url_ = config["url"] | "";
    token_ = config["token"] | "";
    org_ = config["org"] | "";
    bucket_ = config["bucket"] | "";
    database_ = config["database"] | "";
    useV2_ = config["v2"] | false;
    enabled_ = (url_.length() > 0 && ((useV2_ && token_.length() > 0 && bucket_.length() > 0) ||
                                        (!useV2_ && database_.length() > 0)));
    return enabled_;
  }

protected:
  bool doPublish(const Measurement& m) override {
    if (!enabled_) return false;

    WiFiClient client;
    HTTPClient http;
    http.setTimeout(2000);

    String writeUrl = url_;
    if (useV2_) {
      writeUrl += "/api/v2/write?org=" + urlEncode(org_) + "&bucket=" + urlEncode(bucket_) + "&precision=s";
      http.begin(client, writeUrl);
      http.addHeader("Authorization", "Token " + token_);
    } else {
      writeUrl += "/write?db=" + urlEncode(database_) + "&precision=s";
      http.begin(client, writeUrl);
      if (token_.length() > 0) {
        http.setAuthorization(token_.c_str());
      }
    }
    http.addHeader("Content-Type", "text/plain");

    String line = "weather,station=" + m.stationId + ",sensor=" + m.sensorId + " ";
    line += m.measurement + "=" + String(m.value, 2);
    line += " " + String(m.timestamp);

    int code = http.POST(line);
    http.end();
    return code > 0 && code < 400;
  }

private:
  String urlEncode(const String& str) {
    String encoded;
    encoded.reserve(str.length() * 3);
    for (size_t i = 0; i < str.length(); i++) {
      char c = str[i];
      if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
        encoded += c;
      } else {
        encoded += '%';
        char hex[3];
        sprintf(hex, "%02X", (unsigned char)c);
        encoded += hex;
      }
    }
    return encoded;
  }

  String url_;
  String token_;
  String org_;
  String bucket_;
  String database_;
  bool useV2_ = false;
};


// =============================================================================
// Publicador Agregado para Servicios Meteorológicos
// =============================================================================
class WeatherAggregatedPublisher : public Publisher {
public:
  WeatherAggregatedPublisher() : Publisher(), lastSend_(0), interval_(300) {}

  const char* id() const override { return "weather_aggregated"; }
  bool enabled() const override { return anyEnabled(); }

  void setInterval(uint32_t seconds) { interval_ = seconds; }

  bool configure(const JsonObject& config) {
#if SEMA_USE_WUNDERGROUND
    if (config.containsKey("wunderground")) {
      wunderground_.setEnabled(true);
      wunderground_.configure(config["wunderground"]);
    }
#endif
#if SEMA_USE_WINDY
    if (config.containsKey("windy")) {
      windy_.setEnabled(true);
      windy_.configure(config["windy"]);
    }
#endif
#if SEMA_USE_WEATHERCLOUD
    if (config.containsKey("weathercloud")) {
      weathercloud_.setEnabled(true);
      weathercloud_.configure(config["weathercloud"]);
    }
#endif
#if SEMA_USE_OPENWEATHERMAP
    if (config.containsKey("openweathermap")) {
      openweathermap_.setEnabled(true);
      openweathermap_.configure(config["openweathermap"]);
    }
#endif
#if SEMA_USE_THINGSPEAK
    if (config.containsKey("thingspeak")) {
      thingspeak_.setEnabled(true);
      thingspeak_.configure(config["thingspeak"]);
    }
#endif
#if SEMA_USE_BLYNK
    if (config.containsKey("blynk")) {
      blynk_.setEnabled(true);
      blynk_.configure(config["blynk"]);
    }
#endif
#if SEMA_USE_INFLUXDB
    if (config.containsKey("influxdb")) {
      influxdb_.setEnabled(true);
      influxdb_.configure(config["influxdb"]);
    }
#endif
    if (config.containsKey("interval")) {
      interval_ = config["interval"] | 300;
    }
    return anyEnabled();
  }

  bool publish(const Measurement& m) override {
    String key = m.sensorId + ":" + m.channelId;
    latest_[key] = m;

#if SEMA_USE_INFLUXDB
    if (influxdb_.enabled()) {
      influxdb_.publish(m);
    }
#endif

    uint32_t now = nowEpoch();
    if (now - lastSend_ >= interval_) {
      sendAggregated();
      lastSend_ = now;
    }
    return true;
  }

private:
  bool anyEnabled() const {
#if SEMA_USE_WUNDERGROUND
    if (wunderground_.enabled()) return true;
#endif
#if SEMA_USE_WINDY
    if (windy_.enabled()) return true;
#endif
#if SEMA_USE_WEATHERCLOUD
    if (weathercloud_.enabled()) return true;
#endif
#if SEMA_USE_OPENWEATHERMAP
    if (openweathermap_.enabled()) return true;
#endif
#if SEMA_USE_THINGSPEAK
    if (thingspeak_.enabled()) return true;
#endif
#if SEMA_USE_BLYNK
    if (blynk_.enabled()) return true;
#endif
#if SEMA_USE_INFLUXDB
    if (influxdb_.enabled()) return true;
#endif
    return false;
  }

  void sendAggregated() {
    // Obtener valores solo si hay algún servicio habilitado que los necesite
    bool needBasic = false;
#if SEMA_USE_WUNDERGROUND || SEMA_USE_WINDY || SEMA_USE_WEATHERCLOUD || SEMA_USE_OPENWEATHERMAP || SEMA_USE_THINGSPEAK || SEMA_USE_BLYNK
    needBasic = true;
#endif
    bool needOWM = false;
#if SEMA_USE_OPENWEATHERMAP
    needOWM = true;
#endif
    bool needTS = false;
#if SEMA_USE_THINGSPEAK
    needTS = true;
#endif

    float temp = 0, hum = 0, pres = 0, lux = 0, uvIdx = 0, windSpeed = 0, windDir = 0, rain = 0, batt = 0;
    float co = 0, pm1 = 0, pm25 = 0, pm10 = 0, soilTemp = 0;

    if (needBasic) {
      temp = getValue("BME280", "temperature", 0);
      hum = getValue("BME280", "humidity", 0);
      pres = getValue("BME280", "pressure", 0);
      lux = getValue("BH1750", "lux", 0);
      uvIdx = getValue("S12SD", "uv_index", 0);
      windSpeed = getValue("WIND_SPEED", "speed", 0);
      windDir = getValue("WIND_DIR", "direction", 0);
      rain = getValue("RAIN", "rain", 0);
      batt = getValue("BATT", "voltage", 0);
    }
    if (needOWM) {
      co = getValue("MQ7", "co", 0);
      pm25 = getValue("PMS5003", "pm25", 0);
      pm10 = getValue("PMS5003", "pm10", 0);
    }
    if (needTS) {
      pm1 = getValue("PMS5003", "pm1", 0);
    }

#if SEMA_USE_WUNDERGROUND
    if (wunderground_.enabled()) sendWunderground(temp, hum, pres, windSpeed, windDir, rain, lux, uvIdx, batt);
#endif
#if SEMA_USE_WINDY
    if (windy_.enabled()) sendWindy(temp, hum, pres, windSpeed, windDir, rain, lux, uvIdx);
#endif
#if SEMA_USE_WEATHERCLOUD
    if (weathercloud_.enabled()) sendWeathercloud(temp, hum, pres, windSpeed, windDir, rain, lux, uvIdx);
#endif
#if SEMA_USE_OPENWEATHERMAP
    if (openweathermap_.enabled()) sendOpenWeatherMap(temp, hum, pres, windSpeed, windDir, rain, lux, uvIdx, co, pm25, pm10);
#endif
#if SEMA_USE_THINGSPEAK
    if (thingspeak_.enabled()) sendThingSpeak(temp, hum, pres, windSpeed, windDir, rain, lux, uvIdx, batt, co, pm25);
#endif
#if SEMA_USE_BLYNK
    if (blynk_.enabled()) sendBlynk(temp, hum, pres, windSpeed, windDir, rain, lux, uvIdx, batt);
#endif
  }

  float getValue(const String& sensor, const String& channel, float def) {
    String key = sensor + ":" + channel;
    auto it = latest_.find(key);
    return (it != latest_.end()) ? it->second.value : def;
  }

#if SEMA_USE_WUNDERGROUND
  void sendWunderground(float temp, float hum, float pres, float ws, float wd, float rain, float lux, float uv, float batt) {
    WiFiClient client;
    HTTPClient http;
    http.setTimeout(5000);

    String url = "https://weatherstation.wunderground.com/weatherstation/updateweatherstation.php?";
    url += "ID=" + wunderground_.stationId_;
    url += "&PASSWORD=" + wunderground_.stationKey_;
    url += "&dateutc=now";
    url += "&tempf=" + String(cToF(temp), 1);
    url += "&humidity=" + String(hum, 0);
    url += "&baromin=" + String(hPaToInHg(pres), 4);
    url += "&windspeedmph=" + String(msToMph(ws), 1);
    url += "&windgustmph=" + String(msToMph(ws), 1);
    url += "&winddir=" + String((int)wd);
    url += "&rainindaily=" + String(mmToIn(rain), 3);
    url += "&solarradiation=" + String(lux / 120.0, 1);
    url += "&UV=" + String(uv, 1);
    url += "&softwaretype=SEMA";

    http.begin(client, url);
    int code = http.GET();
    http.end();
  }
#endif

#if SEMA_USE_WINDY
  void sendWindy(float temp, float hum, float pres, float ws, float wd, float rain, float lux, float uv) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setTimeout(5000);

    String url = "https://stations.windy.com/pws/update/" + windy_.apiKey_;
    http.begin(client, url);
    http.addHeader("Content-Type", "application/json");

    DynamicJsonDocument doc(512);
    doc["temp"] = cToF(temp);
    doc["rh"] = hum;
    doc["pres"] = pres;
    doc["wind"] = msToMph(ws);
    doc["winddir"] = wd;
    doc["precip"] = rain;
    doc["solar"] = lux / 120.0;
    doc["uv"] = uv;
    doc["station"] = 0;

    String body;
    serializeJson(doc, body);
    http.POST(body);
    http.end();
  }
#endif

#if SEMA_USE_WEATHERCLOUD
  void sendWeathercloud(float temp, float hum, float pres, float ws, float wd, float rain, float lux, float uv) {
    WiFiClient client;
    HTTPClient http;
    http.setTimeout(5000);

    String url = "http://weathercloud.net/api/update?";
    url += "key=" + weathercloud_.apiKey_;
    url += "&temp=" + String(cToF(temp), 1);
    url += "&hum=" + String(hum, 0);
    url += "&bar=" + String(hPaToInHg(pres), 4);
    url += "&wind=" + String(msToMph(ws), 1);
    url += "&winddir=" + String((int)wd);
    url += "&rain=" + String(mmToIn(rain), 3);
    url += "&solar=" + String(lux / 120.0, 1);
    url += "&uv=" + String(uv, 1);

    http.begin(client, url);
    http.GET();
    http.end();
  }
#endif

#if SEMA_USE_OPENWEATHERMAP
  void sendOpenWeatherMap(float temp, float hum, float pres, float ws, float wd, float rain, float lux, float uv, float co, float pm25, float pm10) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setTimeout(5000);

    String url = "https://api.openweathermap.org/data/3.0/measurements?appid=" + openweathermap_.apiKey_;
    http.begin(client, url);
    http.addHeader("Content-Type", "application/json");

    DynamicJsonDocument doc(1024);
    JsonArray measurements = doc.createNestedArray("measurements");
    JsonObject m = measurements.createNestedObject();
    m["station_id"] = openweathermap_.stationId_;
    m["timestamp"] = nowEpoch();
    m["temperature"] = temp;
    m["humidity"] = hum;
    m["pressure"] = pres;
    m["wind_speed"] = ws;
    m["wind_deg"] = wd;
    m["rain_1h"] = rain;
    m["solar_radiation"] = lux / 120.0;
    m["uv_index"] = uv;
    m["co"] = co;
    m["pm25"] = pm25;
    m["pm10"] = pm10;

    String body;
    serializeJson(doc, body);
    http.POST(body);
    http.end();
  }
#endif

#if SEMA_USE_THINGSPEAK
  void sendThingSpeak(float temp, float hum, float pres, float ws, float wd, float rain, float lux, float uv, float batt, float co, float pm25) {
    WiFiClient client;
    HTTPClient http;
    http.setTimeout(5000);

    String url = "https://api.thingspeak.com/update?api_key=" + thingspeak_.writeApiKey_;
    url += "&field1=" + String(temp, 1);
    url += "&field2=" + String(hum, 0);
    url += "&field3=" + String(pres, 1);
    url += "&field4=" + String(ws, 1);
    url += "&field5=" + String(rain, 2);
    url += "&field6=" + String(lux / 120.0, 1);
    url += "&field7=" + String(uv, 1);
    url += "&field8=" + String(batt, 2);

    http.begin(client, url);
    http.GET();
    http.end();
  }
#endif

#if SEMA_USE_BLYNK
  void sendBlynk(float temp, float hum, float pres, float ws, float wd, float rain, float lux, float uv, float batt) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setTimeout(5000);

    String url = "https://blynk.cloud/external/api/update?token=" + blynk_.authToken_;
    url += "&V0=" + String(temp, 1);
    url += "&V1=" + String(hum, 0);
    url += "&V2=" + String(pres, 1);
    url += "&V3=" + String(ws, 1);
    url += "&V4=" + String(wd, 0);
    url += "&V5=" + String(rain, 2);
    url += "&V6=" + String(lux / 120.0, 1);
    url += "&V7=" + String(uv, 1);
    url += "&V8=" + String(batt, 2);

    http.begin(client, url);
    http.GET();
    http.end();
  }
#endif

  static float cToF(float c) { return c * 9.0f / 5.0f + 32.0f; }
  static float hPaToInHg(float hpa) { return hpa * 0.02953f; }
  static float msToMph(float ms) { return ms * 2.23694f; }
  static float mmToIn(float mm) { return mm * 0.0393701f; }

  std::map<String, Measurement> latest_;
  uint32_t lastSend_;
  uint32_t interval_;

#if SEMA_USE_WUNDERGROUND
  WundergroundPublisher wunderground_;
#endif
#if SEMA_USE_WINDY
  WindyPublisher windy_;
#endif
#if SEMA_USE_WEATHERCLOUD
  WeathercloudPublisher weathercloud_;
#endif
#if SEMA_USE_OPENWEATHERMAP
  OpenWeatherMapPublisher openweathermap_;
#endif
#if SEMA_USE_THINGSPEAK
  ThingSpeakPublisher thingspeak_;
#endif
#if SEMA_USE_BLYNK
  BlynkPublisher blynk_;
#endif
#if SEMA_USE_INFLUXDB
  InfluxDbPublisher influxdb_;
#endif
};

}  // namespace sema