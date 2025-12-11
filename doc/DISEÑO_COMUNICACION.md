# Diseño de Comunicación - Sistema de Control PID

## Autoría

**Diseño pedagógico**: Corsino  
**Implementación**: GitHub Copilot  
**Tema**: IPC con POSIX Message Queues y serialización manual  
**Versión**: Diciembre 2024

---

## 1. Descripción General

### 1.1 Arquitectura de Comunicación

**Tecnología**: Colas de mensajes POSIX (`mqueue.h`)

**Motivo de elección**:
- Comunicación IPC local eficiente
- API POSIX estándar (C)
- Más simple que sockets para comunicación local
- Adecuado para contexto educativo (OOP C++ + POSIX)
- Gestión automática de cola y sincronización
- No requiere gestión de conexiones como TCP

**Topología**:
```
┌─────────────────────┐           ┌─────────────────────┐
│                     │           │                     │
│  PROCESO EXTERNO    │           │   INTERFAZ GRÁFICO  │
│  (Sistema Control)  │           │   (Aplicación Qt)   │
│                     │           │                     │
│  - Genera datos     │  ══════>  │  - Visualiza datos  │
│  - Recibe params    │  <══════  │  - Envía parámetros │
│                     │           │                     │
└─────────────────────┘           └─────────────────────┘
         │                                   │
         │                                   │
         └──────> /mq_data_to_gui ───────────┘
         └─────── /mq_params_to_proc <───────┘
```

**Dos colas de mensajes**:
1. `/mq_data_to_gui`: Proceso → GUI (datos de visualización)
2. `/mq_params_to_proc`: GUI → Proceso (parámetros PID)

---

## 2. Especificación de Colas

### 2.1 Cola de Datos (`/mq_data_to_gui`)

**Propósito**: Enviar datos de visualización desde el proceso de control a la GUI

**Configuración**:
```c
#define MQ_DATA_NAME        "/mq_data_to_gui"
#define MQ_DATA_MAXMSG      10              // Máximo mensajes en cola
#define MQ_DATA_MSGSIZE     64              // Tamaño máximo mensaje (bytes, 57 + margen)
#define MQ_DATA_FLAGS       O_CREAT | O_RDWR | O_NONBLOCK
#define MQ_DATA_MODE        0644
```

**Características**:
- **Productor**: Proceso externo (sistema de control)
- **Consumidor**: GUI (aplicación Qt)
- **Modo**: No bloqueante (O_NONBLOCK) para evitar bloqueos en GUI
- **Prioridad**: Baja (0) - datos en tiempo real, se pueden descartar si cola llena

---

### 2.2 Cola de Parámetros (`/mq_params_to_proc`)

**Propósito**: Enviar parámetros PID desde la GUI al proceso de control

**Configuración**:
```c
#define MQ_PARAMS_NAME      "/mq_params_to_proc"
#define MQ_PARAMS_MAXMSG    5               // Máximo mensajes en cola
#define MQ_PARAMS_MSGSIZE   64              // Tamaño máximo mensaje (bytes, 37 + margen)
#define MQ_PARAMS_FLAGS     O_CREAT | O_RDWR | O_NONBLOCK
#define MQ_PARAMS_MODE      0644
```

**Características**:
- **Productor**: GUI (aplicación Qt)
- **Consumidor**: Proceso externo (sistema de control)
- **Modo**: No bloqueante
- **Prioridad**: Alta (10) - parámetros críticos, no descartar

---

## 3. Formato de Mensajes

### 3.1 Mensaje de Datos (GUI visualización)

**Estructura en C/C++**:
```cpp
// Estructura de datos (NO se envía directamente, se serializa)
struct DataMessage {
    double values[6];       // Hasta 6 valores (máximo en modo debug)
    double timestamp;       // Marca temporal (segundos)
    uint8_t num_values;     // Número de valores válidos (3 o 6)
};
```

**Tamaño serializado**: `6*8 + 8 + 1 = 57 bytes` (SIN padding - serialización manual)

**Serialización**: Manual a bytes (evita problemas de padding entre diferentes opciones de compilación)

