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
            m_spr->setOpacity(240); m_spr->setScale(1.1f);
            return true;
        }
        return false;
    }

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

