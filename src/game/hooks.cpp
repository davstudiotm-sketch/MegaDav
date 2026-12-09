#include "core/config.hpp"
#include "core/state.hpp"
#include "modules/extrapolate.hpp"
#include "modules/assist.hpp"
#include "modules/hud.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <type_traits>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;

class $modify(MegaScheduler, cocos2d::CCScheduler) {
    void update(float dt) override {
        auto const& s = megadav::state();
        auto* play = PlayLayer::get();
        float const speed = play && s.speedOn ? std::clamp(s.speed, 0.25f, 5.f) : 1.f;
        cocos2d::CCScheduler::update(dt * speed);
    }
};

class $modify(MegaPlay, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }
        auto const win = CCDirector::get()->getWinSize();
        auto* badge = CCLabelBMFont::create("", "bigFont.fnt");
        badge->setID("megadav-badge");
        badge->setScale(.35f);
        badge->setAnchorPoint(CCPoint(0.f, 1.f));
        badge->setPosition(CCPoint(6.f, win.height - 6.f));
        badge->setColor(ccc3(0, 229, 255));
        badge->setOpacity(160);
        this->addChild(badge, 1000);
        megadav::hudInit(this);
        megadav::hudReset();
        megadav::assistReset();
        megadav::applyLive();
        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        auto const& s = megadav::state();
        if (s.noclip && object != m_anticheatSpike && (!s.noclipPractice || m_isPracticeMode)) {
            bool const first = player == m_player1;
            if ((first && s.noclipP1) || (!first && s.noclipP2)) {
                double const now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
                megadav::hudBlocked(now);
                return;
            }
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        megadav::extrapReset();
        PlayLayer::resetLevel();
        megadav::assistReset();
        megadav::applyLive();
    }

    void pauseGame(bool paused) {
        megadav::extrapRestore();
        megadav::assistReset();
        PlayLayer::pauseGame(paused);
    }

    void onQuit() {
        megadav::extrapReset();
        megadav::applySpeed(false);
        megadav::assistReset();
        PlayLayer::onQuit();
    }

#if MEGADAV_EXTRAPOLATE
    CheckpointObject* createCheckpoint() {
        megadav::extrapRestore();
        return PlayLayer::createCheckpoint();
    }
#endif
};

class $modify(MegaBase, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool first) {
        megadav::extrapRestore();
        if (megadav::assistIntercept(this, down, button, first)) {
            return;
        }
        GJBaseGameLayer::handleButton(down, button, first);
    }

    void update(float delta) {
        megadav::extrapBegin(this);
        GJBaseGameLayer::update(delta);
        megadav::extrapEnd(this, delta);
    }

#if MEGADAV_TPS
    float getModifiedDelta(float delta) {
        auto const& s = megadav::state();
        if (!megadav::tpsActive()) {
            return GJBaseGameLayer::getModifiedDelta(delta);
        }
        float const warp = std::clamp(m_gameState.m_timeWarp, 0.f, 1.f);
        if (!std::isfinite(warp) || warp <= 1e-6f) {
            m_extraDelta = 0;
            return 0.f;
        }
        float const step = (1.f / static_cast<float>(s.tps)) * warp;
        if (!std::isfinite(step) || step <= 1e-6f || !std::isfinite(delta) || delta < 0.f) {
            m_extraDelta = 0;
            return 0.f;
        }
        using Extra = std::remove_reference_t<decltype(m_extraDelta)>;
        Extra const total = static_cast<Extra>(delta) + m_extraDelta;
        if (!std::isfinite(static_cast<double>(total)) || total < 0) {
            m_extraDelta = 0;
            return 0.f;
        }
        int const steps = std::max(0, static_cast<int>(total / static_cast<Extra>(step)));
        float const used = static_cast<float>(steps) * step;
        m_extraDelta = total - static_cast<Extra>(used);
        return used;
    }
#endif
};

class $modify(MegaPlayer, PlayerObject) {
    void update(float deltaTime) {
        auto* play = PlayLayer::get();
        if (play && this == play->m_player1 && !play->m_isPaused) {
            megadav::assistTick(play);
        }
        bool const tracked = play && (this == play->m_player1 || this == play->m_player2);
        CCPoint const before = tracked ? this->getPosition() : CCPoint(0.f, 0.f);
        PlayerObject::update(deltaTime);
        if (tracked) {
            megadav::extrapTick(this, this == play->m_player1, before, this->getPosition(), deltaTime);
        }
        if (play && megadav::state().noTrail && (this == play->m_player1 || this == play->m_player2)) {
            if (m_waveTrail) {
                m_waveTrail->setVisible(false);
            }
            if (m_regularTrail) {
                m_regularTrail->setVisible(false);
            }
        }
    }

    bool pushButton(PlayerButton button) {
        auto* play = PlayLayer::get();
        if (play && megadav::state().jumpHack && (this == play->m_player1 || this == play->m_player2)) {
            m_isOnGround = true;
        }
        return PlayerObject::pushButton(button);
    }
};

class $modify(MegaParticles, CCParticleSystemQuad) {
    void draw() {
        if (megadav::state().noParticles && PlayLayer::get()) {
            return;
        }
        CCParticleSystemQuad::draw();
    }
};

class $modify(MegaLevel, GJGameLevel) {
    void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChallenge) {
        if (megadav::savesBlocked()) {
            return;
        }
        GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChallenge);
    }
};
