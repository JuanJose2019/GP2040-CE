#ifndef _I2CAnalog_H
#define _I2CAnalog_H

#include "gpaddon.h"

#include "GamepadEnums.h"
#include "peripheralmanager.h"
#include "interfaces/i2c/ads1115/ads1115_dev.h"


#ifndef I2C_ANALOG1115_ENABLED
#define I2C_ANALOG1115_ENABLED 1
#endif

// Analog Module Name
#define I2CAnalog1115Name "I2CAnalog1115"

class I2CAnalog1115Input : public GPAddon {
public:
    virtual bool available();
    virtual void setup();       // Analog Setup
    virtual void preprocess() {}
    virtual void process();     // Analog Process
    virtual void postprocess(bool sent) {}
    virtual void reinit() {}
    virtual std::string name() { return I2CAnalog1115Name; }
private:
    ADS1115Device * ads;
    float current_raw_x[2];
		float current_raw_y[2];

		int channelHop;
		uint32_t nextTimer;
		uint8_t i2c_block;
		uint8_t i2c_address;
};

#endif  // _I2CAnalog1115_H_
