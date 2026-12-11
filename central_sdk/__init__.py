"""
Central Server SDK for SEMA Plugin System

Provides base classes and utilities for developing plugins
for the SEMA Central Server (Webs project).

Version: 1.0.0
"""

import asyncio
import logging
from abc import ABC, abstractmethod
from dataclasses import dataclass, field
from functools import wraps
from typing import Any, Callable, Dict, List, Optional, Set, Type, get_type_hints
import inspect

# Re-export key components
from .plugin import Plugin
from .events import EventBus, event_handler
from .config import config_field, ConfigSchema
from .exceptions import PluginError, ConfigurationError, EventError

__all__ = [
    'Plugin',
    'EventBus',
    'event_handler',
    'config_field',
    'ConfigSchema',
    'PluginError',
    'ConfigurationError',
    'EventError',
]

__version__ = '1.0.0'