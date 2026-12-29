#include "lava_common.hpp"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv)
{
    const std::string java = lava::find_jdk_tool("java.exe", "LAVA_JAVA");
    if (java.empty())
    {
        std::cerr << "LAVA Console: java.exe was not found. Install an OpenJDK runtime and set JAVA_HOME.\n";
        return 9009;
    }

    std::vector<std::string> args;
    if (argc == 1)
    {
        std::cout << "LAVA OpenJDK Console 0.1\n";
        args.emplace_back("-version");
    }
    else
    {
        for (int i = 1; i < argc; ++i)
            args.emplace_back(argv[i]);
    }

    return lava::run_process(java, args);
}
