/*
 * @file mainwindow.cpp
 * 
 * @author Corsino (diseño de interfaz y control de aplicación)
 * @author GitHub Copilot (implementación)
 * 
 * @brief Implementación de la ventana principal (Qt6)
 * 
 * Implementa:
 *  - Construcción de UI: gráficas, controles, layout
 *  - Gestión de gráficas: series de datos, actualización de ejes
 *  - Slots para controles: spinboxes, comboboxes, botones
 *  - QTimer: polling periódico cada 100ms
 *  - IPC: recepción de datos y envío de parámetros
 *  - Status bar: visualización de estado de conexión
 * 
 * @usage
 *   Instanciada como ventana principal desde main.cpp
 *   Controla toda la lógica de interacción usuario-simulador
 * 
 * @note Contribuciones:
 *       - Corsino: Diseño pedagógico del layout y flujo de control
 *       - GitHub Copilot: Implementación de Qt signals/slots, QTimer,
 *         gestión de gráficas con QChartView
 *
 * Compilar: cmake --build build --target gui_app
 */

#include "mainwindow.h"
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QSplitter>
#include <QStatusBar>
#include <QDateTimeEdit>
#include <QCoreApplication>
#include <QMessageBox>
#include <QDebug>
#include <ctime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), message_count_(0), last_timestamp_(0.0) {

    setWindowTitle("Sistema de Control PID - Interfaz Gráfico");
    setWindowIcon(QIcon());

    // Inicializar comunicación
    comm_ = std::make_unique<MQueueComm>();

    if (!comm_->initDataQueue(false)) {  // false = receiver
        QMessageBox::critical(this, "Error", "No se pudo abrir cola de datos");
        return;
    }

    if (!comm_->initParamsQueue(true)) {  // true = sender
        QMessageBox::critical(this, "Error", "No se pudo abrir cola de parámetros");
        return;
    }

    // Configurar interfaz
    setupUI();
    setupCharts();
    setupControls();
    setupConnections();

    // Configurar timer para polling de mensajes
    update_timer_ = new QTimer(this);
    connect(update_timer_, &QTimer::timeout, this, &MainWindow::onTimerUpdate);
    update_timer_->start(CHART_UPDATE_MS);

    // Tamaño y posición inicial
    resize(1400, 900);
    move(100, 100);

    // Barra de estado
    label_status_ = new QLabel("Conectado");
    label_message_count_ = new QLabel("Mensajes: 0");
    label_last_update_ = new QLabel("Última actualización: --");

    statusBar()->addWidget(label_status_, 1);
    statusBar()->addPermanentWidget(label_message_count_);
    statusBar()->addPermanentWidget(label_last_update_);

    updateStatusBar();
}

MainWindow::~MainWindow() {
    update_timer_->stop();
    comm_->closeQueues();
    cleanupQueues();
}

