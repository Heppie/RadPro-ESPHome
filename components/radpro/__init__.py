"""Client for the Rad Pro USB protocol.

https://github.com/Gissio/radpro/blob/main/docs/comm.md
"""

import esphome.codegen as cg
from esphome.components import uart
import esphome.config_validation as cv
from esphome.const import CONF_ID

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
    }
).extend(cv.polling_component_schema("10s"))

RADPRO_CHILD_SCHEMA = cv.Schema({cv.GenerateID(CONF_RADPRO_ID): cv.use_id(RadPro)})


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    for uart_id in config[CONF_UARTS]:
        cg.add(var.add_uart(await cg.get_variable(uart_id)))