**Funciones de serialización/deserialización**:
```cpp
// Serializar DataMessage a buffer de bytes
size_t serializeDataMessage(const DataMessage& msg, uint8_t* buffer) {
    size_t offset = 0;
    
    // Serializar values[6]
    for (int i = 0; i < 6; i++) {
        memcpy(buffer + offset, &msg.values[i], sizeof(double));
        offset += sizeof(double);
    }
    
    // Serializar timestamp
    memcpy(buffer + offset, &msg.timestamp, sizeof(double));
    offset += sizeof(double);
    
    // Serializar num_values
    buffer[offset] = msg.num_values;
    offset += sizeof(uint8_t);
    
    return offset;  // Retorna 57 bytes
}

// Deserializar buffer de bytes a DataMessage
size_t deserializeDataMessage(const uint8_t* buffer, DataMessage& msg) {
    size_t offset = 0;
    
    // Deserializar values[6]
    for (int i = 0; i < 6; i++) {
        memcpy(&msg.values[i], buffer + offset, sizeof(double));
        offset += sizeof(double);
    }
    
    // Deserializar timestamp
    memcpy(&msg.timestamp, buffer + offset, sizeof(double));
    offset += sizeof(double);
    
    // Deserializar num_values
    msg.num_values = buffer[offset];
    offset += sizeof(uint8_t);
    
    return offset;  // Retorna 57 bytes
}
```

**Ejemplo de uso**:
```cpp
DataMessage msg;
msg.values[0] = referencia;
msg.values[1] = accion_control;
msg.values[2] = salida;
msg.timestamp = tiempo_actual;
msg.num_values = 3;  // Modo simple

// Serializar a buffer
uint8_t buffer[64];
size_t msg_size = serializeDataMessage(msg, buffer);

// Enviar buffer serializado
mq_send(mq_data, (char*)buffer, msg_size, 0);
```

**Nota**: El número de secuencia se genera **en el lado de la GUI** al recibir, no en el proceso externo.

---

### 3.2 Mensaje de Parámetros (Control PID)

**Estructura en C/C++**:
```cpp
// Estructura de parámetros (NO se envía directamente, se serializa)
struct ParamsMessage {
    double Kp;
    double Ki;
    double Kd;
    double setpoint;
    uint8_t signal_type;    // 0=Escalón, 1=Rampa, 2=Senoidal
    uint32_t timestamp;     // Marca temporal del envío (milisegundos desde epoch)
                            // NOTA: Diferente del timestamp de datos (que está en segundos)
};
```

**Tamaño serializado**: `4*8 + 1 + 4 = 37 bytes` (SIN padding - serialización manual)

**Funciones de serialización/deserialización**:
```cpp
// Serializar ParamsMessage a buffer de bytes
size_t serializeParamsMessage(const ParamsMessage& msg, uint8_t* buffer) {
    size_t offset = 0;
    
    // Serializar Kp
    memcpy(buffer + offset, &msg.Kp, sizeof(double));
    offset += sizeof(double);
    
    // Serializar Ki
    memcpy(buffer + offset, &msg.Ki, sizeof(double));
    offset += sizeof(double);
    
    // Serializar Kd
    memcpy(buffer + offset, &msg.Kd, sizeof(double));
    offset += sizeof(double);
    
    // Serializar setpoint
    memcpy(buffer + offset, &msg.setpoint, sizeof(double));
    offset += sizeof(double);
    
    // Serializar signal_type
    buffer[offset] = msg.signal_type;
    offset += sizeof(uint8_t);
    
    // Serializar timestamp
    memcpy(buffer + offset, &msg.timestamp, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    
    return offset;  // Retorna 37 bytes
}

// Deserializar buffer de bytes a ParamsMessage
size_t deserializeParamsMessage(const uint8_t* buffer, ParamsMessage& msg) {
    size_t offset = 0;
    
    // Deserializar Kp
    memcpy(&msg.Kp, buffer + offset, sizeof(double));
    offset += sizeof(double);
    
    // Deserializar Ki
    memcpy(&msg.Ki, buffer + offset, sizeof(double));
    offset += sizeof(double);
    
    // Deserializar Kd
    memcpy(&msg.Kd, buffer + offset, sizeof(double));
    offset += sizeof(double);
    
    // Deserializar setpoint
    memcpy(&msg.setpoint, buffer + offset, sizeof(double));
    offset += sizeof(double);
    
    // Deserializar signal_type
    msg.signal_type = buffer[offset];
    offset += sizeof(uint8_t);
    
    // Deserializar timestamp
    memcpy(&msg.timestamp, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    
    return offset;  // Retorna 37 bytes
}
```

