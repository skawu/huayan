"""
Device status data models for MES integration.

Defines the schema for device/equipment status reports pushed from
Huayan runtime to MES.
"""

from __future__ import annotations

from datetime import datetime
from enum import Enum
from typing import Any

from pydantic import BaseModel, Field


class DeviceOperationalStatus(str, Enum):
    """Device operational status codes aligned with ISA-95 Equipment model."""

    ONLINE = "online"
    OFFLINE = "offline"
    ALARM = "alarm"
    MAINTENANCE = "maintenance"


class DeviceStatusReport(BaseModel):
    """Device status report sent from Huayan to MES.

    References:
        ISA-95 Part 2: Equipment model — EquipmentClass / EquipmentProperty.
    """

    device_id: str = Field(..., description="Unique device or equipment identifier")
    device_name: str | None = Field(default=None, description="Human-readable device name")
    status: DeviceOperationalStatus = Field(..., description="Current operational status")
    timestamp: str = Field(
        default_factory=lambda: datetime.now().isoformat(),
        description="ISO 8601 status timestamp",
    )
    tags: dict[str, Any] = Field(
        default_factory=dict,
        description="Additional tag values mapped via TagMapper",
    )
    location: str | None = Field(default=None, description="Physical location or area")
    uptime_seconds: int | None = Field(default=None, description="Uptime in seconds")

    class Config:
        use_enum_values = True


class DeviceStatusResponse(BaseModel):
    """Response after reporting device status."""

    success: bool
    device_id: str
    acknowledged: bool = False
