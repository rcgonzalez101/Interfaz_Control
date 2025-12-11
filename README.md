# Sistema de Control PID - Interfaz Gráfico Qt6

## Autoría

**Diseño pedagógico y arquitectura**: Corsino  
**Implementación**: GitHub Copilot  
**Revisión y validación**: Corsino  
**Curso**: Sistemas de Tiempo Real  
**Versión**: Diciembre 2024

---

**Proyecto educativo**: Sistema de tiempo real para visualización y control de sistemas dinámicos mediante PID.

## 📋 Características

- **Simulador PID en tiempo real**: Genera datos de un sistema de primer orden con control PID
- **Interfaz Gráfica Qt6**: Visualización de gráficas en tiempo real con QChartView
- **Comunicación IPC**: Usa POSIX Message Queues para intercambiar datos entre procesos
- **Parámetros ajustables**: Kp, Ki, Kd, Setpoint controlables desde la GUI
- **Múltiples modos de entrada**: Escalón, rampa/triangular, senoidal
- **Serialización manual**: Evita problemas de padding entre procesos

## Estructura del Proyecto

```
Interfaz_Control/
├── bin/                    # Ejecutables compilados
│   ├── gui_app
│   ├── control_simulator
│   ├── test_send
│   └── test_receive
├── lib/                    # Librerías estáticas
│   └── libcomm.a
├── include/                # Headers de la librería
│   ├── comm.h
│   ├── config.h
│   ├── messages.h
│   └── comm_config.h
├── doc/                    # Documentación de diseño
│   ├── DISEÑO_GUI.md
│   └── DISEÑO_COMUNICACION.md
├── src/                    # Código fuente
│   ├── config.h           # Configuración de interfaz gráfico
│   ├── comm_config.h      # Configuración de comunicación
│   ├── messages.h         # Estructuras de mensajes
│   ├── comm.h/cpp         # Biblioteca de comunicación
│   ├── mainwindow.h/cpp   # Ventana principal Qt6
│   ├── main.cpp           # Entry point
│   ├── control_simulator.cpp # Simulador PID
│   ├── test_send.cpp      # Test de envío
│   ├── test_receive.cpp   # Test de recepción
│   └── CMakeLists.txt
├── build/                  # Directorio de compilación temporal
│   └── (archivos intermedios)
├── CMakeLists.txt         # Configuración CMake (root)
├── build.sh               # Script de compilación
└── README.md
```

## Compilación

### Usando el script de build (recomendado)

```bash
./build.sh
```

### Pasos de compilación manual

```bash
mkdir build && cd build
cmake ..
make
```

Los ejecutables se generarán en:
- `./bin/` - Ejecutables del proyecto
- `./lib/` - Librerías (libcomm.a)
- `./include/` - Headers públicos
5. Genera librería estática en `build/lib/`
6. Genera ejecutables en `build/bin/`

### Compilación manual con CMake

```bash
mkdir -p build
cd build
cmake ..
make
```

### Limpiar

```bash
# Eliminar directorio de build completo
rm -rf build/

# O compilar limpio
cd build
make clean
```

## Uso

### 1. Probar la comunicación

En un terminal:
```bash
./build/bin/test_receive
```

En otro terminal:
```bash
./build/bin/test_send
```

Deberías ver los mensajes siendo enviados y recibidos.

### 2. Limpiar colas de mensajes

Si los programas terminan abruptamente, las colas pueden quedar abiertas:

```bash
rm -f /dev/mqueue/mq_data_to_gui
rm -f /dev/mqueue/mq_params_to_proc
```

O usar el target de CMake:
```bash
cd build
make clean_queues
```

### 3. Ver colas activas

```bash
ls -l /dev/mqueue/
```

## Archivos Generados

Después de compilar, encontrarás:

### Librerías
```
build/lib/libcomm.a        # Librería estática de comunicación
```

### Headers copiados
```
build/include/comm.h
build/include/messages.h
build/include/comm_config.h
build/include/config.h
```

### Ejecutables
```
build/bin/test_send        # Programa de prueba de envío
build/bin/test_receive     # Programa de prueba de recepción
```

## Configuración

### Parámetros de Gráficas

Editar `src/config.h`:
- `REPRESENTACION_SIMPLE`: 1 para 3 gráficas, 0 para 6 gráficas
- `MAX_DATA_POINTS`: Puntos históricos por gráfica
- `CHART_UPDATE_MS`: Período de actualización (sincronizar con proceso externo)
- Rangos de parámetros PID (Kp, Ki, Kd, Setpoint)

### Parámetros de Comunicación

Editar `src/comm_config.h`:
- `MQ_DATA_MAXMSG`: Máximo mensajes en cola de datos
- `MQ_PARAMS_MAXMSG`: Máximo mensajes en cola de parámetros
- Tamaños de mensaje y prioridades

## Notas Importantes

### Serialización Manual
Los mensajes se serializan manualmente para evitar problemas de padding entre diferentes opciones de compilación. Esto es importante en entornos educativos donde los alumnos pueden usar diferentes flags de compilación.

### Timestamps
- **DataMessage**: Usa `double` en **segundos** (para gráficas)
- **ParamsMessage**: Usa `uint32_t` en **milisegundos** desde epoch (para trazabilidad)

### Comunicación No Bloqueante
Las colas están configuradas como no bloqueantes (`O_NONBLOCK`) para evitar que la GUI se congele.

## Sistema de Build

El proyecto utiliza **CMake** para mayor portabilidad y facilidad de uso. 

### Ventajas:
- ✅ Configuración centralizada
- ✅ Compilación automática de dependencias
- ✅ Copia automática de headers
- ✅ Generación automática de librerías estáticas
- ✅ Compatible con IDEs (Qt Creator, Visual Studio Code, etc.)
- ✅ Fácil escalabilidad para añadir GUI Qt

## Próximos Pasos

- [ ] Implementar GUI con Qt
- [ ] Implementar proceso de control de ejemplo
- [ ] Añadir tests unitarios
- [ ] Documentación de usuario final

## Requisitos

- Linux (colas de mensajes POSIX)
- g++ con soporte C++11
- cmake >= 3.10
- librt (POSIX real-time extensions)
- pthread
- Qt 5/6 (para GUI, próximamente)

## Compilación en Diferentes Entornos

### Con Qt Creator

1. Abrir `CMakeLists.txt` con Qt Creator
2. Qt Creator detectará automáticamente el proyecto CMake
3. Seleccionar el kit y clicar en "Configure Project"
4. Build → Build Project

### Con Visual Studio Code

1. Instalar extensión "CMake Tools"
2. Abrir la carpeta del proyecto
3. CMake configurará automáticamente el proyecto
4. Usar Ctrl+Shift+B para compilar

## Autor

Sistema desarrollado para curso de OOP con C++ y concurrencia POSIX.
