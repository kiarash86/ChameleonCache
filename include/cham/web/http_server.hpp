#pragma once

// A very small HTTP server for the local web page (one client at a time, only 127.0.0.1).
//   GET  /  /app.js  /style.css   the three files of the page (folder web_dir)
//   GET  /state                   the live view of the cache (JSON)
//   POST /api                     one command (form fields, see web_app.hpp), answer is JSON

#include "cham/web/web_app.hpp"

#include <string>

namespace cham::web {

// runs until the program is stopped; returns 1 if the server can not start
int run_server(web_app &app, const std::string &web_dir, int port);

} // namespace cham::web
