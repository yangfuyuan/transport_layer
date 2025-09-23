#include <transport_layer/udp_transport.hpp>

namespace transport_layer {

UdpTransport::UdpTransport(const TransportConfig& config)
    : TransportInterface(config),
      m_remote_endpoint(asio::ip::address::from_string(config.address),
                        config.port),
      m_host_endpoint(address::from_string(config.host_address),
                      config.host_port) {
  udp_socket = std::make_shared<udp::socket>(io_ctx_->ios());
  m_remote_endpoint =
      config.address.empty()
          ? udp::endpoint{udp::v4(), (unsigned short)config.port}
          : udp::endpoint{address::from_string(config.address),
                          (unsigned short)config.port};
  m_host_endpoint =
      config.address.empty()
          ? udp::endpoint{udp::v4(), (unsigned short)config.host_port}
          : udp::endpoint{address::from_string(config.host_address),
                          (unsigned short)config.host_port};
  m_recv_buffer.resize(m_recv_buffer_size);
}
UdpTransport::~UdpTransport() {
  try {
    if (udp_socket && udp_socket->is_open()) {
      asio::error_code ec;
      udp_socket->close(ec);
      if (ec) {
        LOG(ERROR) << "[UdpTransport::~UdpTransport] close error: "
                   << ec.message();
      }
    }
  } catch (const std::exception& e) {
    LOG(ERROR) << "[UdpTransport::~UdpTransport] exception: " << e.what();
  } catch (...) {
    LOG(ERROR) << "[UdpTransport::~UdpTransport] unknown exception";
  }
}

void UdpTransport::open() {
  try {
    udp_socket->open(udp::v4());
    udp_socket->set_option(udp::socket::reuse_address(true));
  } catch (const std::exception& e) {
    LOG(ERROR) << "[UdpTransport::open] exception: " << e.what();
    close();
  } catch (...) {
    LOG(ERROR) << "[UdpTransport::open] unknown exception";
    close();
  }
}
void UdpTransport::close() {
  try {
    asio::error_code error;
    udp_socket->close(error);
    if (error) {
      LOG(ERROR) << "[UdpTransport::close] " << error.message();
    }
  } catch (const std::exception& e) {
    LOG(ERROR) << "[UdpTransport::close] exception: " << e.what();
  }
}

void UdpTransport::bind() {
  try {
    udp_socket->bind(m_host_endpoint);
  } catch (const std::exception& e) {
    LOG(ERROR) << "[UdpTransport::bind] exception: " << e.what();
  }
}

bool UdpTransport::isOpen() const { return udp_socket->is_open(); }

size_t UdpTransport::available() const {
  try {
    return udp_socket->available();
  } catch (const std::exception& e) {
    LOG(ERROR) << "[UdpTransport::available] exception: " << e.what();
  }
  return 0;
}

size_t UdpTransport::send(const std::vector<uint8_t>& buffer) {
  try {
    return udp_socket->send_to(asio::buffer(buffer), m_remote_endpoint);
  } catch (const std::system_error& e) {
    LOG(ERROR) << "[UdpTransport::send] system_error: " << e.what();
  } catch (const std::exception& e) {
    LOG(ERROR) << "[UdpTransport::send] exception: " << e.what();
  }
  return 0;
}

size_t UdpTransport::receive(std::vector<uint8_t>& buffer) {
  buffer.resize(m_recv_buffer_size);
  try {
    asio::error_code error;
    std::size_t len = udp_socket->receive_from(asio::buffer(buffer),
                                               m_host_endpoint, 0, error);

    if (error && error != asio::error::message_size) {
      LOG(ERROR) << "[UdpTransport::receive] error: " << error.message();
      return 0;
    }
    buffer.resize(len);
    return len;
  } catch (const std::exception& e) {
    LOG(ERROR) << "[UdpTransport::receive] exception: " << e.what();
  }
  return 0;
}
void UdpTransport::async_send(const std::vector<uint8_t>& buffer) {
  try {
    udp_socket->async_send_to(
        asio::buffer(buffer), m_remote_endpoint,
        [this](std::error_code error, std::size_t bytes_transferred) {
          try {
            asyncSendHandler(error, bytes_transferred);
          } catch (const std::exception& e) {
            LOG(ERROR) << "[UdpTransport::async_send handler] exception: "
                       << e.what();
          }
        });
  } catch (const std::exception& e) {
    LOG(ERROR) << "[UdpTransport::async_send] exception: " << e.what();
  }
}
void UdpTransport::async_receive(Functor func) {
  m_func = std::move(func);
  try {
    udp_socket->async_receive_from(
        asio::buffer(m_recv_buffer), m_host_endpoint,
        [this](std::error_code error, std::size_t bytes_transferred) {
          try {
            asyncReceiveHandler(error, bytes_transferred);
          } catch (const std::exception& e) {
            LOG(ERROR) << "[UdpTransport::async_receive handler] exception: "
                       << e.what();
          }
        });
  } catch (const std::exception& e) {
    LOG(ERROR) << "[UdpTransport::async_receive] exception: " << e.what();
  }
}

void UdpTransport::asyncSendHandler(const asio::error_code& error,
                                    std::size_t bytes_transferred) {
  (void)bytes_transferred;
  if (error) {
    LOG(ERROR) << "[UdpTransport::async_send_handler]: " << error.message();
  }
}

void UdpTransport::asyncReceiveHandler(const asio::error_code& error,
                                       std::size_t bytes_transferred) {
  (void)bytes_transferred;
  if (error) {
    LOG(ERROR) << "[UdpTransport::async_receive_handler]: " << error.message();
    return;
  }

  if (bytes_transferred > 0 && m_func) {
    m_recv_buffer.resize(bytes_transferred);
    m_func(m_recv_buffer, bytes_transferred);
    m_recv_buffer.resize(m_recv_buffer_size);
    try {
      udp_socket->async_receive_from(
          asio::buffer(m_recv_buffer), m_host_endpoint,
          [this](std::error_code err, std::size_t bytes_tf) {
            try {
              asyncReceiveHandler(err, bytes_tf);
            } catch (const std::exception& e) {
              LOG(ERROR) << "[UdpTransport::nested_async_receive] exception: "
                         << e.what();
            }
          });
    } catch (const std::exception& e) {
      LOG(ERROR) << "[UdpTransport::async_receive restart] exception: "
                 << e.what();
    }
  }
}

}  // namespace transport_layer
