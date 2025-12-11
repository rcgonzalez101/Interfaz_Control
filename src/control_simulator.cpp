/*
 * @file control_simulator.cpp
 * 
 * @author Corsino (diseño del modelo PID y simulación)
 * @author GitHub Copilot (implementación)
 * 
 * @brief Proceso simulador: genera datos de control PID en tiempo real
 * 
 * Implementa:
 *  - Generadores de señal: escalón, rampa/triangular, senoidal
 *  - Controlador PID: componentes P, I, D discretizados
 *  - Modelo de planta: sistema de primer orden
 *  - IPC: comunica datos con GUI vía message queues
 *  - Recepción no-bloqueante: lee parámetros sin pausar simulación
 *  - Dinámica visible: setpoint=50 para mostrar respuesta del sistema
 * 
 * @usage ./bin/control_simulator
 * 
 * @note Contribuciones:
 *       - Corsino: Diseño de ecuaciones diferenciales de la planta
 *         y fórmulas discretas del PID
 *       - GitHub Copilot: Implementación del simulador con actualización
 *         periódica, manejo de señales, y comunicación IPC
 *
 * Compilar: cmake --build build --target control_simulator
 */

#include "comm.h"
#include "config.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <unistd.h>
#include <signal.h>
#include <ctime>

// Manejo de señales para terminar limpiamente
volatile bool running = true;

void signal_handler(int sig) {
    (void)sig;
    std::cout << "\nTerminando proceso de control..." << std::endl;
    running = false;
}

// Genera una señal escalón
double generateStep(double setpoint) {
    return setpoint;
}

// Genera una señal senoidal
double generateSine(double t, double amplitude, double frequency) {
    return amplitude * std::sin(2.0 * M_PI * frequency * t);
}

// Genera una señal triangular/rampa
double generateTriangle(double t, double amplitude, double period) {
    double phase = std::fmod(t, period) / period;  // 0 a 1
    if (phase < 0.5) {
        return amplitude * (4.0 * phase - 1.0);
    } else {
        return amplitude * (3.0 - 4.0 * phase);
    }
}

