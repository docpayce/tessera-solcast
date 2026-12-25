"""Local Solcast forecast for the Tessera display."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import smart_display
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]
ns = cg.esphome_ns.namespace("solcast_24h")
Solcast24h = ns.class_("Solcast24h", cg.Component)
CONFIG_SCHEMA = cv.Schema({cv.GenerateID(): cv.declare_id(Solcast24h)}).extend(
    cv.COMPONENT_SCHEMA
)


async def to_code(config):
    component = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(component, config)
    await smart_display.register_plugin(component, __file__)
