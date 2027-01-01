#pragma once
#include "M7Data.hpp"
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <cctype>

inline std::string toLowerStr(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

class M7ModMenu : public geode::Popup {
protected:
    int m_tab = 0;  // 0=Gameplay, 1=Visual, 2=Creator, 3=Labels, 4=Stats(Yellow), 5=Theme
    int m_page = 0; // Paginacao limpa dentro do quadro central
    std::string m_search = "";
    std::string m_statAmount = "1000";

    CCLayer* m_boxLayer = nullptr;
    CCMenu* m_boxMenu = nullptr;
    CCSprite* m_customBg = nullptr;
    CCScale9Sprite* m_sidePanel = nullptr;
    CCScale9Sprite* m_rightPanel = nullptr;
    CCScale9Sprite* m_headerBar = nullptr;
    CCLabelBMFont* m_titleLbl = nullptr;
    CCLabelBMFont* m_pageLbl = nullptr;
    TextInput* m_searchInput = nullptr;
    TextInput* m_numInput = nullptr;
    std::vector<CCScale9Sprite*> m_tabBgs;

    ccColor3B getThemeBg() {
        switch (m7Theme()) {
            case 1: return {14, 38, 22};
            case 2: return {14, 26, 52};
            case 3: return {48, 14, 18};
            case 4: return {16, 16, 20};
            case 5: return {0, 0, 0};
            case 6: return {44, 34, 10};
            default: return {24, 15, 42};
        }
    }

    ccColor3B getThemeAccent() {
        switch (m7Theme()) {
            case 1: return {65, 240, 125};
            case 2: return {75, 170, 255};
            case 3: return {255, 80, 95};
            case 4: return {160, 160, 175};
            case 5: return {255, 255, 255};
            case 6: return {255, 215, 50};
            default: return {175, 110, 255};
        }
    }

    void applyThemeVisuals() {
        ccColor3B bg = getThemeBg();
        ccColor3B acc = getThemeAccent();
        int op = m7Opacity();

        this->setOpacity(std::clamp(op / 2, 25, 140));
        if (m_bgSprite) { m_bgSprite->setColor(bg); m_bgSprite->setOpacity(op); }
        if (m_sidePanel) {
            m_sidePanel->setColor({(GLubyte)(bg.r / 2), (GLubyte)(bg.g / 2), (GLubyte)(bg.b / 2)});
            m_sidePanel->setOpacity(std::min(255, op + 25));
        }
        if (m_rightPanel) {
            m_rightPanel->setColor({10, 10, 14});
            m_rightPanel->setOpacity(std::min(255, op + 10));
        }
        if (m_headerBar) { m_headerBar->setColor(acc); m_headerBar->setOpacity(std::min(255, op + 20)); }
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
    void rebuildContent() {
        if (!m_boxLayer || !m_boxMenu) return;
        m_boxLayer->removeAllChildren();
        m_boxMenu->removeAllChildren();
        ccColor3B acc = getThemeAccent();

        for (int i = 0; i < 6; i++) {
            if (i == 4) {
                m_tabBgs[i]->setColor(m_tab == 4 ? ccc3(255, 215, 40) : ccc3(175, 135, 20));
                m_tabBgs[i]->setOpacity(m_tab == 4 ? 245 : 175);
            } else {
                m_tabBgs[i]->setColor(m_tab == i ? acc : ccc3(28, 28, 36));
                m_tabBgs[i]->setOpacity(m_tab == i ? 235 : 165);
            }
        }

        if (m_searchInput) m_searchInput->setVisible(m_tab <= 3);
        if (m_numInput) m_numInput->setVisible(m_tab == 4);

        // Coordenadas fixas DENTRO do quadro direito (X: 132 ate 438 | Y: 38 ate 188)
        float leftX = 136.f;
        float rightX = 426.f;
        float centerX = 285.f;
        int perPage = 6;

        // ABA 4: ORBS, DIAMONDS, MOONS & STATS (AMARELA)
        if (m_tab == 4) {
            auto const& stats = m7AllStats();
            int maxPages = std::max(1, ((int)stats.size() + perPage - 1) / perPage);
            m_page = std::clamp(m_page, 0, maxPages - 1);
            if (m_pageLbl) m_pageLbl->setString(fmt::format("Page {}/{}", m_page + 1, maxPages).c_str());

            auto gsm = GameStatsManager::sharedState();
            int start = m_page * perPage;
            int end = std::min((int)stats.size(), start + perPage);

            for (int idx = start; idx < end; idx++) {
                float y = 178.f - (idx - start) * 25.f;
                auto const& st = stats[idx];
                int cur = gsm ? gsm->getStat(st.id.c_str()) : 0;

                auto lbl = CCLabelBMFont::create(fmt::format("{}: {}", st.name, cur).c_str(), "bigFont.fnt");
                lbl->setScale(0.28f);
                lbl->setColor(st.col);
                lbl->setAnchorPoint({0.f, 0.5f});
                lbl->setPosition({leftX, y});
                m_boxLayer->addChild(lbl);

                auto setSpr = ButtonSprite::create("Set", 38, true, "bigFont.fnt", "GJ_button_03.png", 17.f, 0.30f);
                auto setBtn = CCMenuItemSpriteExtra::create(setSpr, this, menu_selector(M7ModMenu::onSetExactStat));
                setBtn->setID(st.id);
                setBtn->setPosition({368.f, y});
                m_boxMenu->addChild(setBtn);

                auto addSpr = ButtonSprite::create("+Add", 44, true, "bigFont.fnt", "GJ_button_01.png", 17.f, 0.28f);
                auto addBtn = CCMenuItemSpriteExtra::create(addSpr, this, menu_selector(M7ModMenu::onAddExactStat));
                addBtn->setID(st.id);
                addBtn->setPosition({414.f, y});
                m_boxMenu->addChild(addBtn);
            }
            return;
        }

        // ABA 5: TEMAS & OPACIDADE
        if (m_tab == 5) {
            if (m_pageLbl) m_pageLbl->setString("Theme Settings");

            auto tHdr = CCLabelBMFont::create("Select Theme Color:", "goldFont.fnt");
            tHdr->setScale(0.42f);
            tHdr->setAnchorPoint({0.f, 0.5f});
            tHdr->setPosition({leftX, 196.f});
            m_boxLayer->addChild(tHdr);

            std::vector<const char*> tNames = {"Purple", "Green", "Blue", "Red", "Black", "Super Black", "Gold"};
            for (int i = 0; i < 7; i++) {
                int col = i % 4, row = i / 4;
                auto spr = ButtonSprite::create(tNames[i], 62, true, "bigFont.fnt", m7Theme() == i ? "GJ_button_01.png" : "GJ_button_04.png", 18.f, 0.27f);
                auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7ModMenu::onPickTheme));
                btn->setTag(i);
                btn->setPosition({170.f + col * 74.f, 168.f - row * 26.f});
                m_boxMenu->addChild(btn);
            }

            auto opLbl = CCLabelBMFont::create(fmt::format("Opacity: {}%", (m7Opacity() * 100) / 255).c_str(), "goldFont.fnt");
            opLbl->setScale(0.42f);
            opLbl->setAnchorPoint({0.f, 0.5f});
            opLbl->setPosition({leftX, 102.f});
            m_boxLayer->addChild(opLbl);

            auto opBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Change Opacity", 96, true, "bigFont.fnt", "GJ_button_05.png", 18.f, 0.28f),
                this, menu_selector(M7ModMenu::onCycleOpacity)
            );
            opBtn->setPosition({384.f, 102.f});
            m_boxMenu->addChild(opBtn);

            auto pickImgBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Load m7_bg.png", 112, true, "bigFont.fnt", "GJ_button_01.png", 19.f, 0.30f),
                this, menu_selector(M7ModMenu::onChooseImage)
            );
            pickImgBtn->setPosition({205.f, 62.f});
            m_boxMenu->addChild(pickImgBtn);

            auto clearImgBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Reset BG", 74, true, "bigFont.fnt", "GJ_button_06.png", 19.f, 0.30f),
                this, menu_selector(M7ModMenu::onClearImage)
            );
            clearImgBtn->setPosition({340.f, 62.f});
            m_boxMenu->addChild(clearImgBtn);
            return;
                    }

        auto const& allOpts = m7Options(m_tab);
        std::vector<OptItem> filtered;
        std::string q = toLowerStr(m_search);
        for (auto const& o : allOpts) {
            if (q.empty() || toLowerStr(o.name).find(q) != std::string::npos) filtered.push_back(o);
        }

        int maxPages = std::max(1, ((int)filtered.size() + perPage - 1) / perPage);
        m_page = std::clamp(m_page, 0, maxPages - 1);
        if (m_pageLbl) m_pageLbl->setString(fmt::format("Page {}/{}", m_page + 1, maxPages).c_str());

        int start = m_page * perPage;
        int end = std::min((int)filtered.size(), start + perPage);

        for (int idx = start; idx < end; idx++) {
            float y = 178.f - (idx - start) * 24.f;
            auto const& o = filtered[idx];

            auto l = CCLabelBMFont::create(o.name.c_str(), "bigFont.fnt");
            l->setScale(0.30f); l->setAnchorPoint({0.f, 0.5f}); l->setPosition({leftX, y});
            m_boxLayer->addChild(l);

            auto t = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(M7ModMenu::onToggle), 0.52f);
            t->setID(o.id); t->toggle(m7B(o.id, o.defVal)); t->setPosition({rightX, y});
            m_boxMenu->addChild(t);
        }

        if (m_tab == 0) {
            auto spB = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(fmt::format("Speed: {:.2f}x", m7Spd()).c_str(), 90, true, "goldFont.fnt", "GJ_button_05.png", 17.f, 0.34f),
                this, menu_selector(M7ModMenu::onSpeed)
            );
            spB->setPosition({centerX, 38.f});
            m_boxMenu->addChild(spB);
        }
    }

    bool init() override {
        if (!Popup::init(456.f, 276.f, "square02_001.png")) return false;
        auto sz = m_mainLayer->getContentSize();

        auto border = CCScale9Sprite::create("GJ_square07.png");
        border->setContentSize(sz); border->setPosition(sz / 2);
        m_mainLayer->addChild(border, 10);

        m_headerBar = CCScale9Sprite::create("square02_001.png");
        m_headerBar->setContentSize({sz.width - 16.f, 24.f});
        m_headerBar->setPosition({sz.width / 2, sz.height - 19.f});
        m_mainLayer->addChild(m_headerBar);

        m_titleLbl = CCLabelBMFont::create("M7 MOD MENU", "bigFont.fnt");
        m_titleLbl->setScale(0.40f); m_titleLbl->setPosition({sz.width / 2, sz.height - 19.f});
        m_mainLayer->addChild(m_titleLbl);

        m_sidePanel = CCScale9Sprite::create("square02_001.png");
        m_sidePanel->setContentSize({106.f, 228.f}); m_sidePanel->setPosition({62.f, 124.f});
        m_mainLayer->addChild(m_sidePanel);

        m_rightPanel = CCScale9Sprite::create("square02_001.png");
        m_rightPanel->setContentSize({322.f, 228.f}); m_rightPanel->setPosition({285.f, 124.f});
        m_mainLayer->addChild(m_rightPanel);
        auto sideMenu = CCMenu::create();
        sideMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(sideMenu);

        std::vector<const char*> tNames = {"Gameplay", "Visual", "Creator", "Labels", "Orbs, Moons...", "Theme"};
        for (int i = 0; i < 6; i++) {
            float btnY = sz.height - 54.f - i * 35.f;
            auto bg = CCScale9Sprite::create("square02_001.png");
            bg->setContentSize({96.f, 29.f});
            m_tabBgs.push_back(bg);

            auto btn = CCMenuItemSpriteExtra::create(bg, this, menu_selector(M7ModMenu::onTab));
            btn->setTag(i); btn->setPosition({62.f, btnY});
            sideMenu->addChild(btn);

            auto lbl = CCLabelBMFont::create(tNames[i], "bigFont.fnt");
            lbl->setScale(i == 4 ? 0.22f : 0.30f);
            if (i == 4) lbl->setColor({255, 245, 70});
            lbl->setPosition({62.f, btnY});
            m_mainLayer->addChild(lbl, 5);
        }

        auto prevBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("<", 26, true, "goldFont.fnt", "GJ_button_04.png", 18.f, 0.4f), this, menu_selector(M7ModMenu::onPrevPage));
        prevBtn->setPosition({155.f, 20.f}); sideMenu->addChild(prevBtn);

        auto nextBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create(">", 26, true, "goldFont.fnt", "GJ_button_04.png", 18.f, 0.4f), this, menu_selector(M7ModMenu::onNextPage));
        nextBtn->setPosition({415.f, 20.f}); sideMenu->addChild(nextBtn);

        m_pageLbl = CCLabelBMFont::create("Page 1/5", "goldFont.fnt");
        m_pageLbl->setScale(0.38f); m_pageLbl->setPosition({285.f, 20.f});
        m_mainLayer->addChild(m_pageLbl);

        m_searchInput = TextInput::create(306.f, "Search mods...");
        m_searchInput->setScale(0.82f); m_searchInput->setPosition({285.f, 214.f});
        m_searchInput->setCallback([this](std::string const& txt) { m_search = txt; m_page = 0; rebuildContent(); });
        m_mainLayer->addChild(m_searchInput);

        m_numInput = TextInput::create(306.f, "Type exact number (e.g. 50000)...");
        m_numInput->setFilter("0123456789"); m_numInput->setString("1000");
        m_numInput->setScale(0.82f); m_numInput->setPosition({285.f, 214.f});
        m_numInput->setCallback([this](std::string const& txt) { m_statAmount = txt.empty() ? "0" : txt; });
        m_mainLayer->addChild(m_numInput);

        m_boxLayer = CCLayer::create(); m_mainLayer->addChild(m_boxLayer);
        m_boxMenu = CCMenu::create(); m_boxMenu->setPosition({0.f, 0.f}); m_mainLayer->addChild(m_boxMenu);

        applyThemeVisuals();
        rebuildContent();
        return true;
    }

    int parseInputAmount() { try { return std::max(0, std::stoi(m_statAmount)); } catch (...) { return 0; } }
    void onTab(CCObject* s) { m_tab = s->getTag(); m_page = 0; rebuildContent(); }
    void onPrevPage(CCObject*) { if (m_page > 0) { m_page--; rebuildContent(); } }
    void onNextPage(CCObject*) { m_page++; rebuildContent(); }
    void onToggle(CCObject* s) { auto t = static_cast<CCMenuItemToggler*>(s); m7SetB(t->getID(), !t->isToggled()); }
    void onSetExactStat(CCObject* s) {
        auto b = static_cast<CCMenuItemSpriteExtra*>(s);
        if (auto gsm = GameStatsManager::sharedState()) {
            int val = parseInputAmount(); gsm->setStat(b->getID().c_str(), val);
            if (auto gm = GameManager::sharedState()) gm->save(true);
            FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
            Notification::create(fmt::format("Set exact value: {}", val), NotificationIcon::Success)->show();
        }
        rebuildContent();
    }
    void onAddExactStat(CCObject* s) { auto b = static_cast<CCMenuItemSpriteExtra*>(s); m7ModStat(b->getID(), parseInputAmount()); rebuildContent(); }
    void onPickTheme(CCObject* s) { m7SetTheme(s->getTag()); applyThemeVisuals(); rebuildContent(); }
    void onCycleOpacity(CCObject*) {
        std::vector<int> ops = {245, 210, 175, 130, 85, 50};
        int cur = m7Opacity(), nxt = 175;
        for (int i = 0; i < 6; i++) if (std::abs(cur - ops[i]) < 15) { nxt = ops[(i + 1) % 6]; break; }
        m7SetOpacity(nxt); applyThemeVisuals(); rebuildContent();
    }
    void onChooseImage(CCObject*) { m7SetBgImg("m7_bg.png"); applyThemeVisuals(); Notification::create("Loaded m7_bg.png!", NotificationIcon::Info)->show(); }
    void onClearImage(CCObject*) { m7SetBgImg(""); applyThemeVisuals(); }
    void onSpeed(CCObject*) {
        std::vector<float> sp = {1.f, 0.25f, 0.5f, 0.75f, 1.25f, 1.5f, 2.f, 3.f};
        float c = m7Spd(), n = 1.f;
        for (int i = 0; i < 8; i++) if (std::abs(c - sp[i]) < 0.05f) { n = sp[(i + 1) % 8]; break; }
        m7SetSpd(n); CCDirector::sharedDirector()->getScheduler()->setTimeScale(n); rebuildContent();
    }

public:
    static M7ModMenu* create() {
        auto r = new M7ModMenu();
        if (r && r->init()) { r->autorelease(); return r; }
        delete r;
        return nullptr;
    }
};

           class M7FloatingBtn : public CCLayer {
protected:
    CircleButtonSprite* m_spr = nullptr;
    CCPoint m_tStart;
    CCPoint m_bStart;
    bool m_dragged = false;

    bool init() override {
        if (!CCLayer::init()) return false;
        this->setTouchEnabled(true);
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

    void registerWithTouchDispatcher() override {
        CCTouchDispatcher::get()->addTargetedDelegate(this, -512, true);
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
        delete r;
        return nullptr;
    }
};

