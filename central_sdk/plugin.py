"""
Plugin base class for SEMA Central Server plugin system.
"""

import asyncio
import logging
from abc import ABC, abstractmethod
from typing import Any, Callable, Dict, List, Optional, Set, Type
from dataclasses import dataclass, field


@dataclass
class PluginMetadata:
    """Plugin metadata from plugin.json"""
    name: str
    version: str
    description: str
    author: str
    entry_point: str
    hooks: List[str]
    config_schema: Dict


class Plugin(ABC):
    """
    Base class for all SEMA Central Server plugins.
    
    Plugins should inherit from this class and implement the required
    event handlers using the @event_handler decorator.
    
    Example:
        class MyPlugin(Plugin):
            name = "my-plugin"
            version = "1.0.0"
            
            threshold: int = config_field(default=100)
            
            @event_handler("measurement.received")
            async def on_measurement(self, data: dict):
                pass
    """
    
    # Class attributes (override in subclass)
    name: str = ""
    version: str = "1.0.0"
    description: str = ""
    author: str = ""
    
    def __init__(self, config: Dict = None):
        """
        Initialize plugin with configuration.
        
        Args:
            config: Configuration dictionary (validated against config_schema)
        """
        self.config = config or {}
        self._logger = logging.getLogger(f"plugin.{self.name}")
        self._handlers: Dict[str, List[Callable]] = {}
        self._running = False
        self._startup_tasks: Set[asyncio.Task] = set()
        
        # Register event handlers from decorators
        self._register_handlers()
        
        # Validate required class attributes
        if not self.name:
            raise ValueError("Plugin must have a 'name' class attribute")
        if not self.version:
            raise ValueError("Plugin must have a 'version' class attribute")
    
    @property
    def logger(self) -> logging.Logger:
        """Get plugin logger"""
        return self._logger
    
    def _register_handlers(self):
        """Scan class for @event_handler decorated methods"""
        for attr_name in dir(self):
            attr = getattr(self, attr_name)
            if callable(attr) and hasattr(attr, '_event_hook'):
                hook_name = attr._event_hook
                if hook_name not in self._handlers:
                    self._handlers[hook_name] = []
                self._handlers[hook_name].append(attr)
    
    def get_handlers(self, event: str) -> List[Callable]:
        """Get all handlers registered for an event"""
        return self._handlers.get(event, [])
    
    async def startup(self):
        """
        Called after plugin is loaded and configuration is applied.
        Override for initialization logic (connections, timers, etc.)
        """
        self._logger.info(f"Plugin {self.name} v{self.version} starting up")
    
    async def shutdown(self):
        """
        Called when plugin is being unloaded.
        Override for cleanup logic (close connections, cancel tasks, etc.)
        """
        self._logger.info(f"Plugin {self.name} shutting down")
    
    async def emit(self, event: str, data: Dict):
        """
        Emit an event to the central event bus.
        
        This should be called by plugins to notify other plugins
        or the central system of events.
        
        Args:
            event: Event name (e.g., "alarm.triggered")
            data: Event payload
        """
        # Implementation provided by central server via EventBus
        # This is a placeholder - actual implementation injects the event bus
        pass
    
    def get_config(self, key: str, default: Any = None) -> Any:
        """Get configuration value with type coercion"""
        return self.config.get(key, default)
    
    def set_config(self, key: str, value: Any):
        """Set configuration value"""
        self.config[key] = value


class PluginManager:
    """
    Manages plugin lifecycle: loading, starting, stopping, unloading.
    """
    
    def __init__(self, event_bus):
        self.event_bus = event_bus
        self.plugins: Dict[str, Plugin] = {}
        self._load_order: List[str] = []
    
    def load_plugin(self, plugin_class: Type[Plugin], config: Dict = None) -> Plugin:
        """
        Load and initialize a plugin.
        
        Args:
            plugin_class: Plugin class to instantiate
            config: Configuration dictionary
            
        Returns:
            Initialized plugin instance
        """
        if plugin_class.name in self.plugins:
            raise ValueError(f"Plugin {plugin_class.name} already loaded")
        
        plugin = plugin_class(config or {})
        plugin._event_bus = self.event_bus  # Inject event bus for emit()
        
        self.plugins[plugin.name] = plugin
        self._load_order.append(plugin.name)
        
        return plugin
    
    async def start_all(self):
        """Start all loaded plugins in load order"""
        for name in self._load_order:
            plugin = self.plugins[name]
            try:
                await plugin.startup()
            except Exception as e:
                plugin.logger.error(f"Failed to start plugin {name}: {e}")
                raise
    
    async def stop_all(self):
        """Stop all plugins in reverse load order"""
        for name in reversed(self._load_order):
            plugin = self.plugins[name]
            try:
                await plugin.shutdown()
            except Exception as e:
                plugin.logger.error(f"Error stopping plugin {name}: {e}")
    
    def get_plugin(self, name: str) -> Optional[Plugin]:
        """Get plugin by name"""
        return self.plugins.get(name)
    
    def list_plugins(self) -> List[Dict]:
        """List all loaded plugins with metadata"""
        return [
            {
                "name": p.name,
                "version": p.version,
                "description": p.description,
                "author": p.author,
                "hooks": list(p._handlers.keys())
            }
            for p in self.plugins.values()
        ]