**Ejemplo de uso**:
```cpp
ParamsMessage msg;
msg.Kp = 1.5;
msg.Ki = 0.3;
msg.Kd = 0.1;
msg.setpoint = 25.0;
msg.signal_type = 0;  // Escalón

// Timestamp en milisegundos (diferente del timestamp de datos)
struct timespec ts;
clock_gettime(CLOCK_REALTIME, &ts);
msg.timestamp = (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);

// Serializar a buffer
uint8_t buffer[64];
size_t msg_size = serializeParamsMessage(msg, buffer);

// Enviar buffer serializado
mq_send(mq_params, (char*)buffer, msg_size, 10);  // Prioridad 10
```

---

## 4. API de Comunicación

### 4.1 Inicialización

**Función para abrir colas** (común para ambos procesos):

```cpp
// comm.h
#include <mqueue.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <cstdint>
#include <cstring>

// Forward declarations de estructuras
struct DataMessage;
struct ParamsMessage;

// Funciones de serialización (declaradas en comm.h, implementadas en comm.cpp)
size_t serializeDataMessage(const DataMessage& msg, uint8_t* buffer);
size_t deserializeDataMessage(const uint8_t* buffer, DataMessage& msg);
size_t serializeParamsMessage(const ParamsMessage& msg, uint8_t* buffer);
size_t deserializeParamsMessage(const uint8_t* buffer, ParamsMessage& msg);

class MQueueComm {
public:
    // Constructor/Destructor
    MQueueComm();
    ~MQueueComm();
    
    // Inicialización
    bool initDataQueue(bool as_sender);      // true=sender (proceso), false=receiver (GUI)
    bool initParamsQueue(bool as_sender);    // true=sender (GUI), false=receiver (proceso)
    
    // Envío (serializa internamente)
    bool sendData(const DataMessage& msg);
    bool sendParams(const ParamsMessage& msg);
    
    // Recepción (deserializa internamente)
    bool receiveData(DataMessage& msg);
    bool receiveParams(ParamsMessage& msg);
    
    // Limpieza
    void closeQueues();
    
private:
    mqd_t mq_data_;
    mqd_t mq_params_;
    uint32_t sequence_counter_;  // Para generar sequence en GUI
};
```

**Implementación de inicialización**:

```cpp
// comm.cpp
#include "comm.h"
#include <cstring>
#include <iostream>

MQueueComm::MQueueComm() 
    : mq_data_(-1), mq_params_(-1), sequence_counter_(0) {
}

MQueueComm::~MQueueComm() {
    closeQueues();
}

bool MQueueComm::initDataQueue(bool as_sender) {
    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = MQ_DATA_MAXMSG;
    attr.mq_msgsize = MQ_DATA_MSGSIZE;
    attr.mq_curmsgs = 0;
    
    int flags = as_sender ? (O_WRONLY | O_CREAT) : (O_RDONLY | O_CREAT | O_NONBLOCK);
    
    mq_data_ = mq_open(MQ_DATA_NAME, flags, MQ_DATA_MODE, &attr);
    if (mq_data_ == (mqd_t)-1) {
        perror("mq_open data queue");
        return false;
    }
    return true;
}

bool MQueueComm::initParamsQueue(bool as_sender) {
    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = MQ_PARAMS_MAXMSG;
    attr.mq_msgsize = MQ_PARAMS_MSGSIZE;
    attr.mq_curmsgs = 0;
    
    int flags = as_sender ? (O_WRONLY | O_CREAT) : (O_RDONLY | O_CREAT | O_NONBLOCK);
    
    mq_params_ = mq_open(MQ_PARAMS_NAME, flags, MQ_PARAMS_MODE, &attr);
    if (mq_params_ == (mqd_t)-1) {
        perror("mq_open params queue");
        return false;
    }
    return true;
}
```

