#include "zipx/app/Application.h"
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    try {
        zipx::app::Application app;
        return app.run(argc, argv);
    } catch (const std::exception& ex) {
        std::cerr << "Fatal Exception: " << ex.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Fatal Unknown Exception." << std::endl;
        return 1;
    }
}
