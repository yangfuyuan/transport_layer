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
    if (!transport->isOpen()) {
      LOG(ERROR) << "Failed to connect device [" << config.address << ":"
                 << config.port << "] "
                 << "- transport did not open: " << std::strerror(errno);
      return 0;
    }
    LOG(INFO) << "Successfully connected to device [" << config.address << ":"
              << config.port << "]";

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
