#include <iostream>
#include <string>
#include "cxxopts.hpp"
#include <filesystem>
#include "fp.h"
#include <iomanip>

namespace fs = std::filesystem;


int pack_file(cxxopts::ParseResult args, cxxopts::Options options)
{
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
    fp::write_pack(input.string(), output.string());
    return 0;
}


void print_hex(const void *ptr, std::size_t size) {
    const unsigned char *bytes = static_cast<const unsigned char *>(ptr);

    for (std::size_t i = 0; i < size; ++i)
        QUIET_LOG_FP(std::hex << std::setw(2) << std::setfill('0')
                  << static_cast<int>(bytes[i]) << ' ');

    QUIET_LOG_FP( std::dec << '\n');   // back to decimal
}

int test_file(cxxopts::ParseResult args, cxxopts::Options options)
{
    if (!args.count("input") || !args.count("asset"))
    {
        std::cerr << "input and test asset required\n"
                  << options.help() << '\n';
        return 1;
    }

    fs::path input = args["input"].as<std::string>();
    fs::path asset = args["asset"].as<std::string>();
    fp::pack test_pack(input.string());
    uint32_t hash = fp::Fnv1a32(asset.string());
    fp::shared_file_pack fp = test_pack.get_fp(hash);

    if(fp) print_hex(fp->cached,fp->size);

    
    return 0;
    
}

int main(int argc, char **argv)
{

    cxxopts::Options options("fp", "Pack a folder into a file");
    options.add_options()("q,quiet", "Non verbose running")("t,test", "Test the integrity of a pack")("a,asset", "Asset name for testing ", cxxopts::value<std::string>())("i,input", "Input folder", cxxopts::value<std::string>())("o,output", "Output file", cxxopts::value<std::string>())("h,help", "Show help");
    options.parse_positional({"input", "output", "asset"});
    options.positional_help("<input> <output>\n  fp --test <input> <asset>");

    try
    {
        auto args = options.parse(argc, argv);

        if(!args.count("quiet")){
            fp::QUIET = false;
        }

        if (args.count("help"))
        {
            std::cout << options.help() << std::endl;
            return 0;
        }

        if (args.count("input") && args.count("output"))
        {
            return pack_file(args, options);
        }
        const bool test = args.count("test") > 0;

        if (test && args.count("input")&& args.count("asset"))
        {

            return test_file(args, options);
        }
        else {
            std::cout <<options.help() << std::endl;
        }
    }
    catch (const cxxopts::exceptions::exception &e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    return 0;
}