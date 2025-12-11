#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QChart>
#include <QChartView>
#include <QLineSeries>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QSplitter>
#include <QColor>
#include <memory>
#include "comm.h"
#include "config.h"

QT_BEGIN_NAMESPACE
class QGridLayout;
class QVBoxLayout;
class QHBoxLayout;
class QGroupBox;
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onTimerUpdate();              // Actualizar gráficas
    void onSendParams();               // Botón enviar parámetros
    void onResetDefaults();            // Resetear valores por defecto

private:
    // Métodos privados
    void setupUI();                    // Configurar interfaz
    void setupCharts();                // Configurar gráficas
    void setupControls();              // Configurar controles
    void setupConnections();           // Conectar señales/slots
    void updateStatusBar();            // Actualizar barra de estado

    // Widgets de gráficas
    std::unique_ptr<QChartView> chart_views_[NUM_CHARTS];
    std::unique_ptr<QChart> charts_[NUM_CHARTS];
    std::unique_ptr<QLineSeries> series_[NUM_CHARTS];

    // Widgets de controles
    QDoubleSpinBox *spinbox_kp_;
    QDoubleSpinBox *spinbox_ki_;
    QDoubleSpinBox *spinbox_kd_;
    QDoubleSpinBox *spinbox_setpoint_;
    QComboBox *combo_signal_type_;
    QPushButton *button_send_;
    QPushButton *button_reset_;

    // Labels
    QLabel *label_status_;
    QLabel *label_message_count_;
    QLabel *label_last_update_;

    // Timer para actualización periódica
    QTimer *update_timer_;

    // Comunicación
    std::unique_ptr<MQueueComm> comm_;

    // Contadores
    uint32_t message_count_;
    double last_timestamp_;

    // Colores para las gráficas
    QColor chart_colors_[NUM_CHARTS];
};

#endif  // MAINWINDOW_H
