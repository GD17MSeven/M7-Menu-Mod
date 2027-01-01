#include "M7Data.hpp"
#include "M7UI.hpp"
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/GameManager.hpp>

void ensureFloatingBtn(CCScene* scene) {
    if (scene && !scene->getChildByID("m7-float"_spr)) {
        auto btn = M7FloatingBtn::create();
        btn->setID("m7-float"_spr);
        scene->addChild(btn, 9999);
    }
}

class $modify(M7MenuInit, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        ensureFloatingBtn(CCScene::get());
        return true;
    }
};

class $modify(M7Director, CCDirector) {
    void willSwitchToScene(CCScene* scene) {
        CCDirector::willSwitchToScene(scene);
        ensureFloatingBtn(scene);
    }
};

class $modify(M7GameManager, GameManager) {
    bool isIconUnlocked(int id, IconType t) { return m7B("crt_icons") ? true : GameManager::isIconUnlocked(id, t); }
    bool isColorUnlocked(int id, UnlockType t) { return m7B("crt_icons") ? true : GameManager::isColorUnlocked(id, t); }
};
class $modify(M7PlayLayer, PlayLayer) {
    struct Fields { CCDrawNode* hb = nullptr; CCLabelBMFont* hud = nullptr; bool dead = false; };

    void box(CCDrawNode* dn, CCRect const& r, ccColor4F col, bool fill) {
        std::vector<CCPoint> p = {{r.getMinX(), r.getMinY()}, {r.getMaxX(), r.getMinY()}, {r.getMaxX(), r.getMaxY()}, {r.getMinX(), r.getMaxY()}};
        dn->drawPolygon(p.data(), 4, fill ? ccc4f(col.r, col.g, col.b, 0.22f) : ccc4f(0, 0, 0, 0), 0.85f, col);
    }

    bool init(GJGameLevel* l, bool noObj) {
        if (!PlayLayer::init(l, noObj)) return false;
        g_live = M7Live{};
        CCDirector::sharedDirector()->getScheduler()->setTimeScale(m7Spd());
        if (m7B("gp_autoprac") && !m_isPracticeMode) this->togglePracticeMode(true);

        auto dn = CCDrawNode::create();
        if (m_objectLayer) m_objectLayer->addChild(dn, 999);
        m_fields->hb = dn;

        auto h = CCLabelBMFont::create("", "bigFont.fnt");
        h->setScale(0.30f); h->setAnchorPoint({0.f, 1.f});
        h->setPosition({8.f, CCDirector::sharedDirector()->getWinSize().height - 8.f});
        this->addChild(h, 1000);
        m_fields->hud = h;
        return true;
    }

    void resetLevel() { PlayLayer::resetLevel(); m_fields->dead = false; g_live.deaths = 0; g_live.clicks = 0; g_live.trail.clear(); }

    void destroyPlayer(PlayerObject* p, GameObject* obj) {
        if (obj != m_anticheatSpike && (m7B("gp_noclip") || m7B("gp_nospike"))) { g_live.deaths++; return; }
        m_fields->dead = true;
        PlayLayer::destroyPlayer(p, obj);
    }

    void levelComplete() {
        bool cheats = m7B("gp_noclip") || m7B("gp_jumphack") || m7B("gp_instcomp") || m7Spd() != 1.f;
        if (m7B("gp_safemode", true) && cheats) { this->resetLevel(); return; }
        PlayLayer::levelComplete();
    }

    void startMusic() {
        if (m7B("gp_pracmus") && m_isPracticeMode) { m_isPracticeMode = false; PlayLayer::startMusic(); m_isPracticeMode = true; return; }
        PlayLayer::startMusic();
    }

    void shakeCamera(float d, float s, float i) { if (!m7B("vis_noshake")) PlayLayer::shakeCamera(d, s, i); }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (m7B("gp_instcomp") && !m_levelEndAnimationStarted) this->playEndAnimationToPos({0.f, 0.f});
        g_live.timeSec += dt; g_live.frames++; g_live.fpsTimer += dt;
        if (g_live.fpsTimer >= 0.5f) { g_live.fps = g_live.frames / g_live.fpsTimer; g_live.frames = 0; g_live.fpsTimer = 0.f; }
        float pct = this->getCurrentPercent();
        if (pct > g_live.bestPct) g_live.bestPct = pct;

