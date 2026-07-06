#ifndef _ANALOG_PIPELINE_H_
#define _ANALOG_PIPELINE_H_

#include <stdint.h>
#include <algorithm>
#include <cmath>

// Esta clase es el "Motor Matemático" de tus joysticks.
// Cada joystick (ej. Izquierdo y Derecho) tendrá su propia instancia
// para recordar sus propios filtros, centros y zonas muertas de forma independiente.
// Estructura de configuración universal.
// Cualquier Addon analógico llenará esta estructura con las opciones de config.proto
// y se la pasará al motor matemático.
struct AnalogPipelineConfig {
    float manualCenterX;
    float manualCenterY;
    float minX;
    float maxX;
    float minY;
    float maxY;
    bool autoCalibrate;
    bool mapToSquare;
    float innerDeadzone;
    float outerDeadzone;
    float smoothingAlpha;
};

class AnalogPipeline {
public:
    AnalogPipeline();

    // Inicializa la configuración base
    void init(const AnalogPipelineConfig& config);

    // La cadena de montaje. Recibe el voltaje crudo (0.0 a 1.0)
    // y devuelve los valores listos de 16-bits para inyectar al Gamepad.
    void process(float rawX, float rawY, uint16_t& outX, uint16_t& outY);

private:
    // Variables de Estado (Para filtros y calibración)
    float centerX;
    float centerY;
    float emaPreviousX;
    float emaPreviousY;
    
    // Variables de Calibración Físicas
    float minX, maxX;
    float minY, maxY;
    
    // Opciones guardadas del usuario
    bool mapToSquare;
    bool autoCalibrate;
    float innerDeadzone;
    float outerDeadzone;
    float smoothingAlpha;

    // Variables de Auto-Calibración (Ventana de Ruido)
    bool isCalibrating;
    uint32_t calibrationStartTime;
    float calibMinX, calibMaxX;
    float calibMinY, calibMaxY;

    // Capa 0: Calibración Asimétrica
    float applyCalibration(float raw, float minVal, float centerVal, float maxVal);
    
    // Función que corre durante los primeros 500ms si autoCalibrate == true
    void processAutoCalibration(float rawX, float rawY);

    // Métodos internos de la Cadena de Montaje (Tus 8 Capas irán aquí)
    float applyLowPassFilter(float current, float& previous);
    // Capa 2 y 3: Zonas Muertas (Interna y Externa)
    void applyDeadzones(float& x, float& y, float innerDeadzone, float outerDeadzone);
    
    // Capa 4: Círculo a Cuadrado
    void applyCircleToSquare(float& x, float& y);
};

#endif // _ANALOG_PIPELINE_H_
