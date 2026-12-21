#include "core/prediction/ForecastEngine.hpp"

#include <Arduino.h>
#include <math.h>
#include <algorithm>
#include <cstring>

#include "core/Time.hpp"
#include "core/ConfigManager.hpp"
#include "core/SemaCore.hpp"
#include "core/storage/NvsStore.hpp"

namespace sema {

// =============================================================================
// Helpers
// =============================================================================

void ForecastEngine::Series::push(uint32_t ts, float value) {
  ring[head] = {ts, value};
  head = (head + 1) % kMaxSamples;
  if (count < kMaxSamples) count++;
}

bool ForecastEngine::Series::get(uint8_t idx, Sample& out) const {
  if (idx >= count) return false;
  uint8_t realIdx = (head + idx - count + kMaxSamples) % kMaxSamples;
  out = ring[realIdx];
  return true;
}

void ForecastEngine::Model::clear() {
  series.clear();
  for (uint8_t i = 0; i < kDiurnalBins; ++i) {
    diurnal[i].clear();
  }
  residualVariance = 0.0f;
  nResiduals = 0;
}

ForecastEngine::Mag ForecastEngine::toMag(const char* name) {
  if (!name) return Mag::Count;
  if (strcmp(name, "temperature") == 0) return Mag::Temperature;
  if (strcmp(name, "humidity") == 0) return Mag::Humidity;
  if (strcmp(name, "pressure") == 0) return Mag::Pressure;
  if (strcmp(name, "wind_speed") == 0) return Mag::WindSpeed;
  if (strcmp(name, "wind_direction") == 0) return Mag::WindDirection;
  if (strcmp(name, "rain") == 0 || strcmp(name, "precipitation") == 0) return Mag::Rain;
  if (strcmp(name, "co2") == 0) return Mag::CO2;
  if (strcmp(name, "pm25") == 0) return Mag::PM25;
  if (strcmp(name, "pm10") == 0) return Mag::PM10;
  return Mag::Count;
}

const char* ForecastEngine::toString(Mag m) {
  switch (m) {
    case Mag::Temperature: return "temperature";
    case Mag::Humidity: return "humidity";
    case Mag::Pressure: return "pressure";
    case Mag::WindSpeed: return "wind_speed";
    case Mag::WindDirection: return "wind_direction";
    case Mag::Rain: return "rain";
    case Mag::CO2: return "co2";
    case Mag::PM25: return "pm25";
    case Mag::PM10: return "pm10";
    default: return "unknown";
  }
}

uint8_t ForecastEngine::hourOfDay(uint32_t ts) {
  // UTC hour 0-23
  return (ts % 86400) / 3600;
}

// Linear regression: y = a + b*x where x is hours from first sample
bool ForecastEngine::trend(const Series& s, float& slope, float& intercept) const {
  if (s.count < 2) return false;
  
  float sumX = 0, sumY = 0, sumXY = 0, sumXX = 0;
  Sample first, cur;
  s.get(0, first);
  
  for (uint8_t i = 0; i < s.count; ++i) {
    s.get(i, cur);
    float x = (cur.ts - first.ts) / 3600.0f;  // hours from first
    float y = cur.value;
    sumX += x;
    sumY += y;
    sumXY += x * y;
    sumXX += x * x;
  }
  
  float n = s.count;
  float denom = n * sumXX - sumX * sumX;
  if (fabsf(denom) < 1e-6f) return false;
  
  slope = (n * sumXY - sumX * sumY) / denom;
  intercept = (sumY - slope * sumX) / n;  // value at x=0 (first sample time)
  return true;
}

void ForecastEngine::updateDiurnal(Mag mag, uint32_t ts, float value) {
  uint8_t h = hourOfDay(ts);
  models_[static_cast<uint8_t>(mag)].diurnal[h].add(value);
}

void ForecastEngine::updateResiduals(Mag mag, float predicted, float actual) {
  Model& m = models_[static_cast<uint8_t>(mag)];
  float residual = predicted - actual;
  // Running variance (Welford's online algorithm)
  float n = m.nResiduals + 1;
  float delta = residual * residual - m.residualVariance;
  m.residualVariance += delta / n;
  m.nResiduals++;
}

float ForecastEngine::confidenceFromVariance(float variance, uint8_t samples, uint32_t horizonHours) const {
  if (samples < kMinSamples) return 0.0f;
  if (variance <= 0) return 1.0f;
  
  // Base confidence from sample count and variance
  float conf = 1.0f / (1.0f + variance * 0.1f);
  
  // Decay with horizon (more uncertainty further out)
  conf *= expf(-0.15f * horizonHours);
  
  // Boost with more samples
  conf *= std::min(1.0f, samples / 32.0f);
  
  return std::max(0.0f, std::min(1.0f, conf));
}

// =============================================================================
// Public API
// =============================================================================

ForecastEngine::ForecastEngine() {
  // Models are zero-initialized
}

void ForecastEngine::addSample(const char* measurement, uint32_t ts, float value) {
  if (!enabled_) return;
  
  Mag mag = toMag(measurement);
  if (mag == Mag::Count) return;
  
  Model& model = models_[static_cast<uint8_t>(mag)];
  model.series.push(ts, value);
  updateDiurnal(mag, ts, value);
}

bool ForecastEngine::predict(const char* measurement, uint32_t horizonHours,
                             float& value, float& confidence) {
  if (!enabled_) return false;
  
  Mag mag = toMag(measurement);
  if (mag == Mag::Count) return false;
  
  if (horizonHours < kMinHorizon) horizonHours = kMinHorizon;
  if (horizonHours > kMaxHorizon) horizonHours = kMaxHorizon;
  
  const Model& model = models_[static_cast<uint8_t>(mag)];
  if (model.series.count < kMinSamples) return false;
  
  bool ok = false;
  switch (mag) {
    case Mag::Temperature: ok = predictTemperature(horizonHours, value, confidence); break;
    case Mag::Humidity: ok = predictHumidity(horizonHours, value, confidence); break;
    case Mag::Pressure: ok = predictPressure(horizonHours, value, confidence); break;
    case Mag::WindSpeed: ok = predictWindSpeed(horizonHours, value, confidence); break;
    case Mag::WindDirection: ok = predictWindDirection(horizonHours, value, confidence); break;
    case Mag::Rain: ok = predictRain(horizonHours, value, confidence); break;
    case Mag::CO2: ok = predictCO2(horizonHours, value, confidence); break;
    case Mag::PM25:
    case Mag::PM10: ok = predictPM(mag, horizonHours, value, confidence); break;
    default: ok = false;
  }
  
  return ok;
}

void ForecastEngine::reset() {
  for (auto& model : models_) {
    model.clear();
  }
}

uint8_t ForecastEngine::sampleCount(const char* measurement) const {
  Mag mag = toMag(measurement);
  if (mag == Mag::Count) return 0;
  return models_[static_cast<uint8_t>(mag)].series.count;
}

// =============================================================================
// NVS Persistence (placeholder - implement with base::NvsStore)
// =============================================================================

bool ForecastEngine::saveState() {
  if (!enabled_) return false;
  
  base::SemaCore& core = base::SemaCore::instance();
  base::NvsStore& store = core.storage();
  
  // Open namespace for forecast data
  if (!store.begin("forecast")) return false;
  
  char key[32];
  bool ok = true;
  
  for (uint8_t magIdx = 0; magIdx < static_cast<uint8_t>(Mag::Count); ++magIdx) {
    const Model& model = models_[magIdx];
    if (model.series.count == 0) continue;
    
    // Save series count
    snprintf(key, sizeof(key), "%s_count", toString(static_cast<Mag>(magIdx)));
    ok &= store.putUInt(key, model.series.count);
    
    // Save series samples
    for (uint8_t i = 0; i < model.series.count; ++i) {
      Sample s;
      model.series.get(i, s);
      snprintf(key, sizeof(key), "%s_ts_%d", toString(static_cast<Mag>(magIdx)), i);
      ok &= store.putUInt(key, s.ts);
      snprintf(key, sizeof(key), "%s_val_%d", toString(static_cast<Mag>(magIdx)), i);
      // Store float as uint32_t (bitwise copy)
      uint32_t floatBits;
      memcpy(&floatBits, &s.value, sizeof(float));
      ok &= store.putUInt(key, floatBits);
    }
    
    // Save diurnal bins
    for (uint8_t h = 0; h < kDiurnalBins; ++h) {
      if (model.diurnal[h].count > 0) {
        snprintf(key, sizeof(key), "%s_diur_sum_%d", toString(static_cast<Mag>(magIdx)), h);
        uint32_t sumBits;
        memcpy(&sumBits, &model.diurnal[h].sum, sizeof(float));
        ok &= store.putUInt(key, sumBits);
        
        snprintf(key, sizeof(key), "%s_diur_cnt_%d", toString(static_cast<Mag>(magIdx)), h);
        ok &= store.putUInt(key, model.diurnal[h].count);
      }
    }
    
    // Save residual stats
    if (model.nResiduals > 0) {
      snprintf(key, sizeof(key), "%s_res_var", toString(static_cast<Mag>(magIdx)));
      uint32_t varBits;
      memcpy(&varBits, &model.residualVariance, sizeof(float));
      ok &= store.putUInt(key, varBits);
      
      snprintf(key, sizeof(key), "%s_res_cnt", toString(static_cast<Mag>(magIdx)));
      ok &= store.putUInt(key, model.nResiduals);
    }
  }
  
  return ok;
}

bool ForecastEngine::loadState() {
  if (!enabled_) return false;
  
  base::SemaCore& core = base::SemaCore::instance();
  base::NvsStore& store = core.storage();
  
  // Open namespace for forecast data
  if (!store.begin("forecast")) return false;
  
  char key[32];
  bool anyLoaded = false;
  
  for (uint8_t magIdx = 0; magIdx < static_cast<uint8_t>(Mag::Count); ++magIdx) {
    Model& model = models_[magIdx];
    model.clear();
    
    // Load series count
    snprintf(key, sizeof(key), "%s_count", toString(static_cast<Mag>(magIdx)));
    uint32_t count = 0;
    if (!store.getUInt(key, count) || count == 0) continue;
    if (count > kMaxSamples) count = kMaxSamples;
    
    // Load series samples
    bool seriesOk = true;
    for (uint8_t i = 0; i < count; ++i) {
      uint32_t ts = 0;
      uint32_t valBits = 0;
      float value = 0;
      
      snprintf(key, sizeof(key), "%s_ts_%d", toString(static_cast<Mag>(magIdx)), i);
      if (!store.getUInt(key, ts)) { seriesOk = false; break; }
      
      snprintf(key, sizeof(key), "%s_val_%d", toString(static_cast<Mag>(magIdx)), i);
      if (!store.getUInt(key, valBits)) { seriesOk = false; break; }
      
      memcpy(&value, &valBits, sizeof(float));
      model.series.ring[i] = {ts, value};
    }
    
    if (!seriesOk) continue;
    model.series.count = count;
    model.series.head = count % kMaxSamples;
    
    // Load diurnal bins
    for (uint8_t h = 0; h < kDiurnalBins; ++h) {
      uint32_t sumBits = 0, cnt = 0;
      snprintf(key, sizeof(key), "%s_diur_sum_%d", toString(static_cast<Mag>(magIdx)), h);
      if (!store.getUInt(key, sumBits)) continue;
      snprintf(key, sizeof(key), "%s_diur_cnt_%d", toString(static_cast<Mag>(magIdx)), h);
      if (!store.getUInt(key, cnt)) continue;
      if (cnt > 0) {
        float sum;
        memcpy(&sum, &sumBits, sizeof(float));
        model.diurnal[h].sum = sum;
        model.diurnal[h].count = cnt;
      }
    }
    
    // Load residual stats
    uint32_t varBits = 0, resCnt = 0;
    snprintf(key, sizeof(key), "%s_res_var", toString(static_cast<Mag>(magIdx)));
    if (store.getUInt(key, varBits)) {
      memcpy(&model.residualVariance, &varBits, sizeof(float));
    }
    snprintf(key, sizeof(key), "%s_res_cnt", toString(static_cast<Mag>(magIdx)));
    if (store.getUInt(key, resCnt)) {
      model.nResiduals = resCnt;
    }
    
    anyLoaded = true;
  }
  
  return anyLoaded;
}

// =============================================================================
// Magnitude-specific prediction models
// =============================================================================

bool ForecastEngine::predictTemperature(uint32_t horizonHours, float& value, float& confidence) {
  const Model& model = models_[static_cast<uint8_t>(Mag::Temperature)];
  if (model.series.count < kMinSamples) return false;
  
  Sample last;
  model.series.get(model.series.count - 1, last);
  
  // Linear trend
  float slope, intercept;
  bool hasTrend = trend(model.series, slope, intercept);
  
  // Diurnal cycle (24h pattern)
  uint8_t targetHour = hourOfDay(last.ts + horizonHours * 3600);
  float diurnalMean = model.diurnal[targetHour].mean();
  float currentHourMean = model.diurnal[hourOfDay(last.ts)].mean();
  
  float pred;
  if (!isnan(diurnalMean) && !isnan(currentHourMean)) {
    // Diurnal adjustment: diurnal pattern shift
    float diurnalShift = diurnalMean - currentHourMean;
    if (hasTrend) {
      // Blend trend + diurnal
      pred = last.value + slope * horizonHours + diurnalShift * 0.7f;
    } else {
      pred = last.value + diurnalShift;
    }
  } else {
    // Fallback to trend or persistence
    pred = hasTrend ? last.value + slope * horizonHours : last.value;
  }
  
  // Clamp to physical range
  pred = std::max(-50.0f, std::min(60.0f, pred));
  
  value = pred;
  confidence = confidenceFromVariance(model.residualVariance, model.series.count, horizonHours);
  return true;
}

bool ForecastEngine::predictHumidity(uint32_t horizonHours, float& value, float& confidence) {
  const Model& model = models_[static_cast<uint8_t>(Mag::Humidity)];
  if (model.series.count < kMinSamples) return false;
  
  Sample last;
  model.series.get(model.series.count - 1, last);
  
  float slope, intercept;
  bool hasTrend = trend(model.series, slope, intercept);
  
  uint8_t targetHour = hourOfDay(last.ts + horizonHours * 3600);
  float diurnalMean = model.diurnal[targetHour].mean();
  float currentHourMean = model.diurnal[hourOfDay(last.ts)].mean();
  
  float pred;
  if (!isnan(diurnalMean) && !isnan(currentHourMean)) {
    float diurnalShift = diurnalMean - currentHourMean;
    if (hasTrend) {
      pred = last.value + slope * horizonHours + diurnalShift * 0.7f;
    } else {
      pred = last.value + diurnalShift;
    }
  } else {
    pred = hasTrend ? last.value + slope * horizonHours : last.value;
  }
  
  // Clamp to 0-100%
  pred = std::max(0.0f, std::min(100.0f, pred));
  
  value = pred;
  confidence = confidenceFromVariance(model.residualVariance, model.series.count, horizonHours);
  return true;
}

bool ForecastEngine::predictPressure(uint32_t horizonHours, float& value, float& confidence) {
  const Model& model = models_[static_cast<uint8_t>(Mag::Pressure)];
  if (model.series.count < kMinSamples) return false;
  
  Sample last;
  model.series.get(model.series.count - 1, last);
  
  // Pressure has strong diurnal cycle + weather trends
  float slope, intercept;
  bool hasTrend = trend(model.series, slope, intercept);
  
  uint8_t targetHour = hourOfDay(last.ts + horizonHours * 3600);
  float diurnalMean = model.diurnal[targetHour].mean();
  float currentHourMean = model.diurnal[hourOfDay(last.ts)].mean();
  
  float pred;
  if (!isnan(diurnalMean) && !isnan(currentHourMean)) {
    float diurnalShift = diurnalMean - currentHourMean;
    if (hasTrend) {
      pred = last.value + slope * horizonHours + diurnalShift * 0.8f;  // Pressure diurnal is strong
    } else {
      pred = last.value + diurnalShift;
    }
  } else {
    pred = hasTrend ? last.value + slope * horizonHours : last.value;
  }
  
  // Clamp to reasonable range
  pred = std::max(800.0f, std::min(1100.0f, pred));
  
  value = pred;
  confidence = confidenceFromVariance(model.residualVariance, model.series.count, horizonHours);
  return true;
}

bool ForecastEngine::predictWindSpeed(uint32_t horizonHours, float& value, float& confidence) {
  const Model& model = models_[static_cast<uint8_t>(Mag::WindSpeed)];
  if (model.series.count < kMinSamples) return false;
  
  Sample last;
  model.series.get(model.series.count - 1, last);
  
  // Wind: persistence + diurnal + Weibull-ish gust factor
  float slope, intercept;
  bool hasTrend = trend(model.series, slope, intercept);
  
  uint8_t targetHour = hourOfDay(last.ts + horizonHours * 3600);
  float diurnalMean = model.diurnal[targetHour].mean();
  float currentHourMean = model.diurnal[hourOfDay(last.ts)].mean();
  
  float pred;
  if (!isnan(diurnalMean) && !isnan(currentHourMean)) {
    float diurnalShift = diurnalMean - currentHourMean;
    if (hasTrend) {
      pred = last.value + slope * horizonHours + diurnalShift * 0.5f;
    } else {
      pred = last.value + diurnalShift;
    }
  } else {
    // Wind is often persistent
    pred = hasTrend ? last.value + slope * horizonHours : last.value;
  }
  
  pred = std::max(0.0f, pred);
  
  value = pred;
  confidence = confidenceFromVariance(model.residualVariance, model.series.count, horizonHours);
  return true;
}

bool ForecastEngine::predictWindDirection(uint32_t horizonHours, float& value, float& confidence) {
  const Model& model = models_[static_cast<uint8_t>(Mag::WindDirection)];
  if (model.series.count < kMinSamples) return false;
  
  // Wind direction: circular mean + persistence
  Sample last;
  model.series.get(model.series.count - 1, last);
  
  // Compute circular mean of recent samples
  float sumSin = 0, sumCos = 0;
  uint8_t n = std::min(model.series.count, uint8_t(24));
  for (uint8_t i = 0; i < n; ++i) {
    Sample s;
    model.series.get(model.series.count - 1 - i, s);
    float rad = s.value * M_PI / 180.0f;
    sumSin += sinf(rad);
    sumCos += cosf(rad);
  }
  float meanDir = atan2f(sumSin / n, sumCos / n) * 180.0f / M_PI;
  if (meanDir < 0) meanDir += 360.0f;
  
  // For short horizons, use circular mean; for longer, persist last
  float pred = (horizonHours <= 3) ? meanDir : last.value;
  
  value = pred;
  confidence = confidenceFromVariance(model.residualVariance, model.series.count, horizonHours);
  return true;
}

bool ForecastEngine::predictRain(uint32_t horizonHours, float& value, float& confidence) {
  const Model& model = models_[static_cast<uint8_t>(Mag::Rain)];
  if (model.series.count < kMinSamples) return false;
  
  Sample last;
  model.series.get(model.series.count - 1, last);
  
  // Rain: recent rate with seasonal decay (not fixed 3h)
  // Calculate recent rate (last 6 hours)
  float recentRain = 0;
  uint8_t recentCount = 0;
  for (uint8_t i = 0; i < std::min(model.series.count, uint8_t(12)); ++i) {
    Sample s;
    model.series.get(model.series.count - 1 - i, s);
    if (s.value > 0) {
      recentRain += s.value;
      recentCount++;
    }
  }
  
  float rate = recentCount > 0 ? recentRain / std::max(1.0f, recentCount * 0.5f) : 0.0f;  // mm per sample period
  
  // Seasonal decay: slower in monsoon seasons, faster otherwise
  // Simplified: exponential decay with time constant 6h (vs old 3h)
  const float decayHours = 6.0f;
  float pred = rate * decayHours * (1.0f - expf(-static_cast<float>(horizonHours) / decayHours));
  
  // Clamp
  pred = std::max(0.0f, std::min(100.0f, pred));
  
  value = pred;
  confidence = confidenceFromVariance(model.residualVariance, model.series.count, horizonHours);
  return true;
}

bool ForecastEngine::predictCO2(uint32_t horizonHours, float& value, float& confidence) {
  const Model& model = models_[static_cast<uint8_t>(Mag::CO2)];
  if (model.series.count < kMinSamples) return false;
  
  Sample last;
  model.series.get(model.series.count - 1, last);
  
  // CO2: slow trends + diurnal (indoor/outdoor cycles)
  float slope, intercept;
  bool hasTrend = trend(model.series, slope, intercept);
  
  uint8_t targetHour = hourOfDay(last.ts + horizonHours * 3600);
  float diurnalMean = model.diurnal[targetHour].mean();
  float currentHourMean = model.diurnal[hourOfDay(last.ts)].mean();
  
  float pred;
  if (!isnan(diurnalMean) && !isnan(currentHourMean)) {
    float diurnalShift = diurnalMean - currentHourMean;
    if (hasTrend) {
      pred = last.value + slope * horizonHours + diurnalShift * 0.6f;
    } else {
      pred = last.value + diurnalShift;
    }
  } else {
    pred = hasTrend ? last.value + slope * horizonHours : last.value;
  }
  
  pred = std::max(300.0f, std::min(5000.0f, pred));
  
  value = pred;
  confidence = confidenceFromVariance(model.residualVariance, model.series.count, horizonHours);
  return true;
}

bool ForecastEngine::predictPM(Mag mag, uint32_t horizonHours, float& value, float& confidence) {
  const Model& model = models_[static_cast<uint8_t>(mag)];
  if (model.series.count < kMinSamples) return false;
  
  Sample last;
  model.series.get(model.series.count - 1, last);
  
  // PM: persistence + diurnal + slow trend
  float slope, intercept;
  bool hasTrend = trend(model.series, slope, intercept);
  
  uint8_t targetHour = hourOfDay(last.ts + horizonHours * 3600);
  float diurnalMean = model.diurnal[targetHour].mean();
  float currentHourMean = model.diurnal[hourOfDay(last.ts)].mean();
  
  float pred;
  if (!isnan(diurnalMean) && !isnan(currentHourMean)) {
    float diurnalShift = diurnalMean - currentHourMean;
    if (hasTrend) {
      pred = last.value + slope * horizonHours + diurnalShift * 0.5f;
    } else {
      pred = last.value + diurnalShift;
    }
  } else {
    pred = hasTrend ? last.value + slope * horizonHours : last.value;
  }
  
  pred = std::max(0.0f, pred);
  
  value = pred;
  confidence = confidenceFromVariance(model.residualVariance, model.series.count, horizonHours);
  return true;
}

}  // namespace sema