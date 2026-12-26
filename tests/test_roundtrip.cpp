// Layer 2 — round-trip tests: write a folder into a pack, read it back,
// compare every file byte-for-byte.

#include "helpers.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>

using namespace fp_tests;

TEST_CASE("round trip: flat folder of small files", "[roundtrip]") {
    Scratch scratch;
    write_file(scratch.dir / "alpha.txt", "first file");
    write_file(scratch.dir / "beta.bin", std::string(1024, 'x'));
    write_file(scratch.dir / "gamma.txt", "third");

    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    fp::pack p(scratch.pack_path.string());

    REQUIRE(p.file_packs.size() == 3);

    auto alpha = find_by_name(p, "alpha.txt");
    auto beta = find_by_name(p, "beta.bin");
    auto gamma = find_by_name(p, "gamma.txt");
    REQUIRE(alpha != nullptr);
    REQUIRE(beta != nullptr);
    REQUIRE(gamma != nullptr);

    REQUIRE(p.get_fp(alpha->hash) != nullptr);
    REQUIRE(p.get_fp(beta->hash) != nullptr);
    REQUIRE(p.get_fp(gamma->hash) != nullptr);

    CHECK(contents_of(alpha) == "first file");
    CHECK(contents_of(beta) == std::string(1024, 'x'));
    CHECK(contents_of(gamma) == "third");
}

TEST_CASE("round trip: sizes at the edges", "[roundtrip]") {
    Scratch scratch;
    write_file(scratch.dir / "empty.bin", "");
    write_file(scratch.dir / "one.bin", "1");
    write_file(scratch.dir / "big.bin", std::string(1u << 20, 'q'));

    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    fp::pack p(scratch.pack_path.string());

    REQUIRE(p.file_packs.size() == 3);
    auto empty = find_by_name(p, "empty.bin");
    auto one = find_by_name(p, "one.bin");
    auto big = find_by_name(p, "big.bin");
    REQUIRE(empty != nullptr);
    REQUIRE(one != nullptr);
    REQUIRE(big != nullptr);

    REQUIRE(p.get_fp(empty->hash) != nullptr);
    REQUIRE(p.get_fp(one->hash) != nullptr);
    REQUIRE(p.get_fp(big->hash) != nullptr);

    CHECK(empty->size == 0);
    CHECK(contents_of(empty) == "");
    CHECK(contents_of(one) == "1");
    CHECK(contents_of(big) == std::string(1u << 20, 'q'));
}

TEST_CASE("round trip: subdirectories keep relative paths", "[roundtrip]") {
    Scratch scratch;
    fs::create_directories(scratch.dir / "assets" / "textures");
    write_file(scratch.dir / "assets" / "readme.txt", "root file");
    write_file(scratch.dir / "assets" / "textures" / "tile.png", std::string(512, 't'));

    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    fp::pack p(scratch.pack_path.string());

    REQUIRE(p.file_packs.size() == 2);

    auto readme = find_by_name(p, "assets" + std::string(1, fs::path::preferred_separator) + "readme.txt");
    auto tile = find_by_name(p, "assets" + std::string(1, fs::path::preferred_separator) + "textures" +
                                             std::string(1, fs::path::preferred_separator) + "tile.png");
    REQUIRE(readme != nullptr);
    REQUIRE(tile != nullptr);

    REQUIRE(p.get_fp(readme->hash) != nullptr);
    REQUIRE(p.get_fp(tile->hash) != nullptr);

    CHECK(contents_of(readme) == "root file");
    CHECK(contents_of(tile) == std::string(512, 't'));
}

TEST_CASE("round trip: empty folder packs and unpacks to zero files", "[roundtrip]") {
    Scratch scratch; // no files written

    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    fp::pack p(scratch.pack_path.string());

    CHECK(p.file_packs.size() == 0);
    CHECK(p.size == 0);
}

TEST_CASE("round trip: many files", "[roundtrip]") {
    Scratch scratch;
    constexpr int count = 300;
    for (int i = 0; i < count; ++i) {
        write_file(scratch.dir / ("file_" + std::to_string(i) + ".dat"),
                   std::to_string(i) + std::string(64, 'z'));
    }

    fp::write_pack(scratch.dir.string(), scratch.pack_path.string());
    fp::pack p(scratch.pack_path.string());

    REQUIRE(p.file_packs.size() == count);
    for (int i = 0; i < count; ++i) {
        auto entry = find_by_name(p, "file_" + std::to_string(i) + ".dat");
        REQUIRE(entry != nullptr);
        REQUIRE(p.get_fp(entry->hash) != nullptr);
        CHECK(contents_of(entry) == std::to_string(i) + std::string(64, 'z'));
    }
}