#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

static int g_deaths = 0, g_clicks = 0;
static std::vector<CCRect> g_trail;

bool getB(const char* k, bool d = false) { return Mod::get()->getSavedValue<bool>(k, d); }
void setB(const char* k, bool v) { Mod::get()->setSavedValue<bool>(k, v); }
float getSpd() { return Mod::get()->getSavedValue<float>("spd", 1.f); }

void addStat(const char* id, int add) {
    if (auto gsm = GameStatsManager::sharedState()) {
        int val = std::max(0, gsm->getStat(id) + add);
        gsm->setStat(id, val);
        if (auto gm = GameManager::sharedState()) gm->save(true);
        FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
        Notification::create(fmt::format("Updated: {}", val), NotificationIcon::Success)->show();
    }
}

class M7Popup : public geode::Popup {
protected:
    int m_tab = 0;
    CCLayer* m_box = nullptr;
    CCMenu* m_menu = nullptr;

    void tog(float y, const char* txt, const char* id, bool def = false) {
        auto l = CCLabelBMFont::create(txt, "bigFont.fnt");
        l->setScale(0.36f); l->setAnchorPoint({0.f, 0.5f}); l->setPosition({25.f, y});
        m_box->addChild(l);
        auto t = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(M7Popup::onTog), 0.6f);
        t->setID(id); t->toggle(getB(id, def)); t->setPosition({395.f, y});
        m_menu->addChild(t);
    }

    void statBtn(float y, const char* name, const char* id, int add) {
        int cur = GameStatsManager::sharedState() ? GameStatsManager::sharedState()->getStat(id) : 0;
        auto l = CCLabelBMFont::create(fmt::format("{}: {}", name, cur).c_str(), "bigFont.fnt");
        l->setScale(0.35f); l->setColor({255, 240, 80}); l->setAnchorPoint({0.f, 0.5f}); l->setPosition({25.f, y});
        m_box->addChild(l);
        auto b = CCMenuItemSpriteExtra::create(ButtonSprite::create(fmt::format("+{}", add).c_str(), 65, true, "bigFont.fnt", "GJ_button_03.png", 20.f, 0.35f), this, menu_selector(M7Popup::onStat));
        b->setID(id); b->setTag(add); b->setPosition({375.f, y});
        m_menu->addChild(b);
    }

    void refresh() {
        m_box->removeAllChildren(); m_menu->removeAllChildren();
        if (m_tab == 0) {
            tog(155.f, "Noclip (Invincible)", "noclip");
            tog(125.f, "Jump Hack (Infinite Jump)", "jumphack");
            tog(95.f, "Auto Safe Mode", "safemode", true);
            tog(65.f, "Instant Complete", "instcomp");
            auto sb = CCMenuItemSpriteExtra::create(ButtonSprite::create(fmt::format("Speed: {:.2f}x", getSpd()).c_str(), 110, true, "goldFont.fnt", "GJ_button_05.png", 22.f, 0.42f), this, menu_selector(M7Popup::onSpd));
            sb->setPosition({215.f, 32.f}); m_menu->addChild(sb);
        } else if (m_tab == 1) {
            tog(155.f, "Show Hitboxes", "hb");
            tog(125.f, "Show Hitbox Trail", "hbtrail");
            tog(95.f, "Fill Hitbox Interiors", "hbfill");
            tog(65.f, "Practice Music Sync", "pracmus");
            tog(35.f, "Disable Camera Shake", "noshake");
        } else if (m_tab == 2) {
            tog(155.f, "Copy Hack (Any Level)", "copy");
            tog(125.f, "Verify Hack", "verify");
            tog(95.f, "Unlock All Icons & Colors", "icons");
        } else if (m_tab == 3) {
            tog(155.f, "Label: Watermark", "l_wm", true);
            tog(125.f, "Label: Clicks", "l_cps");
            tog(95.f, "Label: Progress (%)", "l_pct");
            tog(65.f, "Label: Noclip Deaths", "l_nd");
        } else {
            statBtn(155.f, "Mana Orbs", "14", 10000);
            statBtn(125.f, "Diamonds", "13", 1000);
            statBtn(95.f, "Moons", "28", 100);
            statBtn(65.f, "Stars", "6", 100);
            statBtn(35.f, "Demons", "5", 10);
        }
    }

    bool init() {
        if (!Popup::init(430.f, 265.f, "square02_001.png")) return false;
        this->setOpacity(95);
        if (m_bgSprite) { m_bgSprite->setColor({12, 12, 18}); m_bgSprite->setOpacity(175); }
        this->setTitle("M7 MOD MENU");
        auto sz = m_mainLayer->getContentSize();
        auto tm = CCMenu::create(); tm->setPosition({0.f, 0.f}); m_mainLayer->addChild(tm);
        const char* tabs[] = {"Gameplay", "Visual", "Creator", "Labels"};
        for (int i = 0; i < 4; i++) {
            auto b = CCMenuItemSpriteExtra::create(ButtonSprite::create(tabs[i], 78, true, "goldFont.fnt", "GJ_button_04.png", 20.f, 0.4f), this, menu_selector(M7Popup::onTab));
            b->setTag(i); b->setPosition({60.f + i * 103.f, sz.height - 45.f}); tm->addChild(b);
        }
        auto ys = ButtonSprite::create("Orbs, Diamonds, Moons, more...", 300, true, "goldFont.fnt", "GJ_button_03.png", 20.f, 0.42f);
        ys->m_label->setColor({255, 245, 70});
        auto yb = CCMenuItemSpriteExtra::create(ys, this, menu_selector(M7Popup::onTab));
        yb->setTag(4); yb->setPosition({sz.width / 2, sz.height - 72.f}); tm->addChild(yb);
        m_box = CCLayer::create(); m_mainLayer->addChild(m_box);
        m_menu = CCMenu::create(); m_menu->setPosition({0.f, 0.f}); m_mainLayer->addChild(m_menu);
        refresh(); return true;
    }

    void onTab(CCObject* s) { m_tab = s->getTag(); refresh(); }
    void onTog(CCObject* s) { auto t = static_cast<CCMenuItemToggler*>(s); setB(t->getID().c_str(), !t->isToggled()); }
    void onStat(CCObject* s) { auto b = static_cast<CCMenuItemSpriteExtra*>(s); addStat(b->getID().c_str(), b->getTag()); refresh(); }
    void onSpd(CCObject*) {
        float next = (getSpd() == 1.f) ? 0.5f : (getSpd() == 0.5f) ? 1.5f : (getSpd() == 1.5f) ? 2.f : 1.f;
        Mod::get()->setSavedValue<float>("spd", next);
        CCDirector::sharedDirector()->getScheduler()->setTimeScale(next); refresh();
    }
