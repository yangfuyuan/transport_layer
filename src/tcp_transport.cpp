#include <transport_layer/tcp_transport.hpp>

namespace transport_layer {

TcpTransport::TcpTransport(const TransportConfig& config)
    : TransportInterface(config),
      m_remote_endpoint(asio::ip::make_address(config.address), config.port) {
  tcp_socket = std::make_shared<tcp::socket>(io_ctx_->ios());
  m_recv_buffer.resize(m_recv_buffer_size);
}
TcpTransport::~TcpTransport() {
  if (isOpen()) {
    close();
  }
}

void TcpTransport::open() {
  tcp_socket->open(tcp::v4());
  tcp_socket->connect(m_remote_endpoint);
}
void TcpTransport::close() {
  if (tcp_socket->is_open()) {
    asio::error_code ec;
    tcp_socket->shutdown(tcp::socket::shutdown_both, ec);
    tcp_socket->close(ec);
  }
}
bool TcpTransport::isOpen() const { return tcp_socket->is_open(); }

size_t TcpTransport::available() const { return tcp_socket->available(); }
size_t TcpTransport::send(const std::vector<uint8_t>& buffer) {
  try {
    return asio::write(*tcp_socket.get(), asio::buffer(buffer, buffer.size()));
  } catch (const std::system_error& error) {
    LOG(ERROR) << "[TcpTransport::send]: " << error.what();

    return -1;
  }
}
size_t TcpTransport::receive(std::vector<uint8_t>& buffer) {
  buffer.resize(m_recv_buffer_size);
  asio::error_code ec;
  size_t len = tcp_socket->read_some(asio::buffer(buffer), ec);
  if (ec) {
    return 0;
  }
  buffer.resize(len);
  return len;
}
void TcpTransport::async_send(const std::vector<uint8_t>& buffer) {
  asio::async_write(
      *tcp_socket.get(), asio::buffer(buffer),
      [this](const asio::error_code& error, std::size_t bytes_transferred) {
        asyncSendHandler(error, bytes_transferred);
      });
}
void TcpTransport::async_receive(Functor func) {
  m_func = std::move(func);
  tcp_socket->async_read_some(
      asio::buffer(m_recv_buffer),
      [this](const asio::error_code& error, std::size_t bytes_transferred) {
        asyncReceiveHandler(error, bytes_transferred);
      });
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
    tcp_socket->async_read_some(
        asio::buffer(m_recv_buffer),
        [this](const asio::error_code& error, std::size_t bytes_transferred) {
          m_recv_buffer.resize(bytes_transferred);
          asyncReceiveHandler(error, bytes_transferred);
        });
  }
}

}  // namespace transport_layer
