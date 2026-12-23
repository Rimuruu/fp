#include "fp.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;

fp::file_pack::file_pack(std::string file_path, std::string file_name, uint32_t offset)
{
    std::cout << "[file_pack] opening: " << file_path << std::endl;

    std::ifstream file(file_path, std::ios::binary);
    if (!file)
        throw std::runtime_error("error while reading file: " + file_path);
    file.seekg(0, file.end);
    this->size = file.tellg();
    file.seekg(0, file.beg);

    file.close();

    this->hash = Fnv1a32(std::string_view(file_name));
    this->offset = offset;
    this->file_path = file_path;
    this->file_name = file_name;

    std::cout << "[file_pack] name=" << this->file_name
              << " hash=" << this->hash
              << " size=" << this->size
              << " offset=" << this->offset << std::endl;
}

char* fp::file_pack::serialize(uint32_t* count){
    size_t fs = this->file_name.size();
    uint32_t bsize = sizeof(uint32_t)*3 + fs;
    char* buffer = new char[bsize];

    memcpy_s(buffer,bsize,&this->hash,sizeof(uint32_t));
    memcpy_s(buffer+sizeof(uint32_t),bsize,&this->size,sizeof(uint32_t));
    memcpy_s(buffer+sizeof(uint32_t)*2,bsize,&this->offset,sizeof(uint32_t));
    memcpy_s(buffer+sizeof(uint32_t)*3,bsize,this->file_name.c_str(),fs);

    *count = bsize;   // FIX: tell the caller how many bytes to write

    std::cout << "[serialize] " << this->file_name
              << " name_length=" << fs << " bytes=" << bsize << std::endl;
    return buffer;
}

void fp::pack::cache_file_pack(fp::shared_file_pack f)
{
}
void fp::pack::pop_file_pack()
{
}
void fp::pack::free_cache()
{
}

void fp::write_pack(std::string folder_path, std::string output_path)
{
    std::cout << "[write_pack] folder=" << folder_path
              << " output=" << output_path << std::endl;

    std::error_code ec;
    const fs::path folder = folder_path;
    std::ofstream file(output_path, std::ios::binary);
    std::vector<file_pack> file_packs;
    if (!file)
        throw std::runtime_error("error output");

    if (!fs::is_directory(folder, ec))
        throw std::runtime_error("not a folder");

    uint32_t count = std::count_if(
        fs::recursive_directory_iterator(folder),
        fs::recursive_directory_iterator{}, // end iterator
        [](const fs::directory_entry &e)
        { return e.is_regular_file(); });

    std::cout << "[write_pack] file count=" << count
              << " (written on " << sizeof(count) << " bytes)" << std::endl;

    file.write(reinterpret_cast<const char *>(&count), sizeof(count));
    uint32_t offset = 0;
    for (const auto &entry : fs::recursive_directory_iterator(folder))
    {
        if (entry.is_regular_file())
        {
            file_pack fp_tmp = file_pack(entry.path().string(), entry.path().lexically_relative(folder).string(),offset);
            uint32_t size = 0;
            char* buffer = fp_tmp.serialize(&size);
            file.write(buffer, size);
            file_packs.emplace_back(fp_tmp);
            offset += fp_tmp.size;
            delete[] buffer;

            std::cout << "[header] position=" << file.tellp()
                      << " next_offset=" << offset << std::endl;
        }
    }

    std::cout << "[data] starts at " << file.tellp() << std::endl;

    for (const auto &fp_temp : file_packs)
    {
        std::ifstream fr(fp_temp.file_path, std::ios::binary);
        if (!fr)
            std::cout << "[data] CANNOT OPEN " << fp_temp.file_path << std::endl;
        fr.seekg(0, fr.end);
        uint32_t fr_size = fr.tellg();
        fr.seekg(0, fr.beg);
        char* buffer = new char[fr_size];
        fr.read(buffer, fr_size);
        std::cout << "[data] " << fp_temp.file_name
                  << " expected=" << fp_temp.size
                  << " read=" << fr.gcount()
                  << " position=" << file.tellp() << std::endl;
        file.write(buffer, fr_size);
        delete[] buffer;
    }

    file.close();
    std::cout << "[write_pack] " << (file.fail() ? "FAILED" : "done") << std::endl;
}