int main() {
    std::cout << "╔════════════════════════════════════════╗" << std::endl;
    std::cout << "║  SIMULADOR DE CONTROL PID              ║" << std::endl;
    std::cout << "║  (Proceso Generador de Datos)          ║" << std::endl;
    std::cout << "╚════════════════════════════════════════╝" << std::endl;
    std::cout << std::endl;

    // Configurar manejo de señales
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    MQueueComm comm;

    // Inicializar colas como sender (enviador de datos) y receiver (receptor de parámetros)
    std::cout << "Inicializando comunicación..." << std::endl;
    if (!comm.initDataQueue(true)) {
        std::cerr << "Error: No se pudo abrir cola de datos" << std::endl;
        return 1;
    }
    std::cout << "  ✓ Cola de datos abierta" << std::endl;

    if (!comm.initParamsQueue(false)) {
        std::cerr << "Error: No se pudo abrir cola de parámetros" << std::endl;
        return 1;
    }
    std::cout << "  ✓ Cola de parámetros abierta" << std::endl;

    // Parámetros PID actuales (valores iniciales)
    double Kp = KP_DEFAULT;
    double Ki = KI_DEFAULT;
    double Kd = KD_DEFAULT;
    double setpoint = 5.0;  // Setpoint inicial para demostración (no usar 0)
    uint8_t signal_type = 0;  // 0=Escalón, 1=Rampa, 2=Senoidal

    // Variables de control
    double tiempo = 0.0;
    const double dt = 0.1;  // Período de muestreo (100ms)
    double error_anterior = 0.0;
    double integral_error = 0.0;

    // Variables de simulación
    double salida = 0.0;
    // int contador_rampa = 0;

    std::cout << std::endl;
    std::cout << "Parámetros iniciales:" << std::endl;
    std::cout << "  Kp: " << Kp << ", Ki: " << Ki << ", Kd: " << Kd << std::endl;
    std::cout << "  Setpoint: " << setpoint << std::endl;
    std::cout << std::endl;
    std::cout << "Estado: Ejecutando... (Ctrl+C para salir)" << std::endl;
    std::cout << "─────────────────────────────────────────" << std::endl;

    // Loop principal
    int iteraciones = 0;
    while (running) {
        // Verificar si hay nuevos parámetros (sin bloquear)
        ParamsMessage params_msg;
        if (comm.receiveParams(params_msg)) {
            Kp = params_msg.Kp;
            Ki = params_msg.Ki;
            Kd = params_msg.Kd;
            setpoint = params_msg.setpoint;
            signal_type = params_msg.signal_type;
            
            std::cout << "📥 Parámetros actualizados:" << std::endl;
            std::cout << "   Kp=" << Kp << " Ki=" << Ki << " Kd=" << Kd 
                      << " SP=" << setpoint;
            
            switch (signal_type) {
                case 0:
                    std::cout << " [Escalón]" << std::endl;
                    break;
                case 1:
                    std::cout << " [Rampa]" << std::endl;
                    break;
                case 2:
                    std::cout << " [Senoidal]" << std::endl;
                    break;
            }
        }

        // Generar referencia según tipo de señal
        double referencia = 0.0;
        switch (signal_type) {
            case 0:  // Escalón
                referencia = generateStep(setpoint);
                break;
            case 1:  // Rampa/Triangular
                referencia = generateTriangle(tiempo, setpoint, 10.0);
                break;
            case 2:  // Senoidal
                referencia = generateSine(tiempo, setpoint, 0.1);
                break;
        }

        // Calcular error
        double error = referencia - salida;

        // Control PID simplificado
        double accion_control = Kp * error;  // Parte proporcional

        // Integral (aproximación rectangular)
        integral_error += error * dt;
        accion_control += Ki * integral_error;  // Agregar término integral

        // Derivada
        double derivada_error = (error - error_anterior) / dt;
        accion_control += Kd * derivada_error;  // Agregar término derivativo

        error_anterior = error;

        // Simular sistema de primer orden (ganancia 1, tau = 1 segundo)
        // dy/dt = -y + u
        double dydt = -salida + accion_control;
        salida += dydt * dt;

        // Saturar salida
        if (salida > 100.0) salida = 100.0;
        if (salida < -100.0) salida = -100.0;

        // Preparar mensaje de datos
        DataMessage data_msg;
        data_msg.values[0] = referencia;      // Gráfica 1
        data_msg.values[1] = accion_control;  // Gráfica 2
        data_msg.values[2] = salida;          // Gráfica 3
        data_msg.values[3] = error;           // Gráfica 4 (debug)
        data_msg.values[4] = 0.0;             // Gráfica 5 (debug, sin usar)
        data_msg.values[5] = 0.0;             // Gráfica 6 (debug, sin usar)
        data_msg.timestamp = tiempo;
        data_msg.num_values = 3;  // Modo simple

        // Enviar datos
        if (!comm.sendData(data_msg)) {
            // No es crítico si falla (cola llena en modo no bloqueante)
        }

        // Mostrar progreso cada 10 iteraciones
        if (++iteraciones % 10 == 0) {
            std::cout << "\r";
            std::cout << "t=" << std::fixed << std::setprecision(1) << tiempo 
                      << "s | Ref=" << std::setw(6) << std::setprecision(1) << referencia 
                      << " | Salida=" << std::setw(6) << salida 
                      << " | Error=" << std::setw(6) << error;
            std::cout.flush();
        }

        // Esperar período de muestreo
        usleep((int)(dt * 1000000));
        tiempo += dt;

        // Límite de 10 horas de simulación (360000 segundos)
        if (tiempo > 360000.0) {
            running = false;
        }
    }

    std::cout << std::endl << std::endl;
    std::cout << "Limpiando recursos..." << std::endl;
    comm.closeQueues();
    cleanupQueues();

    std::cout << "✓ Proceso de control finalizado" << std::endl;
    return 0;
}
