#!/bin/bash

# Script para ejecutar la demostración del sistema de control PID
# Requiere: Qt 6.9, CMake 3.16+, build compilado

set -e

cd "$(dirname "$0")"

echo "╔═══════════════════════════════════════════════════╗"
echo "║  DEMO: Sistema de Control PID con Qt6             ║"
echo "╚═══════════════════════════════════════════════════╝"
echo ""

# Verificar que los ejecutables existen
if [ ! -f "bin/control_simulator" ] || [ ! -f "bin/gui_app" ]; then
    echo "❌ Error: Ejecutables no encontrados. Ejecuta primero: bash build.sh"
    exit 1
fi

echo "📌 Este script ejecutará:"
echo "   1. Simulador de Control PID (proceso generador de datos)"
echo "   2. Interfaz Gráfica (receptor de datos y control)"
echo ""
echo "🔗 Comunicación: POSIX Message Queues"
echo "   - /mq_data_to_gui       (datos del simulador hacia GUI)"
echo "   - /mq_params_to_proc    (parámetros de GUI hacia simulador)"
echo ""

# Limpiar colas antiguas si existen
echo "🧹 Limpiando colas de mensajes antiguas..."
rm -f /dev/mqueue/mq_data_to_gui /dev/mqueue/mq_params_to_proc 2>/dev/null || true

# Dar un delay pequeño
sleep 0.5

echo ""
echo "🚀 Iniciando simulador de control..."
./bin/control_simulator &
SIMULATOR_PID=$!
echo "   PID: $SIMULATOR_PID"

# Esperar a que el simulador se inicialice
sleep 2

echo ""
echo "🎨 Iniciando interfaz gráfica..."
./bin/gui_app &
GUI_PID=$!
echo "   PID: $GUI_PID"

echo ""
echo "✅ Sistema iniciado correctamente"
echo ""
echo "💡 En la GUI puedes:"
echo "   • Ver las gráficas actualizarse en tiempo real"
echo "   • Ajustar Kp, Ki, Kd (parámetros PID)"
echo "   • Cambiar el tipo de señal (Escalón, Rampa, Senoidal)"
echo "   • Modificar el Setpoint"
echo "   • Enviar parámetros al simulador"
echo ""
echo "⏹️  Para detener todo, presiona Ctrl+C aquí o cierra la GUI"
echo ""

# Esperar a que ambos procesos terminen
wait $SIMULATOR_PID $GUI_PID 2>/dev/null || true

echo ""
echo "🛑 Demostración finalizada"
echo "🧹 Limpiando colas de mensajes..."
rm -f /dev/mqueue/mq_data_to_gui /dev/mqueue/mq_params_to_proc 2>/dev/null || true

exit 0
