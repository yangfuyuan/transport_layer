#include <sys/ioctl.h>

#include <transport_layer/serial_transport.hpp>

namespace transport_layer {

static bool is_standard_baudrate(int baudrate) {
  // termios.h
  static const std::vector<int> standard_rates = {
      0,       50,      75,      110,     134,     150,     200,    300,
      600,     1200,    1800,    2400,    4800,    9600,    19200,  38400,
      57600,   115200,  230400,  460800,  500000,  576000,  921600, 1000000,
      1152000, 1500000, 2000000, 2500000, 3000000, 3500000, 4000000};

  for (auto rate : standard_rates) {
    if (rate == baudrate) return true;
  }
  return false;
}

static bool set_baudrate(std::shared_ptr<asio::serial_port> port,
                         int baudrate) {
#include <asm/termbits.h>
  if (is_standard_baudrate(baudrate)) {
    port->set_option(asio::serial_port_base::baud_rate(baudrate));
    return true;
  }

  // 非标准波特率，走 termios2
  int fd = port->native_handle();
  struct termios2 tio;
  if (ioctl(fd, TCGETS2, &tio)) {
    perror("TCGETS2");
    return false;
  }

  tio.c_cflag &= ~CBAUD;
  tio.c_cflag |= BOTHER;
  tio.c_ispeed = baudrate;
  tio.c_ospeed = baudrate;

  if (ioctl(fd, TCSETS2, &tio)) {
    perror("TCSETS2");
    return false;
  }
  return true;
}

SerialTransport::SerialTransport(const TransportConfig& config)
    : TransportInterface(config),
      m_port_config(config.port, config.flow_control, config.parity,
                    config.stop_bits) {
  m_serial_port = std::make_shared<asio::serial_port>(io_ctx_->ios());
}
SerialTransport::~SerialTransport() {
  try {
    if (m_serial_port && m_serial_port->is_open()) {
      asio::error_code ec;
      m_serial_port->close(ec);
      if (ec) {
        LOG(ERROR) << "[SerialTransport::~SerialTransport] close error: "
                   << ec.message();
      }
    }
  } catch (const std::exception& e) {
    LOG(ERROR) << "[SerialTransport::~SerialTransport] exception: " << e.what();
  } catch (...) {
    LOG(ERROR) << "[SerialTransport::~SerialTransport] unknown exception";
  }
}

void SerialTransport::open() {
  try {
    m_serial_port->open(device_name());
    m_serial_port->set_option(asio::serial_port_base::flow_control(
        m_port_config.get_flow_control_asio()));
    m_serial_port->set_option(
        asio::serial_port_base::parity(m_port_config.get_parity_asio()));
    m_serial_port->set_option(
        asio::serial_port_base::stop_bits(m_port_config.get_stop_bits_asio()));
    if (!set_baudrate(m_serial_port, device_port())) {
      close();
      LOG(ERROR) << "Failed to set baudrate: " << device_port()
                 << ", closing port";
    }
  } catch (const std::exception& e) {
    LOG(ERROR) << "Exception while opening/configuring serial port: "
               << e.what();
    close();
  }
}
void SerialTransport::close() {
  asio::error_code error;
  m_serial_port->close(error);
  if (error) {
    LOG(ERROR) << "[SerialTransport::close]: " << error.message();
  }
}
bool SerialTransport::isOpen() const { return m_serial_port->is_open(); }

size_t SerialTransport::available() const {
  int nbytes = 0;
  int fd = m_serial_port->native_handle();
  if (ioctl(fd, TIOCINQ, &nbytes) == -1) {
    perror("ioctl TIOCINQ failed");
    return 0;
  }
  return nbytes;
}
size_t SerialTransport::send(const std::vector<uint8_t>& buffer) {
  try {
    return m_serial_port->write_some(
        asio::buffer(buffer.data(), buffer.size()));
  } catch (const std::system_error& e) {
    LOG(ERROR) << "Serial write error: " << e.what()
               << " (code=" << e.code().value() << ")";
  } catch (const std::exception& e) {
    LOG(ERROR) << "Unexpected exception in send: " << e.what();
  } catch (...) {
    LOG(ERROR) << "Unknown exception in send";
  }
  return 0;
}
size_t SerialTransport::receive(std::vector<uint8_t>& buffer) {
  buffer.resize(m_recv_buffer_size);
  try {
    return m_serial_port->read_some(asio::buffer(buffer.data(), buffer.size()));
  } catch (const std::system_error& e) {
    LOG(ERROR) << "Serial read error: " << e.what()
               << " (code=" << e.code().value() << ")";
  } catch (const std::exception& e) {
    LOG(ERROR) << "Unexpected exception in receive: " << e.what();
  } catch (...) {
    LOG(ERROR) << "Unknown exception in receive";
  }
  return 0;
}
void SerialTransport::async_send(const std::vector<uint8_t>& buffer) {
  try {
    m_serial_port->async_write_some(
        asio::buffer(buffer),
        [this](std::error_code error, size_t bytes_transferred) {
          try {
            async_send_handler(error, bytes_transferred);
          } catch (const std::exception& e) {
            LOG(ERROR) << "Exception in async_send_handler: " << e.what();
          } catch (...) {
            LOG(ERROR) << "Unknown exception in async_send_handler";
          }
        });
  } catch (const std::exception& e) {
    LOG(ERROR) << "Exception when starting async_send: " << e.what();
  }
}
void SerialTransport::async_receive(Functor func) {
  m_func = std::move(func);
  try {
    m_serial_port->async_read_some(
        asio::buffer(m_recv_buffer),
        [this](std::error_code error, size_t bytes_transferred) {
          try {
            async_receive_handler(error, bytes_transferred);
          } catch (const std::exception& e) {
            LOG(ERROR) << "Exception in async_receive_handler: " << e.what();
          } catch (...) {
            LOG(ERROR) << "Unknown exception in async_receive_handler";
          }
        });
  } catch (const std::exception& e) {
    LOG(ERROR) << "Exception when starting async_receive: " << e.what();
  }
}

bool SerialTransport::send_break() {
  bool break_sent = false;
  if (isOpen()) {
    m_serial_port->send_break();
    break_sent = true;
  }
  return break_sent;
}

void SerialTransport::async_send_handler(const asio::error_code& error,
                                         size_t bytes_transferred) {
  (void)bytes_transferred;
  if (error) {
    LOG(ERROR) << "[SerialTransport::async_send_handler]: " << error.message();

    return;
  }
}

void SerialTransport::async_receive_handler(const asio::error_code& error,
                                            size_t bytes_transferred) {
  if (error) {
    LOG(ERROR) << "[SerialTransport::async_receive_handler]: "
               << error.message();
    close();
    return;
  }
  if (bytes_transferred > 0 && m_func) {
    m_func(m_recv_buffer, bytes_transferred);
    try {
      m_serial_port->async_read_some(
          asio::buffer(m_recv_buffer),
          [this](std::error_code error, size_t bytes_transferred) {
            try {
              async_receive_handler(error, bytes_transferred);
            } catch (const std::exception& e) {
              LOG(ERROR) << "Exception in nested async_receive_handler: "
                         << e.what();
            } catch (...) {
              LOG(ERROR) << "Unknown exception in nested async_receive_handler";
            }
          });
    } catch (const std::exception& e) {
      LOG(ERROR) << "Exception when restarting async_receive: " << e.what();
    }
  }
}

}  // namespace transport_layer
