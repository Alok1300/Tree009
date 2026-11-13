#include "Api.h"
#include <cstdlib>
#include <iostream>

int main(int argc, char** argv) {
    int port = argc > 1 ? std::atoi(argv[1]) : 8080;
    httplib::Server svr;
    registerRoutes(svr);
    std::cout << "B-Tree backend listening on http://localhost:" << port << std::endl;
    if (!svr.listen("0.0.0.0", port)) { std::cerr << "Failed to bind port " << port << "\n"; return 1; }
}
