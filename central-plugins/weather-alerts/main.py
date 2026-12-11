#!/usr/bin/env python3
"""
Weather Alerts Plugin for SEMA Central Server

Generates automatic weather alerts from SEMA station data:
- High/low temperature
- High wind speed
- Heavy rain rate
- Low battery voltage

Compatible with central_sdk >= 1.0.0
"""

import asyncio
import time
from dataclasses import dataclass, field
from typing import Dict, Optional, Set
from central_sdk import Plugin, event_handler, config_field


@dataclass
class AlertState:
    """Tracks last alert time per station+type for cooldown"""
    last_alert: Dict[str, float] = field(default_factory=dict)
    
    def can_alert(self, station_id: str, alert_type: str, cooldown: int) -> bool:
        key = f"{station_id}:{alert_type}"
        now = time.time()
        if key not in self.last_alert or (now - self.last_alert[key]) >= cooldown:
            self.last_alert[key] = now
            return True
        return False


class WeatherAlertsPlugin(Plugin):
    """Weather alerts generator for SEMA stations"""
    
    name = "weather-alerts"
    version = "1.0.0"
    
    # Configuration fields with defaults
    threshold_temp_high: float = config_field(default=35.0, description="High temperature threshold (°C)")
    threshold_temp_low: float = config_field(default=0.0, description="Low temperature threshold (°C)")
    threshold_wind_high: float = config_field(default=20.0, description="High wind speed threshold (m/s)")
    threshold_rain_high: float = config_field(default=50.0, description="Heavy rain rate threshold (mm/h)")
    threshold_battery_low: float = config_field(default=11.5, description="Low battery threshold (V)")
    cooldown_seconds: int = config_field(default=3600, description="Cooldown between same alerts (s)")
    notification_channels: list = config_field(default=["webhook", "log"], description="Notification channels")
    webhook_url: str = config_field(default="", description="Webhook URL for notifications")
    
    def __init__(self, config: dict = None):
        super().__init__(config)
        self.alert_state = AlertState()
        self._notification_tasks: Set[asyncio.Task] = set()
    
    @event_handler("measurement.received")
    async def on_measurement(self, data: dict):
        """Process incoming measurement and check thresholds"""
        try:
            station_id = data.get("station_id")
            if not station_id:
                return
            
            measurement = data.get("measurement")
            value = data.get("value")
            
            if measurement is None or value is None:
                return
            
            alerts_to_send = []
            
            # Check temperature thresholds
            if measurement == "temperature":
                if value >= self.threshold_temp_high:
                    if self.alert_state.can_alert(station_id, "temp_high", self.cooldown_seconds):
                        alerts_to_send.append({
                            "type": "HIGH_TEMP",
                            "severity": "WARNING",
                            "value": value,
                            "threshold": self.threshold_temp_high,
                            "unit": "°C"
                        })
                elif value <= self.threshold_temp_low:
                    if self.alert_state.can_alert(station_id, "temp_low", self.cooldown_seconds):
                        alerts_to_send.append({
                            "type": "LOW_TEMP",
                            "severity": "WARNING",
                            "value": value,
                            "threshold": self.threshold_temp_low,
                            "unit": "°C"
                        })
            
            # Check wind speed
            elif measurement == "wind_speed":
                if value >= self.threshold_wind_high:
                    if self.alert_state.can_alert(station_id, "wind_high", self.cooldown_seconds):
                        alerts_to_send.append({
                            "type": "HIGH_WIND",
                            "severity": "WARNING",
                            "value": value,
                            "threshold": self.threshold_wind_high,
                            "unit": "m/s"
                        })
            
            # Check rain rate
            elif measurement == "rain":
                if value >= self.threshold_rain_high:
                    if self.alert_state.can_alert(station_id, "rain_high", self.cooldown_seconds):
                        alerts_to_send.append({
                            "type": "HEAVY_RAIN",
                            "severity": "WARNING",
                            "value": value,
                            "threshold": self.threshold_rain_high,
                            "unit": "mm/h"
                        })
            
            # Check battery
            elif measurement == "battery":
                if value <= self.threshold_battery_low:
                    if self.alert_state.can_alert(station_id, "battery_low", self.cooldown_seconds * 6):  # Longer cooldown for battery
                        alerts_to_send.append({
                            "type": "LOW_BATTERY",
                            "severity": "CRITICAL" if value < 10.5 else "WARNING",
                            "value": value,
                            "threshold": self.threshold_battery_low,
                            "unit": "V"
                        })
            
            # Send alerts
            for alert in alerts_to_send:
                await self._send_alert(station_id, data, alert)
                
        except Exception as e:
            self.logger.error(f"Error processing measurement: {e}")
    
    @event_handler("alarm.triggered")
    async def on_alarm(self, alarm: dict):
        """Handle alarms triggered by SEMA or other plugins"""
        # Log and potentially escalate
        self.logger.info(f"Alarm received: {alarm.get('type')} from station {alarm.get('station')}")
        
        # Re-broadcast to notification channels
        await self._notify_channels(alarm)
    
    @event_handler("station.status_changed")
    async def on_station_status(self, event: dict):
        """Handle station online/offline events"""
        station_id = event.get("station_id")
        new_status = event.get("new_status")
        
        if new_status == "offline":
            await self._send_alert(station_id, event, {
                "type": "STATION_OFFLINE",
                "severity": "CRITICAL",
                "message": f"Station {station_id} went offline"
            })
        elif new_status == "online":
            self.logger.info(f"Station {station_id} came online")
    
    async def _send_alert(self, station_id: str, measurement: dict, alert: dict):
        """Create and send alert"""
        alert_data = {
            "type": alert["type"],
            "station": station_id,
            "source": measurement.get("sensor_id"),
            "value": alert["value"],
            "threshold": alert["threshold"],
            "unit": alert.get("unit", ""),
            "severity": alert["severity"],
            "timestamp": int(time.time()),
            "measurement": measurement.get("measurement")
        }
        
        # Emit alarm event for other plugins
        await self.emit("alarm.triggered", alert_data)
        
        # Send to notification channels
        await self._notify_channels(alert_data)
    
    async def _notify_channels(self, alert: dict):
        """Send alert to configured notification channels"""
        tasks = []
        
        if "webhook" in self.notification_channels and self.webhook_url:
            tasks.append(self._send_webhook(alert))
        
        if "log" in self.notification_channels:
            tasks.append(self._log_alert(alert))
        
        if "mqtt" in self.notification_channels:
            tasks.append(self._publish_mqtt(alert))
        
        if tasks:
            results = await asyncio.gather(*tasks, return_exceptions=True)
            for i, result in enumerate(results):
                if isinstance(result, Exception):
                    self.logger.error(f"Notification channel failed: {result}")
    
    async def _send_webhook(self, alert: dict):
        """Send alert via webhook"""
        if not self.webhook_url:
            return
        
        import aiohttp
        try:
            async with aiohttp.ClientSession() as session:
                async with session.post(
                    self.webhook_url,
                    json=alert,
                    timeout=aiohttp.ClientTimeout(total=5)
                ) as resp:
                    if resp.status >= 400:
                        self.logger.warning(f"Webhook returned {resp.status}: {await resp.text()}")
        except Exception as e:
            self.logger.error(f"Webhook error: {e}")
    
    async def _log_alert(self, alert: dict):
        """Log alert locally"""
        self.logger.warning(
            f"ALERT [{alert['severity']}] {alert['type']} "
            f"station={alert['station']} value={alert['value']}{alert.get('unit','')}"
        )
    
    async def _publish_mqtt(self, alert: dict):
        """Publish alert via MQTT (if configured)"""
        # Implementation depends on central_sdk MQTT client
        self.logger.debug(f"MQTT publish: {alert}")
    
    async def shutdown(self):
        """Cleanup on plugin shutdown"""
        for task in self._notification_tasks:
            task.cancel()
        await asyncio.gather(*self._notification_tasks, return_exceptions=True)
        self.logger.info("Weather alerts plugin shutdown complete")


# Plugin entry point
WeatherAlertsPlugin = WeatherAlertsPlugin