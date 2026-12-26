#ifndef FP_TESTS_HELPERS_HPP
#define FP_TESTS_HELPERS_HPP

#include "fp.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace fp_tests {

inline std::string read_file(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>{}};
}

inline void write_file(const fs::path& path, const std::string& contents) {
    std::ofstream out(path, std::ios::binary);
    out << contents;
}

inline std::vector<unsigned char> read_bytes(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<unsigned char>{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>{}};
}

inline void write_bytes(const fs::path& path, const std::vector<unsigned char>& bytes) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

// Unique scratch folder under the system temp directory, removed on
// destruction. The pack output lives next to it so the folder being packed
// never contains the pack itself.
struct Scratch {
    fs::path dir;
    fs::path pack_path;
    Scratch() {
        static int counter = 0;
        const int id = ++counter;
        dir = fs::temp_directory_path() / ("fp_test_" + std::to_string(id));
        pack_path = fs::temp_directory_path() / ("fp_test_" + std::to_string(id) + ".pack");
        fs::create_directories(dir);
    }
    ~Scratch() {
        std::error_code ec;
        fs::remove_all(dir, ec);
        fs::remove(pack_path, ec);
    }
};

// write_pack stores the lexically-relative path (backslashes on Windows), so
// look files up by their stored name instead of re-hashing.
inline fp::shared_file_pack find_by_name(fp::pack& p, const std::string& name) {
    for (auto& [hash, entry] : p.file_packs) {
        if (entry->file_name == name) {
            return entry;
        }
    }
    return nullptr;
}

inline std::string contents_of(fp::shared_file_pack entry) {
    return std::string{static_cast<const char*>(entry->cached), entry->size};
}

} // namespace fp_tests

#endif