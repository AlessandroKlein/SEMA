"""
Configuration system for SEMA Central Server plugins.

Provides config_field for type-safe configuration and ConfigSchema
for JSON Schema validation.
"""

from dataclasses import dataclass, field
from typing import Any, Dict, List, Optional, Type, get_type_hints, get_origin, get_args
import json


@dataclass
class ConfigField:
    """Represents a configuration field with metadata"""
    name: str
    type_hint: Type
    default: Any
    description: str
    required: bool = False
    enum: Optional[List[Any]] = None
    minimum: Optional[float] = None
    maximum: Optional[float] = None
    pattern: Optional[str] = None


def config_field(
    default: Any = None,
    description: str = "",
    required: bool = False,
    enum: Optional[List[Any]] = None,
    minimum: Optional[float] = None,
    maximum: Optional[float] = None,
    pattern: Optional[str] = None
) -> Any:
    """
    Create a configuration field with metadata.
    
    Usage:
        class MyPlugin(Plugin):
            threshold: float = config_field(default=100.0, description="Threshold value")
            channels: list = config_field(default=[], description="List of channels")
            mode: str = config_field(default="auto", enum=["auto", "manual", "off"])
    
    Args:
        default: Default value if not provided in config
        description: Human-readable description
        required: Whether this field is required (no default)
        enum: List of allowed values (for string/enum types)
        minimum: Minimum value (for numeric types)
        maximum: Maximum value (for numeric types)
        pattern: Regex pattern (for string types)
    
    Returns:
        Default value (the actual value used when attribute accessed)
    """
    # The actual metadata is stored on the class via __annotations__
    # This function just returns the default value for the class attribute
    return default


class ConfigSchema:
    """
    Validates and processes plugin configuration against JSON Schema.
    """
    
    def __init__(self, schema: Dict):
        """
        Initialize with JSON Schema (Draft 7).
        
        Args:
            schema: JSON Schema dictionary
        """
        self.schema = schema
        self._validate_schema()
    
    def _validate_schema(self):
        """Basic schema validation"""
        if not isinstance(self.schema, dict):
            raise ValueError("Schema must be a dictionary")
        
        if self.schema.get("type") != "object":
            raise ValueError("Root schema must be type 'object'")
    
    def validate(self, config: Dict) -> List[str]:
        """
        Validate configuration against schema.
        
        Returns:
            List of error messages (empty if valid)
        """
        errors = []
        self._validate_object(config, self.schema, "", errors)
        return errors
    
    def _validate_object(self, value: Any, schema: Dict, path: str, errors: List[str]):
        """Validate object against schema"""
        if schema.get("type") == "object":
            if not isinstance(value, dict):
                errors.append(f"{path}: expected object, got {type(value).__name__}")
                return
            
            # Check required fields
            required = schema.get("required", [])
            for req in required:
                if req not in value:
                    errors.append(f"{path}.{req}: required field missing")
            
            # Validate properties
            properties = schema.get("properties", {})
            for key, val in value.items():
                if key in properties:
                    self._validate_value(val, properties[key], f"{path}.{key}", errors)
                # Allow additional properties unless explicitly forbidden
                elif not schema.get("additionalProperties", True):
                    errors.append(f"{path}.{key}: additional property not allowed")
            
            # Check missing required
            for req in required:
                if req not in value:
                    errors.append(f"{path}.{req}: required")
    
    def _validate_value(self, value: Any, schema: Dict, path: str, errors: List[str]):
        """Validate a single value against schema"""
        expected_type = schema.get("type")
        
        if expected_type == "string":
            if not isinstance(value, str):
                errors.append(f"{path}: expected string, got {type(value).__name__}")
            else:
                # Check enum
                enum = schema.get("enum")
                if enum and value not in enum:
                    errors.append(f"{path}: value '{value}' not in allowed enum {enum}")
                # Check pattern
                pattern = schema.get("pattern")
                if pattern:
                    import re
                    if not re.match(pattern, value):
                        errors.append(f"{path}: value '{value}' does not match pattern '{pattern}'")
                # Check min/max length
                min_len = schema.get("minLength")
                if min_len is not None and len(value) < min_len:
                    errors.append(f"{path}: string too short (min {min_len})")
                max_len = schema.get("maxLength")
                if max_len is not None and len(value) > max_len:
                    errors.append(f"{path}: string too long (max {max_len})")
        
        elif expected_type == "number":
            if not isinstance(value, (int, float)):
                errors.append(f"{path}: expected number, got {type(value).__name__}")
            else:
                minimum = schema.get("minimum")
                if minimum is not None and value < minimum:
                    errors.append(f"{path}: value {value} below minimum {minimum}")
                maximum = schema.get("maximum")
                if maximum is not None and value > maximum:
                    errors.append(f"{path}: value {value} above maximum {maximum}")
        
        elif expected_type == "integer":
            if not isinstance(value, int) or isinstance(value, bool):
                errors.append(f"{path}: expected integer, got {type(value).__name__}")
            else:
                minimum = schema.get("minimum")
                if minimum is not None and value < minimum:
                    errors.append(f"{path}: value {value} below minimum {minimum}")
                maximum = schema.get("maximum")
                if maximum is not None and value > maximum:
                    errors.append(f"{path}: value {value} above maximum {maximum}")
        
        elif expected_type == "boolean":
            if not isinstance(value, bool):
                errors.append(f"{path}: expected boolean, got {type(value).__name__}")
        
        elif expected_type == "array":
            if not isinstance(value, list):
                errors.append(f"{path}: expected array, got {type(value).__name__}")
            else:
                min_items = schema.get("minItems")
                if min_items is not None and len(value) < min_items:
                    errors.append(f"{path}: array too short (min {min_items})")
                max_items = schema.get("maxItems")
                if max_items is not None and len(value) > max_items:
                    errors.append(f"{path}: array too long (max {max_items})")
                
                # Validate items
                items_schema = schema.get("items")
                if items_schema:
                    for i, item in enumerate(value):
                        self._validate_value(item, items_schema, f"{path}[{i}]", [])
        
        elif expected_type == "object":
            self._validate_object(value, schema, path, errors)
        
        # Check enum for any type
        enum = schema.get("enum")
        if enum and value not in enum:
            errors.append(f"{path}: value '{value}' not in allowed enum {enum}")
    
    def get_defaults(self) -> Dict:
        """Extract default values from schema"""
        defaults = {}
        properties = self.schema.get("properties", {})
        for key, prop in properties.items():
            if "default" in prop:
                defaults[key] = prop["default"]
        return defaults
    
    def apply_defaults(self, config: Dict) -> Dict:
        """Apply schema defaults to config"""
        result = config.copy()
        defaults = self.get_defaults()
        for key, default in defaults.items():
            if key not in result:
                result[key] = default
        return result


def validate_config(config: Dict, schema: Dict) -> List[str]:
    """
    Convenience function to validate config against schema.
    
    Returns:
        List of error messages (empty if valid)
    """
    validator = ConfigSchema(schema)
    return validator.validate(config)


def get_config_defaults(schema: Dict) -> Dict:
    """Extract default values from schema"""
    validator = ConfigSchema(schema)
    return validator.get_defaults()


def apply_config_defaults(config: Dict, schema: Dict) -> Dict:
    """Apply schema defaults to config"""
    validator = ConfigSchema(schema)
    return validator.apply_defaults(config)