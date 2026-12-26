#ifndef FP_H
#define FP_H
#include <string>
#include <memory>
#include <unordered_map>
#include <cstdint>

#ifdef FP_ENABLE_LOG
    #define DEBUG_LOG_FP(x) do { std::cout << x; } while (0)
#else
    #define DEBUG_LOG_FP(x) do { } while (0)
#endif

#define QUIET_LOG_FP(x) do { if(!fp::QUIET) std::cout << x; } while (0)

namespace fp {

extern bool QUIET;

bool safe_copy(void *dest, std::size_t dest_size, const void *src, std::size_t count);
bool copy_bytes(std::ifstream &in, std::ofstream &out, std::uint32_t n) ;

constexpr std::uint32_t Fnv1a32(std::string_view s) {
    std::uint32_t h = 2166136261u;       // offset basis (0x811C9DC5)
    for (unsigned char c : s) {
        h ^= c;
        h *= 16777619u;                  // FNV prime (0x01000193)
    }
    return h;
}


struct file_pack{
    uint32_t hash,size = 0,offset = 0;
    std::string file_name,file_path;
    void* cached = nullptr;
    file_pack(){}
    file_pack(std::string file_path,std::string relative_file_path, uint32_t offset);

    char* serialize(uint32_t* count);
};

typedef  std::shared_ptr<file_pack> shared_file_pack; 



struct pack {
    std::string path;
    uint32_t size,start_offset = 0;
    std::unordered_map<uint32_t, shared_file_pack> file_packs;
    pack(std::string path);
    
    shared_file_pack get_fp(uint32_t hash);
    shared_file_pack get_fp(std::string assetName);
    void free_fp(uint32_t hash);
    void free_fp(std::string assetName);
    ~pack();



};




void write_pack(std::string folder_path,std::string output_path);

}

#endif