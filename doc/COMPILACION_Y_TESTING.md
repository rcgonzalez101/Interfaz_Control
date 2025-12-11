# Compilación y Testing - Sistema de Control PID

## Autoría

**Diseño pedagógico**: Corsino  
**Implementación**: GitHub Copilot  
**Tema**: Guía de compilación con CMake y pruebas de sistema  
**Versión**: Diciembre 2024

---

## Estado actual: ✅ COMPILACIÓN EXITOSA

### Ejecutables generados

```bash
/home/corsino/Work/Interfaz_Control/build/bin/
├── control_simulator    (23 KB) - Simulador de control PID
├── gui_app             (116 KB) - Interfaz gráfica con Qt6
├── test_send           (18 KB) - Programa de prueba: envía mensajes
└── test_receive        (18 KB) - Programa de prueba: recibe mensajes
```

### Librerías y headers

```bash
/home/corsino/Work/Interfaz_Control/build/lib/
└── libcomm.a           - Librería de comunicación estática

/home/corsino/Work/Interfaz_Control/build/include/
├── comm.h
├── messages.h
├── config.h
└── comm_config.h
```

## Proceso de compilación

Se utilizó **CMake 3.16+** con **Qt6.9.3** para crear un proyecto modular y profesional:

```bash
cd /home/corsino/Work/Interfaz_Control
bash build.sh
```

### Configuración de CMake

- **CMakeLists.txt (raíz)**: Detecta Qt6, configura directorios de salida
- **src/CMakeLists.txt**: Define targets (libcomm, test_send, test_receive, control_simulator, gui_app)
- **Compilador**: GCC 13.3.0, C++11 estándar
- **Flags**: `-Wall -Wextra -O2`

## Componentes implementados

### 1. Librería de comunicación (libcomm.a)

**Archivos fuente:**
- `src/comm.h` - Interfaz con clase `MQueueComm`
- `src/comm.cpp` - Implementación (serialización, queues POSIX)
- `src/messages.h` - Estructuras de datos
- `src/config.h` - Configuración centralizada
- `src/comm_config.h` - Nombres y tamaños de colas

**Características:**
- Comunicación bidireccional con dos colas POSIX (/mq_data_to_gui, /mq_params_to_proc)
- Serialización manual de 57 bytes (DataMessage) y 37 bytes (ParamsMessage)
- Evita padding de structs para compatibilidad cross-compilación
- API no bloqueante para GUI responsiva
- Priority 10 para mensajes de parámetros

### 2. Simulador de control (control_simulator)

**Archivo fuente:** `src/control_simulator.cpp` (230 líneas)

**Funcionalidad:**
- Generación de señales: escalón, triangular, senoidal
- Controlador PID: Kp (proporcional) + Ki (integral) + Kd (derivativa)
- Simulación de planta de primer orden: `dy/dt = -y + u`
- Saturación de salida: [-100, 100]
- Recepción no-bloqueante de parámetros del GUI
- Envío periódico de datos (referencia, control, salida)
- Manejo de señales SIGINT/SIGTERM para cierre limpio
- Salida en terminal: tiempo, referencia, salida, error

**Parámetros por defecto (desde config.h):**
- Kp: 1.0, Ki: 0.5, Kd: 0.2
- Setpoint: 0.0
- Período de muestreo: 100ms

### 3. Interfaz gráfica (gui_app)

**Archivos fuente:**
- `src/main.cpp` - Punto de entrada Qt
- `src/mainwindow.h` - Definición de clase (82 líneas)
- `src/mainwindow.cpp` - Implementación (339 líneas)

**Componentes Qt6:**
- **Gráficas:** 3 o 6 `QChartView` con `QLineSeries` (configurable con `REPRESENTACION_SIMPLE`)
- **Controles:**
  - 4 `QDoubleSpinBox`: Kp, Ki, Kd, Setpoint
  - 1 `QComboBox`: Tipo de entrada (Escalón, Rampa, Senoidal)
  - 2 `QPushButton`: Enviar Parámetros, Restaurar Valores
- **Layout:** Splitter vertical (70% gráficas, 30% controles)
- **Timer:** Polling cada 100ms para nuevos datos
- **Barra de estado:** Contador de mensajes, timestamp

**Métodos principales:**
- `setupUI()` - Crea layouts y widgets
- `setupCharts()` - Configura gráficas con títulos y rangos
- `setupControls()` - Crea spinboxes y botones con ranges de config.h
- `setupConnections()` - Conecta señales/slots
- `onTimerUpdate()` - Recibe mensajes DataMessage, actualiza series
- `onSendParams()` - Envía ParamsMessage con parámetros actuales
- `onResetDefaults()` - Restaura valores por defecto

### 4. Programas de prueba

**test_send:** Envía 10 mensajes DataMessage de prueba
**test_receive:** Recibe mensajes continuamente con contador de secuencia

## Errores de compilación superados

1. **Qt5 vs Qt6**: Cambio de find_package(Qt5) a find_package(Qt6)
   - Actualizado en CMakeLists.txt raíz y src/
   - Target link: Qt6::Core, Qt6::Gui, Qt6::Charts

