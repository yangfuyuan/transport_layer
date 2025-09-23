#ifndef SERIAL_TRANSPORT_HPP
#define SERIAL_TRANSPORT_HPP
#include <memory>
#include <transport_layer/io_context.hpp>
#include <transport_layer/transport_interface.hpp>
#include <transport_layer/types.hpp>
namespace transport_layer {

class SerialPortConfig {
 public:
  /// \brief Default constructor
  SerialPortConfig(uint32_t baud_rate, FlowControl flow_control, Parity parity,
                   StopBits stop_bits)
      : m_baud_rate{baud_rate},
        m_flow_control{flow_control},
        m_parity{parity},
        m_stop_bits{stop_bits} {}

  /// \brief Function that returns the configured buad rate
  /// \returns The configured buad rate in bps
  uint32_t get_baud_rate() const { return m_baud_rate; }

  /// \brief Function that returns the configured baud rate as an ASIO object
  /// \returns The configured baud rate as an ASIO baud_rate object
  asio::serial_port_base::baud_rate get_baud_rate_asio() const {
    return asio::serial_port_base::baud_rate{m_baud_rate};
  }

  /// \breif Function that returns the configured flow control
  /// \returns The configured flow control type
  FlowControl get_flow_control() const { return m_flow_control; }

  /// \breif Function that returns the configured flow control as an ASIO object
  /// \returns The configured flow control type as an ASIO flow_control object
  asio::serial_port_base::flow_control::type get_flow_control_asio() const {
    switch (m_flow_control) {
      case FlowControl::HARDWARE:
        return asio::serial_port_base::flow_control::hardware;
        break;
      case FlowControl::SOFTWARE:
        return asio::serial_port_base::flow_control::software;
        break;
      case FlowControl::NONE:
      default:
        return asio::serial_port_base::flow_control::none;
    }
  }

  /// \brief Function that returns the configured parity type
  /// \returns The configured parity type
  Parity get_parity() const { return m_parity; }

  /// \brief Function that returns the configured parity type as an ASIO object
  /// \returns The configured parity type as an ASIO parity object
  asio::serial_port_base::parity::type get_parity_asio() const {
    switch (m_parity) {
      case Parity::ODD:
        return asio::serial_port_base::parity::odd;
        break;
      case Parity::EVEN:
        return asio::serial_port_base::parity::even;
        break;
      case Parity::NONE:
      default:
        return asio::serial_port_base::parity::none;
    }
  }

  /// \brief Function that returns the configured stop bits
  /// \returns The configured stop bits
  StopBits get_stop_bits() const { return m_stop_bits; }

  /// \brief Function that returns the configured stop bits as an ASIO object
  /// \returns The configured stop bits as an ASIO stop_bits object
  asio::serial_port_base::stop_bits::type get_stop_bits_asio() const {
    switch (m_stop_bits) {
      case StopBits::ONE_POINT_FIVE:
        return asio::serial_port_base::stop_bits::onepointfive;
        break;
      case StopBits::TWO:
        return asio::serial_port_base::stop_bits::two;
        break;
      case StopBits::ONE:
      default:
        return asio::serial_port_base::stop_bits::one;
    }
  }

 private:
  uint32_t m_baud_rate;
  FlowControl m_flow_control;
  Parity m_parity;
  StopBits m_stop_bits;
};

class SerialTransport : public TransportInterface {
 public:
  SerialTransport(const TransportConfig& config);
  virtual ~SerialTransport();
  void open() override;
  void close() override;
  bool isOpen() const override;
  size_t available() const override;
  size_t send(const std::vector<uint8_t>& buffer) override;
  size_t receive(std::vector<uint8_t>& buffer) override;
  void async_send(const std::vector<uint8_t>& buffer) override;
  void async_receive(Functor func) override;
  bool send_break();

 private:
  void async_send_handler(const asio::error_code& error,
                          size_t bytes_transferred);

  void async_receive_handler(const asio::error_code& error,
                             size_t bytes_transferred);

 private:
  std::string m_device_name;
  std::shared_ptr<asio::serial_port> m_serial_port;
  SerialPortConfig m_port_config;
  Functor m_func;
  static constexpr size_t m_recv_buffer_size{2048};
  std::vector<uint8_t> m_recv_buffer;
};

}  // namespace transport_layer
#endif  // SERIAL_TRANSPORT_HPP
