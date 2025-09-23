# transport\_layer

## 简介

`transport_layer` 是一个通用传输抽象库，基于[ROS2 transport_driver](https://github.com/ros-drivers/transport_drivers)更改，提供 **TCP、UDP、Serial** 等多种通信协议接口，支持统一的 **TransportInterface** 抽象层，方便在不同传输方式间切换而无需修改上层逻辑。

该库适用于 ROS 2 或其他 C++ 项目中，作为通信模块的底层实现。

---

## 功能特点

- **多协议支持**：TCP、UDP、Serial
- **统一接口**：通过 `TransportInterface` 实现协议抽象
- **灵活工厂**：`TransportFactory` 根据配置生成对应的传输实例
- **类型安全**：自定义数据类型支持 `types.hpp` 定义
- **异步 IO 支持**：基于 `io_context.hpp` 的异步通信接口

---

## 模块结构

```
transport_layer
├── cmake
│   ├── FindASIO.cmake
│   └── glog.cmake
├── CMakeLists.txt
├── CMakeLists.txt.user
├── examples
│   └── demo.cpp
├── include
│   └── transport_layer
│       ├── io_context.hpp
│       ├── serial_transport.hpp
│       ├── tcp_transport.hpp
│       ├── transport_factory.hpp
│       ├── transport_interface.hpp
│       ├── types.hpp
│       └── udp_transport.hpp
├── README.md
└── src
    ├── io_context.cpp
    ├── serial_transport.cpp
    ├── tcp_transport.cpp
    └── udp_transport.cpp
```

---

## 类说明

### 1. `TransportInterface`

抽象类，定义统一的传输接口，包括：

- `bool open()`
- `void close()`
- `bool isOpen() const`;
- `size_t available() const`;
- `size_t send(const std::vector<uint8_t>& buffer)`;
- `size_t receive(std::vector<uint8_t>& buffer)`;
- `void async_send(const std::vector<uint8_t>& buffer)`;
- `void async_receive(Functor func)`;

### 2. `TCPTransport`

继承自 `TransportInterface`，实现 TCP 客户端/服务器通信。

### 3. `UDPTransport`

继承自 `TransportInterface`，实现 UDP 点对点通信。

### 4. `SerialTransport`

继承自 `TransportInterface`，实现串口通信。

### 5. `TransportFactory`

工厂类，根据传入类型创建对应的 `TransportInterface` 实例。

### 6. `io_context`

异步 IO 上下文，用于管理异步通信操作。

### 7. `types.hpp`

定义通用数据类型，如：
```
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
```
---

## 使用示例

```cpp
#include <chrono>
#include <csignal>
#include <thread>
#include <transport_layer/transport_factory.hpp>
using namespace transport_layer;
std::atomic_bool g_running(true);
void signalHandler(int signum) {
  LOG(INFO) << "Received Ctrl+C (SIGINT), stopping...";
  g_running = false;
}

int main(int argc, char** argv) {
  std::signal(SIGINT, signalHandler);
  TransportConfig config;
  config.type = TransportType::TCP;
  config.address = "127.0.0.1";
  config.port = 9000;
  TransportInterface::Ptr transport = TransportFactory::create(config);

  try {
    transport->open();
  } catch (const std::exception& e) {
    LOG(ERROR) << "Failed to connect device[" << config.address << "]["
               << config.port << "]: " << e.what();
    return 0;
  }

  while (g_running) {
    size_t buffer_size = transport->available();
    if (buffer_size) {
      std::vector<uint8_t> buffer(buffer_size);
      buffer_size = transport->receive(buffer);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }

  transport->close();
  LOG(INFO) << "Device stopped and disconnected gracefully.";
  return 0;
}

```

---

## 配置说明

- TCP:
  ```cpp
  TransportConfig config;
  config.type = TransportType::TCP;
  config.address = "127.0.0.1";
  config.port = 12345;
  TransportFactory::create(config);
  ```
- UDP:
  ```cpp
  TransportConfig config;
  config.type = TransportType::UDP;
  config.address = "192.168.1.100";
  config.port = 5005;
  TransportFactory::create(config);
  ```
- Serial:
  ```cpp
  TransportConfig config;
  config.type = TransportType::Serial;
  config.address = "/dev/ttyUSB0";
  config.port = 115200;
  TransportFactory::create(config);
  ```

---

## 注意事项

- TCP/UDP 默认阻塞，可结合 `io_context` 做异步处理。
- Serial 需确保波特率与设备一致。
- 工厂创建实例返回 `shared_ptr`，方便统一管理资源。

