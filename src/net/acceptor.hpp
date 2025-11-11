#pragma once
#include <boost/asio.hpp>
#include <memory>
#include <string>
#include <string_view>
#include <iostream>
#include "../storage/lmdb_wrap.hpp"
#include "../util/metrics.hpp"

namespace aether {

using boost::asio::ip::tcp;

class HttpServer {
 public:
  explicit HttpServer(boost::asio::io_context& io, uint16_t port)
      : io_(io), acceptor_(io, tcp::endpoint(tcp::v4(), port)), env_("data") {
    MDB_txn* txn{};
    if (mdb_txn_begin(env_.env, nullptr, 0, &txn)) throw std::runtime_error("txn_begin");
    mdb_dbi_open(txn, nullptr, 0, &dbi_);
    mdb_txn_commit(txn);
  }

  void start() { do_accept(); }

 private:
  void do_accept() {
    acceptor_.async_accept([this](boost::system::error_code ec, tcp::socket sock){
      if (!ec) handle(std::move(sock));
      do_accept();
    });
  }

  static std::string_view parse_target(std::string_view req) {
    auto pos = req.find(' ');
    if (pos==std::string_view::npos) return {};
    auto pos2 = req.find(' ', pos+1);
    if (pos2==std::string_view::npos) return {};
    return req.substr(pos+1, pos2-(pos+1));
  }

  static bool starts_with(std::string_view s, std::string_view p){ return s.substr(0,p.size())==p; }

  void handle(tcp::socket sock) {
    auto sp = std::make_shared<tcp::socket>(std::move(sock));
    auto buf = std::make_shared<boost::asio::streambuf>();
    boost::asio::async_read_until(*sp, *buf, "\r\n\r\n",
      [this,sp,buf](boost::system::error_code ec, std::size_t){
        if (ec) return;
        auto data = buf->data();
        std::string req(boost::asio::buffers_begin(data), boost::asio::buffers_end(data));
        auto target = parse_target(req);
        std::string res;
        if (target == "/health") {
          const std::string body = R"({"status":"ok","role":"single","version":1})";
          res = http_response(200, "application/json", body);
        } else if (starts_with(target, "/kv?id=")) {
          auto id = target.substr(7);
          std::string_view val;
          if (lmdb_get(env_.env, dbi_, id, val)) {
            res = http_response(200, "text/plain", std::string(val));
          } else {
            res = http_response(404, "text/plain", "Not Found");
          }
        } else {
          res = http_response(404, "text/plain", "Not Found");
        }
        boost::asio::async_write(*sp, boost::asio::buffer(res),
          [sp](boost::system::error_code, std::size_t){ sp->shutdown(tcp::socket::shutdown_both); });
      });
  }

  static std::string http_response(int code, std::string_view ctype, const std::string& body) {
    std::string status = (code==200) ? "200 OK" : (code==404 ? "404 Not Found" : "400 Bad Request");
    std::string res;
    res.reserve(128 + body.size());
    res += "HTTP/1.1 " + status + "\r\n";
    res += "Content-Type: "; res += ctype; res += "\r\n";
    res += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    res += "Connection: close\r\n\r\n";
    res += body;
    return res;
  }

  boost::asio::io_context& io_;
  tcp::acceptor acceptor_;
  LmdbEnv env_;
  MDB_dbi dbi_{};
};

} // namespace aether
