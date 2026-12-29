#include "lava_common.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static void help()
{
    std::cout << "LAVA Runtime 0.1\n"
              << "Usage: lav -run <program.lav> [application arguments...]\n"
              << "       lav -version\n"
              << "       lav -help\n";
}

int main(int argc, char** argv)
{
    if (argc < 2 || std::string(argv[1]) == "-help" ||
        std::string(argv[1]) == "--help" || std::string(argv[1]) == "/?")
    {
        help();
        return argc < 2 ? 2 : 0;
    }

    if (std::string(argv[1]) == "-version" || std::string(argv[1]) == "--version")
    {
        std::cout << "LAVA Runtime 0.1 (OpenJDK-backed)\n";
        return 0;
    }

    if (std::string(argv[1]) != "-run" || argc < 3)
    {
        std::cerr << "LAVA: expected '-run <program.lav>'.\n";
        help();
        return 2;
    }

    const fs::path program = fs::absolute(fs::path(argv[2])).lexically_normal();
    if (lava::lowercase(program.extension().string()) != ".lav")
    {
        std::cerr << "LAVA: runtime accepts .lav packages only.\n";
        return 2;
    }
    if (!fs::exists(program))
    {
        std::cerr << "LAVA: package not found: " << program.string() << "\n";
        return 1;
    }

    const std::string java = lava::find_jdk_tool("java.exe", "LAVA_JAVA");
    if (java.empty())
    {
        std::cerr << "LAVA: java.exe was not found. Install an OpenJDK runtime and set JAVA_HOME.\n";
        return 9009;
    }

    std::vector<std::string> java_args = {"-jar", program.string()};
    for (int i = 3; i < argc; ++i)
        java_args.emplace_back(argv[i]);

    return lava::run_process(java, java_args);
}
