"""ESPHome component for the DFRobot DFR1184 0-10V 2-channel ADC module in I2C mode.

The module is NOT a bare ADS1115 on the I2C bus: it has its own register map
(see DFRobot_ADS1115_0_10V.cpp), so ESPHome's built-in `ads1115` component cannot read it.
"""

import esphome.codegen as cg
from esphome.components import i2c, sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_ID,
    DEVICE_CLASS_VOLTAGE,
    STATE_CLASS_MEASUREMENT,
    UNIT_VOLT,
)

CODEOWNERS = []
DEPENDENCIES = ["i2c"]
AUTO_LOAD = ["sensor"]
MULTI_CONF = True

dfr1184_ns = cg.esphome_ns.namespace("dfr1184")
DFR1184Component = dfr1184_ns.class_(
    "DFR1184Component", cg.PollingComponent, i2c.I2CDevice
)

CONF_CHANNEL_1 = "channel_1"
CONF_CHANNEL_2 = "channel_2"

_CHANNEL_SCHEMA = sensor.sensor_schema(
    unit_of_measurement=UNIT_VOLT,
    accuracy_decimals=3,
    device_class=DEVICE_CLASS_VOLTAGE,
    state_class=STATE_CLASS_MEASUREMENT,
)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(DFR1184Component),
            cv.Optional(CONF_CHANNEL_1): _CHANNEL_SCHEMA,
            cv.Optional(CONF_CHANNEL_2): _CHANNEL_SCHEMA,
        }
    )
    .extend(cv.polling_component_schema("10s"))
    .extend(i2c.i2c_device_schema(0x48))
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await i2c.register_i2c_device(var, config)

    if CONF_CHANNEL_1 in config:
        sens = await sensor.new_sensor(config[CONF_CHANNEL_1])
        cg.add(var.set_channel_1_sensor(sens))
    if CONF_CHANNEL_2 in config:
        sens = await sensor.new_sensor(config[CONF_CHANNEL_2])
        cg.add(var.set_channel_2_sensor(sens))
