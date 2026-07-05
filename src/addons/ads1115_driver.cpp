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
	const AnalogADS1115Options& options = Storage::getInstance().getAddonOptions().analogADS1115Options;

	ads = new ADS1115Device(PeripheralManager::getInstance().getI2C(i2c_block), i2c_address);

	memset(&current_raw_x, 0, sizeof(current_raw_x));
	memset(&current_raw_y, 0, sizeof(current_raw_y));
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
			int16_t readValue = ads->getLastConversionResults();
			float result = ads->computeVolts(readValue) / 3.3f;
			if (channelHop == 0) {
				current_raw_x[0] = result;
				ads->startADCReading(ADS1115_REG_CONFIG_MUX_SINGLE_1, false);
			} else if (channelHop == 1) {
				current_raw_y[0] = result;
				ads->startADCReading(ADS1115_REG_CONFIG_MUX_SINGLE_2, false);
			} else if (channelHop == 2) {
				current_raw_x[1] = result;
				ads->startADCReading(ADS1115_REG_CONFIG_MUX_SINGLE_3, false);
			} else if (channelHop == 3) {
				current_raw_y[1] = result;
				ads->startADCReading(ADS1115_REG_CONFIG_MUX_SINGLE_0, false);
			}
			channelHop = (channelHop + 1) % 4; // Loop 0-3
			nextTimer = getMillis() + 1; // interval for read (we can't be too fast)
		}
	}

	Gamepad * gamepad = Storage::getInstance().GetGamepad();
	gamepad->state.lx = (uint16_t)(65535.f * current_raw_x[0]);
	gamepad->state.ly = (uint16_t)(65535.f * current_raw_y[0]);
	gamepad->state.rx = (uint16_t)(65535.f * current_raw_x[1]);
	gamepad->state.ry = (uint16_t)(65535.f * current_raw_y[1]);
}
