/*
 * @file main.cpp
 * 
 * @author Corsino (diseño de punto de entrada)
 * @author GitHub Copilot (implementación)
 * 
 * @brief Punto de entrada de la aplicación GUI
 * 
 * Crea e inicializa:
 *  - QApplication: gestor de eventos de Qt
 *  - MainWindow: ventana principal
 *  - Event loop: ejecuta la interfaz gráfica
 * 
 * @usage ./bin/gui_app
 * 
 * @note Contribuciones:
 *       - Corsino: Decisión de arquitectura (programa principal vs simulador)
 *       - GitHub Copilot: Setup de Qt y event loop
 *
 * Compilar: cmake --build build --target gui_app
 */

#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    return app.exec();
}
