#ifndef TRANSPORT_INTERFACE_HPP
#define TRANSPORT_INTERFACE_HPP
#include <glog/logging.h>

#include <functional>
#include <transport_layer/io_context.hpp>
#include <transport_layer/types.hpp>
#include <vector>
namespace transport_layer {
using Functor = std::function<void(std::vector<uint8_t>&, const size_t&)>;
class TransportInterface {
 public:
  using Ptr = std::shared_ptr<TransportInterface>;
  explicit TransportInterface(const TransportConfig& config) : config_(config) {
    io_ctx_ = std::make_shared<IoContext>(1);
  }
  virtual ~TransportInterface() = default;
  TransportType device_type() const { return config_.type; }
  std::string device_name() const { return config_.address; }
  int device_port() const { return config_.port; }
  virtual void open() = 0;
  virtual void close() = 0;
  virtual bool isOpen() const = 0;
  virtual size_t available() const = 0;
  virtual size_t send(const std::vector<uint8_t>& buffer) = 0;
  virtual size_t receive(std::vector<uint8_t>& buffer) = 0;
  virtual void async_send(const std::vector<uint8_t>& buffer) = 0;
  virtual void async_receive(Functor func) = 0;

 protected:
  TransportConfig config_;
  std::shared_ptr<IoContext> io_ctx_;
};
}  // namespace transport_layer

#endif  // TRANSPORT_INTERFACE_HPP
