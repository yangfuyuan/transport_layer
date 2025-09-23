#ifndef TCP_TRANSPORT_HPP
#define TCP_TRANSPORT_HPP
#include <memory>
#include <transport_layer/io_context.hpp>
#include <transport_layer/transport_interface.hpp>
#include <transport_layer/types.hpp>
using asio::ip::address;
using asio::ip::tcp;
namespace transport_layer {

class TcpTransport : public TransportInterface {
 public:
  TcpTransport(const TransportConfig& config);
  virtual ~TcpTransport();
  void open() override;
  void close() override;
  bool isOpen() const override;
  size_t available() const override;
  size_t send(const std::vector<uint8_t>& buffer) override;
  size_t receive(std::vector<uint8_t>& buffer) override;
  void async_send(const std::vector<uint8_t>& buffer) override;
  void async_receive(Functor func) override;

 private:
  void asyncSendHandler(const asio::error_code& error,
                        std::size_t bytes_transferred);

  void asyncReceiveHandler(const asio::error_code& error,
                           std::size_t bytes_transferred);

 private:
  std::shared_ptr<tcp::socket> tcp_socket;
  tcp::endpoint m_remote_endpoint;
  Functor m_func;
  static const size_t m_recv_buffer_size{2048};
  std::vector<uint8_t> m_recv_buffer;
};

}  // namespace transport_layer
#endif  // TCP_TRANSPORT_HPP
