#include "Game.h"
#include <exception>
#include <filesystem>
#include <iostream>

int main(int, char* argv[]) {
    try {
        // the build copies "assets" next to the .exe
        std::filesystem::path assets = std::filesystem::path(argv[0]).parent_path() / "assets";
        if (!std::filesystem::exists(assets)) assets = "assets";
        Game game(assets);
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        std::cin.get();
        return 1;
    }
    return 0;
}
