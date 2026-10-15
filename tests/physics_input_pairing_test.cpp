#include "../PhysicsInputPairing.h"
#include <cassert>

struct Input { int jump = 0; float steer = 0; };
using PhysicsInputPairing::Kind;

int main() {
    PhysicsInputPairing::Pairer<Input> p;
    assert(p.observe(635, Input{ 1, -0.5f }).kind == Kind::Seeded);
    // Simulated state observed at 636 belongs to input applied at 635.
    auto step = p.observe(636, Input{ 0, 0.2f });
    assert(step.kind == Kind::Matched);
    assert(step.appliedFrame == 635 && step.input.jump == 1 && step.input.steer == -0.5f);
    assert(p.observe(636, Input{ 1, 0.5f }).kind == Kind::Duplicate);
    step = p.observe(637, Input{ 0, 0 });
    assert(step.kind == Kind::Matched && step.input.jump == 1 && step.input.steer == 0.5f);
    assert(p.observe(641, Input{ 1, 0 }).kind == Kind::Gap);
    step = p.observe(642, Input{ 0, 0 });
    assert(step.kind == Kind::Matched && step.appliedFrame == 641);
    assert(p.observe(20, Input{ 0, 0 }).kind == Kind::Reset);
    assert(p.observe(21, Input{ 1, 0 }).kind == Kind::Matched);
    p.reset();
    assert(p.observe(23, Input{ 1, 0 }).kind == Kind::Seeded);
}
