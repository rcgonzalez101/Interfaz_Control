# Plantilla de Autoría para Código Fuente

Esta plantilla estandariza cómo agregar información de autoría a archivos de código fuente (.c, .cpp, .h) del proyecto.

---

## Formato General para Encabezados Doxygen

### Ubicación
**Inicio del archivo**, antes de cualquier `#include` o código

### Estructura Base

```cpp
/*
 * @file nombre.cpp
 * 
 * @author Corsino (rol pedagógico específico)
 * @author GitHub Copilot (implementación técnica)
 * 
 * @brief Descripción breve del módulo/componente
 * 
 * Descripción detallada:
 *   - Qué hace este archivo
 *   - Qué componentes contiene
 *   - Cómo se integra en el sistema
 * 
 * @usage ./bin/nombre_ejecutable [opciones]
 * 
 * @note Contribuciones:
 *       - Corsino: Aspecto pedagógico específico (qué enseña)
 *       - GitHub Copilot: Aspecto técnico específico (cómo lo implementa)
 *
 * Compilar: cmake --build build --target nombre_ejecutable
 */
```

---

## Ejemplos por Tipo de Archivo

### Headers (.h)

```cpp
/*
 * @file nombre.h
 * 
 * @author Corsino (diseño de interfaz)
 * @author GitHub Copilot (implementación)
 * 
 * @brief Definiciones y declaraciones de clase/structs
 * 
 * Define la interfaz pública para [módulo/funcionalidad]:
 *  - Clase MiClase: [descripción breve]
 *  - Funciones de utilidad: [descripción breve]
 *  - Tipos/estructuras: [descripción breve]
 * 
 * @note Contribuciones:
 *       - Corsino: Diseño de interfaz limpia y pedagógica
 *       - GitHub Copilot: Implementación de métodos
 */

#ifndef NOMBRE_H
#define NOMBRE_H

// ... código ...

#endif
```

### Implementación (.cpp / .c)

```cpp
/*
 * @file nombre.cpp
 * 
 * @author Corsino (diseño arquitectónico)
 * @author GitHub Copilot (implementación)
 * 
 * @brief Implementación de [módulo/componente]
 * 
 * Proporciona funcionalidad para:
 *  - [Responsabilidad 1]: Cómo se implementa
 *  - [Responsabilidad 2]: Cómo se implementa
 *  - [Responsabilidad 3]: Cómo se implementa
 * 
 * @usage
 *   Ejemplo de uso:
 *   ```cpp
 *   miObjeto.hacer_algo();
 *   ```
 * 
 * @note Contribuciones:
 *       - Corsino: Decisión de usar [patrón X] para [razón pedagógica]
 *       - GitHub Copilot: Implementación de funciones y métodos
 *
 * Compilar: cmake --build build --target objetivo
 */

#include "nombre.h"

// ... código ...
```

### Configuración (.h sin implementación)

```cpp
/*
 * @file config.h
 * 
 * @author Corsino (definición de parámetros pedagógicos)
 * @author GitHub Copilot (organización)
 * 
 * @brief Parámetros de configuración del sistema
 * 
 * Define constantes y macros para:
 *  - Parámetros PID: rango, valores iniciales
 *  - Gráficas: número, tamaño, actualización
 *  - Comunicación: timeouts, tamaños de cola
 * 
 * @note Modificar estos valores para:
 *       - Ajustar dinámicas del sistema
 *       - Cambiar modo simple/debug
 *       - Tuning de parámetros de control
 */

#ifndef CONFIG_H
#define CONFIG_H

// ... defines ...

#endif
```

---

## Ejemplos Específicos para Este Proyecto

### comm.h

```cpp
/*
 * @file comm.h
 * 
 * @author Corsino (diseño de interfaz IPC)
 * @author GitHub Copilot (implementación de serialización)
 * 
 * @brief Interfaz de comunicación IPC con POSIX Message Queues
 * 
 * Define la API pública para:
 *  - Serialización/deserialización de mensajes (sin padding)
 *  - Gestión de colas POSIX (crear, cerrar, enviar, recibir)
 *  - Tipos de datos para intercambio entre procesos
 * 
 * @note Contribuciones:
 *       - Corsino: Decisión de usar serialización manual para evitar padding
 *         y hacer código portable entre arquitecturas
 *       - GitHub Copilot: Implementación de funciones de serialización
 *         con soporte para endianness
 */

#ifndef COMM_H
#define COMM_H

// ...
```

### mainwindow.h

