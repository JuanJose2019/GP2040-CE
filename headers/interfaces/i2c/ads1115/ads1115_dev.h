#ifndef _ADS1115DEVICE_H_
#define _ADS1115DEVICE_H_

#include <vector>
#include "i2cdevicebase.h"
#include "interfaces/i2c/ads1115/ADS1115.h"

// Esta clase une "Tu Driver" + "La Base de GP2040"
class ADS1115Device : public ADS1115, public I2CDeviceBase {
    public:
        // Constructor vacío necesario para crear objetos temporales
        ADS1115Device() : ADS1115(nullptr, 0) {}

        // Constructor real que pasa los datos a tu driver
        ADS1115Device(PeripheralI2C *i2cController, uint8_t addr) : ADS1115(i2cController, addr) {}

        // Aquí definimos las direcciones posibles del chip para el escaneo automático
        std::vector<uint8_t> getDeviceAddresses() const override {
            return {0x48, 0x49, 0x4A, 0x4B}; 
        }
};

#endif