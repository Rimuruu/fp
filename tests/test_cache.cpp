// Layer 2 — cache tests: get_fp / free_fp behavior, including the
// dangling-pointer bug free_fp leaves behind.

#include "helpers.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace fp_tests;

TEST_CASE("cache: second get_fp hits the cache", "[cache]") {
    Scratch scratch;
    write_file(scratch.dir / "a.txt", "cached content");
    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    fp::pack p(scratch.pack_path.string());

    auto entry = find_by_name(p, "a.txt");
    REQUIRE(entry != nullptr);
    REQUIRE(entry->cached == nullptr);

    auto first = p.get_fp(entry->hash);
    REQUIRE(first != nullptr);
    REQUIRE(first->cached != nullptr);
    void* first_ptr = first->cached;

    auto second = p.get_fp(entry->hash);
    REQUIRE(second != nullptr);
    CHECK(second->cached == first_ptr); // cache hit: same buffer, no re-read
}

TEST_CASE("cache: unknown hash returns nullptr", "[cache]") {
    Scratch scratch;
    write_file(scratch.dir / "a.txt", "x");
    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    fp::pack p(scratch.pack_path.string());

    auto entry = find_by_name(p, "a.txt");
    REQUIRE(entry != nullptr);
    REQUIRE(p.get_fp(entry->hash) != nullptr);
    CHECK(p.get_fp(0xDEADBEEF) == nullptr); // miss
}

TEST_CASE("cache: free_fp on an unknown hash is a no-op", "[cache]") {
    Scratch scratch;
    write_file(scratch.dir / "a.txt", "x");
    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    fp::pack p(scratch.pack_path.string());

    REQUIRE(p.file_packs.size() == 1);
    p.free_fp(0x12345678); // must not throw or crash
    CHECK(p.file_packs.size() == 1);
}

TEST_CASE("cache: free_fp releases the buffer and the next get_fp re-reads", "[cache]") {
    Scratch scratch;
    write_file(scratch.dir / "a.txt", "hello");
    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    fp::pack p(scratch.pack_path.string());
    auto entry = find_by_name(p, "a.txt");
    REQUIRE(entry != nullptr);
    p.get_fp(entry->hash);
    REQUIRE(entry->cached != nullptr);
    p.free_fp(entry->hash);
    // free_fp deletes the buffer and nulls the pointer, so the entry no
    // longer looks cached and get_fp reads the file again.
    CHECK(entry->cached == nullptr);
    auto again = p.get_fp(entry->hash);
    REQUIRE(again->cached != nullptr);
    CHECK(contents_of(entry) == "hello");
}