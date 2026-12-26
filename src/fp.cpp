#include "fp.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;


#ifndef FP_ENABLE_LOG
    bool fp::QUIET = false;
#else
    bool fp::QUIET = true;
#endif

bool fp::safe_copy(void *dest, std::size_t dest_size, const void *src, std::size_t count) {
    if (count == 0)
        return true;
    if (dest == nullptr || src == nullptr || count > dest_size)
        return false;
    std::memcpy(dest, src, count);
    return true;
}

bool fp::copy_bytes(std::ifstream &in, std::ofstream &out, std::uint32_t n) {
    char buffer[4096];

    while (n > 0) {
        std::streamsize chunk = static_cast<std::streamsize>(
            std::min<std::uint32_t>(n, sizeof(buffer)));

        if (!in.read(buffer, chunk))
            return false;    // input ended too early
        if (!out.write(buffer, chunk))
            return false;    // write error
        n -= chunk;
    }
    return true;
}

fp::file_pack::file_pack(std::string file_path, std::string file_name, uint32_t offset)
{
    QUIET_LOG_FP("[file_pack] opening: " << file_path << std::endl);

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

    QUIET_LOG_FP( "[file_pack] name=" << this->file_name
              << " hash=" << this->hash
              << " size=" << this->size
              << " offset=" << this->offset );
}

char* fp::file_pack::serialize(uint32_t* count){
    uint32_t fs = this->file_name.size();
    uint32_t bsize = sizeof(uint32_t)*4 + fs;
    char* buffer = new char[bsize];
    uint32_t offset = 0;

    safe_copy(buffer,bsize,&this->hash,sizeof(uint32_t));
    offset += sizeof(uint32_t);
    safe_copy(buffer+offset,bsize-offset,&this->size,sizeof(uint32_t));
    offset += sizeof(uint32_t);
    safe_copy(buffer+offset,bsize-offset,&this->offset,sizeof(uint32_t));
    offset += sizeof(uint32_t);
    safe_copy(buffer+offset,bsize-offset,&fs,sizeof(uint32_t));
    offset += sizeof(uint32_t);
    safe_copy(buffer+offset,bsize-offset,this->file_name.c_str(),fs);

    *count = bsize;   // FIX: tell the caller how many bytes to write

    QUIET_LOG_FP( "[serialize] " << this->file_name
              << " name_length=" << fs << " bytes=" << bsize << std::endl );
    return buffer;
}



void fp::write_pack(std::string folder_path, std::string output_path)
{
    QUIET_LOG_FP( "[write_pack] folder=" << folder_path
              << " output=" << output_path << std::endl);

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

    QUIET_LOG_FP( "[write_pack] file count=" << count
              << " (written on " << sizeof(count) << " bytes)" << std::endl);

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

            QUIET_LOG_FP( "[header] position=" << file.tellp()
                      << " next_offset=" << offset << std::endl );
        }
    }

    QUIET_LOG_FP("[data] starts at " << file.tellp() << std::endl);

    for (const auto &fp_temp : file_packs)
    {
        std::ifstream fr(fp_temp.file_path, std::ios::binary);
        if (!fr)
            QUIET_LOG_FP("[data] CANNOT OPEN " << fp_temp.file_path << std::endl);
        fr.seekg(0, fr.end);
        uint32_t fr_size = fr.tellg();
        fr.seekg(0, fr.beg);

        if(!fp::copy_bytes(fr, file, fr_size))
            throw std::runtime_error("error while reading file " + fp_temp.file_name );

        QUIET_LOG_FP( "[data] " << fp_temp.file_name
                  << " expected=" << fp_temp.size
                  << " read=" << fr.gcount()
                  << " position=" << file.tellp() << std::endl );
        fr.close();

    }

    file.close();
    DEBUG_LOG_FP("[write_pack] " << (file.fail() ? "FAILED" : "done") << std::endl);
}



