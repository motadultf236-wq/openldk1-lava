#include "lava_common.hpp"

#include <filesystem>
#include <iostream>
#include <regex>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static void print_help()
{
    std::cout << "LAVA Compiler (lavac) 0.1\n"
              << "Usage: lavac <source.lava> [-o output.lavc]\n\n"
              << "Compiles Java-compatible LAVA source through the installed OpenJDK javac.\n";
}

static bool detect_main_class(const std::string& source,
                              const std::string& file_stem,
                              std::string& main_class)
{
    static const std::regex package_pattern(
        R"(\bpackage\s+([A-Za-z_$][A-Za-z0-9_$]*(?:\.[A-Za-z_$][A-Za-z0-9_$]*)*)\s*;)"
    );
    static const std::regex class_pattern(
        R"(\b(?:public\s+)?(?:(?:abstract|final|strictfp)\s+)*class\s+([A-Za-z_$][A-Za-z0-9_$]*)\b)"
    );
    static const std::regex main_pattern(
        R"(\bstatic\s+void\s+main\s*\(\s*(?:java\.lang\.)?String\s*(?:\[\s*\]|\.\.\.)\s+[A-Za-z_$][A-Za-z0-9_$]*\s*\))"
    );

    std::smatch match;
    if (!std::regex_search(source, match, class_pattern))
    {
        std::cerr << "LAVA: no top-level class declaration found.\n";
        return false;
    }

    const std::string class_name = match[1].str();
    if (class_name != file_stem)
    {
        std::cerr << "LAVA: for this first release, the public class name must match the .lava filename.\n"
                  << "       File: " << file_stem << ".lava; class: " << class_name << "\n";
        return false;
    }

    if (!std::regex_search(source, main_pattern))
    {
        std::cerr << "LAVA: entry point not found. Add: public static void main(String[] args).\n";
        return false;
    }

    std::string package_name;
    if (std::regex_search(source, match, package_pattern))
        package_name = match[1].str();

    main_class = package_name.empty() ? class_name : package_name + "." + class_name;
    return true;
}

int main(int argc, char** argv)
{
    if (argc < 2 || std::string(argv[1]) == "-help" ||
        std::string(argv[1]) == "--help" || std::string(argv[1]) == "/?")
    {
        print_help();
        return argc < 2 ? 2 : 0;
    }

    fs::path input = fs::absolute(fs::path(argv[1])).lexically_normal();
    fs::path output = input;
    output.replace_extension(".lavc");

    for (int i = 2; i < argc; ++i)
    {
        if (std::string(argv[i]) == "-o" && i + 1 < argc)
            output = fs::absolute(fs::path(argv[++i])).lexically_normal();
        else
        {
            std::cerr << "LAVA: unknown argument: " << argv[i] << "\n";
            return 2;
        }
    }

    if (lava::lowercase(input.extension().string()) != ".lava")
    {
        std::cerr << "LAVA: input must have the .lava extension.\n";
        return 2;
    }

    std::string source;
    if (!lava::read_text_file(input.string(), source))
    {
        std::cerr << "LAVA: cannot read source: " << input.string() << "\n";
        return 1;
    }

    const std::string file_stem = input.stem().string();
    std::string main_class;
    if (!detect_main_class(source, file_stem, main_class))
        return 1;

    const std::string javac = lava::find_jdk_tool("javac.exe", "LAVA_JAVAC");
    const std::string jar = lava::find_jdk_tool("jar.exe", "LAVA_JAR");
    if (javac.empty() || jar.empty())
    {
        std::cerr << "LAVA: javac.exe and jar.exe were not found. Install an OpenJDK JDK and set JAVA_HOME.\n";
        return 9009;
    }

    const std::string work = lava::make_temp_directory();
    if (work.empty())
    {
        std::cerr << "LAVA: could not create a temporary build directory.\n";
        return 1;
    }

    const fs::path work_path(work);
    const fs::path source_copy = work_path / (file_stem + ".java");
    const fs::path classes = work_path / "classes";
    std::error_code error;
    fs::create_directories(classes, error);

    if (error || !lava::write_text_file(source_copy.string(), source))
    {
        lava::remove_tree(work);
        std::cerr << "LAVA: could not prepare compiler input.\n";
        return 1;
    }

    std::cout << "LAVA Compiler 0.1\nCompiling " << input.filename().string() << "...\n";
    int result = lava::run_process(javac,
        {"-encoding", "UTF-8", "-d", classes.string(), source_copy.string()});
    if (result != 0)
    {
        lava::remove_tree(work);
        return result;
    }

    // Convert the fully qualified class name into its output path.
    fs::path class_path = classes;
    size_t start = 0;
    size_t dot = main_class.find('.');
    while (dot != std::string::npos)
    {
        class_path /= main_class.substr(start, dot - start);
        start = dot + 1;
        dot = main_class.find('.', start);
    }
    class_path /= main_class.substr(start) + ".class";
    if (!fs::exists(class_path))
    {
        lava::remove_tree(work);
        std::cerr << "LAVA: expected entry class was not produced: " << main_class << "\n";
        return 1;
    }

    const std::string metadata =
        "LAVA-Format-Version: 1\r\n"
        "Main-Class: " + main_class + "\r\n";

    if (!lava::write_text_file((classes / "META-INF" / "LAVA.MF").string(), metadata))
    {
        lava::remove_tree(work);
        std::cerr << "LAVA: could not write LAVA class metadata.\n";
        return 1;
    }

    result = lava::run_process(jar,
        {"--create", "--file", output.string(), "-C", classes.string(), "."});

    lava::remove_tree(work);
    if (result != 0)
        return result;

    std::cout << "Created LAVA class: " << output.string() << "\n";
    return 0;
}