---

### 4.2 Envío de Mensajes (con serialización)

```cpp
bool MQueueComm::sendData(const DataMessage& msg) {
    if (mq_data_ == (mqd_t)-1) {
        return false;
    }
    
    // Serializar mensaje a buffer
    uint8_t buffer[MQ_DATA_MSGSIZE];
    size_t msg_size = serializeDataMessage(msg, buffer);
    
    // Enviar buffer serializado
    int ret = mq_send(mq_data_, (const char*)buffer, msg_size, 0);
    if (ret == -1) {
        if (errno == EAGAIN) {
            // Cola llena - descartar mensaje (datos en tiempo real)
            std::cerr << "Warning: Data queue full, message discarded\n";
            return false;
        }
        perror("mq_send data");
        return false;
    }
    return true;
}

bool MQueueComm::sendParams(const ParamsMessage& msg) {
    if (mq_params_ == (mqd_t)-1) {
        return false;
    }
    
    // Serializar mensaje a buffer
    uint8_t buffer[MQ_PARAMS_MSGSIZE];
    size_t msg_size = serializeParamsMessage(msg, buffer);
    
    // Enviar buffer serializado
    int ret = mq_send(mq_params_, (const char*)buffer, msg_size, 10);  // Prioridad alta
    if (ret == -1) {
        perror("mq_send params");
        return false;
    }
    return true;
}
```

---

### 4.3 Recepción de Mensajes (con deserialización)

```cpp
bool MQueueComm::receiveData(DataMessage& msg) {
    if (mq_data_ == (mqd_t)-1) {
        return false;
    }
    
    uint8_t buffer[MQ_DATA_MSGSIZE];
    ssize_t bytes = mq_receive(mq_data_, (char*)buffer, MQ_DATA_MSGSIZE, NULL);
    
    if (bytes == -1) {
        if (errno == EAGAIN) {
            // No hay mensajes disponibles (cola vacía)
            return false;
        }
        perror("mq_receive data");
        return false;
    }
    
    // Deserializar buffer a mensaje
    size_t expected_size = deserializeDataMessage(buffer, msg);
    
    if (bytes != (ssize_t)expected_size) {
        std::cerr << "Warning: Received " << bytes << " bytes, expected " 
                  << expected_size << " bytes\n";
    }
    
    sequence_counter_++;  // Generar secuencia en GUI
    return true;
}

bool MQueueComm::receiveParams(ParamsMessage& msg) {
    if (mq_params_ == (mqd_t)-1) {
        return false;
    }
    
    uint8_t buffer[MQ_PARAMS_MSGSIZE];
    ssize_t bytes = mq_receive(mq_params_, (char*)buffer, MQ_PARAMS_MSGSIZE, NULL);
    
    if (bytes == -1) {
        if (errno == EAGAIN) {
            // No hay mensajes disponibles
            return false;
        }
        perror("mq_receive params");
        return false;
    }
    
    // Deserializar buffer a mensaje
    size_t expected_size = deserializeParamsMessage(buffer, msg);
    
    if (bytes != (ssize_t)expected_size) {
        std::cerr << "Warning: Received " << bytes << " bytes, expected " 
                  << expected_size << " bytes\n";
    }
    
    return true;
}
```

---

### 4.4 Limpieza

```cpp
void MQueueComm::closeQueues() {
    if (mq_data_ != (mqd_t)-1) {
        mq_close(mq_data_);
        mq_data_ = (mqd_t)-1;
    }
    
    if (mq_params_ != (mqd_t)-1) {
        mq_close(mq_params_);
        mq_params_ = (mqd_t)-1;
    }
}

// Función auxiliar para eliminar colas (llamar al finalizar procesos)
void cleanupQueues() {
    mq_unlink(MQ_DATA_NAME);
    mq_unlink(MQ_PARAMS_NAME);
}
```

---

## 5. Integración con GUI (Qt)

### 5.1 Recepción Asíncrona con QTimer

**Opción recomendada**: Polling periódico con `QTimer`

