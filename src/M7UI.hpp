#pragma once
#include "M7Data.hpp"
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/file.hpp>

class M7ModMenu : public geode::Popup {
protected:
    int m_tab = 0;
    ScrollLayer* m_scroll = nullptr;
    CCSprite* m_customBg = nullptr;
    CCScale9Sprite* m_sideBar = nullptr;
    CCScale9Sprite* m_topBar = nullptr;
    CCLabelBMFont* m_titleLbl = nullptr;
    std::vector<CCScale9Sprite*> m_tabBgs;

    ccColor3B getThemeBg() {
        switch (m7Theme()) {
            case 1: return {12, 34, 20};
            case 2: return {12, 24, 48};
            case 3: return {44, 12, 16};
            case 4: return {14, 14, 16};
            case 5: return {0, 0, 0};
            case 6: return {40, 32, 10};
            default: return {22, 14, 38};
        }
    }

    ccColor3B getThemeAccent() {
        switch (m7Theme()) {
            case 1: return {60, 235, 120};
            case 2: return {70, 165, 255};
            case 3: return {255, 75, 90};
            case 4: return {140, 140, 155};
            case 5: return {255, 255, 255};
            case 6: return {255, 215, 50};
            default: return {165, 100, 255};
        }
    }

    void applyThemeVisuals() {
        ccColor3B bg = getThemeBg();
        ccColor3B acc = getThemeAccent();
        int op = m7Opacity();

        this->setOpacity(std::clamp(op / 2, 20, 140));
        if (m_bgSprite) {
            m_bgSprite->setColor(bg);
            m_bgSprite->setOpacity(op);
        }
        if (m_sideBar) {
            m_sideBar->setColor({(GLubyte)(bg.r / 2), (GLubyte)(bg.g / 2), (GLubyte)(bg.b / 2)});
            m_sideBar->setOpacity(std::min(255, op + 25));
        }
        if (m_topBar) {
            m_topBar->setColor(acc);
            m_topBar->setOpacity(std::min(255, op + 20));
        }
        if (m_titleLbl) m_titleLbl->setColor(acc);

        if (m_customBg) { m_customBg->removeFromParent(); m_customBg = nullptr; }
        std::string path = m7BgImg();
        if (!path.empty() && std::filesystem::exists(path)) {
            if (auto spr = CCSprite::create(path.c_str())) {
                auto sz = m_mainLayer->getContentSize();
                spr->setScaleX(sz.width / spr->getContentSize().width);
                spr->setScaleY(sz.height / spr->getContentSize().height);
                spr->setPosition(sz / 2);
                spr->setOpacity(std::max(60, op));
                m_mainLayer->addChild(spr, -1);
                m_customBg = spr;
            }
        }
    }
    void rebuildList() {
        if (!m_scroll) return;
        auto content = m_scroll->m_contentLayer;
        content->removeAllChildren();
        ccColor3B acc = getThemeAccent();

        for (int i = 0; i < 6; i++) {
            if (i == 4) {
                m_tabBgs[i]->setColor(m_tab == 4 ? ccc3(255, 215, 40) : ccc3(175, 135, 20));
                m_tabBgs[i]->setOpacity(m_tab == 4 ? 240 : 165);
            } else {
                m_tabBgs[i]->setColor(m_tab == i ? acc : ccc3(25, 25, 32));
                m_tabBgs[i]->setOpacity(m_tab == i ? 230 : 150);
            }
        }

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        content->addChild(menu);
        float w = m_scroll->getContentSize().width;

        if (m_tab == 4) {
            auto const& stats = m7AllStats();
            float rowH = 30.f;
            float totalH = std::max(m_scroll->getContentSize().height, stats.size() * rowH + 30.f);
            content->setContentSize({w, totalH});
            float y = totalH - 16.f;

            auto gsm = GameStatsManager::sharedState();
            for (auto const& st : stats) {
                int cur = gsm ? gsm->getStat(st.id.c_str()) : 0;
                auto lbl = CCLabelBMFont::create(fmt::format("{}: {}", st.name, cur).c_str(), "bigFont.fnt");
                lbl->setScale(0.30f); lbl->setColor(st.col);
                lbl->setAnchorPoint({0.f, 0.5f}); lbl->setPosition({8.f, y});
                content->addChild(lbl);

                std::vector<int> vals = {-1000, 1000, 10000, 100000};
                std::vector<const char*> txts = {"-1K", "+1K", "+10K", "+100K"};
                for (int b = 0; b < 4; b++) {
                    auto spr = ButtonSprite::create(txts[b], 30, true, "bigFont.fnt", b == 0 ? "GJ_button_06.png" : "GJ_button_03.png", 17.f, 0.28f);
                    auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7ModMenu::onStatBtn));
                    btn->setID(st.id); btn->setTag(vals[b]);
                    btn->setPosition({195.f + b * 36.f, y});
                    menu->addChild(btn);
                }
                y -= rowH;
            }
            m_scroll->moveToTop();
            return;
        }

        if (m_tab == 5) {
            content->setContentSize({w, 260.f});
            float y = 240.f;

            auto tHdr = CCLabelBMFont::create("Select Menu Theme:", "goldFont.fnt");
            tHdr->setScale(0.48f); tHdr->setAnchorPoint({0.f, 0.5f}); tHdr->setPosition({10.f, y});
            content->addChild(tHdr);
            y -= 28.f;

            std::vector<const char*> tNames = {"Purple", "Green", "Blue", "Red", "Black", "Super Black", "Gold"};
            for (int i = 0; i < 7; i++) {
                int col = i % 4, row = i / 4;
                auto spr = ButtonSprite::create(tNames[i], 68, true, "bigFont.fnt", m7Theme() == i ? "GJ_button_01.png" : "GJ_button_04.png", 20.f, 0.30f);
                auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7ModMenu::onPickTheme));
                btn->setTag(i);
                btn->setPosition({48.f + col * 80.f, y - row * 28.f});
                menu->addChild(btn);
            }
            y -= 66.f;

            auto opLbl = CCLabelBMFont::create(fmt::format("Menu Opacity: {}%", (m7Opacity() * 100) / 255).c_str(), "goldFont.fnt");
            opLbl->setScale(0.48f); opLbl->setAnchorPoint({0.f, 0.5f}); opLbl->setPosition({10.f, y});
            content->addChild(opLbl);

            auto opBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Change Opacity", 95, true, "bigFont.fnt", "GJ_button_05.png", 20.f, 0.32f),
                this, menu_selector(M7ModMenu::onCycleOpacity)
            );
            opBtn->setPosition({w - 62.f, y});
            menu->addChild(opBtn);
            y -= 38.f;

            auto bgLbl = CCLabelBMFont::create("Custom Background Image:", "goldFont.fnt");
            bgLbl->setScale(0.48f); bgLbl->setAnchorPoint({0.f, 0.5f}); bgLbl->setPosition({10.f, y});
            content->addChild(bgLbl);
            y -= 28.f;

            auto pickImgBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Choose Image (PNG/JPG)", 145, true, "bigFont.fnt", "GJ_button_01.png", 22.f, 0.34f),
                this, menu_selector(M7ModMenu::onChooseImage)
            );
            pickImgBtn->setPosition({95.f, y});
            menu->addChild(pickImgBtn);

            auto clearImgBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Reset BG", 75, true, "bigFont.fnt", "GJ_button_06.png", 22.f, 0.34f),
                this, menu_selector(M7ModMenu::onClearImage)
            );
            clearImgBtn->setPosition({235.f, y});
            menu->addChild(clearImgBtn);

            m_scroll->moveToTop();
            return;
        }
        auto const& opts = m7Options(m_tab);
        float rowH = 26.f;
        float extra = (m_tab == 0) ? 32.f : 4.f;
        float totalH = std::max(m_scroll->getContentSize().height, opts.size() * rowH + extra + 8.f);
        content->setContentSize({w, totalH});
        float y = totalH - 16.f;

        if (m_tab == 0) {
            auto spL = CCLabelBMFont::create("Speedhack Multiplier:", "goldFont.fnt");
            spL->setScale(0.48f); spL->setAnchorPoint({0.f, 0.5f}); spL->setPosition({10.f, y});
            content->addChild(spL);
            auto spB = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(fmt::format("{:.2f}x", m7Spd()).c_str(), 55, true, "bigFont.fnt", "GJ_button_05.png", 20.f, 0.38f),
                this, menu_selector(M7ModMenu::onSpeed)
            );
            spB->setPosition({w - 40.f, y});
            menu->addChild(spB);
            y -= 30.f;
        }

        for (size_t i = 0; i < opts.size(); i++) {
            auto const& o = opts[i];
            auto l = CCLabelBMFont::create(fmt::format("{}. {}", i + 1, o.name).c_str(), "bigFont.fnt");
            l->setScale(0.32f); l->setAnchorPoint({0.f, 0.5f}); l->setPosition({10.f, y});
            content->addChild(l);

            auto t = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(M7ModMenu::onToggle), 0.56f);
            t->setID(o.id); t->toggle(m7B(o.id, o.defVal)); t->setPosition({w - 22.f, y});
            menu->addChild(t);
            y -= rowH;
        }
        m_scroll->moveToTop();
    }

    bool init() {
        if (!Popup::init(475.f, 280.f, "square02_001.png")) return false;
        auto sz = m_mainLayer->getContentSize();

        m_topBar = CCScale9Sprite::create("square02_001.png");
        m_topBar->setContentSize({sz.width - 10.f, 28.f});
        m_topBar->setPosition({sz.width / 2, sz.height - 19.f});
        m_mainLayer->addChild(m_topBar);

        m_titleLbl = CCLabelBMFont::create("M7 MOD MENU", "bigFont.fnt");
        m_titleLbl->setScale(0.44f);
        m_titleLbl->setPosition({sz.width / 2, sz.height - 19.f});
        m_mainLayer->addChild(m_titleLbl);

        m_sideBar = CCScale9Sprite::create("square02_001.png");
        m_sideBar->setContentSize({114.f, 232.f});
        m_sideBar->setPosition({64.f, 124.f});
        m_mainLayer->addChild(m_sideBar);

        auto sideMenu = CCMenu::create();
        sideMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(sideMenu);

        std::vector<const char*> tNames = {"Gameplay", "Visual", "Creator", "Labels", "Orbs, Moons...", "Theme"};
        for (int i = 0; i < 6; i++) {
            auto bg = CCScale9Sprite::create("square02_001.png");
            bg->setContentSize({104.f, 31.f});
            m_tabBgs.push_back(bg);

            auto lbl = CCLabelBMFont::create(tNames[i], "bigFont.fnt");
            lbl->setScale(i == 4 ? 0.25f : 0.33f);
            if (i == 4) lbl->setColor({255, 245, 70});
            lbl->setPosition(bg->getContentSize() / 2);
            bg->addChild(lbl);

            auto btn = CCMenuItemSpriteExtra::create(bg, this, menu_selector(M7ModMenu::onTab));
            btn->setTag(i);
            btn->setPosition({64.f, sz.height - 54.f - i * 36.f});
            sideMenu->addChild(btn);
        }

        auto panel = CCScale9Sprite::create("square02_001.png");
        panel->setColor({8, 8, 12});
        panel->setOpacity(115);
        panel->setContentSize({340.f, 232.f});
        panel->setPosition({298.f, 124.f});
        m_mainLayer->addChild(panel);

        m_scroll = ScrollLayer::create({336.f, 228.f});
        m_scroll->setPosition({130.f, 10.f});
        m_mainLayer->addChild(m_scroll);

        applyThemeVisuals();
        rebuildList();
        return true;
    }

    void onTab(CCObject* s) { m_tab = s->getTag(); rebuildList(); }
    void onToggle(CCObject* s) { auto t = static_cast<CCMenuItemToggler*>(s); m7SetB(t->getID(), !t->isToggled()); }
    void onStatBtn(CCObject* s) { auto b = static_cast<CCMenuItemSpriteExtra*>(s); m7ModStat(b->getID(), b->getTag()); rebuildList(); }
    void onPickTheme(CCObject* s) { m7SetTheme(s->getTag()); applyThemeVisuals(); rebuildList(); }
    void onCycleOpacity(CCObject*) {
        std::vector<int> ops = {245, 210, 175, 130, 85, 50};
        int cur = m7Opacity(), nxt = 175;
        for (int i = 0; i < 6; i++) if (std::abs(cur - ops[i]) < 15) { nxt = ops[(i + 1) % 6]; break; }
        m7SetOpacity(nxt); applyThemeVisuals(); rebuildList();
    }
    void onChooseImage(CCObject*) {
    file::FilePickOptions opts;
    opts.filters.push_back({"Images", {"*.png", "*.jpg", "*.jpeg"}});
    file::pick(file::PickMode::OpenFile, opts).listen([](auto res) {
        if (res.isOk()) {
            auto val = res.unwrap();
            if constexpr (requires { val.has_value(); }) {
                if (val.has_value()) {
                    m7SetBgImg(geode::utils::string::pathToString(*val));
                    Notification::create("Background saved! Reopen menu to see.", NotificationIcon::Success)->show();
                }
            } else {
                m7SetBgImg(geode::utils::string::pathToString(val));
                Notification::create("Background saved! Reopen menu to see.", NotificationIcon::Success)->show();
            }
        }
    });
}

    void onClearImage(CCObject*) { m7SetBgImg(""); applyThemeVisuals(); }
    void onSpeed(CCObject*) {
        std::vector<float> sp = {1.f, 0.25f, 0.5f, 0.75f, 1.25f, 1.5f, 2.f, 3.f};
        float c = m7Spd(), n = 1.f;
        for (int i = 0; i < 8; i++) if (std::abs(c - sp[i]) < 0.05f) { n = sp[(i + 1) % 8]; break; }
        m7SetSpd(n); CCDirector::sharedDirector()->getScheduler()->setTimeScale(n); rebuildList();
    }

