#include "gamepad/AnalogPipeline.h"
#include "gamepad.h"

AnalogPipeline::AnalogPipeline() {
    // El inicializador vacío ahora solo setea defaults seguros
    // Se espera que el addon llame a init(config) posteriormente.
    centerX = 0.5f; centerY = 0.5f;
    minX = 0.0f; maxX = 1.0f;
    minY = 0.0f; maxY = 1.0f;
    emaPreviousX = 0.5f; emaPreviousY = 0.5f;
    mapToSquare = false;
    autoCalibrate = true;
    innerDeadzone = 0.05f;
    outerDeadzone = 0.45f;
    smoothingAlpha = 0.1f;
    isCalibrating = false;
}

void AnalogPipeline::init(const AnalogPipelineConfig& config) {
    // Cargamos la configuración del usuario
    centerX = config.manualCenterX;
    centerY = config.manualCenterY;
    minX = config.minX;
    maxX = config.maxX;
    minY = config.minY;
    maxY = config.maxY;

    mapToSquare = config.mapToSquare;
    autoCalibrate = config.autoCalibrate;
    innerDeadzone = config.innerDeadzone;
    outerDeadzone = config.outerDeadzone;
    smoothingAlpha = config.smoothingAlpha;

    // Estado inicial de filtros
    emaPreviousX = centerX;
    emaPreviousY = centerY;

    // Preparar estado de auto-calibración inicial
    if (autoCalibrate) {
        isCalibrating = true;
        calibrationStartTime = getMillis();
        // Inicializamos con valores extremos para que se ajusten rápido a la primera lectura
        calibMinX = 2.0f; calibMaxX = -1.0f;
        calibMinY = 2.0f; calibMaxY = -1.0f;
    } else {
        isCalibrating = false;
    }
}

void AnalogPipeline::processAutoCalibration(float rawX, float rawY) {
    if (!isCalibrating) return;

    // 1. Guardamos los picos de voltaje (Ventana de ruido)
    calibMinX = std::min(calibMinX, rawX);
    calibMaxX = std::max(calibMaxX, rawX);
    calibMinY = std::min(calibMinY, rawY);
    calibMaxY = std::max(calibMaxY, rawY);

    // 2. Comprobamos si ya pasaron los 500ms
    if (getMillis() - calibrationStartTime >= 500) {
        // Tolerancia de ruido: 2% (0.02f) de fluctuación máxima permitida
        float tolerance = 0.02f;

        // Si el usuario no tocó el stick, el ruido será mínimo
        if ((calibMaxX - calibMinX) < tolerance && (calibMaxY - calibMinY) < tolerance) {
            // ¡Calibración Exitosa! El centro exacto es el promedio del ruido.
            centerX = (calibMaxX + calibMinX) / 2.0f;
            centerY = (calibMaxY + calibMinY) / 2.0f;
        }
        // Si la diferencia es mayor a 0.02, alguien estaba moviendo el stick.
        // En ese caso abortamos y nos quedamos con el centerX de 0.5f por seguridad.

        isCalibrating = false; // Terminamos, ya no se vuelve a ejecutar.
    }
}

float AnalogPipeline::applyCalibration(float raw, float minVal, float centerVal, float maxVal) {
    if (raw >= centerVal) {
        float range = maxVal - centerVal;
        if (range <= 0.0f) return 1.0f;
        return 0.5f + (0.5f * std::clamp((raw - centerVal) / range, 0.0f, 1.0f));
    } else {
        float range = centerVal - minVal;
        if (range <= 0.0f) return 0.0f;
        return 0.5f - (0.5f * std::clamp((centerVal - raw) / range, 0.0f, 1.0f));
    }
}

float AnalogPipeline::applyLowPassFilter(float current, float& previous) {
    float filtered = (smoothingAlpha * current) + ((1.0f - smoothingAlpha) * previous);
    previous = filtered;
    return filtered;
}

void AnalogPipeline::applyDeadzones(float& x, float& y, float innerDeadzone, float outerDeadzone) {
    float magX = x - centerX;
    float magY = y - centerY;
    float magnitude = std::sqrt((magX * magX) + (magY * magY));

    if (magnitude < innerDeadzone) {
        x = centerX;
        y = centerY;
    }
    else {
        float clampedMag = std::min(magnitude, outerDeadzone);
        float scaling_factor = (clampedMag - innerDeadzone) / (outerDeadzone - innerDeadzone);
        x = ((magX / magnitude) * scaling_factor * 0.5f) + centerX;
        y = ((magY / magnitude) * scaling_factor * 0.5f) + centerY;
    }
}

void AnalogPipeline::applyCircleToSquare(float& x, float& y) {
    float u = (x - 0.5f) * 2.0f;
    float v = (y - 0.5f) * 2.0f;

    if (u == 0.0f && v == 0.0f) return;

    float u2 = u * u;
    float v2 = v * v;
    float radius = std::sqrt(u2 + v2);
    float max_comp = std::max(std::abs(u), std::abs(v));

    u = (u / radius) * max_comp;
    v = (v / radius) * max_comp;

    x = (u * 0.5f) + 0.5f;
    y = (v * 0.5f) + 0.5f;
}

void AnalogPipeline::process(float rawX, float rawY, uint16_t& outX, uint16_t& outY) {
    // Fase de Arranque: Calibración Automática del Centro
    processAutoCalibration(rawX, rawY);

    // Capa 0: Calibración Física (Límites y Centro reales del ADC)
    float calX = applyCalibration(rawX, minX, centerX, maxX);
    float calY = applyCalibration(rawY, minY, centerY, maxY);

    // Capa 1: Filtrado de Ruido (EMA)
    float filteredX = applyLowPassFilter(calX, emaPreviousX);
    float filteredY = applyLowPassFilter(calY, emaPreviousY);

    // Capa 2 y 3: Zonas Muertas
    applyDeadzones(filteredX, filteredY, innerDeadzone, outerDeadzone);

    // Capa 4: Transformación Geométrica Opcional
    if (mapToSquare) {
        applyCircleToSquare(filteredX, filteredY);
    }

    // Capa Final: Escalamiento a 16-bits (0 a 65535)
    outX = (uint16_t)(std::clamp(filteredX, 0.0f, 1.0f) * 65535.0f);
    outY = (uint16_t)(std::clamp(filteredY, 0.0f, 1.0f) * 65535.0f);
}