2. **Namespace deprecated**: `using namespace QtCharts;` removido
   - Qt6 usa namespaces estándar de Qt

3. **Includes faltantes**: Agregados `<iomanip>`, `<QStatusBar>`, `<QColor>`

4. **Parámetros por defecto**: Agregado `#include "config.h"` a simulator

5. **Métodos deprecados en Qt6**: axisX()/axisY() muestran warnings pero funcionan
   - Futura mejora: usar axes() con índices

## Advertencias en compilación (no-bloqueantes)

```
warning: unused parameter 'sig' [-Wunused-parameter]
warning: unused variable 'contador_rampa' [-Wunused-variable]
warning: deprecated axisX/axisY methods
```

Estas son avisos menores que no afectan la funcionalidad.

## Testing

### 1. Pruebas de compilación: ✅ EXITOSO
```bash
cd /home/corsino/Work/Interfaz_Control
bash build.sh
```
Resultado: Todos los 4 ejecutables compilados sin errores

### 2. Ejecución del simulador: ✅ EXITOSO
```bash
./build/bin/control_simulator
```
Output esperado:
```
╔════════════════════════════════════════╗
║  SIMULADOR DE CONTROL PID              ║
║  (Proceso Generador de Datos)          ║
╚════════════════════════════════════════╝

Inicializando comunicación...
  ✓ Cola de datos abierta
  ✓ Cola de parámetros abierta

Parámetros iniciales:
  Kp: 1, Ki: 0.5, Kd: 0.2
  Setpoint: 0

Estado: Ejecutando... (Ctrl+C para salir)
─────────────────────────────────────────
t=0.9s | Ref=   0.0 | Salida=   0.0 | Error=   0.0
```

El simulador envía datos cada 100ms en formato serializado a través de `/mq_data_to_gui`.

### 3. Ejecución de la GUI: ⏳ EN DESARROLLO
```bash
./build/bin/gui_app
```

**Nota:** En entornos sin X11 (servidores sin GUI), la aplicación Qt6 puede fallar.
Para testing en sistema con Xorg:
1. Asegurar que X11 esté disponible
2. Ejecutar `gui_app` en una sesión X11
3. Verificar que el simulador está corriendo en paralelo
4. Las gráficas deberían actualizarse cada 100ms
5. Probar cambios de parámetros con los spinboxes

## Arquitectura en tiempo de ejecución

```
┌─────────────────────────────────────────┐
│   SIMULADOR (control_simulator)         │
│  - Lee parámetros de /mq_params_to_proc│
│  - Simula PID + planta                  │
│  - Envía datos a /mq_data_to_gui        │
└──────────────┬──────────────────────────┘
               │ POSIX Message Queues
       ┌───────┴────────┐
       │                │
   /mq_params_to_proc    /mq_data_to_gui
   (37 bytes, prio=10)   (57 bytes, prio=0)
       │                │
       └───────┬────────┘
┌──────────────▼──────────────────────────┐
│   GUI (gui_app)                          │
│  - Recibe datos cada 100ms               │
│  - Actualiza 3 gráficas                  │
│  - Usuario modifica parámetros           │
│  - Envía nuevos parámetros al simulador  │
└─────────────────────────────────────────┘
```

## Proximos pasos

1. ✅ Compilación con Qt6
2. ✅ Ejecutables en build/bin/
3. ✅ Simulador funcionando
4. ⏳ Verificar GUI en sistema con X11
5. ⏳ Prueba de comunicación bidireccional
6. ⏳ Optimizar métodos deprecados de Qt6

## Comandos útiles

```bash
# Limpiar y recompilar
cd /home/corsino/Work/Interfaz_Control
rm -rf build
bash build.sh

# Ejecutar simulador (proceso 1)
./build/bin/control_simulator

# Ejecutar GUI (proceso 2)
./build/bin/gui_app

# Ejecutar tests de comunicación
./build/bin/test_send &
./build/bin/test_receive

# Ver colas activas
ls -la /dev/mqueue/

# Limpiar colas (si es necesario)
rm /dev/mqueue/mq_data_to_gui
rm /dev/mqueue/mq_params_to_proc
```

## Configuración centralizada

Todos los parámetros están en `src/config.h`:

```cpp
#define REPRESENTACION_SIMPLE   1      // 1=3 gráficas, 0=6 gráficas
#define NUM_CHARTS              3      // Dinámico según REPRESENTACION_SIMPLE
#define MAX_DATA_POINTS         500    // Puntos por gráfica
#define CHART_UPDATE_MS         100    // Período de polling

// Rangos PID
#define KP_MIN / MAX / STEP / DEFAULT
#define KI_MIN / MAX / STEP / DEFAULT
#define KD_MIN / MAX / STEP / DEFAULT

// Setpoint (soporta negativos)
#define SETPOINT_MIN            -50.0
#define SETPOINT_MAX            150.0

// Rangos de visualización
#define VALUE_MIN               -10.0
#define VALUE_MAX               110.0
```

Cambiar estos valores y recompilar (`bash build.sh`) actualiza toda la aplicación.

---

**Fecha:** 11 de Diciembre de 2025
**Estado:** Compilación completada, simulador verificado, GUI lista para X11