```cpp
// mainwindow.h
class MainWindow : public QMainWindow {
    Q_OBJECT
    
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
private slots:
    void onTimerUpdate();      // Llamado periódicamente
    void onSendParams();       // Botón "Enviar Parámetros"
    
private:
    MQueueComm comm_;
    QTimer* update_timer_;
    uint32_t sequence_counter_;
};

// mainwindow.cpp
MainWindow::MainWindow(QWidget *parent) 
    : QMainWindow(parent), sequence_counter_(0) {
    
    // Inicializar comunicación
    comm_.initDataQueue(false);     // GUI recibe datos
    comm_.initParamsQueue(true);    // GUI envía parámetros
    
    // Timer para polling de mensajes (sincronizado con CHART_UPDATE_MS)
    update_timer_ = new QTimer(this);
    connect(update_timer_, &QTimer::timeout, this, &MainWindow::onTimerUpdate);
    update_timer_->start(CHART_UPDATE_MS);  // e.g., 100ms
}

void MainWindow::onTimerUpdate() {
    DataMessage msg;
    
    // Intentar recibir mensaje (no bloqueante)
    if (comm_.receiveData(msg)) {
        // Procesar datos y actualizar gráficas
        for (int i = 0; i < msg.num_values && i < NUM_CHARTS; i++) {
            // Agregar punto a la serie correspondiente
            chart_series_[i]->append(msg.timestamp, msg.values[i]);
        }
        
        sequence_counter_++;
        // Actualizar barra de estado
        statusBar()->showMessage(
            QString("Datos: %1 puntos | Última actualización: %2s")
            .arg(sequence_counter_)
            .arg(msg.timestamp, 0, 'f', 2)
        );
    }
}

void MainWindow::onSendParams() {
    ParamsMessage msg;
    msg.Kp = spinbox_kp_->value();
    msg.Ki = spinbox_ki_->value();
    msg.Kd = spinbox_kd_->value();
    msg.setpoint = spinbox_setpoint_->value();
    msg.signal_type = combo_signal_->currentIndex();
    
    // Timestamp en milisegundos desde epoch
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    msg.timestamp = (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
    
    if (comm_.sendParams(msg)) {
        statusBar()->showMessage("Parámetros enviados correctamente", 2000);
    } else {
        statusBar()->showMessage("Error al enviar parámetros", 2000);
    }
}
```

---

## 6. Integración con Proceso Externo

### 6.1 Ejemplo de Proceso de Control

```cpp
// control_process.cpp
#include "comm.h"
#include <unistd.h>
#include <signal.h>

volatile bool running = true;

void signal_handler(int sig) {
    running = false;
}

int main() {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    MQueueComm comm;
    
    // Proceso envía datos, recibe parámetros
    if (!comm.initDataQueue(true)) {
        return 1;
    }
    if (!comm.initParamsQueue(false)) {
        return 1;
    }
    
    // Parámetros PID actuales (usando double)
    double Kp = 1.0, Ki = 0.5, Kd = 0.2, setpoint = 0.0;
    uint8_t signal_type = 0;
    
    double tiempo = 0.0;
    const double dt = 0.1;  // Período de muestreo (100ms = 0.1s)
    
    while (running) {
        // Verificar si hay nuevos parámetros
        ParamsMessage params_msg;
        if (comm.receiveParams(params_msg)) {
            Kp = params_msg.Kp;
            Ki = params_msg.Ki;
            Kd = params_msg.Kd;
            setpoint = params_msg.setpoint;
            signal_type = params_msg.signal_type;
            printf("Parámetros actualizados: Kp=%.2f, Ki=%.2f, Kd=%.2f, SP=%.2f\n",
                   Kp, Ki, Kd, setpoint);
        }
        
        // Simular sistema de control (ejemplo simple)
        DataMessage data_msg;
        
        // Generar referencia según tipo de señal
        double referencia = 0.0;
        switch (signal_type) {
            case 0: // Escalón
                referencia = setpoint;
                break;
            case 1: // Rampa
                referencia = setpoint * tiempo / 10.0;
                break;
            case 2: // Senoidal
                referencia = setpoint * sin(2.0 * M_PI * 0.1 * tiempo);
                break;
        }
        
        // Simular sistema (ejemplo simplificado)
        static double salida = 0.0;
        double error = referencia - salida;
        double accion_control = Kp * error;  // PID simplificado
        salida += accion_control * dt;
        
        // Preparar mensaje (timestamp en segundos)
        data_msg.values[0] = referencia;
        data_msg.values[1] = accion_control;
        data_msg.values[2] = salida;
        data_msg.timestamp = tiempo;  // En segundos
        data_msg.num_values = 3;
        
        // Enviar datos (serialización automática en sendData)
        comm.sendData(data_msg);
        
        // Esperar período de muestreo
        usleep((int)(dt * 1000000));  // dt en microsegundos
        tiempo += dt;
    }
    
    comm.closeQueues();
    cleanupQueues();
    
    return 0;
}
```

