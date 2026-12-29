#pragma once

#include <string>
#include <vector>

namespace lava {

std::string exe_directory();
std::string environment(const char* name);
std::string find_jdk_tool(const std::string& tool_name, const char* override_variable);
std::string quote_argument(const std::string& value);
int run_process(const std::string& executable,
                const std::vector<std::string>& arguments,
                bool create_no_window = false);
std::string make_temp_directory();
void remove_tree(const std::string& path);
bool read_text_file(const std::string& path, std::string& contents);
bool write_text_file(const std::string& path, const std::string& contents);
std::string lowercase(std::string value);
bool file_exists(const std::string& path);

} // namespace lava
