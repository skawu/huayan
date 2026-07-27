"""
Quality inspection result data models for MES integration.

Defines the schema for quality inspection results exchanged between
MES and Huayan, referencing minimal ISA-95 quality fields.
"""

from __future__ import annotations

from datetime import datetime
from enum import Enum
from typing import Any

from pydantic import BaseModel, Field


class QualityResult(str, Enum):
    """Quality inspection outcome."""

    PASS = "pass"
    FAIL = "fail"
    REWORK = "rework"


class QualityInspectionResult(BaseModel):
    """Quality inspection result received from MES.

    References:
        ISA-95 Part 2: Quality test result model.
    """

    result_id: str = Field(..., description="Unique inspection result identifier")
    order_id: str = Field(..., description="Associated production order ID")
    product_code: str = Field(..., description="Product or batch code inspected")
    inspection_type: str = Field(
        ...,
        description="Type of inspection (dimension, weight, visual, electrical, ...)",
    )
    result: QualityResult = Field(..., description="Inspection outcome")
    measured_value: float | None = Field(default=None, description="Measured numeric value")
    tolerance_min: float | None = Field(default=None, description="Lower specification limit")
    tolerance_max: float | None = Field(default=None, description="Upper specification limit")
    inspected_by: str | None = Field(default=None, description="Inspector name or ID")
    inspected_at: str | None = Field(
        default=None,
        description="ISO 8601 inspection timestamp",
    )
    notes: str | None = Field(default=None, description="Additional notes or defect description")

    class Config:
        use_enum_values = True


class QualityResultAcknowledgment(BaseModel):
    """Acknowledgment sent to MES after receiving quality result."""

    result_id: str
    received_at: str
    success: bool = True