fp::pack::pack(std::string path): path(path){

    std::ifstream file(path, std::ios::binary);
    uint32_t start_offset = 0;
    if (!file)
        throw std::runtime_error("error while reading file: " + path);
    file.seekg(0, file.end);
    uint32_t size = file.tellg();
    DEBUG_LOG_FP("[pack] file is " << size << " byte(s) " << std::endl);
    file.seekg(0, file.beg);
    if(size == 0)
        throw std::runtime_error("error while reading file: " + path);
    
    file.read(reinterpret_cast<char *>(&this->size),sizeof(uint32_t));
    if(!file)
        throw std::runtime_error("error while reading file: " + path);
    DEBUG_LOG_FP("[pack] file has " << this->size << " asset(s) " << std::endl);
    this->file_packs.reserve(this->size);
    for (size_t i = 0; i < this->size; i++)
    {
        shared_file_pack fp_tmp =std::make_shared<file_pack>();
        file.read(reinterpret_cast<char *>(&fp_tmp->hash),sizeof(uint32_t));
        if(!file)
            throw std::runtime_error("error while reading file: " + path);
        DEBUG_LOG_FP("[pack] file with hash " << fp_tmp->hash << std::endl);

        file.read(reinterpret_cast<char *>(&fp_tmp->size),sizeof(uint32_t));
        if(!file)
            throw std::runtime_error("error while reading file: " + path);
        DEBUG_LOG_FP("[pack] file with size " << fp_tmp->size << std::endl);

        file.read(reinterpret_cast<char *>(&fp_tmp->offset),sizeof(uint32_t));
        if(!file)
            throw std::runtime_error("error while reading file: " + path);
        DEBUG_LOG_FP("[pack] file with offset " << fp_tmp->offset << std::endl);


        uint32_t file_name_size = 0;
        file.read(reinterpret_cast<char *>(&file_name_size),sizeof(uint32_t));
        if(!file)
            throw std::runtime_error("error while reading file: " + path);
        DEBUG_LOG_FP("[pack] file with file name size " << file_name_size << std::endl);

        char * file_name = new char[file_name_size+1]; 

        file.read(reinterpret_cast<char *>(file_name),file_name_size);
        file_name[file_name_size] = '\0';
        if(!file)
            throw std::runtime_error("error while reading file: " + path);
        DEBUG_LOG_FP("[pack] file with filename " << file_name << std::endl);

        fp_tmp->file_name = std::string(file_name);
        delete[] file_name;

        this->file_packs.emplace(fp_tmp->hash,fp_tmp);
        
        
    }
    this->start_offset = file.tellg();
    DEBUG_LOG_FP("[pack] files start at offset " << this->start_offset << std::endl);
    file.close();




}
fp::shared_file_pack fp::pack::get_fp(std::string assetName){
    return get_fp(Fnv1a32(assetName));
}

fp::shared_file_pack fp::pack::get_fp(uint32_t hash){
    char* data = nullptr;
    auto it = this->file_packs.find(hash);
    if(it == this->file_packs.end()){
        return nullptr;
    }

    shared_file_pack fp = it->second;

    if(fp->cached){
        return fp;
    }

    data = new char[fp->size];
    std::ifstream file(this->path, std::ios::binary);
    if(!file){
        throw std::runtime_error("error while reading file: " + this->path);
    }
    file.seekg(this->start_offset + fp->offset, file.beg);
    file.read(data,fp->size);

    file.close();
    fp->cached = data;
    return fp;

}
void fp::pack::free_fp(uint32_t hash){
    auto it = this->file_packs.find(hash);
    if(it == this->file_packs.end()){
        return;
    }
    shared_file_pack fp = it->second;
    if(fp->cached){
        delete[] fp->cached;
        fp->cached = nullptr;
    }

}


void fp::pack::free_fp(std::string assetName){
    this->free_fp(fp::Fnv1a32(assetName));

}


fp::pack::~pack(){
    for (auto& it: this->file_packs) {
    
    if(it.second->cached){
        delete[] it.second->cached;
        it.second->cached = nullptr;
    }
}


}