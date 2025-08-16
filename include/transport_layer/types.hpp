#ifndef TYPES_HPP
#define TYPES_HPP
#include <string>

namespace transport_layer {

enum class TransportType { Serial, TCP, UDP };

enum class FlowControl { NONE, HARDWARE, SOFTWARE };

enum class Parity { NONE, ODD, EVEN };

enum class StopBits { ONE, ONE_POINT_FIVE, TWO };
class TransportConfig {
 public:
  TransportType type = TransportType::Serial;
  std::string address = "/dev/ttyUSB0";
  int port = 115200;
  // udp
  std::string host_address;
  int host_port = 9000;
  // serial
  FlowControl flow_control = FlowControl::NONE;
  Parity parity = Parity::NONE;
  StopBits stop_bits = StopBits::ONE;
};

}  // namespace transport_layer

#endif  // TYPES_HPP
