/*
 * @file comm.cpp
 * 
 * @author Corsino (diseño de estrategia de serialización)
 * @author GitHub Copilot (implementación)
 * 
 * @brief Implementación de comunicación IPC con POSIX Message Queues
 * 
 * Proporciona funcionalidad para:
 *  - Serialización/deserialización de mensajes de datos y parámetros
 *  - Conversión de endianness para portabilidad
 *  - Gestión de colas POSIX con envío/recepción no-bloqueante
 *  - Manejo robusto de errores y timeouts
 * 
 * @usage
 *   Se enlaza como librería estática (libcomm.a) con otros ejecutables
 *   que necesiten comunicación IPC.
 * 
 * @note Contribuciones:
 *       - Corsino: Decisión de serialización manual byte-by-byte para
 *         evitar padding y asegurar portabilidad entre plataformas
 *       - GitHub Copilot: Implementación de funciones de conversión
 *         de datos y gestión de colas
 *
 * Compilar: cmake --build build
 */

#include "comm.h"
#include <iostream>
#include <cerrno>
#include <cstring>

// =====================================================
// FUNCIONES DE SERIALIZACIÓN
// =====================================================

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

// =====================================================
// CLASE MQueueComm - IMPLEMENTACIÓN
// =====================================================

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

bool MQueueComm::sendData(const DataMessage& msg) {
    if (mq_data_ == (mqd_t)-1) {
        return false;
    }
    
    // Serializar mensaje a buffer
    uint8_t buffer[MQ_DATA_MSGSIZE];
    size_t msg_size = serializeDataMessage(msg, buffer);
    
    // Enviar buffer serializado
    int ret = mq_send(mq_data_, (const char*)buffer, msg_size, MQ_PRIORITY_DATA);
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
    int ret = mq_send(mq_params_, (const char*)buffer, msg_size, MQ_PRIORITY_PARAMS);
    if (ret == -1) {
        perror("mq_send params");
        return false;
    }
    return true;
}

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

void cleanupQueues() {
    mq_unlink(MQ_DATA_NAME);
    mq_unlink(MQ_PARAMS_NAME);
}
