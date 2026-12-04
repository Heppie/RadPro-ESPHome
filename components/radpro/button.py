import esphome.codegen as cg
from esphome.components import button
import esphome.config_validation as cv
from esphome.const import ENTITY_CATEGORY_CONFIG

from . import CONF_RADPRO_ID, RADPRO_CHILD_SCHEMA, radpro_ns

CONF_SYNC_CLOCK = "sync_clock"

SyncClockButton = radpro_ns.class_("SyncClockButton", button.Button)

CONFIG_SCHEMA = RADPRO_CHILD_SCHEMA.extend(
    {
        cv.Optional(CONF_SYNC_CLOCK): button.button_schema(
            SyncClockButton,
            entity_category=ENTITY_CATEGORY_CONFIG,
            icon="mdi:clock-sync",
        ),
    }
)


async def to_code(config):
    if conf := config.get(CONF_SYNC_CLOCK):
        var = await button.new_button(conf)
        await cg.register_parented(var, config[CONF_RADPRO_ID])
