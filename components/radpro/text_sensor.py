import esphome.codegen as cg
from esphome.components import text_sensor
import esphome.config_validation as cv
from esphome.const import ENTITY_CATEGORY_DIAGNOSTIC

from . import CONF_RADPRO_ID, RADPRO_CHILD_SCHEMA

TEXT_SENSORS = ("hardware", "firmware", "device_id", "tube_type")

CONFIG_SCHEMA = RADPRO_CHILD_SCHEMA.extend(
    {
        cv.Optional(key): text_sensor.text_sensor_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC
        )
        for key in TEXT_SENSORS
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_RADPRO_ID])
    for key in TEXT_SENSORS:
        if key in config:
            var = await text_sensor.new_text_sensor(config[key])
            cg.add(getattr(parent, f"set_{key}_text_sensor")(var))
