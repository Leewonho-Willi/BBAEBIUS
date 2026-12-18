#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
using Visit = Shop::Visit;

static void openShop(Game& g, Visit& shop, float dt) {
    g.selectSeries(Series::Story);
    g.restart();
    g.b.hp = 0;
    for (int i = 0; i * dt < 1.f; ++i) g.tick(dt, 0);
    assert(g.phase == Reward && g.purse.paidBout == g.boutId && g.wait > .85f);
    shop.begin(g, 0);
}

static void checkAxes(float dt, int sens) {
    Game g, duel;
    Visit shop;
    openShop(g, shop, dt);
    duel.playerView = true;
    const float start = shop.pitch;
    duel.elevation = -start;
    const float scale = .001f * sens;
    const float z0 = shop.direction().z;
    // ArenaMode passes the same per-sample deltas to both cameras.
    auto move = [&](float x, float y) {
        duel.rotateView(x * scale, -y * scale);
        shop.advance(g, dt, 0, x * scale, -y * scale);
        // FieldCamera::Frame constructs the forward ray in world coordinates.
        const V ray = duel.forward() * cosf(duel.elevation) - Up * sinf(duel.elevation);
        assert((shop.direction() - ray).len() < 1e-5f);
    };
    move(0, 40);
    assert(shop.direction().z > z0 && shop.yaw == 0);
    assert(fabsf(shop.pitch - start - 40 * scale) < 1e-6f);
    move(0, -80);
    assert(shop.direction().z < z0);
    move(0, 40);
    move(30, 0);
    assert(shop.direction().y > 0 && fabsf(shop.pitch - start) < 1e-6f);
    move(-60, 0);
    assert(shop.direction().y < 0);
    move(30, 0);
    assert(fabsf(shop.yaw) < 1e-6f && fabsf(shop.direction().z - z0) < 1e-6f);

    // Shop limits differ from the field. Reversing at a stop must respond immediately.
    shop.advance(g, dt, 0, 0, -4.f);
    assert(shop.pitch == .9f);
    shop.advance(g, dt, 0, 0, scale);
    assert(shop.pitch < .9f);
    shop.advance(g, dt, 0, 0, 4.f);
    assert(shop.pitch == -1.20f);
    shop.advance(g, dt, 0, 0, -scale);
    assert(shop.pitch > -1.20f);
}

static void checkReturn(float dt, bool buy) {
    Game g;
    Visit shop;
    openShop(g, shop, dt);
    for (int i = 0; i * dt < .85f; ++i) shop.advance(g, dt, Forward);
    shop.advance(g, dt, 0, .17f, -.2f);
    assert(shop.atCounter());
    const V before = shop.direction();
    const float pitch = shop.pitch, yaw = shop.yaw;
    shop.advance(g, dt, Shove);
    assert(shop.stage == Visit::Approach);
    auto locked = [&](int key) {
        shop.advance(g, dt, key, .31f, -.42f);
        assert(shop.pitch == pitch && shop.yaw == yaw);
    };
    for (int i = 0; i * dt < 1.f; ++i) locked(0);
    assert(shop.stage == Visit::Inspect);
    const V focused = shop.direction();
    locked(0);
    assert((shop.direction() - focused).len() < 1e-5f);
    locked(buy ? Shove : Heavy);
    assert(shop.stage == (buy ? Visit::Handover : Visit::Withdraw));
    for (int i = 0; i * dt < 3.f && shop.stage != Visit::Explore; ++i) locked(0);
    assert(shop.stage == Visit::Explore && shop.sold == buy);
    assert((shop.direction() - before).len() < 1e-5f);
    shop.advance(g, dt, 0, 0, .05f);
    assert(shop.direction().z < before.z);
}

int main() {
    for (int hz : {30, 60, 120}) {
        const float dt = 1.f / hz;
        for (int sens = 1; sens <= 6; ++sens) checkAxes(dt, sens);
        checkReturn(dt, false);
        checkReturn(dt, true);
        std::printf("E01 %d Hz: sensitivities 1-6, world rays, limits, cancel and purchase OK\n", hz);
    }
}
