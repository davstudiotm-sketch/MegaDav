#include "core/state.hpp"
#include "modules/assist.hpp"
#include "modules/hud.hpp"
#include <chrono>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;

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
        PlayLayer::resetLevel();
        megadav::assistReset();
        megadav::applyLive();
    }

    void pauseGame(bool paused) {
        megadav::assistReset();
        PlayLayer::pauseGame(paused);
    }

    void onQuit() {
        megadav::applySpeed(false);
        megadav::assistReset();
        PlayLayer::onQuit();
    }
};

class $modify(MegaBase, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool first) {
        if (megadav::assistIntercept(this, down, button, first)) {
            return;
        }
        GJBaseGameLayer::handleButton(down, button, first);
    }
};

class $modify(MegaPlayer, PlayerObject) {
    void update(float deltaTime) {
        auto* play = PlayLayer::get();
        if (play && this == play->m_player1 && !play->m_isPaused) {
            megadav::assistTick(play);
        }
        PlayerObject::update(deltaTime);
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
