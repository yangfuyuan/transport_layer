#include <transport_layer/tcp_transport.hpp>

namespace transport_layer {

TcpTransport::TcpTransport(const TransportConfig& config)
    : TransportInterface(config),
      m_remote_endpoint(asio::ip::address::from_string(config.address),
                        config.port) {
  tcp_socket = std::make_shared<tcp::socket>(io_ctx_->ios());
  m_recv_buffer.resize(m_recv_buffer_size);
}
TcpTransport::~TcpTransport() {
  try {
    if (tcp_socket && tcp_socket->is_open()) {
      asio::error_code ec;
      tcp_socket->shutdown(tcp::socket::shutdown_both, ec);
      tcp_socket->close(ec);
      if (ec) {
        LOG(ERROR) << "[TcpTransport::~TcpTransport] close error: "
                   << ec.message();
      }
    }
  } catch (const std::exception& e) {
    LOG(ERROR) << "[TcpTransport::~TcpTransport] exception: " << e.what();
  } catch (...) {
    LOG(ERROR) << "[TcpTransport::~TcpTransport] unknown exception";
  }
}

void TcpTransport::open() {
  try {
    tcp_socket->open(tcp::v4());
    tcp_socket->connect(m_remote_endpoint);
  } catch (const std::system_error& e) {
    LOG(ERROR) << "[TcpTransport::open] Failed: " << e.what();
    close();
  } catch (const std::exception& e) {
    LOG(ERROR) << "[TcpTransport::open] Unexpected exception: " << e.what();
    close();
  } catch (...) {
    LOG(ERROR) << "[TcpTransport::open] Unknown exception";
    close();
  }
}
void TcpTransport::close() {
  try {
    if (tcp_socket->is_open()) {
      asio::error_code ec;
      tcp_socket->shutdown(tcp::socket::shutdown_both, ec);
      tcp_socket->close(ec);
      if (ec) {
        LOG(ERROR) << "[TcpTransport::close] error: " << ec.message();
      }
    }
  } catch (const std::exception& e) {
    LOG(ERROR) << "[TcpTransport::close] exception: " << e.what();
  }
}
bool TcpTransport::isOpen() const { return tcp_socket->is_open(); }

size_t TcpTransport::available() const {
  try {
    return tcp_socket->available();
  } catch (const std::system_error& e) {
    LOG(ERROR) << "[TcpTransport::available] error: " << e.what();
  } catch (...) {
    LOG(ERROR) << "[TcpTransport::available] unknown exception";
  }
  return 0;
}
size_t TcpTransport::send(const std::vector<uint8_t>& buffer) {
  try {
    return asio::write(*tcp_socket, asio::buffer(buffer, buffer.size()));
  } catch (const std::system_error& e) {
    LOG(ERROR) << "[TcpTransport::send] error: " << e.what();
  } catch (const std::exception& e) {
    LOG(ERROR) << "[TcpTransport::send] unexpected exception: " << e.what();
  } catch (...) {
    LOG(ERROR) << "[TcpTransport::send] unknown exception";
  }
  return 0;
}
size_t TcpTransport::receive(std::vector<uint8_t>& buffer) {
  buffer.resize(m_recv_buffer_size);
  try {
    asio::error_code ec;
    size_t len = tcp_socket->read_some(asio::buffer(buffer), ec);
    if (ec) {
      LOG(ERROR) << "[TcpTransport::receive] read error: " << ec.message();
      return 0;
    }
    buffer.resize(len);
    return len;
  } catch (const std::exception& e) {
    LOG(ERROR) << "[TcpTransport::receive] exception: " << e.what();
  }
  return 0;
}
void TcpTransport::async_send(const std::vector<uint8_t>& buffer) {
  try {
    asio::async_write(
        *tcp_socket, asio::buffer(buffer),
        [this](const asio::error_code& error, std::size_t bytes_transferred) {
          try {
            asyncSendHandler(error, bytes_transferred);
          } catch (const std::exception& e) {
            LOG(ERROR) << "[TcpTransport::async_send] handler exception: "
                       << e.what();
          } catch (...) {
            LOG(ERROR)
                << "[TcpTransport::async_send] handler unknown exception";
          }
        });
  } catch (const std::exception& e) {
    LOG(ERROR) << "[TcpTransport::async_send] exception: " << e.what();
  }
}
void TcpTransport::async_receive(Functor func) {
  m_func = std::move(func);
  try {
    tcp_socket->async_read_some(
        asio::buffer(m_recv_buffer),
        [this](const asio::error_code& error, std::size_t bytes_transferred) {
          try {
            asyncReceiveHandler(error, bytes_transferred);
          } catch (const std::exception& e) {
            LOG(ERROR) << "[TcpTransport::async_receive] handler exception: "
                       << e.what();
          } catch (...) {
            LOG(ERROR)
                << "[TcpTransport::async_receive] handler unknown exception";
          }
        });
  } catch (const std::exception& e) {
    LOG(ERROR) << "[TcpTransport::async_receive] exception: " << e.what();
  }
}

void TcpTransport::asyncSendHandler(const asio::error_code& error,
                                    std::size_t bytes_transferred) {
  (void)bytes_transferred;
  if (error) {
    LOG(ERROR) << "[TcpTransport::async_send_handler]: " << error.message();
  }
}

void TcpTransport::asyncReceiveHandler(const asio::error_code& error,
                                       std::size_t bytes_transferred) {
  (void)bytes_transferred;
  if (error) {
    LOG(ERROR) << "[TcpTransport::async_receive_handler]: " << error.message();
    return;
  }

  if (bytes_transferred > 0 && m_func) {
    m_recv_buffer.resize(bytes_transferred);
    m_func(m_recv_buffer, bytes_transferred);
    m_recv_buffer.resize(m_recv_buffer_size);
    try {
      tcp_socket->async_read_some(
          asio::buffer(m_recv_buffer),
          [this](const asio::error_code& error, std::size_t bytes_transferred) {
            try {
              asyncReceiveHandler(error, bytes_transferred);
            } catch (const std::exception& e) {
              LOG(ERROR) << "[TcpTransport::nested_async_receive] exception: "
                         << e.what();
            } catch (...) {
              LOG(ERROR)
                  << "[TcpTransport::nested_async_receive] unknown exception";
            }
          });
    } catch (const std::exception& e) {
      LOG(ERROR) << "[TcpTransport::async_receive restart] exception: "
                 << e.what();
    }
  }
}

}  // namespace transport_layer
