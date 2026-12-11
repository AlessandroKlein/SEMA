"""
Custom exceptions for SEMA Central Server plugin system.
"""


class PluginError(Exception):
    """Base exception for plugin-related errors"""
    
    def __init__(self, message: str, plugin_name: str = ""):
        self.plugin_name = plugin_name
        if plugin_name:
            message = f"[{plugin_name}] {message}"
        super().__init__(message)


class ConfigurationError(PluginError):
    """Raised when plugin configuration is invalid"""
    
    def __init__(self, message: str, plugin_name: str = "", field: str = ""):
        self.field = field
        if field:
            message = f"{message} (field: {field})"
        super().__init__(message, plugin_name)


class EventError(PluginError):
    """Raised when event handling fails"""
    
    def __init__(self, message: str, plugin_name: str = "", event_name: str = ""):
        self.event_name = event_name
        if event_name:
            message = f"{message} (event: {event_name})"
        super().__init__(message, plugin_name)


class PluginLoadError(PluginError):
    """Raised when plugin fails to load"""
    
    def __init__(self, message: str, plugin_name: str = "", cause: Exception = None):
        self.cause = cause
        if cause:
            message = f"{message} (cause: {cause})"
        super().__init__(message, plugin_name)


class PluginNotFoundError(PluginError):
    """Raised when a plugin is not found"""
    
    def __init__(self, plugin_name: str):
        super().__init__(f"Plugin not found: {plugin_name}", plugin_name)


class PluginAlreadyLoadedError(PluginError):
    """Raised when trying to load an already loaded plugin"""
    
    def __init__(self, plugin_name: str):
        super().__init__(f"Plugin already loaded: {plugin_name}", plugin_name)


class HookRegistrationError(PluginError):
    """Raised when event hook registration fails"""
    
    def __init__(self, message: str, plugin_name: str = "", hook_name: str = ""):
        self.hook_name = hook_name
        if hook_name:
            message = f"{message} (hook: {hook_name})"
        super().__init__(message, plugin_name)