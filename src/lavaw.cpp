#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include "lava_common.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static std::string narrow(const wchar_t* value)
{
    if (!value)
        return {};
    const int needed = WideCharToMultiByte(CP_ACP, 0, value, -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1)
        return {};
    std::string result(static_cast<size_t>(needed), '\0');
    if (WideCharToMultiByte(CP_ACP, 0, value, -1, result.data(), needed, nullptr, nullptr) == 0)
        return {};
    result.resize(static_cast<size_t>(needed - 1));
    return result;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    int argc = 0;
    LPWSTR* wide_argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!wide_argv || argc < 2)
    {
        MessageBoxA(nullptr, "Usage: lavaw <program.lav> [arguments]",
                    "LAVA Platform", MB_OK | MB_ICONINFORMATION);
        if (wide_argv) LocalFree(wide_argv);
        return 2;
    }

    int start = 1;
    if (narrow(wide_argv[1]) == "-run")
        start = 2;

    if (start >= argc)
    {
        LocalFree(wide_argv);
        MessageBoxA(nullptr, "No .lav package was supplied.",
                    "LAVA Platform", MB_OK | MB_ICONERROR);
        return 2;
    }

    const std::string program_text = narrow(wide_argv[start]);
    const fs::path program = fs::absolute(fs::path(program_text)).lexically_normal();
    if (lava::lowercase(program.extension().string()) != ".lav" || !fs::exists(program))
    {
        LocalFree(wide_argv);
        MessageBoxA(nullptr, "The selected file is not a valid .lav package.",
                    "LAVA Platform", MB_OK | MB_ICONERROR);
        return 1;
    }

    const std::string javaw = lava::find_jdk_tool("javaw.exe", "LAVA_JAVAW");
    if (javaw.empty())
    {
        LocalFree(wide_argv);
        MessageBoxA(nullptr, "javaw.exe was not found. Install an OpenJDK runtime and set JAVA_HOME.",
                    "LAVA Platform", MB_OK | MB_ICONERROR);
        return 9009;
    }

    std::vector<std::string> args = {"-jar", program.string()};
    for (int i = start + 1; i < argc; ++i)
        args.push_back(narrow(wide_argv[i]));

    LocalFree(wide_argv);
    return lava::run_process(javaw, args, true);
}
