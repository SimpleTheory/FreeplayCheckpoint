#include "../TrainingCheckpointStore.h"
#include <cassert>
#include <chrono>
#include <limits>
struct State {
    int marker;
    float time;
    void write(std::ostream& out) const { out.write(reinterpret_cast<const char*>(&marker), sizeof marker); }
};
int main() {
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() / ("cpt-timers-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    const auto preset = dir / "test.data";
    std::vector<State> states{{10, 7.25f}, {20, -1}};
    assert(TrainingCheckpointStore::Save(preset, states));
    states[0].time = -1;
    assert(TrainingCheckpointStore::Load(preset, states));
    assert(states[0].time == 7.25f && states[1].time == -1);
    states[0].marker = 11; // A different .data checkpoint must reject stale timer metadata.
    assert(TrainingCheckpointStore::Load(preset, states));
    assert(states[0].time == -1);
    states[0] = {10, 7.25f};
    assert(TrainingCheckpointStore::Save(preset, states));
    const auto sidecar = TrainingCheckpointStore::SidecarPath(preset);
    fs::resize_file(sidecar, fs::file_size(sidecar) - 1);
    states[0].time = -1;
    assert(!TrainingCheckpointStore::Load(preset, states));
    assert(states[0].time == -1); // All-or-nothing load on truncation.
    assert(TrainingCheckpointStore::Save(preset, states));
    assert(!fs::exists(sidecar)); // No metadata needed for all-legacy checkpoints.
    states[0].time = 5;
    assert(TrainingCheckpointStore::Save(preset, states));
    { std::ofstream out(sidecar, std::ios::binary | std::ios::app); out.put('!'); }
    assert(!TrainingCheckpointStore::Load(preset, states));
    states[0].time = std::numeric_limits<float>::quiet_NaN();
    assert(!TrainingCheckpointStore::Save(preset, states));
    fs::remove_all(dir);
}