        if (auto dn = m_fields->hb) {
            dn->clear();
            bool hb = m7B("vis_hb") || (m7B("vis_hbdeath") && m_fields->dead);
            bool tr = m7B("vis_hbtrail"), fl = m7B("vis_hbfill");
            if (m_player1 && (hb || tr)) {
                CCRect pr = m_player1->getObjectRect();
                if (tr) {
                    g_live.trail.push_back(pr);
                    if (g_live.trail.size() > 130) g_live.trail.erase(g_live.trail.begin());
                    for (auto const& r : g_live.trail) box(dn, r, ccc4f(0.f, 1.f, 0.85f, 0.55f), false);
                }
                if (hb && m7B("vis_hb_player", true)) box(dn, pr, ccc4f(1.f, 0.15f, 0.15f, 1.f), fl);
            }
            if (hb && m_objects && m_player1) {
                float px = m_player1->getPositionX();
                for (auto* o : CCArrayExt<GameObject*>(m_objects)) {
                    if (!o || std::abs(o->getPositionX() - px) > 310.f) continue;
                    auto t = o->m_objectType;
                    if ((t == GameObjectType::Hazard || t == GameObjectType::AnimatedHazard) && m7B("vis_hb_haz", true))
                        box(dn, o->getObjectRect(), ccc4f(1.f, 0.1f, 0.1f, 0.9f), fl);
                    else if ((t == GameObjectType::Solid || t == GameObjectType::Slope) && m7B("vis_hb_sol", true))
                        box(dn, o->getObjectRect(), ccc4f(0.15f, 0.55f, 1.f, 0.9f), fl);
                    else if (m7B("vis_hb_por", true))
                        box(dn, o->getObjectRect(), ccc4f(0.15f, 1.f, 0.35f, 0.9f), fl);
                }
            }
        }

        if (auto hud = m_fields->hud) {
            std::string txt;
            if (m7B("lbl_wm", true)) txt += "M7 Mod v1.0.0\n";
            if (m7B("lbl_fps")) txt += fmt::format("FPS: {:.0f}\n", g_live.fps);
            if (m7B("lbl_cps")) txt += fmt::format("Clicks: {}\n", g_live.clicks);
            if (m7B("lbl_acc")) txt += fmt::format("Accuracy: {:.2f}%\n", std::max(0.f, 100.f - g_live.deaths * 0.25f));
            if (m7B("lbl_nd")) txt += fmt::format("Noclip Deaths: {}\n", g_live.deaths);
            if (m7B("lbl_att")) txt += fmt::format("Attempt: {}\n", m_attempts);
            if (m7B("lbl_pct")) txt += fmt::format("Progress: {:.2f}%\n", pct);
            if (m7B("lbl_time")) txt += fmt::format("Time: {:.1f}s\n", g_live.timeSec);
            if (m7B("lbl_spd")) txt += fmt::format("Speed: {:.2f}x\n", m7Spd());
            if (m7B("lbl_x") && m_player1) txt += fmt::format("X: {:.1f}\n", m_player1->getPositionX());
            if (m7B("lbl_y") && m_player1) txt += fmt::format("Y: {:.1f}\n", m_player1->getPositionY());
            if (m7B("lbl_lvl") && m_level) txt += fmt::format("Level: {}\n", m_level->m_levelName);
            if (m7B("lbl_id") && m_level) txt += fmt::format("ID: {}\n", m_level->m_levelID.value());
            if (m7B("lbl_sbest")) txt += fmt::format("Session Best: {:.1f}%\n", g_live.bestPct);
            hud->setString(txt.c_str());
        }
    }

    void onQuit() { CCDirector::sharedDirector()->getScheduler()->setTimeScale(1.f); PlayLayer::onQuit(); }
};

class $modify(M7Player, PlayerObject) {
    bool pushButton(PlayerButton b) { if (b == PlayerButton::Jump) g_live.clicks++; return PlayerObject::pushButton(b); }
    void update(float dt) {
        PlayerObject::update(dt);
        if (m7B("gp_jumphack")) m_isOnGround = true;
        if (m7B("gp_mini")) this->togglePlayerScale(true, false);
        if (m7B("gp_giant")) this->togglePlayerScale(false, false);
        if (m7B("gp_antigrav")) this->flipGravity(true, true);
        if (m7B("vis_notrail") && m_regularTrail) m_regularTrail->setVisible(false);
        if (m7B("vis_alwaystrail") && m_regularTrail) m_regularTrail->setVisible(true);
        if (m7B("vis_hideplayer")) this->setVisible(false);
    }
};

class $modify(M7LevelInfo, LevelInfoLayer) {
    bool init(GJGameLevel* l, bool c) { if (m7B("crt_copy") && l) l->m_password = 1; return LevelInfoLayer::init(l, c); }
};

class $modify(M7EditLevel, EditLevelLayer) {
    bool init(GJGameLevel* l) { if (m7B("crt_verify") && l) l->m_isVerified = true; return EditLevelLayer::init(l); }
};
