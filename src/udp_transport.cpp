#include <transport_layer/udp_transport.hpp>

namespace transport_layer {

UdpTransport::UdpTransport(const TransportConfig& config)
    : TransportInterface(config),
      m_remote_endpoint(asio::ip::make_address(config.address), config.port),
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
  if (isOpen()) {
    close();
  }
}

void UdpTransport::open() {
  udp_socket->open(udp::v4());
  udp_socket->set_option(udp::socket::reuse_address(true));
}
void UdpTransport::close() {
  asio::error_code error;
  udp_socket->close(error);
  if (error) {
    LOG(ERROR) << ("UdpTransport::close") << error.message();
  }
}

void UdpTransport::bind() { udp_socket->bind(m_host_endpoint); }

bool UdpTransport::isOpen() const { return udp_socket->is_open(); }

size_t UdpTransport::available() const { return udp_socket->available(); }

size_t UdpTransport::send(const std::vector<uint8_t>& buffer) {
  try {
    return udp_socket->send_to(asio::buffer(buffer), m_remote_endpoint);
  } catch (const std::system_error& error) {
    LOG(ERROR) << ("UdpTransport::send") << error.what();
    return -1;
  }
}

size_t UdpTransport::receive(std::vector<uint8_t>& buffer) {
  buffer.resize(m_recv_buffer_size);
  asio::error_code error;
  asio::ip::udp::endpoint sender_endpoint;

  std::size_t len =
      udp_socket->receive_from(asio::buffer(buffer), m_host_endpoint, 0, error);

  if (error && error != asio::error::message_size) {
    LOG(ERROR) << ("UdpTransport::receive") << error.message();
    return -1;
  }
  buffer.resize(len);
  return len;
}
void UdpTransport::async_send(const std::vector<uint8_t>& buffer) {
  udp_socket->async_send_to(
      asio::buffer(buffer), m_remote_endpoint,
      [this](std::error_code error, std::size_t bytes_transferred) {
        asyncSendHandler(error, bytes_transferred);
      });
}
void UdpTransport::async_receive(Functor func) {
  m_func = std::move(func);
  udp_socket->async_receive_from(
      asio::buffer(m_recv_buffer), m_host_endpoint,
      [this](std::error_code error, std::size_t bytes_transferred) {
        asyncReceiveHandler(error, bytes_transferred);
      });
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
    udp_socket->async_receive_from(
        asio::buffer(m_recv_buffer), m_host_endpoint,
        [this](std::error_code error, std::size_t bytes_tf) {
          m_recv_buffer.resize(bytes_tf);
          asyncReceiveHandler(error, bytes_tf);
        });
  }
}

}  // namespace transport_layer
