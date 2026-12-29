#include "lava_common.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;

namespace lava {

static std::string module_path()
{
    char buffer[MAX_PATH] = {};
    DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        return {};
    return std::string(buffer, length);
}

std::string exe_directory()
{
    const std::string path = module_path();
    if (path.empty())
        return {};
    return fs::path(path).parent_path().string();
}

std::string environment(const char* name)
{
    if (!name || !*name)
        return {};

    DWORD needed = GetEnvironmentVariableA(name, nullptr, 0);
    if (needed == 0)
        return {};

    std::string value(static_cast<size_t>(needed), '\0');
    DWORD written = GetEnvironmentVariableA(name, value.data(), needed);
    if (written == 0 || written >= needed)
        return {};
    value.resize(written);
    return value;
}

bool file_exists(const std::string& path)
{
    if (path.empty())
        return false;
    const DWORD attributes = GetFileAttributesA(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static std::string tool_from_home(const std::string& home,
                                  const std::string& tool_name)
{
    if (home.empty())
        return {};

    fs::path candidate = fs::path(home) / "bin" / tool_name;
    if (file_exists(candidate.string()))
        return candidate.string();

    candidate = fs::path(home) / tool_name;
    if (file_exists(candidate.string()))
        return candidate.string();

    return {};
}

std::string find_jdk_tool(const std::string& tool_name,
                          const char* override_variable)
{
    if (override_variable)
    {
        const std::string override_value = environment(override_variable);
        if (!override_value.empty())
        {
            if (file_exists(override_value))
                return override_value;

            const std::string from_directory = tool_from_home(override_value, tool_name);
            if (!from_directory.empty())
                return from_directory;
        }
    }

    std::string home = environment("LAVA_JAVA_HOME");
    std::string found = tool_from_home(home, tool_name);
    if (!found.empty())
        return found;

    home = environment("JAVA_HOME");
    found = tool_from_home(home, tool_name);
    if (!found.empty())
        return found;

    // A portable LAVA installation may contain its own runtime directory.
    const std::string exe_dir = exe_directory();
    if (!exe_dir.empty())
    {
        const fs::path root = fs::path(exe_dir).parent_path();
        found = tool_from_home((root / "runtime").string(), tool_name);
        if (!found.empty())
            return found;
        found = tool_from_home((root / "jre").string(), tool_name);
        if (!found.empty())
            return found;
    }

    char buffer[MAX_PATH] = {};
    DWORD length = SearchPathA(nullptr, tool_name.c_str(), nullptr,
                               MAX_PATH, buffer, nullptr);
    if (length > 0 && length < MAX_PATH)
        return std::string(buffer, length);

    return {};
}

std::string quote_argument(const std::string& value)
{
    // Windows command-line quoting rules: escape quotes and trailing backslashes.
    std::string result = "\"";
    size_t slashes = 0;

    for (char ch : value)
    {
        if (ch == '\\')
        {
            ++slashes;
            continue;
        }

        if (ch == '"')
        {
            result.append(slashes * 2 + 1, '\\');
            result.push_back('"');
            slashes = 0;
            continue;
        }

        result.append(slashes, '\\');
        slashes = 0;
        result.push_back(ch);
    }

    result.append(slashes * 2, '\\');
    result.push_back('"');
    return result;
}

int run_process(const std::string& executable,
                const std::vector<std::string>& arguments,
                bool create_no_window)
{
    if (!file_exists(executable))
    {
        std::cerr << "LAVA: executable not found: " << executable << "\n";
        return 9009;
    }

    std::string command_line = quote_argument(executable);
    for (const std::string& argument : arguments)
    {
        command_line.push_back(' ');
        command_line += quote_argument(argument);
    }

    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};

    DWORD flags = 0;
    if (create_no_window)
        flags |= CREATE_NO_WINDOW;

    // CreateProcess may modify its command-line buffer.
    std::vector<char> mutable_command(command_line.begin(), command_line.end());
    mutable_command.push_back('\0');

    const BOOL created = CreateProcessA(
        executable.c_str(),
        mutable_command.data(),
        nullptr,
        nullptr,
        TRUE,
        flags,
        nullptr,
        nullptr,
        &startup,
        &process
    );

    if (!created)
    {
        std::cerr << "LAVA: could not start " << executable
                  << " (Windows error " << GetLastError() << ").\n";
        return 9009;
    }

    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exit_code = 1;
    GetExitCodeProcess(process.hProcess, &exit_code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return static_cast<int>(exit_code);
}

std::string make_temp_directory()
{
    char temp_path[MAX_PATH] = {};
    DWORD length = GetTempPathA(MAX_PATH, temp_path);
    if (length == 0 || length >= MAX_PATH)
        return {};

    char temp_file[MAX_PATH] = {};
    if (GetTempFileNameA(temp_path, "lav", 0, temp_file) == 0)
        return {};

    DeleteFileA(temp_file);
    if (!CreateDirectoryA(temp_file, nullptr))
        return {};

    return temp_file;
}

void remove_tree(const std::string& path)
{
    if (path.empty())
        return;
    std::error_code error;
    fs::remove_all(fs::path(path), error);
}

bool read_text_file(const std::string& path, std::string& contents)
{
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return false;
    std::ostringstream stream;
    stream << input.rdbuf();
    if (!input.good() && !input.eof())
        return false;
    contents = stream.str();
    return true;
}

bool write_text_file(const std::string& path, const std::string& contents)
{
    std::error_code error;
    fs::create_directories(fs::path(path).parent_path(), error);

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return false;
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    return output.good();
}

std::string lowercase(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return value;
}

} // namespace lava