---

## 7. Manejo de Errores y Casos Especiales

### 7.1 Cola Llena (Datos)

**Problema**: El proceso genera datos más rápido de lo que la GUI puede consumir.

**Solución**:
- Usar `O_NONBLOCK` en ambos extremos
- Si `mq_send` retorna `EAGAIN`, descartar mensaje (datos en tiempo real)
- Incrementar `MQ_DATA_MAXMSG` si es necesario

### 7.2 Detección de Pérdida de Mensajes

**Enfoque**: Contador de secuencia en GUI

```cpp
void MainWindow::onTimerUpdate() {
    DataMessage msg;
    
    if (comm_.receiveData(msg)) {
        uint32_t expected = sequence_counter_ + 1;
        
        // Detectar pérdida (si fuera necesario rastrear desde proceso)
        // Por ahora, simplemente contamos mensajes recibidos
        
        sequence_counter_++;
        // ... procesar mensaje
    }
}
```

### 7.3 Timeout de Recepción

```cpp
struct timespec timeout;
timeout.tv_sec = 1;   // 1 segundo
timeout.tv_nsec = 0;

ssize_t bytes = mq_timedreceive(mq_data_, buffer, MQ_DATA_MSGSIZE, NULL, &timeout);
if (bytes == -1) {
    if (errno == ETIMEDOUT) {
        // No hay datos en 1 segundo - posible desconexión
        statusBar()->showMessage("Sin datos del proceso", 2000);
    }
}
```

### 7.4 Limpieza al Finalizar

**Importante**: Llamar `mq_unlink()` solo una vez (por ejemplo, en el proceso que finaliza último)

```cpp
// En destructor de aplicación principal
MainWindow::~MainWindow() {
    comm_.closeQueues();
    // Solo si es la aplicación principal:
    cleanupQueues();  // mq_unlink
}
```

---

## 8. Compilación y Enlace

### 8.1 Flags de Compilación

**Para código C/C++**:
```bash
g++ -o control_process control_process.cpp comm.cpp -lrt -pthread
```

**Para Qt (en `.pro` file)**:
```qmake
QT += core gui widgets charts

LIBS += -lrt -pthread

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    comm.cpp

HEADERS += \
    mainwindow.h \
    comm.h \
    config.h
```

### 8.2 Permisos

Las colas de mensajes POSIX requieren permisos. Asegurarse de que:
- Usuario tiene permisos de lectura/escritura
- Configurar `MQ_DATA_MODE` y `MQ_PARAMS_MODE` apropiadamente (e.g., `0644`)

---

## 9. Testing y Depuración

### 9.1 Verificar Colas Activas

```bash
# Listar colas de mensajes
ls -l /dev/mqueue/

# Ver información de una cola
cat /dev/mqueue/mq_data_to_gui
```

### 9.2 Limpiar Colas Manualmente

```bash
# Eliminar colas manualmente (si procesos terminan abruptamente)
rm /dev/mqueue/mq_data_to_gui
rm /dev/mqueue/mq_params_to_proc
```

### 9.3 Programa de Prueba

