import esphome.codegen as cg
from esphome.components import sensor
import esphome.config_validation as cv
from esphome.const import (
    DEVICE_CLASS_DURATION,
    DEVICE_CLASS_VOLTAGE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_SECOND,
    UNIT_VOLT,
)

from . import CONF_RADPRO_ID, RADPRO_CHILD_SCHEMA

SENSORS = {
    "count_rate": sensor.sensor_schema(
        unit_of_measurement="CPM",
        accuracy_decimals=1,
        state_class=STATE_CLASS_MEASUREMENT,
        icon="mdi:radioactive",
    ),
    "dose_rate": sensor.sensor_schema(
        unit_of_measurement="µSv/h",
        accuracy_decimals=3,
        state_class=STATE_CLASS_MEASUREMENT,
        icon="mdi:radioactive",
    ),
    "pulse_count": sensor.sensor_schema(
        unit_of_measurement="counts",
        accuracy_decimals=0,
        state_class=STATE_CLASS_TOTAL_INCREASING,
        icon="mdi:counter",
    ),
    "battery_voltage": sensor.sensor_schema(
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=3,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    "tube_lifetime": sensor.sensor_schema(
        unit_of_measurement=UNIT_SECOND,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_DURATION,
        state_class=STATE_CLASS_TOTAL_INCREASING,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    # Counter clock minus ESPHome clock; needs time_id on the radpro component
    "clock_drift": sensor.sensor_schema(
        unit_of_measurement=UNIT_SECOND,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_DURATION,
        state_class=STATE_CLASS_MEASUREMENT,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    "tube_sensitivity": sensor.sensor_schema(
        unit_of_measurement="CPM/µSv/h",
        accuracy_decimals=1,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
}

CONFIG_SCHEMA = RADPRO_CHILD_SCHEMA.extend(
    {cv.Optional(key): schema for key, schema in SENSORS.items()}
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_RADPRO_ID])
    for key in SENSORS:
        if key in config:
            var = await sensor.new_sensor(config[key])
            cg.add(getattr(parent, f"set_{key}_sensor")(var))
