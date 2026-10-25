#pragma once
// Optional, fingerprinted timer metadata. Original .data/cpv1 bytes stay intact.
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace TrainingCheckpointStore {
inline std::filesystem::path SidecarPath(std::filesystem::path path) {
    path.replace_extension(".training");
    return path;
}
template<class State>
std::uint64_t Fingerprint(const State& state) {
    std::ostringstream out(std::ios::out | std::ios::binary);
    state.write(out);
    std::uint64_t hash = UINT64_C(14695981039346656037);
    for (unsigned char b : out.str()) { hash ^= b; hash *= UINT64_C(1099511628211); }
    return hash;
}
// Explicit byte encoding, independent of struct padding and host endianness.
inline void Put(std::ostream& out, std::uint64_t value, unsigned bytes) {
    for (unsigned i = 0; i < bytes; ++i) out.put(static_cast<char>((value >> (8*i)) & 255));
}
inline bool Get(std::istream& in, std::uint64_t& value, unsigned bytes) {
    value = 0;
    for (unsigned i = 0; i < bytes; ++i) {
        const int c = in.get();
        if (c == EOF) return false;
        value |= static_cast<std::uint64_t>(c) << (8*i);
    }
    return true;
}
inline constexpr char Magic[] = "FPCTIME1";
template<class State>
bool Save(const std::filesystem::path& preset, const std::vector<State>& states) {
    if (states.size() > 100000) return false;
    const auto path = SidecarPath(preset);
    bool any = false;
    for (const auto& state : states) {
        if (!std::isfinite(state.time) || state.time < -1.0f || state.time > 1.0e8f) return false;
        any = any || state.time >= 0;
    }
    if (!any) { std::error_code ec; std::filesystem::remove(path, ec); return !ec; }
    auto temp = path; temp += ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        out.write(Magic, 8);
        Put(out, states.size(), 4);
        for (const auto& state : states) {
            Put(out, Fingerprint(state), 8);
            static_assert(sizeof(float) == 4, "32-bit float required");
            std::uint32_t bits;
            std::memcpy(&bits, &state.time, 4);
            Put(out, bits, 4);
        }
        out.flush();
        if (!out) return false;
    }
    std::error_code ec;
    std::filesystem::rename(temp, path, ec);
    if (ec) {
        std::error_code existsError;
        if (!std::filesystem::exists(path, existsError) || existsError) return false;
        std::filesystem::remove(path, ec);
        if (ec) return false;
        std::filesystem::rename(temp, path, ec);
    }
    return !ec;
}
template<class State>
bool Load(const std::filesystem::path& preset, std::vector<State>& states) {
    std::ifstream in(SidecarPath(preset), std::ios::binary);
    char magic[8]{};
    if (!in.read(magic, 8) || std::memcmp(magic, Magic, 8)) return false;
    std::uint64_t count;
    if (!Get(in, count, 4) || count != states.size() || count > 100000) return false;
    std::vector<float> times(states.size(), -1.0f);
    for (std::size_t i = 0; i < states.size(); ++i) {
        std::uint64_t fingerprint, encoded;
        if (!Get(in, fingerprint, 8) || !Get(in, encoded, 4)) return false;
        const auto bits = static_cast<std::uint32_t>(encoded);
        float time;
        std::memcpy(&time, &bits, 4);
        if (!std::isfinite(time) || time < -1.0f || time > 1.0e8f) return false;
        if (fingerprint == Fingerprint(states[i])) times[i] = time;
    }
    if (in.peek() != EOF) return false;
    for (std::size_t i = 0; i < states.size(); ++i) states[i].time = times[i];
    return true;
}
}
