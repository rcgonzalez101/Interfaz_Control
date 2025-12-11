# Diseño de Interfaz Gráfica - Sistema de Control PID

## Autoría

**Diseño pedagógico**: Corsino  
**Implementación**: GitHub Copilot  
**Tema**: Interfaz gráfica Qt6 para sistemas de tiempo real  
**Versión**: Diciembre 2024

---

## 1. Estructura General

### 1.1 Descripción Funcional
Aplicación Qt que visualiza datos en tiempo real de un sistema de control discreto y permite ajustar parámetros PID.

**Componentes principales:**
- Panel de gráficas: visualización de 3-6 señales simultáneamente
- Panel de control: ajuste de parámetros PID y configuración
- Barra de estado: información de conectividad y estado

---

## 2. Configuración Mediante #defines

```cpp
// config.h

// === MODO REPRESENTACIÓN ===
#define REPRESENTACION_SIMPLE   1  // 1=Simple (3 gráficas), 0=Debug (6 gráficas)

// === GRÁFICAS ===
#if REPRESENTACION_SIMPLE
    #define NUM_CHARTS          3        // Modo simple: Referencia, Acción, Salida
#else
    #define NUM_CHARTS          6        // Modo debug: + Error, AD, DA
#endif

#define MAX_DATA_POINTS         500      // Puntos históricos en gráfica (configurable)
#define CHART_UPDATE_MS         100      // Frecuencia actualización QLineSeries (ms)
                                          // IMPORTANTE: Sincronizar con período de muestreo del proceso externo

// === PARÁMETROS PID ===
#define KP_MIN              0.0f
#define KP_MAX              10.0f
#define KP_STEP             0.1f
#define KP_DEFAULT          1.0f

#define KI_MIN              0.0f
#define KI_MAX              10.0f
#define KI_STEP             0.1f
#define KI_DEFAULT          0.5f

#define KD_MIN              0.0f
#define KD_MAX              10.0f
#define KD_STEP             0.1f
#define KD_DEFAULT          0.2f

// === SETPOINT (puede ser negativo) ===
#define SETPOINT_MIN        -50.0f     // Ajustar según necesidad
#define SETPOINT_MAX        150.0f     // Ajustar según necesidad
#define SETPOINT_STEP       0.1f
#define SETPOINT_DEFAULT    0.0f
```

---

## 3. Layout Principal (Vertical)

```
┌────────────────────────────────────────────────────────────────────────────────────────────────┐
│                    APLICACIÓN CONTROL                                                          │
├────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                │
│              PANEL GRÁFICAS (QGridLayout)                                                      │
│              (70% altura por defecto)                                                          │
│                                                                                                │
│        ┌──────────────────────────┬──────────────────────────┬──────────────────────────┐      │
│        │  Gráf. 1                 │  Gráf. 2                 │  Gráf. 3                 │      │
│        │  (Ref+Salida)            │ (Acción Control)         │  (Salida)                │      │
│        ├──────────────────────────┼──────────────────────────┼──────────────────────────┼      │
│        │  Gráf. 4*                │  Gráf. 5*                │  Gráf. 6*                │      │
│        │  (Error)                 │  (Salida AD)             │  (Salida DA)             │      │
│        └──────────────────────────┴──────────────────────────┴──────────────────────────┘      │
│                                                                                                │
│   (* = solo en REPRESENTACION_SIMPLE=0)                                                        │
│                                                                                                │
├────────────────────────────────────────────────────────────────────────────────────────────────┤
│  PANEL CONTROLES (QVBoxLayout)  (30% altura por defecto)                                       │
│  ┌───────────────────────────────────────────────────────────────────────────────────────────┐ │
│  │ Kp: [      ]    Ki: [      ]    Kd: [      ]                                              │ │
│  │                                                                                           │ │
│  │ Setpoint: [      ]  Tipo: [Escalón ▼]                                                     │ │
│  │                    [Enviar Parámetros]                                                    │ │
│  └───────────────────────────────────────────────────────────────────────────────────────────┘ │
│                                                                                                │
├────────────────────────────────────────────────────────────────────────────────────────────────┤
│ Estado: Conectado | Datos: 245 puntos | Última actualización: 0.5s ago                         │
└────────────────────────────────────────────────────────────────────────────────────────────────┘
```

---

## 4. Componentes por Panel

### 4.1 Panel Gráficas (Izquierda)

