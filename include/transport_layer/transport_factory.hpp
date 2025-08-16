#ifndef TRANSPORT_FACTORY_HPP
#define TRANSPORT_FACTORY_HPP

#include <memory>
#include <transport_layer/serial_transport.hpp>
#include <transport_layer/tcp_transport.hpp>
#include <transport_layer/udp_transport.hpp>

namespace transport_layer {

class TransportFactory {
 public:
  static std::shared_ptr<TransportInterface> create(
      const TransportConfig& config) {
    switch (config.type) {
      case TransportType::Serial:
        return std::make_shared<SerialTransport>(config);
      case TransportType::TCP:
        return std::make_shared<TcpTransport>(config);
      case TransportType::UDP:
        return std::make_shared<UdpTransport>(config);
      default:
        return nullptr;
    }
  }
};

}  // namespace transport_layer

#endif  // TRANSPORT_FACTORY_HPP
