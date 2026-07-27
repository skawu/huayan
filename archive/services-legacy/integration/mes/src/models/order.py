"""
Production order data models — ISA-95 minimal field set for MES integration.

These models define the schema for production orders exchanged between
Huayan and an external MES (Manufacturing Execution System).
"""

from __future__ import annotations

from datetime import datetime
from enum import Enum
from typing import Any

from pydantic import BaseModel, Field


class OrderStatus(str, Enum):
    """ISA-95 production order status codes (subset)."""

    RELEASED = "released"
    IN_PROGRESS = "in_progress"
    COMPLETED = "completed"
    ABORTED = "aborted"
    HOLD = "hold"


class ProductionOrder(BaseModel):
    """Minimal ISA-95 production order.

    References:
        ISA-95 Part 2: Production Schedule / Production Performance model.
    """

    order_id: str = Field(..., description="Unique order identifier from MES")
    product_code: str = Field(..., description="Product or material identifier")
    quantity: float = Field(..., gt=0, description="Order quantity")
    unit: str = Field(default="pcs", description="Unit of measure (pcs, kg, L, ...)")
    status: OrderStatus = Field(default=OrderStatus.RELEASED, description="Order status")
    due_date: str | None = Field(default=None, description="ISO 8601 due timestamp")
    description: str | None = Field(default=None, description="Order description or notes")
    priority: int | None = Field(default=None, ge=1, le=5, description="Priority 1-5, 5=highest")
    work_center: str | None = Field(default=None, description="Target work center or line")
    customer: str | None = Field(default=None, description="Customer name or code")

    class Config:
        use_enum_values = True


class OrderAcknowledgment(BaseModel):
    """Acknowledgement sent back to MES after order receipt."""

    order_id: str
    received_at: str
    huayan_status: str = "received"
    success: bool = True