**Componente**: `QGridLayout` con `QChartView` items

| Número | Gráfica | Señal | Config |
|--------|---------|-------|--------|
| 1 | Referencia | v1 | Siempre visible (REPRESENTACION_SIMPLE=1 o 0) |
| 2 | Acción Control | v2 | Siempre visible (REPRESENTACION_SIMPLE=1 o 0) |
| 3 | Salida | v3 | Siempre visible (REPRESENTACION_SIMPLE=1 o 0) |
| 4 | Error | v4 | DEBUG solo (REPRESENTACION_SIMPLE=0) |
| 5 | Salida AD | v5 | DEBUG solo (REPRESENTACION_SIMPLE=0) |
| 6 | Salida DA | v6 | DEBUG solo (REPRESENTACION_SIMPLE=0) |

**Características de cada gráfica**:
- Serie de línea continua
- Eje X: tiempo (segundos)
- Eje Y: rango dinámico según señal
- Leyenda visible
- Zoom con scroll
- Buffer circular (últimos 500 puntos)

---

### 4.2 Panel Controles (Inferior)

**Disposición**: Horizontal compacta en una sola fila (o dos filas si es necesario)

**Sección 1: Parámetros PID (horizontal)**
- 3 × `QDoubleSpinBox` para Kp, Ki, Kd
  - Decimales: 4
  - Rango: según defines (KP_MIN/MAX, KI_MIN/MAX, KD_MIN/MAX)
  - Paso: configurable (#define)
  - Valores por defecto: KP_DEFAULT, KI_DEFAULT, KD_DEFAULT
  - Etiquetas: "Kp:", "Ki:", "Kd:"

**Sección 2: Configuración (horizontal)**
- 1 × `QDoubleSpinBox` para Setpoint
  - Decimales: 2
  - Rango: SETPOINT_MIN a SETPOINT_MAX (soporta negativos)
  - Valor por defecto: SETPOINT_DEFAULT
  - Etiqueta: "Setpoint:"

- 1 × `QComboBox` para Tipo de Entrada
  - Opciones:
    - Escalón (default)
    - Rampa
    - Senoidal
  - Etiqueta: "Tipo:"

**Sección 3: Botones**
- `QPushButton` "Enviar Parámetros" → Envía todos los parámetros de una vez

---

## 5. Estructura de Datos

### 5.1 Datos Recibidos (visualización)

**API de usuario (lo que pasa el usuario a la librería de comunicación)**:
```cpp
struct DataPointUser {
    float values[NUM_CHARTS];  // v1, v2, ..., vn
    float timestamp;           // t (segundos)
};
```

**Estructura interna (generada por la librería de comunicación)**:
```cpp
struct DataPoint {
    float values[NUM_CHARTS];  // v1, v2, ..., vn
    float timestamp;           // t (segundos)
    uint32_t sequence;         // número de paquete (generado internamente, detecta pérdidas)
};
```

**Nota**: El usuario solo proporciona `values[]` y `timestamp`. El número de secuencia (`sequence`) se genera automáticamente dentro de la función de envío de la librería de comunicación.

### 5.2 Parámetros Enviados (control)

```cpp
struct ControlParams {
    float Kp;
    float Ki;
    float Kd;
    float setpoint;
    uint8_t signalType;  // 0=Escalón, 1=Rampa, 2=Senoidal
    uint32_t timestamp;  // marca temporal del envío
};
```

### 5.3 Mapeo de Gráficas (según NUM_CHARTS)

| REPRESENTACION_SIMPLE | NUM_CHARTS | Gráfica 1 | Gráfica 2 | Gráfica 3 | Gráfica 4 | Gráfica 5 | Gráfica 6 |
|-----------|-----------|-----------|-----------|-----------|-----------|-----------|----------|
| **1** | **3** | Ref | Acción | Salida | - | - | - |
| **0** | **6** | Ref | Acción | Salida | Error | AD | DA |

---

## 6. Disposición Técnica de la GUI

### 6.1 Clases Qt Necesarias

- `QMainWindow`: ventana principal
- `QWidget`: widget central con splitter
- `QSplitter`: divisor entre panel gráficas y controles
- `QGridLayout`: para gráficas
- `QVBoxLayout`: para controles
- `QGroupBox`: agrupar secciones de controles
- `QChartView`: mostrar cada gráfica
- `QChart` + `QLineSeries`: datos de gráficas
- `QDoubleSpinBox`: entrada numérica flotante
- `QComboBox`: selector tipo entrada
- `QPushButton`: botones de acción
- `QStatusBar`: barra de estado

### 6.2 Proporciones Recomendadas

- Splitter por defecto: 70% gráficas, 30% controles
- Panel controles alto mínimo: 150px
- Cada gráfica: mínimo 200x150px (en grid 2x3 o 2x1.5 según modo)

### 6.3 Características Visuales

- Tema: usar tema del sistema
- Colores gráficas: azul, rojo, verde (+ naranja, morado, cyan para debug)
- Fuente: tamaño 10pt (spinbox), 8pt (gráficas)
- Separación entre controles: 10px

---

## 7. Flujo de Datos (Interfaz)

```
ENTRADA (desde proceso externo)
    ↓
Proceso externo genera valores[] + timestamp
    ↓
Librería de comunicación añade sequence (interno)
    ↓
DataPoint struct completo
    ↓
Agregar a buffer circular por gráfica
    ↓
QLineSeries actualiza (cada CHART_UPDATE_MS)
    ↓
QChart renderiza
    ↓
QChartView muestra

    
SALIDA (hacia proceso externo)
    ↓
Usuario modifica spinbox/combo
    ↓
Valor se actualiza en memoria
    ↓
Click "Enviar Parámetros"
    ↓
ControlParams se serializa
    ↓
Se envía (comunicación, TBD)
```

---

## 8. Estados de la Aplicación

1. **Desconectado**: botón gris, datos = 0, estado: "Esperando conexión"
2. **Conectado**: botón activo, recibe datos, estado: "Conectado - N puntos"
3. **Error**: botón rojo, estado muestra error
4. **Enviando**: botón deshabilitado temporalmente durante envío

---

## 9. Requisitos No Funcionales

- **Responsividad**: UI debe responder en < 100ms a entrada usuario
- **Rendimiento**: max 6 gráficas con 500 puntos c/u sin lag
- **Escalabilidad**: fácil cambiar NUM_CHARTS recompilando
- **Mantenibilidad**: código modular, lógica separada de UI

---

## 10. Especificaciones Pendientes (Comunicación)

*A definir en siguiente fase:*
- Protocolo de comunicación (TCP, UDP, archivo, IPC)
- Formato serialización (JSON, binario, protobuf)
- Frecuencia actualización de parámetros
- Manejo de timeout/reconexión
- Tratamiento de pérdida de paquetes

---

## Archivo de Configuración Propuesto

**Ubicación**: `src/config.h`

```cpp
#ifndef CONFIG_H
#define CONFIG_H

// =====================================================
// CONFIGURACIÓN DE INTERFAZ GRÁFICO
// =====================================================

// === MODO REPRESENTACIÓN ===
#define REPRESENTACION_SIMPLE   1  // 1=Simple (3 gráficas), 0=Debug (6 gráficas)

// === GRÁFICAS ===
#if REPRESENTACION_SIMPLE
    #define NUM_CHARTS          3
#else
    #define NUM_CHARTS          6
#endif

#define MAX_DATA_POINTS         500  // Puntos históricos por gráfica (configurable)
#define CHART_UPDATE_MS         100  // Frecuencia de actualización QLineSeries (ms)
                                      // IMPORTANTE: Sincronizar con período de muestreo del proceso externo

// === PARÁMETROS PID ===
#define KP_MIN              0.0f
#define KP_MAX              10.0f
#define KP_STEP             0.1f
#define KP_DEFAULT          1.0f

#define KI_MIN              0.0f
#define KI_MAX              10.0f
#define KI_STEP             0.1f
#define KI_DEFAULT          0.5f

#define KD_MIN              0.0f
#define KD_MAX              10.0f
#define KD_STEP             0.1f
#define KD_DEFAULT          0.2f

// === SETPOINT (soporta valores negativos) ===
#define SETPOINT_MIN        -50.0f   // Ajustar según aplicación
#define SETPOINT_MAX        150.0f   // Ajustar según aplicación
#define SETPOINT_STEP       0.1f
#define SETPOINT_DEFAULT    0.0f

// === RANGO DE VISUALIZACIÓN GRÁFICAS ===
#define VALUE_MIN           -10.0f
#define VALUE_MAX           110.0f

#endif // CONFIG_H
```

---

**Próximo paso**: Definir estructura de comunicación entre la GUI y el sistema de control.
