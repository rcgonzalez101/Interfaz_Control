#ifndef MESSAGES_H
#define MESSAGES_H

#include <cstdint>

// =====================================================
// ESTRUCTURAS DE MENSAJES
// =====================================================

// Estructura de datos (visualización)
struct DataMessage {
    double values[6];       // Hasta 6 valores (máximo en modo debug)
    double timestamp;       // Marca temporal (segundos)
    uint8_t num_values;     // Número de valores válidos (3 o 6)
};

// Estructura de parámetros (control)
struct ParamsMessage {
    double Kp;
    double Ki;
    double Kd;
    double setpoint;
    uint8_t signal_type;    // 0=Escalón, 1=Rampa, 2=Senoidal
    uint32_t timestamp;     // Marca temporal del envío (milisegundos desde epoch)
};

#endif // MESSAGES_H
