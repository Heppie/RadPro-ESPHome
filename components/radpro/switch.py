import esphome.codegen as cg
from esphome.components import switch
import esphome.config_validation as cv
from esphome.const import ENTITY_CATEGORY_CONFIG

from . import CONF_RADPRO_ID, RADPRO_CHILD_SCHEMA, radpro_ns

CONF_AUTO_CLOCK_SYNC = "auto_clock_sync"

AutoClockSyncSwitch = radpro_ns.class_(
    "AutoClockSyncSwitch", switch.Switch, cg.Component
)

CONFIG_SCHEMA = RADPRO_CHILD_SCHEMA.extend(
    {
        cv.Optional(CONF_AUTO_CLOCK_SYNC): switch.switch_schema(
            AutoClockSyncSwitch,
            default_restore_mode="RESTORE_DEFAULT_ON",
            entity_category=ENTITY_CATEGORY_CONFIG,
            icon="mdi:clock-check-outline",
        ).extend(cv.COMPONENT_SCHEMA),
    }
)


async def to_code(config):
    if conf := config.get(CONF_AUTO_CLOCK_SYNC):
        var = await switch.new_switch(conf)
        await cg.register_component(var, conf)
        await cg.register_parented(var, config[CONF_RADPRO_ID])