```cpp
/*
 * @file mainwindow.h
 * 
 * @author Corsino (diseño pedagógico de interfaz Qt)
 * @author GitHub Copilot (implementación)
 * 
 * @brief Interfaz gráfica principal (Qt6)
 * 
 * Clase MainWindow que proporciona:
 *  - Visualización: 3-6 gráficas con QChartView
 *  - Control: spinboxes para Kp, Ki, Kd, setpoint
 *  - Configuración: combobox para tipo de señal
 *  - Polling: actualización cada 100ms vía QTimer
 *  - IPC: comunicación con simulator vía message queues
 * 
 * @usage
 *   Se instancia desde main.cpp, típicamente una única instancia
 *   que maneja toda la interacción con el usuario.
 * 
 * @note Contribuciones:
 *       - Corsino: Diseño de layout pedagógico (simple vs debug)
 *       - GitHub Copilot: Implementación de slots, signals, QTimer
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// ...
```

### control_simulator.cpp

```cpp
/*
 * @file control_simulator.cpp
 * 
 * @author Corsino (diseño del modelo PID y control)
 * @author GitHub Copilot (implementación)
 * 
 * @brief Proceso simulador: genera datos de control PID
 * 
 * Implementa:
 *  - Generadores de señal: escalón, rampa, senoidal
 *  - Controlador PID: componentes P, I, D
 *  - Modelo de planta: sistema de primer orden
 *  - IPC: comunica con GUI vía message queues
 *  - No-blocking: recibe parámetros sin bloquear
 * 
 * @usage ./bin/control_simulator
 * 
 * @note Contribuciones:
 *       - Corsino: Diseño de ecuaciones diferenciales para la planta
 *         y fórmulas del controlador PID discretizado
 *       - GitHub Copilot: Implementación del simulador con actualización
 *         periódica y comunicación IPC
 *
 * Compilar: cmake --build build --target control_simulator
 */

#include "comm.h"
#include "config.h"

// ...
```

### test_send.cpp

```cpp
/*
 * @file test_send.cpp
 * 
 * @author Corsino (diseño de programa de prueba)
 * @author GitHub Copilot (implementación)
 * 
 * @brief Programa de prueba: envío de mensajes
 * 
 * Prueba unitaria para verificar:
 *  - Creación de colas POSIX
 *  - Serialización de mensajes
 *  - Envío de datos vía IPC
 *  - Manejo de errores
 * 
 * @usage ./bin/test_send
 * 
 * @note Contribuciones:
 *       - Corsino: Casos de prueba pedagógicos
 *       - GitHub Copilot: Implementación con manejo robusto de errores
 *
 * Compilar: cmake --build build --target test_send
 */

#include "comm.h"

// ...
```

---

## Patrones de Contribución

### Para Aspectos Pedagógicos (Corsino)

Describe QUÉ se enseña y POR QUÉ:

- "Diseño de interfaz simple vs debug para mostrar diferentes niveles de abstracción"
- "Decisión de serialización manual para enseñar endianness y problemas de padding"
- "Uso de POSIX Message Queues para demostrar IPC estándar"
- "Generador de señales configurables para explorar respuesta del PID"

### Para Aspectos Técnicos (GitHub Copilot)

Describe CÓMO se implementa:

- "Implementación de spinboxes conectados con signals/slots"
- "Funciones de serialización con conversión de byte order"
- "Thread principal con QTimer para polling no-bloqueante"
- "Manejo de colas POSIX con O_NONBLOCK para GUI responsiva"

---

## Checklist para Nuevos Archivos

Cuando agregues un nuevo archivo de código:

- [ ] ¿Agregué encabezado Doxygen con @file?
  - [ ] @author Corsino (rol específico)
  - [ ] @author GitHub Copilot (implementación)
  - [ ] @brief descripción breve
  - [ ] Descripción detallada
  - [ ] @usage (si aplica)
  - [ ] @note con contribuciones específicas
  - [ ] Compilación (si aplica)

- [ ] ¿El archivo tiene estructura clara?
  - [ ] Headers al inicio
  - [ ] Comentarios en secciones lógicas
  - [ ] Código limpio y legible

- [ ] ¿La información es pedagógica?
  - [ ] Explica QUÉ y POR QUÉ (no solo CÓMO)
  - [ ] Útil para aprender, no solo para usar

---

## Verificación Automática

```bash
# Buscar archivos sin encabezado Doxygen
grep -L "@file" src/*.{h,cpp} 2>/dev/null

# Contar archivos con autoría
grep -r "@author Corsino" src/ --include="*.{h,cpp}" | wc -l

# Ver todos los encabezados
grep -A 2 "@file" src/*.{h,cpp} 2>/dev/null
```

---

**Versión**: Diciembre 2024  
**Responsable**: GitHub Copilot  
**Supervisión**: Corsino
