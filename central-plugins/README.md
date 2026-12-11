# SEMA Central Server — Plugin System

> **Directorio:** `central-plugins/`  
> **Versión:** 1.0.0  
> **SDK:** `central_sdk` (paquete Python interno)

---

## Estructura

```
central-plugins/
├── README.md                    # Este archivo
├── weather-alerts/              # Plugin: alertas meteorológicas
│   ├── plugin.json              # Metadatos del plugin
│   ├── main.py                  # Implementación
│   ├── handlers/                # Handlers opcionales
│   │   ├── measurement.py       # Procesar mediciones
│   │   ├── alarm.py             # Procesar alarmas
│   │   └── status.py            # Procesar estado
│   ├── requirements.txt         # Dependencias (opcional)
│   └── tests/                   # Tests unitarios
├── station-monitor/             # Plugin: monitoreo de estaciones
│   ├── plugin.json
│   ├── main.py
│   ├── handlers/
│   ├── requirements.txt
│   └── tests/
└── ...                          # Más plugins
```

---

## Desarrollo de Plugins

### 1. Crear estructura básica

```bash
mkdir -p central-plugins/mi-plugin/handlers
```

### 2. plugin.json (metadatos obligatorios)

```json
{
  "name": "mi-plugin",
  "version": "1.0.0",
  "description": "Descripción corta",
  "author": "Equipo SEMA",
  "entry_point": "main:MiPluginClass",
  "hooks": [
    "measurement.received",
    "alarm.triggered",
    "station.status_changed"
  ],
  "config_schema": {
    "type": "object",
    "properties": {
      "mi_parametro": {"type": "number", "default": 42}
    }
  }
}
```

### 3. main.py (implementación)

```python
from central_sdk import Plugin, event_handler, config_field

class MiPlugin(Plugin):
    name = "mi-plugin"
    version = "1.0.0"
    
    mi_parametro: int = config_field(default=42)
    
    @event_handler("measurement.received")
    async def on_measurement(self, data: dict):
        # Procesar medición
        pass
    
    @event_handler("alarm.triggered")
    async def on_alarm(self, alarm: dict):
        # Procesar alarma
        pass

# Entry point
MiPluginClass = MiPlugin
```

### 4. Configuración (config_schema)

Usa JSON Schema Draft 7. Tipos soportados:
- `string`, `number`, `integer`, `boolean`, `array`, `object`
- `format`: `uri`, `email`, `date-time`, etc.
- `enum`: valores permitidos
- `default`: valor por defecto
- `description`: ayuda en UI

---

## Hooks Disponibles

| Hook | Payload | Descripción |
|------|---------|-------------|
| `measurement.received` | `{station_id, sensor_id, measurement, value, unit, quality, timestamp}` | Nueva medición de estación |
| `alarm.triggered` | `{type, station, severity, value, threshold, message, timestamp}` | Alarma generada |
| `station.status_changed` | `{station_id, new_status, timestamp, reason}` | Estación online/offline |
| `station.connected` | `{station_id, metadata, timestamp}` | Nueva conexión |
| `station.disconnected` | `{station_id, reason, timestamp}` | Desconexión |
| `diagnostics.received` | `{station_id, firmware, uptime, free_heap, rssi, sensors, ...}` | Diagnóstico periódico |

---

## SDK (`central_sdk`)

El paquete `central_sdk` provee:

```python
from central_sdk import (
    Plugin,           # Clase base
    event_handler,    # Decorador para hooks
    config_field,     # Campo de configuración tipado
    emit,             # Emitir eventos
)
```

### Plugin Base

```python
class Plugin:
    def __init__(self, config: dict = None):
        self.config = config or {}
        self.logger = logging.getLogger(self.name)
    
    async def startup(self): pass      # Inicialización
    async def shutdown(self): pass     # Limpieza
    
    async def emit(self, event: str, data: dict):
        """Emitir evento al bus central"""
        pass
```

### Decorador `@event_handler`

```python
@event_handler("hook.name")
async def mi_handler(self, data: dict):
    # data contiene el payload del hook
    pass
```

### Campo de Configuración

```python
from central_sdk import config_field
from dataclasses import dataclass

# Uso simple
mi_param: int = config_field(default=42, description="Descripción")

# Con validación
mi_lista: list = config_field(default=[], description="Lista de items")
```

---

## Instalación y Gestión

```bash
# Instalar desde Git
central-plugin install git+https://github.com/org/mi-plugin@v1.0.0

# Instalar desde archivo
central-plugin install ./mi-plugin-1.0.0.tar.gz

# Listar instalados
central-plugin list

# Habilitar/deshabilitar
central-plugin enable mi-plugin
central-plugin disable mi-plugin

# Desinstalar
central-plugin uninstall mi-plugin
```

---

## Mejores Prácticas

1. **Idempotencia**: Los handlers deben ser idempotentes (reprocesar mismo evento no duplica efectos)
2. **Cooldown**: Usa timestamps para evitar alertas repetidas
3. **Error handling**: Captura excepciones y loggea, no dejes que fallen el bus
4. **Async/await**: Todo es asíncrono; no uses bloqueos síncronos
5. **Logging**: Usa `self.logger.info/warning/error` del plugin base
6. **Tests**: Incluye tests en `tests/` con pytest

---

## Publicación

1. Versionar con SemVer en `plugin.json`
2. Tag en Git: `v1.0.0`
3. Publicar en registro interno o GitHub Releases
4. Documentar en wiki del proyecto