```cpp
// test_send.cpp - Enviar mensajes de prueba
int main() {
    MQueueComm comm;
    comm.initDataQueue(true);
    
    for (int i = 0; i < 10; i++) {
        DataMessage msg;
        msg.values[0] = i * 1.0f;
        msg.values[1] = i * 2.0f;
        msg.values[2] = i * 3.0f;
        msg.timestamp = i * 0.1f;
        msg.num_values = 3;
        
        comm.sendData(msg);
        printf("Sent message %d\n", i);
        usleep(100000);  // 100ms
    }
    
    comm.closeQueues();
    return 0;
}
```

---

## 10. Ventajas de POSIX Message Queues vs Sockets

**Ventajas para este proyecto**:

| Característica | Message Queues | Sockets TCP |
|----------------|----------------|-------------|
| **Simplicidad de API** | ✅ Alta (mq_send/mq_receive) | ❌ Compleja (socket, bind, listen, accept) |
| **Gestión de conexión** | ✅ Automática | ❌ Manual (estado, reconexión) |
| **Comunicación local** | ✅ Optimizada | ⚠️ Overhead de red |
| **Cola automática** | ✅ Integrada | ❌ Implementar manualmente |
| **Sincronización** | ✅ Built-in | ❌ Requiere locks/semáforos |
| **Contexto educativo** | ✅ POSIX IPC directo | ⚠️ Más complejo |
| **Comunicación remota** | ❌ Solo local | ✅ Soportada |

**Conclusión**: Para este proyecto educativo con comunicación local, message queues POSIX son la elección óptima.

---

## 11. Archivo de Configuración de Comunicación

**Ubicación**: `src/comm_config.h`

```cpp
#ifndef COMM_CONFIG_H
#define COMM_CONFIG_H

// =====================================================
// CONFIGURACIÓN DE COMUNICACIÓN (POSIX MESSAGE QUEUES)
// =====================================================

// === NOMBRES DE COLAS ===
#define MQ_DATA_NAME        "/mq_data_to_gui"
#define MQ_PARAMS_NAME      "/mq_params_to_proc"

// === CONFIGURACIÓN COLA DE DATOS ===
#define MQ_DATA_MAXMSG      10              // Máximo mensajes en cola
#define MQ_DATA_MSGSIZE     64              // Tamaño máximo mensaje (57 bytes + margen)
#define MQ_DATA_MODE        0644            // Permisos

// === CONFIGURACIÓN COLA DE PARÁMETROS ===
#define MQ_PARAMS_MAXMSG    5               // Máximo mensajes en cola
#define MQ_PARAMS_MSGSIZE   64              // Tamaño máximo mensaje (37 bytes + margen)
#define MQ_PARAMS_MODE      0644            // Permisos

// === PRIORIDADES ===
#define MQ_PRIORITY_DATA    0               // Baja prioridad (datos en tiempo real)
#define MQ_PRIORITY_PARAMS  10              // Alta prioridad (parámetros críticos)

// === TIMEOUTS ===
#define MQ_RECEIVE_TIMEOUT_SEC  1           // Timeout recepción (segundos)

#endif // COMM_CONFIG_H
```

---

## 12. Próximos Pasos

**Implementación recomendada**:

1. ✅ Crear `comm_config.h` con configuración
2. ✅ Implementar clase `MQueueComm` (comm.h/comm.cpp)
3. ✅ Crear programa de prueba simple (enviar/recibir)
4. ✅ Integrar con GUI Qt (QTimer polling)
5. ✅ Implementar proceso de control de ejemplo
6. ✅ Testing y depuración
7. ⏭️ *Versión futura*: Migrar a sockets TCP para comunicación remota

---

**Notas para alumnos**:
- **Importancia de serialización manual**: Evita problemas de padding entre diferentes opciones de compilación
- **Diferencia de timestamps**: Datos usan `double` en segundos, parámetros usan `uint32_t` en milisegundos
- Estudiar API POSIX message queues: `man mq_overview`
- Familiarizarse con `mq_open`, `mq_send`, `mq_receive`, `mq_close`, `mq_unlink`
- Entender diferencia entre comunicación bloqueante y no bloqueante
- Practicar manejo de errores con `errno` y `perror()`
- **Ejercicio**: Implementar funciones de serialización/deserialización paso a paso
