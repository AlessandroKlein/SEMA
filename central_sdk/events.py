"""
Event system for SEMA Central Server plugin system.

Provides the EventBus for inter-plugin communication and the
@event_handler decorator for registering event handlers.
"""

import asyncio
import logging
from collections import defaultdict
from dataclasses import dataclass, field
from functools import wraps
from typing import Any, Callable, Dict, List, Optional, Set
import inspect


@dataclass
class Event:
    """Represents an event in the system"""
    name: str
    data: dict
    timestamp: float = field(default_factory=lambda: __import__('time').time())
    source: str = ""


class EventBus:
    """
    Central event bus for plugin communication.
    
    Plugins register handlers for events, and emit events
    that are delivered to all registered handlers.
    """
    
    def __init__(self):
        self._handlers: Dict[str, List[Callable]] = defaultdict(list)
        self._global_handlers: List[Callable] = []
        self._logger = logging.getLogger("eventbus")
        self._running = False
    
    def register(self, event_name: str, handler: Callable):
        """
        Register a handler for an event.
        
        Args:
            event_name: Name of the event (e.g., "measurement.received")
            handler: Async function to call when event occurs
        """
        if not asyncio.iscoroutinefunction(handler):
            raise ValueError("Event handlers must be async functions")
        
        self._handlers[event_name].append(handler)
        self._logger.debug(f"Registered handler for {event_name}")
    
    def register_global(self, handler: Callable):
        """
        Register a handler that receives ALL events.
        
        Useful for logging, monitoring, metrics.
        """
        if not asyncio.iscoroutinefunction(handler):
            raise ValueError("Global handlers must be async functions")
        
        self._global_handlers.append(handler)
    
    def unregister(self, event_name: str, handler: Callable):
        """Unregister a specific handler"""
        if event_name in self._handlers:
            try:
                self._handlers[event_name].remove(handler)
            except ValueError:
                pass
    
    async def emit(self, event_name: str, data: dict, source: str = ""):
        """
        Emit an event to all registered handlers.
        
        Args:
            event_name: Name of the event
            data: Event payload
            source: Source identifier (plugin name, etc.)
        """
        event = Event(name=event_name, data=data, source=source)
        
        self._logger.debug(f"Emitting {event_name} from {source}")
        
        # Call specific handlers
        handlers = self._handlers.get(event_name, [])
        if handlers:
            tasks = [handler(event.data) for handler in handlers]
            results = await asyncio.gather(*tasks, return_exceptions=True)
            
            for i, result in enumerate(results):
                if isinstance(result, Exception):
                    self._logger.error(
                        f"Handler {handlers[i].__name__} for {event_name} failed: {result}"
                    )
        
        # Call global handlers
        if self._global_handlers:
            global_tasks = [handler(event) for handler in self._global_handlers]
            await asyncio.gather(*global_tasks, return_exceptions=True)
    
    def get_handler_count(self, event_name: str) -> int:
        """Get number of handlers registered for an event"""
        return len(self._handlers.get(event_name, []))
    
    def list_events(self) -> List[str]:
        """List all events with registered handlers"""
        return list(self._handlers.keys())


def event_handler(event_name: str):
    """
    Decorator to register a method as an event handler.
    
    Usage:
        class MyPlugin(Plugin):
            @event_handler("measurement.received")
            async def on_measurement(self, data: dict):
                pass
    
    The decorated method must be async and accept a single
    `data` parameter (the event payload).
    """
    def decorator(func: Callable) -> Callable:
        if not asyncio.iscoroutinefunction(func):
            raise ValueError(f"@event_handler requires async function, got {func.__name__}")
        
        @wraps(func)
        async def wrapper(data: dict):
            return await func(data)
        
        # Mark the function with the event name
        wrapper._event_hook = event_name
        return wrapper
    
    return decorator


# Standard event names (for reference)
class Events:
    """Standard event names used in SEMA Central Server"""
    
    # Measurement events
    MEASUREMENT_RECEIVED = "measurement.received"
    MEASUREMENT_BATCH = "measurement.batch"
    
    # Alarm events
    ALARM_TRIGGERED = "alarm.triggered"
    ALARM_ACKNOWLEDGED = "alarm.acknowledged"
    ALARM_CLEARED = "alarm.cleared"
    
    # Station lifecycle
    STATION_CONNECTED = "station.connected"
    STATION_DISCONNECTED = "station.disconnected"
    STATION_STATUS_CHANGED = "station.status_changed"
    
    # Diagnostics
    DIAGNOSTICS_RECEIVED = "diagnostics.received"
    
    # Configuration
    CONFIG_CHANGED = "config.changed"
    CONFIG_APPLIED = "config.applied"
    
    # OTA
    OTA_STARTED = "ota.started"
    OTA_COMPLETED = "ota.completed"
    OTA_FAILED = "ota.failed"
    
    # System
    SYSTEM_STARTUP = "system.startup"
    SYSTEM_SHUTDOWN = "system.shutdown"


# Singleton event bus instance
_default_bus: Optional[EventBus] = None


def get_event_bus() -> EventBus:
    """Get the default event bus instance"""
    global _default_bus
    if _default_bus is None:
        _default_bus = EventBus()
    return _default_bus


def set_event_bus(bus: EventBus):
    """Set the default event bus instance"""
    global _default_bus
    _default_bus = bus