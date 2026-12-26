// Layer 3 — format and corruption tests: the byte layout of the pack file,
// and what happens when it is damaged.

#include "helpers.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

using namespace fp_tests;

namespace {

struct RawEntry {
    uint32_t hash;
    uint32_t size;
    uint32_t offset;
    std::string name;
};

// Parse the pack file exactly as write_pack lays it out:
// u32 count, then per entry: hash, size, offset, u32 name length, name bytes.
std::vector<RawEntry> parse_entries(const std::vector<unsigned char>& bytes) {
    uint32_t count = 0;
    std::memcpy(&count, bytes.data(), sizeof(count));
    size_t pos = sizeof(count);
    std::vector<RawEntry> out;
    for (uint32_t i = 0; i < count; ++i) {
        RawEntry e;
        std::memcpy(&e.hash, bytes.data() + pos, sizeof(e.hash)); pos += sizeof(e.hash);
        std::memcpy(&e.size, bytes.data() + pos, sizeof(e.size)); pos += sizeof(e.size);
        std::memcpy(&e.offset, bytes.data() + pos, sizeof(e.offset)); pos += sizeof(e.offset);
        uint32_t name_len = 0;
        std::memcpy(&name_len, bytes.data() + pos, sizeof(name_len)); pos += sizeof(name_len);
        e.name.assign(reinterpret_cast<const char*>(bytes.data() + pos), name_len);
        pos += name_len;
        out.push_back(e);
    }
    return out;
}

} // namespace

TEST_CASE("format: header, entry layout and data placement", "[format]") {
    Scratch scratch;
    write_file(scratch.dir / "one.txt", "aaaa");
    write_file(scratch.dir / "two.txt", std::string(100, 'b'));

    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    auto bytes = read_bytes(scratch.pack_path);

    REQUIRE(bytes.size() > 4);
    auto entries = parse_entries(bytes);
    REQUIRE(entries.size() == 2);

    uint32_t expected_offset = 0;
    for (const auto& e : entries) {
        CHECK(e.hash == fp::Fnv1a32(e.name));
        CHECK(e.offset == expected_offset);
        expected_offset += e.size;
    }
    CHECK(entries[0].size == 4);
    CHECK(entries[1].size == 100);

    // header size = 4 + sum of entry sizes; data follows immediately after
    size_t header_size = 4;
    for (const auto& e : entries) {
        header_size += 4 + 4 + 4 + 4 + e.name.size();
    }
    CHECK(bytes.size() == header_size + expected_offset);

    // data section: each file sits at start_offset + offset
    for (const auto& e : entries) {
        auto data = std::string(
            reinterpret_cast<const char*>(bytes.data() + header_size + e.offset), e.size);
        CHECK(data == (e.name == "one.txt" ? std::string("aaaa") : std::string(100, 'b')));
    }
}

TEST_CASE("corruption: truncated entry throws", "[format]") {
    Scratch scratch;
    write_file(scratch.dir / "one.txt", "aaaa");
    write_file(scratch.dir / "two.txt", std::string(100, 'b'));
    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());

    auto bytes = read_bytes(scratch.pack_path);
    // cut in the middle of the first entry's name
    bytes.resize(4 + 4 + 4 + 4 + 8 + 2); // hash, size, offset + 2 name bytes
    write_bytes(scratch.pack_path, bytes);

    REQUIRE_THROWS_AS(fp::pack(scratch.pack_path.string()), std::runtime_error);
}

TEST_CASE("corruption: inflated count throws", "[format]") {
    Scratch scratch;
    write_file(scratch.dir / "one.txt", "aaaa");
    write_file(scratch.dir / "two.txt", std::string(100, 'b'));
    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());

    auto bytes = read_bytes(scratch.pack_path);
    uint32_t inflated = 100; // only 2 entries exist
    std::memcpy(bytes.data(), &inflated, sizeof(inflated));
    write_bytes(scratch.pack_path, bytes);

    REQUIRE_THROWS_AS(fp::pack(scratch.pack_path.string()), std::runtime_error);
}

TEST_CASE("corruption: a file that is not a pack throws", "[format]") {
    Scratch scratch;
    std::vector<unsigned char> junk(64, 'A'); // count = 0x41414141, garbage entries
    write_bytes(scratch.pack_path, junk);

    REQUIRE_THROWS(fp::pack(scratch.pack_path.string()));
}

TEST_CASE("corruption: empty file throws", "[format]") {
    Scratch scratch;
    write_bytes(scratch.pack_path, {});

    REQUIRE_THROWS_AS(fp::pack(scratch.pack_path.string()), std::runtime_error);
}

TEST_CASE("collision: two paths with the same hash silently drop one file", "[format]") {
    // birthday search for two names that collide under FNV-1a
    std::unordered_map<uint32_t, std::string> seen;
    std::string a, b;
    for (uint32_t i = 0; i < 2000000 && a.empty(); ++i) {
        std::string name = "f" + std::to_string(i) + ".bin";
        uint32_t h = fp::Fnv1a32(name);
        auto it = seen.find(h);
        if (it != seen.end()) {
            a = it->second;
            b = name;
            break;
        }
        seen[h] = name;
    }
    REQUIRE(!a.empty());

    Scratch scratch;
    write_file(scratch.dir / a, "file a");
    write_file(scratch.dir / b, "file b");

    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    fp::pack p(scratch.pack_path.string());

    // emplace keeps the first entry and silently drops the second
    CHECK(p.file_packs.size() == 1);
}