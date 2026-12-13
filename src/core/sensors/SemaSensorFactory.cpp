#include "core/sensors/SemaSensorFactory.hpp"

#include "core/sensors/SemaLocalSensorFactory.hpp"  // SEMA's original implementation
#include "core/sensors/SensorFlags.hpp"

namespace sema {

// Catálogo de modelos de sensores soportados por SEMA
// Orden: I2C, OneWire, ADC, UART, PCNT, SPI, etc.
const base::SensorModelInfo SemaSensorFactory::kModelCatalog[] = {
  // Sensores I2C - Temperatura/Humedad/Presión
  {"BME280", "BME280", "i2c", "Temperatura, humedad y presión barométrica (I²C 0x76/0x77)", false, 0x76, true, "temperature,humidity,pressure"},
  {"BMP280", "BMP280", "i2c", "Presión barométrica y temperatura (I²C 0x76)", false, 0x76, false, "temperature,pressure"},
  {"SHT40", "SHT40", "i2c", "Temperatura y humedad de alta precisión (I²C 0x44/0x45)", false, 0x44, true, "temperature,humidity"},
  {"SHT31", "SHT31", "i2c", "Temperatura y humedad (I²C 0x44)", false, 0x44, false, "temperature,humidity"},
  {"AHT20", "AHT20", "i2c", "Temperatura y humedad (I²C 0x38)", false, 0x38, false, "temperature,humidity"},
  {"AHT10", "AHT10", "i2c", "Temperatura y humedad (I²C 0x38, versión económica)", false, 0x38, false, "temperature,humidity"},
  
  // Sensores I2C - Luz/UV
  {"BH1750", "BH1750", "i2c", "Luz ambiente en lux (I²C 0x23)", false, 0x23, false, "light"},
  {"VEML6075", "VEML6075", "i2c", "Índice UV, UVA y UVB (I²C 0x10)", false, 0x10, false, "uva,uvb,uvi"},
  
  // Sensores I2C - Calidad de aire
  {"SCD30", "SCD30", "i2c", "CO₂, temperatura y humedad (I²C 0x61)", false, 0x61, false, "co2,temperature,humidity"},
  {"SGP30", "SGP30", "i2c", "eCO₂ y TVOC (I²C 0x58)", false, 0x58, false, "eco2,tvoc"},
  {"CCS811", "CCS811", "i2c", "eCO₂ y TVOC (I²C 0x5A/0x5B)", false, 0x5A, true, "eco2,tvoc"},
  {"HDC1080", "HDC1080", "i2c", "Temperatura y humedad (I²C 0x40)", false, 0x40, false, "temperature,humidity"},
  
  // Sensores I2C - Otros
  {"AS3935", "AS3935", "i2c", "Detector de rayos (I²C 0x03)", false, 0x03, false, "lightning_distance,lightning_energy"},
  {"ADS1115", "ADS1115", "i2c", "ADC 16-bit 4 canales (I²C 0x48-0x4B)", true, 0x48, true, "voltage,voltage,voltage,voltage"},
  {"PCA9685", "PCA9685", "i2c", "PWM 16 canales 12-bit (I²C 0x40)", false, 0x40, false, "pwm"},
  {"PCF8574", "PCF8574", "i2c", "Expansor GPIO 8-bit (I²C 0x20-0x27)", false, 0x20, true, "gpio"},
  {"MCP23017", "MCP23017", "i2c", "Expansor GPIO 16-bit (I²C 0x20-0x27)", false, 0x20, true, "gpio"},
  {"TCA9548A", "TCA9548A", "i2c", "Multiplexor I²C 8 canales (I²C 0x70)", false, 0x70, false, "mux"},
  
  // OneWire
  {"DS18B20", "DS18B20", "1w", "Temperatura 1-Wire (múltiples por bus)", true, 0, false, "temperature"},
  
  // UART
  {"PMS5003", "PMS5003", "uart", "PM1.0, PM2.5, PM10 (UART 9600)", false, 0, false, "pm1,pm25,pm10"},
  
  // ADC analógicos
  {"ADC", "Veleta", "ana", "Dirección del viento (resistencias)", false, 0, false, "wind_direction"},
  {"ADC", "Batería", "ana", "Tensión de batería (divisor resistivo)", false, 0, false, "voltage"},
  {"CO", "CO", "ana", "Monóxido de carbono (MQ-7)", false, 0, false, "co"},
  {"SOLAR", "SOLAR", "ana", "Radiación solar (piranómetro)", false, 0, false, "solar_radiation"},
  {"S12SD", "S12SD (UV)", "ana", "Índice UV analógico", false, 0, false, "uvi"},
  
  // PCNT (pulsos)
  {"PCNT", "Anemómetro", "pulse", "Velocidad del viento (pulsos)", false, 0, false, "wind_speed"},
  {"PCNT", "Pluviómetro", "pulse", "Lluvia (pulsos, mm/pulso configurable)", false, 0, false, "rain"},
};

const uint8_t SemaSensorFactory::kModelCount = sizeof(kModelCatalog) / sizeof(kModelCatalog[0]);

base::Sensor* SemaSensorFactory::create(const base::SensorSpec& spec) {
  return sema::SensorFactory::create(spec);  // Delega a implementación original (namespace sema)
}

const base::SensorModelInfo* SemaSensorFactory::getModelCatalog(uint8_t& count) const {
  count = kModelCount;
  return kModelCatalog;
}

bool SemaSensorFactory::validateSpec(const base::SensorSpec& spec, String* errorOut) const {
  // Validar modelo existe
  bool found = false;
  const base::SensorModelInfo* modelInfo = nullptr;
  
  for (uint8_t i = 0; i < kModelCount; ++i) {
    if (strcmp(spec.model.c_str(), kModelCatalog[i].model) == 0) {
      found = true;
      modelInfo = &kModelCatalog[i];
      break;
    }
  }
  
  if (!found) {
    if (errorOut) *errorOut = "Modelo de sensor desconocido: " + spec.model;
    return false;
  }
  
  // Validar dirección I²C si aplica
  if (modelInfo->interface[0] == 'i' && spec.address != 0) {
    if (!modelInfo->configurableAddr && spec.address != modelInfo->defaultI2CAddr) {
      if (errorOut) *errorOut = "Dirección I²C no válida para " + spec.model + ": esperado 0x" + String(modelInfo->defaultI2CAddr, HEX);
      return false;
    }
  }
  
  // Validar feature flag habilitado
  const char* model = spec.model.c_str();
  bool enabled = false;
  
  #define CHECK_FLAG(flag, modelName) \
    if (strcmp(model, modelName) == 0) { enabled = flag; }
  
  CHECK_FLAG(SEMA_USE_SENSOR_BME280, "BME280");
  CHECK_FLAG(SEMA_USE_SENSOR_BMP280, "BMP280");
  CHECK_FLAG(SEMA_USE_SENSOR_SHT40, "SHT40");
  CHECK_FLAG(SEMA_USE_SENSOR_SHT31, "SHT31");
  CHECK_FLAG(SEMA_USE_SENSOR_AHT20, "AHT20");
  CHECK_FLAG(SEMA_USE_SENSOR_AHT10, "AHT10");
  CHECK_FLAG(SEMA_USE_SENSOR_BH1750, "BH1750");
  CHECK_FLAG(SEMA_USE_SENSOR_VEML6075, "VEML6075");
  CHECK_FLAG(SEMA_USE_SENSOR_SCD30, "SCD30");
  CHECK_FLAG(SEMA_USE_SENSOR_SGP30, "SGP30");
  CHECK_FLAG(SEMA_USE_SENSOR_CCS811, "CCS811");
  CHECK_FLAG(SEMA_USE_SENSOR_HDC1080, "HDC1080");
  CHECK_FLAG(SEMA_USE_SENSOR_AS3935, "AS3935");
  CHECK_FLAG(SEMA_USE_SENSOR_ADS1115, "ADS1115");
  CHECK_FLAG(SEMA_USE_SENSOR_DS18B20, "DS18B20");
  CHECK_FLAG(SEMA_USE_SENSOR_PMS5003, "PMS5003");
  CHECK_FLAG(SEMA_USE_SENSOR_ADC, "Veleta");
  CHECK_FLAG(SEMA_USE_SENSOR_ADC, "Batería");
  CHECK_FLAG(SEMA_USE_SENSOR_CO, "CO");
  CHECK_FLAG(SEMA_USE_SENSOR_SOLAR, "SOLAR");
  CHECK_FLAG(SEMA_USE_SENSOR_S12SD, "S12SD");
  CHECK_FLAG(SEMA_USE_SENSOR_PCNT, "Anemómetro");
  CHECK_FLAG(SEMA_USE_SENSOR_PCNT, "Pluviómetro");
  
  #undef CHECK_FLAG
  
  if (!enabled) {
    if (errorOut) *errorOut = "Sensor " + spec.model + " deshabilitado por build flag";
    return false;
  }
  
  return true;
}

bool SemaSensorFactory::validateSensorGroup(const std::vector<base::SensorSpec>& specs, String* errorOut) const {
  bool hasSHT31 = false, hasSHT40 = false;
  bool hasBME280 = false, hasBMP280 = false;
  bool hasAHT10 = false, hasAHT20 = false;
  
  for (const auto& s : specs) {
    if (!s.enabled) continue;
    if (s.model == "SHT31") hasSHT31 = true;
    else if (s.model == "SHT40") hasSHT40 = true;
    else if (s.model == "BME280") hasBME280 = true;
    else if (s.model == "BMP280") hasBMP280 = true;
    else if (s.model == "AHT10") hasAHT10 = true;
    else if (s.model == "AHT20") hasAHT20 = true;
  }
  
  if (hasSHT31 && hasSHT40) {
    if (errorOut) *errorOut = "Conflicto: SHT31 y SHT40 son mutuamente excluyentes (misma dirección I²C 0x44). Elija uno.";
    return false;
  }
  if (hasBME280 && hasBMP280) {
    if (errorOut) *errorOut = "Conflicto: BME280 y BMP280 comparten dirección I²C (0x76/0x77). Elija uno (BME280 incluye humedad).";
    return false;
  }
  if (hasAHT10 && hasAHT20) {
    if (errorOut) *errorOut = "Conflicto: AHT10 y AHT20 son el mismo sensor (dirección 0x38). Elija uno (AHT20 es más preciso).";
    return false;
  }
  
  // Validar que no hay dos sensores I2C en la misma dirección
  for (size_t i = 0; i < specs.size(); ++i) {
    if (!specs[i].enabled || specs[i].address == 0) continue;
    for (size_t j = i + 1; j < specs.size(); ++j) {
      if (!specs[j].enabled || specs[j].address == 0) continue;
      if (specs[i].address == specs[j].address) {
        // Permitir si al menos uno es configurable y el usuario lo configuró diferente
        // Pero por defecto error
        if (errorOut) {
          *errorOut = "Conflicto I²C: " + specs[i].model + " y " + specs[j].model + 
                      " usan la misma dirección 0x" + String(specs[i].address, HEX);
        }
        return false;
      }
    }
  }
  
  return true;
}

}  // namespace sema