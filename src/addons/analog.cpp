#include "addons/analog.h"
#include "config.pb.h"
#include "enums.pb.h"
#include "hardware/adc.h"
#include "helper.h"
#include "storagemanager.h"
#include "drivermanager.h"

#include <math.h>

#define ADC_MAX ((1 << 12) - 1) // 4095
#define ADC_PIN_OFFSET 26
#define ANALOG_MAX 1.0f
#define ANALOG_CENTER 0.5f
#define ANALOG_MINIMUM 0.0f

bool AnalogInput::available() {
    return Storage::getInstance().getAddonOptions().analogOptions.enabled;
}

void AnalogInput::setup() {
    const AnalogOptions& analogOptions = Storage::getInstance().getAddonOptions().analogOptions;
    
    // Setup ADC Pair 0
    adc_pairs[0].x_pin = analogOptions.analogAdc1PinX;
    adc_pairs[0].y_pin = analogOptions.analogAdc1PinY;
    adc_pairs[0].analog_invert = analogOptions.analogAdc1Invert;
    adc_pairs[0].analog_dpad = analogOptions.analogAdc1Mode;
    
    AnalogPipelineConfig config0;
    config0.autoCalibrate = analogOptions.auto_calibrate;
    config0.mapToSquare = analogOptions.forced_circularity;
    config0.innerDeadzone = analogOptions.inner_deadzone / 100.0f;
    config0.outerDeadzone = analogOptions.outer_deadzone / 100.0f;
    config0.smoothingAlpha = analogOptions.analog_smoothing ? (analogOptions.smoothing_factor / 1000.0f) : 1.0f;
    config0.manualCenterX = 0.5f; config0.manualCenterY = 0.5f;
    config0.minX = 0.0f; config0.maxX = 1.0f;
    config0.minY = 0.0f; config0.maxY = 1.0f;
    adc_pairs[0].pipeline.init(config0);

    // Setup ADC Pair 1
    adc_pairs[1].x_pin = analogOptions.analogAdc2PinX;
    adc_pairs[1].y_pin = analogOptions.analogAdc2PinY;
    adc_pairs[1].analog_invert = analogOptions.analogAdc2Invert;
    adc_pairs[1].analog_dpad = analogOptions.analogAdc2Mode;
    
    AnalogPipelineConfig config1;
    config1.autoCalibrate = analogOptions.auto_calibrate2;
    config1.mapToSquare = analogOptions.forced_circularity2;
    config1.innerDeadzone = analogOptions.inner_deadzone2 / 100.0f;
    config1.outerDeadzone = analogOptions.outer_deadzone2 / 100.0f;
    config1.smoothingAlpha = analogOptions.analog_smoothing2 ? (analogOptions.smoothing_factor2 / 1000.0f) : 1.0f;
    config1.manualCenterX = 0.5f; config1.manualCenterY = 0.5f;
    config1.minX = 0.0f; config1.maxX = 1.0f;
    config1.minY = 0.0f; config1.maxY = 1.0f;
    adc_pairs[1].pipeline.init(config1);

    for (int i = 0; i < ADC_COUNT; i++) {
        adc_pairs[i].x_pin_adc = adc_pairs[i].x_pin - ADC_PIN_OFFSET;
        adc_pairs[i].y_pin_adc = adc_pairs[i].y_pin - ADC_PIN_OFFSET;
        
        if(isValidPin(adc_pairs[i].x_pin)) adc_gpio_init(adc_pairs[i].x_pin);
        if(isValidPin(adc_pairs[i].y_pin)) adc_gpio_init(adc_pairs[i].y_pin);
    }
}

void AnalogInput::process() {
    Gamepad * gamepad = Storage::getInstance().GetGamepad();

    for(int i = 0; i < ADC_COUNT; i++) {
        float rawX = 0.5f;
        float rawY = 0.5f;

        // Read X-Axis
        if (isValidPin(adc_pairs[i].x_pin)) {
            rawX = readPin(adc_pairs[i].x_pin_adc);
            if (adc_pairs[i].analog_invert == InvertMode::INVERT_X || 
                adc_pairs[i].analog_invert == InvertMode::INVERT_XY) {
                rawX = 1.0f - rawX;
            }
        }
        
        // Read Y-Axis
        if (isValidPin(adc_pairs[i].y_pin)) {
            rawY = readPin(adc_pairs[i].y_pin_adc);
            if (adc_pairs[i].analog_invert == InvertMode::INVERT_Y || 
                adc_pairs[i].analog_invert == InvertMode::INVERT_XY) {
                rawY = 1.0f - rawY;
            }
        }

        // Motor Matemático 
        uint16_t outX, outY;
        adc_pairs[i].pipeline.process(rawX, rawY, outX, outY);

        if (adc_pairs[i].analog_dpad == DpadMode::DPAD_MODE_LEFT_ANALOG) {
            gamepad->state.lx = outX;
            gamepad->state.ly = outY;
        } else if (adc_pairs[i].analog_dpad == DpadMode::DPAD_MODE_RIGHT_ANALOG) {
            gamepad->state.rx = outX;
            gamepad->state.ry = outY;
        }
    }
}

float AnalogInput::readPin(Pin_t pin_adc) {
    adc_select_input(pin_adc);
    uint16_t adc_value = adc_read();
    return ((float)adc_value) / ADC_MAX;
}