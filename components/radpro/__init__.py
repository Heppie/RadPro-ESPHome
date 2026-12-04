"""Client for the Rad Pro USB protocol.

https://github.com/Gissio/radpro/blob/main/docs/comm.md
"""

import esphome.codegen as cg
from esphome.components import time, uart
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_TIME_ID

AUTO_LOAD = ["uart"]
MULTI_CONF = True

CONF_RADPRO_ID = "radpro_id"
CONF_UARTS = "uarts"

radpro_ns = cg.esphome_ns.namespace("radpro")
RadPro = radpro_ns.class_("RadPro", cg.PollingComponent)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(RadPro),
        # One entry per supported USB-serial chip; whichever is connected is used
        cv.Required(CONF_UARTS): cv.All(
            cv.ensure_list(cv.use_id(uart.UARTComponent)), cv.Length(min=1)
        ),
        # Needed to check and set the counter's clock
        cv.Optional(CONF_TIME_ID): cv.use_id(time.RealTimeClock),
    }
).extend(cv.polling_component_schema("10s"))

RADPRO_CHILD_SCHEMA = cv.Schema({cv.GenerateID(CONF_RADPRO_ID): cv.use_id(RadPro)})


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    for uart_id in config[CONF_UARTS]:
        cg.add(var.add_uart(await cg.get_variable(uart_id)))
    if CONF_TIME_ID in config:
        cg.add(var.set_time(await cg.get_variable(config[CONF_TIME_ID])))
        cg.add_define("USE_RADPRO_TIME")
