#include "extrapolate.hpp"
#include "core/config.hpp"
#include "core/state.hpp"
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace megadav {

namespace {

constexpr float MAX_TICK_MOVE = 40.f;

struct Applied {
    PlayerObject* player = nullptr;
    CCPoint offset = CCPoint(0.f, 0.f);
};

struct Track {
    CCPoint velocity = CCPoint(0.f, 0.f);
    bool alive = false;
};

Track tracks[2];
Applied applied[2];
CCNode* appliedCamera = nullptr;
float appliedCameraX = 0.f;
float tickStep = 0.f;
int ticksThisFrame = 0;
float pending = 0.f;
float playerTravel = 0.f;
float cameraTravel = 0.f;
float cameraBefore = 0.f;
bool cameraBeforeValid = false;

CCNode* cameraNode(GJBaseGameLayer* layer) {
#if MEGADAV_EXTRAPOLATE
    return layer ? layer->m_objectLayer : nullptr;
#else
    (void)layer;
    return nullptr;
#endif
}

}

void extrapRestore() {
    for (auto& entry : applied) {
        if (entry.player) {
            entry.player->setPosition(entry.player->getPosition() - entry.offset);
        }
        entry.player = nullptr;
        entry.offset = CCPoint(0.f, 0.f);
    }
    if (appliedCamera) {
        appliedCamera->setPositionX(appliedCamera->getPositionX() - appliedCameraX);
    }
    appliedCamera = nullptr;
    appliedCameraX = 0.f;
}

void extrapReset() {
    extrapRestore();
    tracks[0] = Track{};
    tracks[1] = Track{};
    tickStep = 0.f;
    ticksThisFrame = 0;
    pending = 0.f;
    playerTravel = 0.f;
    cameraTravel = 0.f;
    cameraBeforeValid = false;
}

void extrapTick(PlayerObject* player, bool first, CCPoint before, CCPoint after, float step) {
    if (!player || step <= 1e-6f) {
        return;
    }
    auto& track = tracks[first ? 0 : 1];
    CCPoint const move = after - before;
    if (std::abs(move.x) > MAX_TICK_MOVE || std::abs(move.y) > MAX_TICK_MOVE || player->m_isDead) {
        track.velocity = CCPoint(0.f, 0.f);
        track.alive = false;
    }
    else {
        track.velocity = CCPoint(move.x / step, move.y / step);
        track.alive = true;
    }
    if (first) {
        tickStep = step;
        ++ticksThisFrame;
        playerTravel += move.x;
    }
}

void extrapBegin(GJBaseGameLayer* layer) {
    extrapRestore();
    ticksThisFrame = 0;
    auto* camera = cameraNode(layer);
    cameraBeforeValid = camera != nullptr;
    cameraBefore = camera ? camera->getPositionX() : 0.f;
}

void extrapEnd(GJBaseGameLayer* layer, float delta) {
#if MEGADAV_EXTRAPOLATE
    auto const& s = state();
    auto* play = PlayLayer::get();
    if (!s.extrapolate || !layer || !play || layer != static_cast<GJBaseGameLayer*>(play) || play->m_isPaused) {
        pending = 0.f;
        return;
    }
    auto* camera = cameraNode(layer);
    if (camera && cameraBeforeValid && ticksThisFrame > 0) {
        playerTravel *= .94f;
        cameraTravel *= .94f;
        cameraTravel += cameraBefore - camera->getPositionX();
    }
    else {
        playerTravel *= .94f;
        cameraTravel *= .94f;
    }
    if (tickStep <= 1e-6f) {
        return;
    }
    pending += delta - static_cast<float>(ticksThisFrame) * tickStep;
    if (pending < 0.f || pending > tickStep * 4.f) {
        pending = 0.f;
    }
    float const lead = std::min(pending, tickStep) * static_cast<float>(s.extrapStrength) / 100.f;
    if (lead <= 1e-6f) {
        return;
    }
    PlayerObject* const players[2] = { layer->m_player1, layer->m_player2 };
    for (int index = 0; index < 2; ++index) {
        auto* player = players[index];
        auto const& track = tracks[index];
        if (!player || !track.alive || player->m_isDead) {
            continue;
        }
        CCPoint const offset(track.velocity.x * lead, track.velocity.y * lead);
        player->setPosition(player->getPosition() + offset);
        applied[index].player = player;
        applied[index].offset = offset;
    }
    if (s.extrapCamera && camera && tracks[0].alive && std::abs(playerTravel) > 40.f) {
        float const follow = std::clamp(cameraTravel / playerTravel, 0.f, 1.2f);
        if (follow > .2f) {
            float const shift = -tracks[0].velocity.x * lead * follow;
            camera->setPositionX(camera->getPositionX() + shift);
            appliedCamera = camera;
            appliedCameraX = shift;
        }
    }
#else
    (void)layer;
    (void)delta;
#endif
}

}
