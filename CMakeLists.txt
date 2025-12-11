cmake_minimum_required(VERSION 3.16)
project(Interfaz_Control)

# Configuración del compilador
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")

# Directorios de salida (en la raíz del proyecto, no en build/)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/lib)

# Crear directorios de include si no existen
file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/include)

# =====================================================
# DEPENDENCIAS
# =====================================================

# Requiere real-time extensions (POSIX message queues)
find_package(Threads REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Charts)

# Añadir pthread y rt
set(LIBS Threads::Threads rt)

# =====================================================
# LIBRERÍA DE COMUNICACIÓN
# =====================================================

# Crear librería estática
add_library(comm STATIC src/comm.cpp)
target_link_libraries(comm PUBLIC ${LIBS})

# Incluir directorio src para encontrar headers
target_include_directories(comm PUBLIC ${CMAKE_SOURCE_DIR}/src)

# Copiar headers a directorio include (raíz del proyecto)
file(COPY src/comm.h src/messages.h src/comm_config.h src/config.h
     DESTINATION ${CMAKE_SOURCE_DIR}/include)

# =====================================================
# PROGRAMAS DE PRUEBA
# =====================================================

# Test de envío
add_executable(test_send src/test_send.cpp)
target_link_libraries(test_send PRIVATE comm)
target_include_directories(test_send PRIVATE ${CMAKE_SOURCE_DIR}/src)

# Test de recepción
add_executable(test_receive src/test_receive.cpp)
target_link_libraries(test_receive PRIVATE comm)
target_include_directories(test_receive PRIVATE ${CMAKE_SOURCE_DIR}/src)

# =====================================================
# SIMULADOR DE CONTROL (sin Qt)
# =====================================================

add_executable(control_simulator src/control_simulator.cpp)
target_link_libraries(control_simulator PRIVATE comm m)
target_include_directories(control_simulator PRIVATE ${CMAKE_SOURCE_DIR}/src)

# =====================================================
# GUI CON Qt6
# =====================================================

# Habilitar Meta Object Compiler (MOC)
set(CMAKE_AUTOMOC ON)

# Crear ejecutable GUI
add_executable(gui_app src/main.cpp src/mainwindow.cpp src/mainwindow.h)
target_link_libraries(gui_app PRIVATE comm Qt6::Core Qt6::Gui Qt6::Charts)
target_include_directories(gui_app PRIVATE ${CMAKE_SOURCE_DIR}/src)

# =====================================================
# RESUMEN
# =====================================================

message(STATUS "Interfaz de Control PID")
message(STATUS "=====================")
message(STATUS "Ejecutables: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "Librerías:   ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}")
message(STATUS "Headers:     ${CMAKE_SOURCE_DIR}/include")
message(STATUS "Targets: comm, test_send, test_receive, control_simulator, gui_app")