public:
    static M7Popup* create() { auto r = new M7Popup(); if (r && r->init()) { r->autorelease(); return r; } delete r; return nullptr; }
};
void openM7() {
    if (auto ex = CCScene::get()->getChildByID("m7-pop"_spr)) ex->removeFromParentAndCleanup(true);
    else if (auto p = M7Popup::create()) { p->setID("m7-pop"_spr); p->show(); }
}

class $modify(M7MenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto spr = CircleButtonSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png", 1.f, CircleBaseColor::DarkPurple, CircleBaseSize::Medium);
        spr->setCascadeOpacityEnabled(true); spr->setOpacity(170);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7MenuLayer::onBtn));
        if (auto m = this->getChildByID("bottom-menu")) { m->addChild(btn); m->updateLayout(); }
        return true;
    }
    void onBtn(CCObject*) { openM7(); }
};

class $modify(M7PauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto spr = CircleButtonSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png", 1.f, CircleBaseColor::DarkPurple, CircleBaseSize::Small);
        spr->setCascadeOpacityEnabled(true); spr->setOpacity(170);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7PauseLayer::onBtn));
        if (auto m = this->getChildByID("left-button-menu")) { m->addChild(btn); m->updateLayout(); }
    }
    void onBtn(CCObject*) { openM7(); }
};

class $modify(M7GameManager, GameManager) {
    bool isIconUnlocked(int id, IconType t) { return getB("icons") ? true : GameManager::isIconUnlocked(id, t); }
    bool isColorUnlocked(int id, UnlockType t) { return getB("icons") ? true : GameManager::isColorUnlocked(id, t); }
};

