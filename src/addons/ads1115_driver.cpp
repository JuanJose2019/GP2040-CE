#include "addons/ads1115_driver.h"
#include "storagemanager.h"
#include "helper.h"
#include "config.pb.h"

bool I2CAnalog1115Input::available() {
	const AnalogADS1115Options& options = Storage::getInstance().getAddonOptions().analogADS1115Options;
	if (options.enabled) {
		ADS1115Device* tempDevice = new ADS1115Device();
		PeripheralI2CScanResult result = PeripheralManager::getInstance().scanForI2CDevice(tempDevice->getDeviceAddresses());
		delete tempDevice;
		if (result.address > -1){
			i2c_block = result.block;
			i2c_address = result.address;
			return true;
		}
	}
	return false;
}

void I2CAnalog1115Input::setup() {
	ads = new ADS1115Device(PeripheralManager::getInstance().getI2C(i2c_block), i2c_address);

	memset(raw_channels, 0, sizeof(raw_channels));
	channelHop = 0;
	nextTimer = getMillis();

	// Init our ADS1115 library
	ads->init();
	ads->setGain(ADS_GAIN_ONE);
	ads->setDataRate(RATE_ADS1115_860SPS);

	ads->startADCReading(ADS1115_REG_CONFIG_MUX_SINGLE_0, false);
}

void I2CAnalog1115Input::process() {
	if (nextTimer < getMillis()) {
			if (ads->conversionComplete()) {
					// Guardamos el voltaje directamente en su número de canal (0, 1, 2 o 3)
					raw_channels[channelHop] = ads->computeVolts(ads->getLastConversionResults()) / 3.3f;

					// Avanzamos al siguiente
					channelHop = (channelHop + 1) % 4;

					// Le pedimos al chip que lea el siguiente
					// (Asumiendo que MUX_0 es 0x4000, MUX_1 es 0x5000, etc. Revisa los nombres en ADS1115.h)
					if (channelHop == 0) ads->startADCReading(ADS1115_REG_CONFIG_MUX_SINGLE_0, false);
					if (channelHop == 1) ads->startADCReading(ADS1115_REG_CONFIG_MUX_SINGLE_1, false);
					if (channelHop == 2) ads->startADCReading(ADS1115_REG_CONFIG_MUX_SINGLE_2, false);
					if (channelHop == 3) ads->startADCReading(ADS1115_REG_CONFIG_MUX_SINGLE_3, false);

					nextTimer = getMillis() + 1;
			}
	}
// Leemos tu nueva configuración dinámica de config.proto
	const AnalogADS1115Options& options = Storage::getInstance().getAddonOptions().analogADS1115Options;

	// Asignamos según lo que el usuario decida (por ahora usará tus default 0, 1, 2, 3)
	Gamepad * gamepad = Storage::getInstance().GetGamepad();
	gamepad->state.lx = (uint16_t)(65535.f * raw_channels[options.channelLeftX]);
	gamepad->state.ly = (uint16_t)(65535.f * raw_channels[options.channelLeftY]);
	gamepad->state.rx = (uint16_t)(65535.f * raw_channels[options.channelRightX]);
	gamepad->state.ry = (uint16_t)(65535.f * raw_channels[options.channelRightY]);
}

