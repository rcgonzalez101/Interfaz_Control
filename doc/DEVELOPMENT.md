# Guía de Desarrollo - Sistema de Control PID

## Autoría

**Diseño pedagógico**: Corsino  
**Implementación**: GitHub Copilot  
**Tema**: Guía de desarrollo y extensiones futuras  
**Versión**: Diciembre 2024

---

## Configuración del Entorno de Desarrollo

### Requisitos

- Linux (Ubuntu 20.04+, Debian 11+, o similar)
- g++ 9+ con soporte C++11
- CMake 3.10+
- Qt 5.12+ o Qt 6+ (para la GUI, próximamente)

### Instalación de Dependencias

#### En Ubuntu/Debian

```bash
# Herramientas de compilación
sudo apt install build-essential cmake git

# Qt (opcional, para GUI futura)
sudo apt install qt5-qmake qt5-default libqt5charts5-dev

# Herramientas de desarrollo opcionales
sudo apt install gdb valgrind cppcheck
```

#### En Fedora/RHEL

```bash
sudo dnf install gcc-c++ cmake git
sudo dnf install qt5-qtbase-devel qt5-qtcharts-devel
```

## Flujo de Trabajo Recomendado

### 1. Clonar/Descargar el Proyecto

```bash
cd ~/Work
git clone <repo_url> Interfaz_Control
cd Interfaz_Control
```

### 2. Compilación Inicial

```bash
./build.sh
```

O manualmente:

```bash
mkdir -p build
cd build
cmake ..
make
```

### 3. Pruebas de Comunicación

Terminal 1:
```bash
./build/bin/test_receive
```

Terminal 2:
```bash
./build/bin/test_send
```

## Estructura de Código

### Archivos de Configuración (src/)

- **config.h**: Configuración de la GUI (número de gráficas, rangos de parámetros)
- **comm_config.h**: Configuración de comunicación (tamaños de cola, prioridades)
- **messages.h**: Definición de estructuras de datos

### Biblioteca de Comunicación (src/)

- **comm.h/comm.cpp**: Implementación de la API de comunicación
  - Funciones de serialización/deserialización
  - Clase `MQueueComm` para manejo de colas POSIX
  - Manejo de errores robusto

### Programas de Prueba (src/)

- **test_send.cpp**: Programa que envía datos (simula proceso de control)
- **test_receive.cpp**: Programa que recibe datos (simula GUI)

## Compilación para Desarrollo

### Build Debug (con símbolos de depuración)

```bash
mkdir -p build_debug
cd build_debug
cmake -DCMAKE_BUILD_TYPE=Debug ..
make
```

Luego ejecutar con gdb:

```bash
gdb ./bin/test_receive
(gdb) run
```

### Build Release (optimizado)

```bash
mkdir -p build_release
cd build_release
cmake -DCMAKE_BUILD_TYPE=Release ..
make
```

## Limpiar el Proyecto

### Eliminar build completamente

```bash
rm -rf build/ build_debug/ build_release/
```

### Limpiar colas de mensajes POSIX

```bash
rm -f /dev/mqueue/mq_data_to_gui
rm -f /dev/mqueue/mq_params_to_proc
```

## Añadir Nuevos Archivos

Si necesitas añadir nuevos archivos al proyecto:

1. **Creación del archivo** en `src/`
2. **Actualizar `src/CMakeLists.txt`** si añades nuevas librerías o ejecutables
3. **Recompilar**:
   ```bash
   cd build
   cmake ..
   make
   ```

Ejemplo: Crear una nueva librería

```cmake
# En src/CMakeLists.txt
add_library(milib STATIC
    milib.cpp
    milib.h
)
target_link_libraries(milib PUBLIC ${LIBS})
```

## Integración con IDEs

### Qt Creator

1. File → Open File or Project
2. Seleccionar `CMakeLists.txt` (root)
3. Qt Creator detectará automáticamente el proyecto CMake
4. Build → Build Project (Ctrl+B)

### Visual Studio Code

1. Instalar extensiones:
   - C++ (Microsoft)
   - CMake Tools (Microsoft)
   - Clang-Format (LLVM)

2. Abrir carpeta del proyecto
3. La extensión CMake Tools detectará automáticamente CMakeLists.txt

### Code::Blocks

1. File → Open Project
2. Seleccionar `CMakeLists.txt`
3. Build → Build Project

## Checklist de Desarrollo

- [ ] Código compila sin warnings (`-Wall -Wextra`)
- [ ] Tests de comunicación pasan (`test_send` y `test_receive`)
- [ ] Sin memory leaks (`valgrind`)
- [ ] Código formateado (`clang-format`)
- [ ] Documentación actualizada
- [ ] CMakeLists.txt actualizado

## Convenciones de Código

### Nombres

- **Clases**: `MiClase` (PascalCase)
- **Funciones/métodos**: `miFunc()` (camelCase)
- **Variables**: `mi_variable` (snake_case)
- **Constantes**: `MI_CONSTANTE` (UPPER_SNAKE_CASE)

### Espacios en Blanco

```cpp
// 4 espacios para indentación
if (condicion) {
    // código indentado
}

// Espacios alrededor de operadores
int x = a + b;
if (x > 5) {
    //...
}
```

### Documentación

Usar comentarios claros:

```cpp
// Función que serializa un mensaje de datos
// msg: mensaje a serializar
// buffer: buffer donde escribir datos serializados
// Retorna: número de bytes serializados
size_t serializeDataMessage(const DataMessage& msg, uint8_t* buffer);
```

## Depuración

### Habilitar mensajes de debug

En `comm.cpp`, descomentar o añadir:

```cpp
#define DEBUG_COMM 1

#ifdef DEBUG_COMM
std::cout << "Debug: enviando " << msg_size << " bytes" << std::endl;
#endif
```

### Valgrind (detección de memory leaks)

```bash
cd build
valgrind --leak-check=full ./bin/test_receive &
./bin/test_send
```

### Strace (seguimiento de syscalls)

```bash
strace -e openat,mq_open,mq_send,mq_receive ./bin/test_send
```

## Problema Común: Colas de Mensajes Persistentes

Si el programa se cuelga o no inicia debido a colas previas:

```bash
# Ver colas activas
ls -la /dev/mqueue/

# Eliminar colas problemáticas
rm -f /dev/mqueue/mq_data_to_gui
rm -f /dev/mqueue/mq_params_to_proc

# Verificar que se eliminaron
ls -la /dev/mqueue/
```

## Próximos Pasos

1. **GUI con Qt**: Crear `MainWindow` con gráficas y controles
2. **Proceso de Control**: Implementar simulador PID
3. **Tests Unitarios**: Google Test o catch2
4. **Documentación Doxygen**: Generar documentación automática

## Referencias

- [CMake Documentation](https://cmake.org/cmake/help/latest/)
- [POSIX Message Queues](https://linux.die.net/man/7/mq_overview)
- [Qt Documentation](https://doc.qt.io/)
- [C++ Standards](https://en.cppreference.com/)
