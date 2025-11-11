#include <boost/asio.hpp>
#include <iostream>
#include <thread>
#include "net/acceptor.hpp"
#include "util/metrics.hpp"

int main(int argc, char** argv) {
  using namespace aether;
  uint16_t port = (argc > 1) ? static_cast<uint16_t>(std::stoi(argv[1])) : 8080;

  try {
    boost::asio::io_context io;
    HttpServer server(io, port);
    server.start();
    std::cout << "[AetherDB] listening on http://0.0.0.0:" << port << std::endl;

    const unsigned n = std::max(2u, std::thread::hardware_concurrency());
    std::vector<std::jthread> pool;
    pool.reserve(n-1);
    for (unsigned i=0;i<n-1;++i) pool.emplace_back([&]{ io.run(); });
    io.run();
  } catch (const std::exception& e) {
    std::cerr << "fatal: " << e.what() << std::endl;
    return 1;
  }
}
