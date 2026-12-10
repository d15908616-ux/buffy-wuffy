#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
using namespace geode::prelude;

class $modify(Buffy, GJBaseGameLayer) {
    struct Fields {
        bool down[2] = {};
        int held[2] = {};
        int pending[2] = {};
    };

    void handleButton(bool down, int button, bool isPlayer1) {
        if (button != 1) return GJBaseGameLayer::handleButton(down, button, isPlayer1);
        int p = isPlayer1 ? 0 : 1;
        auto f = m_fields.self();

        if (down) {
            if (f->pending[p]) GJBaseGameLayer::handleButton(false, 1, isPlayer1);
            f->pending[p] = 0;
            f->held[p] = 0;
            f->down[p] = true;
        } else {
            f->down[p] = false;
            auto pl = isPlayer1 ? m_player1 : m_player2;
            int ticks = Mod::get()->getSettingValue<int64_t>("ticks");
            if (pl && !pl->m_isOnGround && !pl->m_isShip && !pl->m_isBird
                && !pl->m_isDart && !pl->m_isSwing && f->held[p] < ticks) {
                f->pending[p] = ticks - f->held[p];
                return;
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (!isHalfTick) {
            auto f = m_fields.self();
            for (int p = 0; p < 2; p++) {
                if (f->down[p]) f->held[p]++;
                if (f->pending[p] && --f->pending[p] == 0)
                    GJBaseGameLayer::handleButton(false, 1, p == 0);
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};
#include <Geode/modify/PlayLayer.hpp>

static int sinceClick = -1;

class $modify(TrainerInput, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (down && button == 1) sinceClick = 0;
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (!isHalfTick && sinceClick >= 0) sinceClick++;
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

class $modify(TrainerDeath, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (m_isPracticeMode && object != m_anticheatSpike && sinceClick >= 0) {
            Notification::create(
                fmt::format("clicked {} ticks before death", sinceClick),
                NotificationIcon::None, 1.f
            )->show();
            sinceClick = -1;
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        sinceClick = -1;
        PlayLayer::resetLevel();
    }
};
