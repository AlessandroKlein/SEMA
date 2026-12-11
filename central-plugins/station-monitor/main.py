#!/usr/bin/env python3
"""
Station Monitor Plugin for SEMA Central Server

Monitors station health, connectivity, and operational status:
- Online/offline detection
- Signal strength (RSSI) monitoring
- Memory (heap) monitoring
- Firmware version tracking
- Automated health checks

Compatible with central_sdk >= 1.0.0
"""

import asyncio
import time
from dataclasses import dataclass, field
from typing import Dict, Optional, Set
from central_sdk import Plugin, event_handler, config_field


@dataclass
class StationState:
    """Tracks state for a single station"""
    last_seen: float = 0
    last_measurement: Dict = field(default_factory=dict)
    last_diagnostics: Dict = field(default_factory=dict)
    is_online: bool = False
    firmware_version: str = ""
    last_rssi: int = 0
    last_heap: int = 0
    alert_cooldowns: Dict[str, float] = field(default_factory=dict)


class StationMonitorPlugin(Plugin):
    """Station health and connectivity monitor for SEMA stations"""
    
    name = "station-monitor"
    version = "1.0.0"
    
    # Configuration fields
    offline_timeout_seconds: int = config_field(default=300, description="Seconds without data to consider offline")
    health_check_interval: int = config_field(default=60, description="Health check interval (s)")
    firmware_notify_on_update: bool = config_field(default=True, description="Notify on firmware update")
    rssi_warning_threshold: int = config_field(default=-80, description="RSSI warning threshold (dBm)")
    heap_warning_threshold: int = config_field(default=50000, description="Free heap warning threshold (bytes)")
    notification_channels: list = config_field(default=["webhook", "log"], description="Notification channels")
    webhook_url: str = config_field(default="", description="Webhook URL for notifications")
    
    def __init__(self, config: dict = None):
        super().__init__(config)
        self.stations: Dict[str, StationState] = {}
        self._monitor_task: Optional[asyncio.Task] = None
        self._notification_tasks: Set[asyncio.Task] = set()
    
    async def startup(self):
        """Initialize periodic health check task"""
        self._monitor_task = asyncio.create_task(self._periodic_health_check())
        self.logger.info("Station monitor started")
    
    async def shutdown(self):
        """Cleanup on plugin shutdown"""
        if self._monitor_task:
            self._monitor_task.cancel()
            try:
                await self._monitor_task
            except asyncio.CancelledError:
                pass
        
        for task in self._notification_tasks:
            task.cancel()
        await asyncio.gather(*self._notification_tasks, return_exceptions=True)
        self.logger.info("Station monitor shutdown complete")
    
    @event_handler("station.status_changed")
    async def on_station_status(self, event: dict):
        """Handle explicit status change events"""
        station_id = event.get("station_id")
        new_status = event.get("new_status")
        
        if not station_id:
            return
        
        state = self._get_station_state(station_id)
        
        if new_status == "online":
            await self._handle_station_online(station_id, event)
        elif new_status == "offline":
            await self._handle_station_offline(station_id, event)
    
    @event_handler("station.connected")
    async def on_station_connected(self, event: dict):
        """Handle new station connection"""
        station_id = event.get("station_id")
        if station_id:
            await self._handle_station_online(station_id, event)
    
    @event_handler("station.disconnected")
    async def on_station_disconnected(self, event: dict):
        """Handle station disconnection"""
        station_id = event.get("station_id")
        if station_id:
            await self._handle_station_offline(station_id, event)
    
    @event_handler("measurement.received")
    async def on_measurement(self, data: dict):
        """Track station activity via measurements"""
        station_id = data.get("station_id")
        if not station_id:
            return
        
        state = self._get_station_state(station_id)
        state.last_seen = time.time()
        state.last_measurement = data
        
        # Update online status if was offline
        if not state.is_online:
            await self._handle_station_online(station_id, {"source": "measurement"})
    
    @event_handler("diagnostics.received")
    async def on_diagnostics(self, data: dict):
        """Process diagnostic data from station"""
        station_id = data.get("station_id") or data.get("name")
        if not station_id:
            # Try to extract from status
            return
        
        state = self._get_station_state(station_id)
        state.last_diagnostics = data
        state.last_seen = time.time()
        
        # Extract key metrics
        if "fw_version" in data or "firmware" in data:
            fw = data.get("fw_version") or data.get("firmware")
            if fw and fw != state.firmware_version:
                await self._handle_firmware_change(station_id, state.firmware_version, fw)
                state.firmware_version = fw
        
        if "rssi" in data:
            rssi = data.get("rssi")
            if isinstance(rssi, (int, float)):
                state.last_rssi = int(rssi)
                if rssi < self.rssi_warning_threshold:
                    await self._send_alert(station_id, {
                        "type": "LOW_RSSI",
                        "severity": "WARNING",
                        "value": rssi,
                        "threshold": self.rssi_warning_threshold,
                        "unit": "dBm",
                        "message": f"Señal débil: {rssi} dBm"
                    })
        
        if "free_heap" in data:
            heap = data.get("free_heap")
            if isinstance(heap, (int, float)):
                state.last_heap = int(heap)
                if heap < self.heap_warning_threshold:
                    await self._send_alert(station_id, {
                        "type": "LOW_HEAP",
                        "severity": "WARNING",
                        "value": heap,
                        "threshold": self.heap_warning_threshold,
                        "unit": "bytes",
                        "message": f"Memoria baja: {heap/1024:.0f} KB"
                    })
        
        if "sensors" in data:
            sensors = data.get("sensors", {})
            if isinstance(sensors, dict):
                online = sensors.get("online", 0)
                total = sensors.get("total", 0)
                if total > 0 and online < total:
                    await self._send_alert(station_id, {
                        "type": "SENSORS_OFFLINE",
                        "severity": "WARNING",
                        "value": online,
                        "threshold": total,
                        "message": f"{total - online} de {total} sensores desconectados"
                    })
    
    async def _periodic_health_check(self):
        """Periodic check for station offline status"""
        while True:
            try:
                await asyncio.sleep(self.health_check_interval)
                now = time.time()
                
                for station_id, state in list(self.stations.items()):
                    if state.is_online and (now - state.last_seen) > self.offline_timeout_seconds:
                        await self._handle_station_offline(station_id, {
                            "reason": "timeout",
                            "last_seen": state.last_seen,
                            "elapsed": now - state.last_seen
                        })
                        
            except asyncio.CancelledError:
                break
            except Exception as e:
                self.logger.error(f"Error in health check: {e}")
    
    def _get_station_state(self, station_id: str) -> StationState:
        if station_id not in self.stations:
            self.stations[station_id] = StationState()
        return self.stations[station_id]
    
    async def _handle_station_online(self, station_id: str, event: dict):
        """Handle station coming online"""
        state = self._get_station_state(station_id)
        
        was_offline = not state.is_online
        state.is_online = True
        state.last_seen = time.time()
        
        if was_offline:
            self.logger.info(f"Station {station_id} ONLINE")
            await self._send_alert(station_id, {
                "type": "STATION_ONLINE",
                "severity": "INFO",
                "message": f"Station {station_id} conectada",
                "source": event.get("source", "unknown")
            })
            
            # Trigger health check for connected station
            await self.emit("station.status_changed", {
                "station_id": station_id,
                "new_status": "online",
                "timestamp": int(time.time())
            })
    
    async def _handle_station_offline(self, station_id: str, event: dict):
        """Handle station going offline"""
        state = self._get_station_state(station_id)
        
        was_online = state.is_online
        state.is_online = False
        
        if was_online:
            self.logger.warning(f"Station {station_id} OFFLINE: {event.get('reason', 'unknown')}")
            await self._send_alert(station_id, {
                "type": "STATION_OFFLINE",
                "severity": "CRITICAL",
                "message": f"Station {station_id} desconectada",
                "reason": event.get("reason", "timeout"),
                "elapsed": event.get("elapsed", time.time() - state.last_seen)
            })
            
            await self.emit("station.status_changed", {
                "station_id": station_id,
                "new_status": "offline",
                "timestamp": int(time.time()),
                "reason": event.get("reason", "timeout")
            })
    
    async def _handle_firmware_change(self, station_id: str, old_version: str, new_version: str):
        """Handle firmware version change"""
        if old_version and self.firmware_notify_on_update:
            self.logger.info(f"Station {station_id} firmware updated: {old_version} -> {new_version}")
            await self._send_alert(station_id, {
                "type": "FIRMWARE_UPDATE",
                "severity": "INFO",
                "message": f"Firmware actualizado: {old_version} -> {new_version}",
                "old_version": old_version,
                "new_version": new_version
            })
    
    async def _send_alert(self, station_id: str, alert: dict):
        """Create and send alert"""
        alert_data = {
            "type": alert["type"],
            "station": station_id,
            "severity": alert.get("severity", "INFO"),
            "message": alert.get("message", ""),
            "timestamp": int(time.time()),
            **{k: v for k, v in alert.items() if k not in ("type", "severity", "message")}
        }
        
        # Emit for other plugins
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
        
        try:
            import aiohttp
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
            f"STATION ALERT [{alert['severity']}] {alert['type']} "
            f"station={alert['station']} msg={alert.get('message', '')}"
        )
    
    async def _publish_mqtt(self, alert: dict):
        """Publish alert via MQTT (if configured)"""
        self.logger.debug(f"MQTT publish: {alert}")