#!/bin/bash

# Script para compilar el proyecto con CMake

set -e  # Exit on error

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${PROJECT_ROOT}/build"

echo "======================================"
echo "Sistema de Control PID - Compilación"
echo "======================================"
echo ""

# Crear directorio de build si no existe
if [ ! -d "$BUILD_DIR" ]; then
    echo "Creando directorio de build..."
    mkdir -p "$BUILD_DIR"
fi

# Ir al directorio de build
cd "$BUILD_DIR"

# Ejecutar CMake
echo "Configurando proyecto con CMake..."
cmake ..

# Compilar
echo ""
echo "Compilando..."
make

# Mostrar resumen
echo ""
echo "======================================"
echo "Compilación completada exitosamente!"
echo "======================================"
echo ""
echo "Directorios generados:"
echo "  Ejecutables:  ${PROJECT_ROOT}/bin/"
echo "  Librerías:    ${PROJECT_ROOT}/lib/"
echo "  Headers:      ${PROJECT_ROOT}/include/"
echo ""
echo "Para ejecutar los tests:"
echo "  ./bin/test_send"
echo "  ./bin/test_receive"
echo ""