public:
    static M7ModMenu* create() {
        auto r = new M7ModMenu();
        if (r && r->init()) { r->autorelease(); return r; }
        delete r; return nullptr;
    }
};

class M7FloatingBtn : public CCLayer {
protected:
    CircleButtonSprite* m_spr = nullptr;
    CCPoint m_tStart, m_bStart;
    bool m_dragged = false;

    bool init() {
        if (!CCLayer::init()) return false;
        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchEnabled(true);
        this->setTouchPriority(-512);

        m_spr = CircleButtonSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png", 1.f, CircleBaseColor::DarkPurple, CircleBaseSize::Small);
        m_spr->setCascadeOpacityEnabled(true);
        m_spr->setOpacity(125);

        auto win = CCDirector::sharedDirector()->getWinSize();
        float x = Mod::get()->getSavedValue<float>("fbtn_x", 26.f);
        float y = Mod::get()->getSavedValue<float>("fbtn_y", win.height * 0.5f);
        m_spr->setPosition({std::clamp(x, 18.f, win.width - 18.f), std::clamp(y, 18.f, win.height - 18.f)});
        this->addChild(m_spr);
        return true;
    }

    bool ccTouchBegan(CCTouch* t, CCEvent*) override {
        if (!m_spr || !m_spr->isVisible()) return false;
        CCPoint p = t->getLocation();
        if (m_spr->getPosition().getDistance(p) <= 22.f) {
            m_tStart = p; m_bStart = m_spr->getPosition(); m_dragged = false;
            m_spr->setOpacity(240); m_spr->setScale(1.1f);
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* t, CCEvent*) override {
        CCPoint p = t->getLocation();
        if (!m_dragged && p.getDistance(m_tStart) > 5.f) m_dragged = true;
        if (m_dragged) {
            auto win = CCDirector::sharedDirector()->getWinSize();
            CCPoint d = p - m_tStart;
            m_spr->setPosition({std::clamp(m_bStart.x + d.x, 18.f, win.width - 18.f), std::clamp(m_bStart.y + d.y, 18.f, win.height - 18.f)});
        }
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        m_spr->setOpacity(m7B("vis_hide_float") ? 60 : 125);
        m_spr->setScale(1.0f);
        if (m_dragged) {
            Mod::get()->setSavedValue<float>("fbtn_x", m_spr->getPositionX());
            Mod::get()->setSavedValue<float>("fbtn_y", m_spr->getPositionY());
        } else {
            if (auto ex = CCScene::get()->getChildByID("m7-menu"_spr)) ex->removeFromParentAndCleanup(true);
            else if (auto pop = M7ModMenu::create()) { pop->setID("m7-menu"_spr); pop->show(); }
        }
        m_dragged = false;
    }

public:
    static M7FloatingBtn* create() {
        auto r = new M7FloatingBtn();
        if (r && r->init()) { r->autorelease(); return r; }
        delete r; return nullptr;
    }
};
