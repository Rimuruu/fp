#include <iostream>
#include <string>
#include "cxxopts.hpp"
#include <filesystem>
#include "fp.h"

namespace fs = std::filesystem;

int main(int argc, char **argv)
{

    cxxopts::Options options("packer", "Pack a folder into a file");
    options.add_options()("i,input", "Input folder", cxxopts::value<std::string>())("o,output", "Output file", cxxopts::value<std::string>())("h,help", "Show help");
    options.parse_positional({"input", "output"});
    options.positional_help("<input> <output>");

    try
    {
        auto args = options.parse(argc, argv);

        if (args.count("help"))
        {
            std::cout << options.help() << '\n';
            return 0;

        }
        if (!args.count("input") || !args.count("output"))
        {
            std::cerr << "Both input and output are required\n"
                      << options.help() << '\n';
            return 1;
        }

        fs::path input = args["input"].as<std::string>();
        fs::path output = args["output"].as<std::string>();

        if (!fs::is_directory(input))
        {
            std::cerr << "Input is not a folder: " << input << '\n';
            return 1;
        }
        std::cout << input << " -> " << output << '\n';
        fp::write_pack(input.string(),output.string());

        
    }
    catch (const cxxopts::exceptions::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }

    return 0;
}