void MainWindow::setupUI() {
    QWidget *central_widget = new QWidget(this);
    QVBoxLayout *main_layout = new QVBoxLayout(central_widget);

    // Crear splitter vertical (gráficas arriba, controles abajo)
    QSplitter *splitter = new QSplitter(Qt::Vertical);

    // Widget para gráficas
    QWidget *charts_widget = new QWidget();
    QGridLayout *charts_layout = new QGridLayout(charts_widget);
    charts_layout->setSpacing(5);
    charts_layout->setContentsMargins(5, 5, 5, 5);

    // Crear gráficas en grid 2x3 (o 2x1.5 dependiendo de NUM_CHARTS)
    int row = 0, col = 0;
    for (int i = 0; i < NUM_CHARTS; i++) {
        // Será configurado en setupCharts()
        if (col >= 3) {
            col = 0;
            row++;
        }
        // Placeholder para la gráfica
        charts_layout->addWidget(new QLabel("Gráfica " + QString::number(i + 1)), row, col);
        col++;
    }

    splitter->addWidget(charts_widget);

    // Widget para controles
    QWidget *controls_widget = new QWidget();
    QVBoxLayout *controls_layout = new QVBoxLayout(controls_widget);

    // Grupo de parámetros PID
    QGroupBox *group_params = new QGroupBox("Parámetros PID");
    QHBoxLayout *params_layout = new QHBoxLayout(group_params);

    // Kp
    params_layout->addWidget(new QLabel("Kp:"));
    spinbox_kp_ = new QDoubleSpinBox();
    spinbox_kp_->setRange(KP_MIN, KP_MAX);
    spinbox_kp_->setSingleStep(KP_STEP);
    spinbox_kp_->setValue(KP_DEFAULT);
    spinbox_kp_->setDecimals(4);
    params_layout->addWidget(spinbox_kp_);

    // Ki
    params_layout->addWidget(new QLabel("Ki:"));
    spinbox_ki_ = new QDoubleSpinBox();
    spinbox_ki_->setRange(KI_MIN, KI_MAX);
    spinbox_ki_->setSingleStep(KI_STEP);
    spinbox_ki_->setValue(KI_DEFAULT);
    spinbox_ki_->setDecimals(4);
    params_layout->addWidget(spinbox_ki_);

    // Kd
    params_layout->addWidget(new QLabel("Kd:"));
    spinbox_kd_ = new QDoubleSpinBox();
    spinbox_kd_->setRange(KD_MIN, KD_MAX);
    spinbox_kd_->setSingleStep(KD_STEP);
    spinbox_kd_->setValue(KD_DEFAULT);
    spinbox_kd_->setDecimals(4);
    params_layout->addWidget(spinbox_kd_);

    // Setpoint
    params_layout->addWidget(new QLabel("Setpoint:"));
    spinbox_setpoint_ = new QDoubleSpinBox();
    spinbox_setpoint_->setRange(SETPOINT_MIN, SETPOINT_MAX);
    spinbox_setpoint_->setSingleStep(SETPOINT_STEP);
    spinbox_setpoint_->setValue(SETPOINT_DEFAULT);
    spinbox_setpoint_->setDecimals(2);
    params_layout->addWidget(spinbox_setpoint_);

    params_layout->addStretch();

    controls_layout->addWidget(group_params);

    // Grupo de configuración
    QGroupBox *group_config = new QGroupBox("Configuración");
    QHBoxLayout *config_layout = new QHBoxLayout(group_config);

    config_layout->addWidget(new QLabel("Tipo de entrada:"));
    combo_signal_type_ = new QComboBox();
    combo_signal_type_->addItem("Escalón", 0);
    combo_signal_type_->addItem("Rampa/Triangular", 1);
    combo_signal_type_->addItem("Senoidal", 2);
    config_layout->addWidget(combo_signal_type_);

    button_send_ = new QPushButton("Enviar Parámetros");
    button_send_->setStyleSheet("QPushButton { background-color: #4CAF50; color: white; font-weight: bold; padding: 8px; }");
    config_layout->addWidget(button_send_);

    button_reset_ = new QPushButton("Restaurar Valores");
    button_reset_->setStyleSheet("QPushButton { background-color: #2196F3; color: white; padding: 8px; }");
    config_layout->addWidget(button_reset_);

    config_layout->addStretch();

    controls_layout->addWidget(group_config);
    controls_layout->addStretch();

    splitter->addWidget(controls_widget);

    // Configurar proporciones del splitter (70% gráficas, 30% controles)
    splitter->setStretchFactor(0, 7);
    splitter->setStretchFactor(1, 3);

    main_layout->addWidget(splitter);
    setCentralWidget(central_widget);
}

