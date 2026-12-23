#ifndef FP_H
#define FP_H
#include <string>
#include <queue>
#include <memory>
#include <unordered_map>
#include <string_view>

#define DEFAULT_CACHED_SIZE 1024*32

namespace fp {



constexpr std::uint32_t Fnv1a32(std::string_view s) {
    std::uint32_t h = 2166136261u;       // offset basis (0x811C9DC5)
    for (unsigned char c : s) {
        h ^= c;
        h *= 16777619u;                  // FNV prime (0x01000193)
    }
    return h;
}


struct file_pack{
    uint32_t hash,size = 0, priority = 0,offset = 0;
    std::string file_name,file_path;
    void* cached;
    file_pack() = delete;
    file_pack(std::string file_path,std::string relative_file_path, uint32_t offset);
    file_pack(char* buffer, uint32_t size);
    char* serialize(uint32_t* count);
};

typedef  std::shared_ptr<file_pack> shared_file_pack; 

struct by_priority{
    bool operator()(const file_pack& a, const file_pack& b ){
        return a.priority > b.priority;
    }
};

struct pack {
    std::string path;
    uint32_t size,max_cached_size = DEFAULT_CACHED_SIZE,start_offset = 0;
    std::priority_queue<shared_file_pack,std::vector<shared_file_pack>, by_priority> cached_stack;


    void cache_file_pack(shared_file_pack f);
    void pop_file_pack();
    void free_cache();
 



};




void write_pack(std::string folder_path,std::string output_path);

void read_pack(std::string folder_path,std::string output_path);


}



#endif