#include "linden_common.h"
#include "llsd.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <vector>

struct LLModel { static constexpr size_t NUM_LODS = 5; };
struct LLVolumeLODGroup { static constexpr size_t NUM_LODS = 4; };

struct LLFileSystem
{
    bool can_seek = true;
    std::vector<U8> data;
    S32 bytes_read = 0;

    bool seek(S32 offset) const { return can_seek && offset == 5; }
    bool read(U8* buffer, S32 size)
    {
        bytes_read = llmin(size, static_cast<S32>(data.size()));
        std::copy_n(data.begin(), bytes_read, buffer);
        return bytes_read > 0;
    }
    S32 getLastBytesRead() const { return bytes_read; }
};

struct Request
{
    S32* mDecompID = nullptr;
    std::vector<S32> mPositions;
    std::vector<U16> mIndices;
    // @REQUEST_VALIDATION@
};

// @MESH_VALIDATION@

static void check(bool passed, const char* description)
{
    if (!passed)
    {
        std::cerr << "Failed: " << description << '\n';
        std::exit(1);
    }
}

int main()
{
    check(mesh_range_fits(100, 8, 24, 132), "exact response endpoint");
    check(!mesh_range_fits(100, 8, 24, 131), "one byte short");
    check(!mesh_range_fits(100, -1, 24, 132), "negative offset");
    check(!mesh_range_fits(100, 8, 0, 132), "empty section");
    check(!mesh_range_fits(100, S32_MAX, S32_MAX, S32_MAX), "wide range arithmetic");

    LLSD encoded = LLSD::emptyMap();
    encoded["version"] = 1;
    encoded["high_lod"]["offset"] = 0;
    encoded["high_lod"]["size"] = 32;
    encoded["skin"]["offset"] = 32;
    encoded["skin"]["size"] = 16;
    encoded["physics_convex"]["offset"] = S32_MAX - 100 - CACHE_PREAMBLE_SIZE - 1;
    encoded["physics_convex"]["size"] = 1;
    encoded["physics_mesh"]["offset"] = S32_MAX - 1;
    encoded["physics_mesh"]["size"] = 2;
    LLMeshHeader header;
    check(header.fromLLSD(encoded, 100), "neighboring sections and optional malformed extent");
    check(header.mLodSize[3] == 32 && header.mSkinOffset == 32, "valid section geometry");
    check(header.mPhysicsConvexSize == 1, "largest representable cache endpoint");
    check(header.mPhysicsMeshSize == -1, "reject unrepresentable cache endpoint");
    header.setFromFlags(~U32{0});
    check(header.mSkinInCache && !header.mPhysicsMeshInCache && !header.mLodInCache[0],
          "cache flags cannot revive absent sections");

    encoded["skin"]["offset"] = 31;
    check(!header.fromLLSD(encoded, 100), "overlapping LOD and skin");
    encoded["skin"]["offset"] = "32";
    check(header.fromLLSD(encoded, 100) && header.mSkinSize == -1, "noninteger section");
    encoded["version"] = -1;
    check(header.fromLLSD(encoded, 100) && header.mVersion == S32_MAX, "unsupported negative version");
    check(!header.fromLLSD(LLSD::emptyArray(), 100), "non-map header");

    LLFileSystem file;
    std::array<U8, 4> buffer = {9, 9, 9, 9};
    file.data = {1, 2, 3};
    check(!read_mesh_cache_section(file, 5, buffer.data(), 4), "short disk read ignores old buffer tail");
    file.data = {0, 0, 0, 0};
    check(!read_mesh_cache_section(file, 5, buffer.data(), 4), "unwritten reserved section");
    file.data[3] = 4;
    check(read_mesh_cache_section(file, 5, buffer.data(), 4), "complete cached section");
    file.can_seek = false;
    check(!read_mesh_cache_section(file, 5, buffer.data(), 4), "failed cache seek");

    Request request;
    S32 decomposition_id = -1;
    check(!request.isValid() && !request.isValid(true), "empty decomposition");
    request.mDecompID = &decomposition_id;
    request.mPositions = {1, 2, 3};
    check(!request.isValid() && request.isValid(true), "vertex-only single hull");
    request.mIndices = {0, 1, 2};
    check(request.isValid(), "indexed decomposition");
    request.mDecompID = nullptr;
    check(!request.isValid(), "missing decomposition owner");

    std::cout << "Mesh input validation passed\n";
}