void MainWindow::setupCharts() {
    QWidget *central = centralWidget();
    QVBoxLayout *main_layout = qobject_cast<QVBoxLayout*>(central->layout());
    QSplitter *splitter = qobject_cast<QSplitter*>(main_layout->itemAt(0)->widget());
    QWidget *charts_widget = splitter->widget(0);
    QGridLayout *charts_layout = qobject_cast<QGridLayout*>(charts_widget->layout());

    // Limpiar layout anterior
    while (QLayoutItem *item = charts_layout->takeAt(0)) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    // Colores para las gráficas
    chart_colors_[0] = QColor(0, 0, 255);      // Azul
    chart_colors_[1] = QColor(255, 0, 0);      // Rojo
    chart_colors_[2] = QColor(0, 128, 0);      // Verde
    chart_colors_[3] = QColor(255, 165, 0);    // Naranja
    chart_colors_[4] = QColor(128, 0, 128);    // Púrpura
    chart_colors_[5] = QColor(0, 255, 255);    // Cian

    // Etiquetas de gráficas
    QString chart_titles[NUM_CHARTS] = {
        "Referencia",
        "Acción de Control",
        "Salida"
#if NUM_CHARTS > 3
        , "Error"
#endif
#if NUM_CHARTS > 4
        , "Salida AD"
#endif
#if NUM_CHARTS > 5
        , "Salida DA"
#endif
    };

    int row = 0, col = 0;
    for (int i = 0; i < NUM_CHARTS; i++) {
        // Crear serie de línea
        series_[i] = std::make_unique<QLineSeries>();
        series_[i]->setName(chart_titles[i]);

        // Crear gráfica
        charts_[i] = std::make_unique<QChart>();
        charts_[i]->setTitle(chart_titles[i]);
        charts_[i]->addSeries(series_[i].get());
        charts_[i]->setAnimationOptions(QChart::NoAnimation);
        charts_[i]->legend()->setVisible(true);
        charts_[i]->legend()->setAlignment(Qt::AlignBottom);

        // Ejes
        charts_[i]->createDefaultAxes();
        auto axes_x = charts_[i]->axisX();
        auto axes_y = charts_[i]->axisY();

        if (axes_x) {
            axes_x->setRange(0, 100);
            axes_x->setTitleText("Tiempo (s)");
        }
        if (axes_y) {
            axes_y->setRange(VALUE_MIN, VALUE_MAX);
            axes_y->setTitleText("Valor");
        }

        // Vista de gráfica
        chart_views_[i] = std::make_unique<QChartView>(charts_[i].get());
        chart_views_[i]->setRenderHint(QPainter::Antialiasing);

        // Añadir a layout
        charts_layout->addWidget(chart_views_[i].get(), row, col);

        col++;
        if (col >= 3) {
            col = 0;
            row++;
        }
    }
}

void MainWindow::setupControls() {
    // Los controles ya se crean en setupUI()
}

void MainWindow::setupConnections() {
    connect(button_send_, &QPushButton::clicked, this, &MainWindow::onSendParams);
    connect(button_reset_, &QPushButton::clicked, this, &MainWindow::onResetDefaults);
}

void MainWindow::onTimerUpdate() {
    DataMessage msg;

    // Intentar recibir mensaje (no bloqueante)
    if (comm_->receiveData(msg)) {
        // Actualizar series con nuevos datos
        for (int i = 0; i < msg.num_values && i < NUM_CHARTS; i++) {
            // Agregar punto a la serie
            series_[i]->append(msg.timestamp, msg.values[i]);

            // Limitar número de puntos (buffer circular)
            if (series_[i]->count() > MAX_DATA_POINTS) {
                series_[i]->removePoints(0, series_[i]->count() - MAX_DATA_POINTS);
            }
        }

        // Actualizar rangos de ejes X
        for (int i = 0; i < NUM_CHARTS; i++) {
            if (series_[i]->count() > 0) {
                auto axes_x = charts_[i]->axisX();
                if (axes_x) {
                    double max_time = msg.timestamp + 10.0;  // Mostrar 10s adelante
                    double min_time = std::max(0.0, msg.timestamp - 100.0);
                    axes_x->setRange(min_time, max_time);
                }
            }
        }

        message_count_++;
        last_timestamp_ = msg.timestamp;

        updateStatusBar();
    }
}

void MainWindow::onSendParams() {
    ParamsMessage msg;
    msg.Kp = spinbox_kp_->value();
    msg.Ki = spinbox_ki_->value();
    msg.Kd = spinbox_kd_->value();
    msg.setpoint = spinbox_setpoint_->value();
    msg.signal_type = combo_signal_type_->currentIndex();

    // Timestamp en milisegundos
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    msg.timestamp = (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);

    if (comm_->sendParams(msg)) {
        statusBar()->showMessage("✓ Parámetros enviados correctamente", 2000);
    } else {
        statusBar()->showMessage("✗ Error al enviar parámetros", 2000);
    }
}

void MainWindow::onResetDefaults() {
    spinbox_kp_->setValue(KP_DEFAULT);
    spinbox_ki_->setValue(KI_DEFAULT);
    spinbox_kd_->setValue(KD_DEFAULT);
    spinbox_setpoint_->setValue(SETPOINT_DEFAULT);
    combo_signal_type_->setCurrentIndex(0);

    statusBar()->showMessage("Valores restaurados a defaults", 1000);
}

void MainWindow::updateStatusBar() {
    label_status_->setText("✓ Conectado");
    label_message_count_->setText(QString("Mensajes: %1").arg(message_count_));
    label_last_update_->setText(
        QString("Última actualización: %1s").arg(last_timestamp_, 0, 'f', 1)
    );
}
