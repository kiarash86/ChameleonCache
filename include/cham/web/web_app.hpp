#pragma once

// Logic of the local web page (no sockets here, so the tests can call it directly).
// The page sends one command (create, mode, get, put, remove, clear, run, compare, state)
// and gets back one JSON text : message, log lines, state of the cache and (for compare)
// the data of the chart.

#include "cham/core/ICache.hpp"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace cham::web {

typedef std::map<std::string, std::string> params;

// "a=1&b=hello+world%21"  ->  {a:"1", b:"hello world!"}
params parse_form(const std::string &body);

// text with quotes, as JSON ("" are added)
std::string json_str(const std::string &s);

class web_app
{
  public:
    std::string handle(const std::string &cmd, const params &p);
    std::string state_json() const;

  private:
    std::unique_ptr<cham::core::ICache> cache;
    std::vector<std::string> logs;
    std::string msg;
    std::string color;
    std::string chart;

    void say(const std::string &text, const std::string &c);
    void need_cache() const;
    void set_callback();

    void do_create(const params &p);
    void do_mode(const params &p);
    void do_get(const params &p);
    void do_put(const params &p);
    void do_remove(const params &p);
    void do_clear();
    void do_run(const params &p);
    void do_compare(const params &p);
};

} // namespace cham::web