class $modify(M7PlayLayer, PlayLayer) {
    struct Fields { CCDrawNode* hb = nullptr; CCLabelBMFont* hud = nullptr; };
    void box(CCDrawNode* dn, CCRect const& r, ccColor4F col, bool fill) {
        CCPoint p[4] = {{r.getMinX(), r.getMinY()}, {r.getMaxX(), r.getMinY()}, {r.getMaxX(), r.getMaxY()}, {r.getMinX(), r.getMaxY()}};
        dn->drawPolygon(p, 4, fill ? ccc4f(col.r, col.g, col.b, 0.22f) : ccc4f(0, 0, 0, 0), 0.85f, col);
    }
    bool init(GJGameLevel* l, bool noObj) {
        if (!PlayLayer::init(l, noObj)) return false;
        g_deaths = 0; g_clicks = 0; g_trail.clear();
        CCDirector::sharedDirector()->getScheduler()->setTimeScale(getSpd());
        auto dn = CCDrawNode::create(); if (m_objectLayer) m_objectLayer->addChild(dn, 999); m_fields->hb = dn;
        auto h = CCLabelBMFont::create("", "bigFont.fnt"); h->setScale(0.32f); h->setAnchorPoint({0.f, 1.f});
        h->setPosition({8.f, CCDirector::sharedDirector()->getWinSize().height - 8.f}); this->addChild(h, 1000); m_fields->hud = h;
        return true;
    }
    void resetLevel() { PlayLayer::resetLevel(); g_deaths = 0; g_clicks = 0; g_trail.clear(); }
    void destroyPlayer(PlayerObject* p, GameObject* obj) { if (obj != m_anticheatSpike && getB("noclip")) { g_deaths++; return; } PlayLayer::destroyPlayer(p, obj); }
    void levelComplete() { if (getB("safemode", true) && (getB("noclip") || getB("jumphack") || getSpd() != 1.f)) { this->resetLevel(); return; } PlayLayer::levelComplete(); }
    void startMusic() { if (getB("pracmus") && m_isPracticeMode) { m_isPracticeMode = false; PlayLayer::startMusic(); m_isPracticeMode = true; return; } PlayLayer::startMusic(); }
    void shakeCamera(float d, float s, float i) { if (!getB("noshake")) PlayLayer::shakeCamera(d, s, i); }
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (getB("instcomp") && !m_levelEndAnimationStarted) this->playEndAnimationToPos({0.f, 0.f});
        if (auto dn = m_fields->hb) {
            dn->clear(); bool hb = getB("hb"), tr = getB("hbtrail"), fl = getB("hbfill");
            if (m_player1 && (hb || tr)) {
                CCRect pr = m_player1->getObjectRect();
                if (tr) { g_trail.push_back(pr); if (g_trail.size() > 110) g_trail.erase(g_trail.begin()); for (auto const& r : g_trail) box(dn, r, ccc4f(0.f, 1.f, 0.85f, 0.55f), false); }
                if (hb) box(dn, pr, ccc4f(1.f, 0.15f, 0.15f, 1.f), fl);
            }
            if (hb && m_objects && m_player1) {
                float px = m_player1->getPositionX();
                for (auto* o : CCArrayExt<GameObject*>(m_objects)) {
                    if (!o || std::abs(o->getPositionX() - px) > 300.f) continue;
                    auto t = o->m_objectType;
                    if (t == GameObjectType::Hazard || t == GameObjectType::AnimatedHazard) box(dn, o->getObjectRect(), ccc4f(1.f, 0.1f, 0.1f, 0.9f), fl);
                    else if (t == GameObjectType::Solid || t == GameObjectType::Slope) box(dn, o->getObjectRect(), ccc4f(0.15f, 0.55f, 1.f, 0.9f), fl);
                }
            }
        }
        if (auto hud = m_fields->hud) {
            std::string txt;
            if (getB("l_wm", true)) txt += "M7 Mod v1.0.0\n";
            if (getB("l_cps")) txt += fmt::format("Clicks: {}\n", g_clicks);
            if (getB("l_pct")) txt += fmt::format("Progress: {:.2f}%\n", this->getCurrentPercent());
            if (getB("l_nd")) txt += fmt::format("Noclip Deaths: {}\n", g_deaths);
            hud->setString(txt.c_str());
        }
    }
    void onQuit() { CCDirector::sharedDirector()->getScheduler()->setTimeScale(1.f); PlayLayer::onQuit(); }
};

class $modify(M7PlayerObject, PlayerObject) {
    bool pushButton(PlayerButton b) { if (b == PlayerButton::Jump) g_clicks++; return PlayerObject::pushButton(b); }
    void update(float dt) { PlayerObject::update(dt); if (getB("jumphack")) m_isOnGround = true; }
};

class $modify(M7LevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* l, bool c) { if (getB("copy") && l) l->m_password = 1; return LevelInfoLayer::init(l, c); }
};

class $modify(M7EditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* l) { if (getB("verify") && l) l->m_isVerified = true; return EditLevelLayer::init(l); }
};
