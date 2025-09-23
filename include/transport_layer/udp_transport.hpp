#ifndef UDP_TRANSPORT_HPP
#define UDP_TRANSPORT_HPP
#include <memory>
#include <transport_layer/io_context.hpp>
#include <transport_layer/transport_interface.hpp>
#include <transport_layer/types.hpp>
using asio::ip::address;
using asio::ip::udp;
namespace transport_layer {

class UdpTransport : public TransportInterface {
 public:
  UdpTransport(const TransportConfig& config);
  virtual ~UdpTransport();
  void open() override;
  void close() override;
  bool isOpen() const override;
  size_t available() const override;
  size_t send(const std::vector<uint8_t>& buffer) override;
  size_t receive(std::vector<uint8_t>& buffer) override;
  void async_send(const std::vector<uint8_t>& buffer) override;
  void async_receive(Functor func) override;

  void bind();

 private:
  void asyncSendHandler(const asio::error_code& error,
                        std::size_t bytes_transferred);

  void asyncReceiveHandler(const asio::error_code& error,
                           std::size_t bytes_transferred);

 private:
  std::shared_ptr<udp::socket> udp_socket;
  udp::endpoint m_remote_endpoint;
  udp::endpoint m_host_endpoint;
  Functor m_func;
  static const size_t m_recv_buffer_size{2048};
  std::vector<uint8_t> m_recv_buffer;
};

}  // namespace transport_layer
#endif  // UDP_TRANSPORT_HPP
