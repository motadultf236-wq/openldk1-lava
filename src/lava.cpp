#include "lava_common.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static void help()
{
    std::cout << "LAVA Translator / Packager 0.1\n"
              << "Usage: lava <input.lavc> [-o output.lav]\n\n"
              << "Packages a compiled LAVA class archive as an executable JAR-compatible .lav file.\n";
}

static std::string find_main_class(const std::string& manifest)
{
    size_t start = 0;
    while (start < manifest.size())
    {
        size_t end = manifest.find_first_of("\r\n", start);
        if (end == std::string::npos)
            end = manifest.size();

        const std::string line = manifest.substr(start, end - start);
        const std::string prefix = "Main-Class:";
        if (line.rfind(prefix, 0) == 0)
        {
            size_t value_start = prefix.size();
            while (value_start < line.size() && line[value_start] == ' ')
                ++value_start;
            return line.substr(value_start);
        }

        start = end;
        while (start < manifest.size() &&
               (manifest[start] == '\r' || manifest[start] == '\n'))
            ++start;
    }
    return {};
}

int main(int argc, char** argv)
{
    if (argc < 2 || std::string(argv[1]) == "-help" ||
        std::string(argv[1]) == "--help" || std::string(argv[1]) == "/?")
    {
        help();
        return argc < 2 ? 2 : 0;
    }

    fs::path input = fs::absolute(fs::path(argv[1])).lexically_normal();
    fs::path output = input;
    output.replace_extension(".lav");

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

    if (lava::lowercase(input.extension().string()) != ".lavc")
    {
        std::cerr << "LAVA: input must have the .lavc extension.\n";
        return 2;
    }
    if (!fs::exists(input))
    {
        std::cerr << "LAVA: input file does not exist: " << input.string() << "\n";
        return 1;
    }

    const std::string jar = lava::find_jdk_tool("jar.exe", "LAVA_JAR");
    if (jar.empty())
    {
        std::cerr << "LAVA: jar.exe was not found. Install an OpenJDK JDK and set JAVA_HOME.\n";
        return 9009;
    }

    const std::string work = lava::make_temp_directory();
    if (work.empty())
    {
        std::cerr << "LAVA: could not create temporary directory.\n";
        return 1;
    }

    std::cout << "LAVA Translator 0.1\nPackaging " << input.filename().string() << "...\n";
    int result = lava::run_process(jar,
        {"--extract", "--file", input.string(), "--dir", work});
    if (result != 0)
    {
        lava::remove_tree(work);
        std::cerr << "LAVA: input is not a readable LAVA class archive.\n";
        return result;
    }

    std::string metadata;
    const fs::path metadata_path = fs::path(work) / "META-INF" / "LAVA.MF";
    if (!lava::read_text_file(metadata_path.string(), metadata))
    {
        lava::remove_tree(work);
        std::cerr << "LAVA: missing META-INF/LAVA.MF. Compile the source with lavac.exe first.\n";
        return 1;
    }

    const std::string main_class = find_main_class(metadata);
    if (main_class.empty())
    {
        lava::remove_tree(work);
        std::cerr << "LAVA: Main-Class is missing from the compiled module.\n";
        return 1;
    }

    // Drop the compiler-stage default manifest so jar can generate the
    // final executable manifest with the Main-Class entry.
    std::error_code manifest_error;
    fs::remove(fs::path(work) / "META-INF" / "MANIFEST.MF", manifest_error);

    result = lava::run_process(jar,
        {"--create", "--file", output.string(), "--main-class", main_class,
         "-C", work, "."});

    lava::remove_tree(work);
    if (result != 0)
        return result;

    std::cout << "Created runnable LAVA package: " << output.string() << "\n"
              << "Main-Class: " << main_class << "\n";
    return 0;
}
