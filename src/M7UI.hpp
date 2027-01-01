#pragma once
#include "M7Data.hpp"
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <algorithm>
#include <cctype>

inline std::string toLowerStr(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

class M7ModMenu : public geode::Popup {
protected:
    int m_tab = 0; // 0=Gameplay, 1=Visual, 2=Creator, 3=Labels, 4=Stats(Yellow), 5=Theme
    std::string m_search = "";
    std::string m_statAmount = "1000";
    ScrollLayer* m_scroll = nullptr;
    CCSprite* m_customBg = nullptr;
    CCScale9Sprite* m_sideBar = nullptr;
    CCScale9Sprite* m_topBar = nullptr;
    CCLabelBMFont* m_titleLbl = nullptr;
    TextInput* m_searchInput = nullptr;
    TextInput* m_numInput = nullptr;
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
        if (m_bgSprite) { m_bgSprite->setColor(bg); m_bgSprite->setOpacity(op); }
        if (m_sideBar) {
            m_sideBar->setColor({(GLubyte)(bg.r / 2), (GLubyte)(bg.g / 2), (GLubyte)(bg.b / 2)});
            m_sideBar->setOpacity(std::min(255, op + 25));
        }
        if (m_topBar) { m_topBar->setColor(acc); m_topBar->setOpacity(std::min(255, op + 20)); }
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

        if (m_searchInput) m_searchInput->setVisible(m_tab <= 3);
        if (m_numInput) m_numInput->setVisible(m_tab == 4);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        content->addChild(menu);
        float w = m_scroll->getContentSize().width;
        float h = m_scroll->getContentSize().height;

        // ABA 4: ORBS, DIAMONDS, MOONS & STATS (COM VALOR EXATO DIGITADO)
        if (m_tab == 4) {
            auto const& stats = m7AllStats();
            float rowH = 28.f;
            float totalH = std::max(h, stats.size() * rowH + 16.f);
            content->setContentSize({w, totalH});
            float y = totalH - 16.f;

            auto gsm = GameStatsManager::sharedState();
            for (auto const& st : stats) {
                int cur = gsm ? gsm->getStat(st.id.c_str()) : 0;
                auto lbl = CCLabelBMFont::create(fmt::format("{}: {}", st.name, cur).c_str(), "bigFont.fnt");
                lbl->setScale(0.28f); lbl->setColor(st.col);
                lbl->setAnchorPoint({0.f, 0.5f}); lbl->setPosition({8.f, y});
                content->addChild(lbl);

                auto setSpr = ButtonSprite::create("Set", 42, true, "bigFont.fnt", "GJ_button_03.png", 18.f, 0.32f);
                auto setBtn = CCMenuItemSpriteExtra::create(setSpr, this, menu_selector(M7ModMenu::onSetExactStat));
                setBtn->setID(st.id);
                setBtn->setPosition({w - 58.f, y});
                menu->addChild(setBtn);

                auto addSpr = ButtonSprite::create("+Add", 46, true, "bigFont.fnt", "GJ_button_01.png", 18.f, 0.30f);
                auto addBtn = CCMenuItemSpriteExtra::create(addSpr, this, menu_selector(M7ModMenu::onAddExactStat));
                addBtn->setID(st.id);
                addBtn->setPosition({w - 18.f, y});
                menu->addChild(addBtn);

                y -= rowH;
            }
            m_scroll->moveToTop();
            return;
        }

        // ABA 5: TEMAS & OPACIDADE
        if (m_tab == 5) {
            content->setContentSize({w, std::max(h, 225.f)});
            float y = content->getContentSize().height - 18.f;

            auto tHdr = CCLabelBMFont::create("Select Theme:", "goldFont.fnt");
            tHdr->setScale(0.45f); tHdr->setAnchorPoint({0.f, 0.5f}); tHdr->setPosition({10.f, y});
            content->addChild(tHdr);
            y -= 26.f;

            std::vector<const char*> tNames = {"Purple", "Green", "Blue", "Red", "Black", "Super Black", "Gold"};
            for (int i = 0; i < 7; i++) {
                int col = i % 4, row = i / 4;
                auto spr = ButtonSprite::create(tNames[i], 64, true, "bigFont.fnt", m7Theme() == i ? "GJ_button_01.png" : "GJ_button_04.png", 19.f, 0.28f);
                auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7ModMenu::onPickTheme));
                btn->setTag(i);
                btn->setPosition({44.f + col * 76.f, y - row * 26.f});
                menu->addChild(btn);
            }
            y -= 62.f;

            auto opLbl = CCLabelBMFont::create(fmt::format("Opacity: {}%", (m7Opacity() * 100) / 255).c_str(), "goldFont.fnt");
            opLbl->setScale(0.45f); opLbl->setAnchorPoint({0.f, 0.5f}); opLbl->setPosition({10.f, y});
            content->addChild(opLbl);

            auto opBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Change Opacity", 92, true, "bigFont.fnt", "GJ_button_05.png", 19.f, 0.30f),
                this, menu_selector(M7ModMenu::onCycleOpacity)
            );
            opBtn->setPosition({w - 56.f, y});
            menu->addChild(opBtn);
            y -= 34.f;

            auto pickImgBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Load m7_bg.png", 110, true, "bigFont.fnt", "GJ_button_01.png", 20.f, 0.32f),
                this, menu_selector(M7ModMenu::onChooseImage)
            );
            pickImgBtn->setPosition({72.f, y});
            menu->addChild(pickImgBtn);

            auto clearImgBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Reset BG", 75, true, "bigFont.fnt", "GJ_button_06.png", 20.f, 0.32f),
                this, menu_selector(M7ModMenu::onClearImage)
            );
            clearImgBtn->setPosition({185.f, y});
            menu->addChild(clearImgBtn);

            m_scroll->moveToTop();
            return;
        }
        // ABAS 0..3 COM FILTRO DE PESQUISA EM TEMPO REAL
        auto const& allOpts = m7Options(m_tab);
        std::vector<OptItem> filtered;
        std::string q = toLowerStr(m_search);
        for (auto const& o : allOpts) {
            if (q.empty() || toLowerStr(o.name).find(q) != std::string::npos) {
                filtered.push_back(o);
            }
        }

        float rowH = 25.f;
        float extra = (m_tab == 0 && q.empty()) ? 30.f : 4.f;
        float totalH = std::max(h, filtered.size() * rowH + extra + 8.f);
        content->setContentSize({w, totalH});
        float y = totalH - 15.f;

        if (m_tab == 0 && q.empty()) {
            auto spL = CCLabelBMFont::create("Speedhack:", "goldFont.fnt");
            spL->setScale(0.45f); spL->setAnchorPoint({0.f, 0.5f}); spL->setPosition({10.f, y});
            content->addChild(spL);
            auto spB = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(fmt::format("{:.2f}x", m7Spd()).c_str(), 52, true, "bigFont.fnt", "GJ_button_05.png", 19.f, 0.36f),
                this, menu_selector(M7ModMenu::onSpeed)
            );
            spB->setPosition({w - 36.f, y});
            menu->addChild(spB);
            y -= 28.f;
        }

        for (auto const& o : filtered) {
            auto l = CCLabelBMFont::create(o.name.c_str(), "bigFont.fnt");
            l->setScale(0.30f); l->setAnchorPoint({0.f, 0.5f}); l->setPosition({10.f, y});
            content->addChild(l);

            auto t = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(M7ModMenu::onToggle), 0.54f);
            t->setID(o.id); t->toggle(m7B(o.id, o.defVal)); t->setPosition({w - 20.f, y});
            menu->addChild(t);
            y -= rowH;
        }
        m_scroll->moveToTop();
    }

    bool init() {
        if (!Popup::init(450.f, 270.f, "square02_001.png")) return false;
        auto sz = m_mainLayer->getContentSize();

        m_topBar = CCScale9Sprite::create("square02_001.png");
        m_topBar->setContentSize({sz.width - 14.f, 26.f});
        m_topBar->setPosition({sz.width / 2, sz.height - 18.f});
        m_mainLayer->addChild(m_topBar);

        m_titleLbl = CCLabelBMFont::create("M7 MOD MENU", "bigFont.fnt");
        m_titleLbl->setScale(0.42f);
        m_titleLbl->setPosition({sz.width / 2, sz.height - 18.f});
        m_mainLayer->addChild(m_titleLbl);

        // Barra lateral perfeitamente alinhada dentro do quadro esquerdo
        m_sideBar = CCScale9Sprite::create("square02_001.png");
        m_sideBar->setContentSize({104.f, 224.f});
        m_sideBar->setPosition({60.f, 120.f});
        m_mainLayer->addChild(m_sideBar);

        auto sideMenu = CCMenu::create();
        sideMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(sideMenu);

        std::vector<const char*> tNames = {"Gameplay", "Visual", "Creator", "Labels", "Orbs, Moons...", "Theme"};
        for (int i = 0; i < 6; i++) {
            auto bg = CCScale9Sprite::create("square02_001.png");
            bg->setContentSize({96.f, 30.f});
            m_tabBgs.push_back(bg);

            auto lbl = CCLabelBMFont::create(tNames[i], "bigFont.fnt");
            lbl->setScale(i == 4 ? 0.23f : 0.31f);
            if (i == 4) lbl->setColor({255, 245, 70});
            lbl->setPosition(bg->getContentSize() / 2);
            bg->addChild(lbl);

            auto btn = CCMenuItemSpriteExtra::create(bg, this, menu_selector(M7ModMenu::onTab));
            btn->setTag(i);
            btn->setPosition({60.f, sz.height - 52.f - i * 35.f});
            sideMenu->addChild(btn);
        }

        // Caixa de Pesquisa no topo do painel direito
        m_searchInput = TextInput::create(322.f, "Search mods...");
        m_searchInput->setScale(0.85f);
        m_searchInput->setPosition({278.f, sz.height - 47.f});
        m_searchInput->setCallback([this](std::string const& txt) {
            m_search = txt;
            rebuildList();
        });
        m_mainLayer->addChild(m_searchInput);

        // Caixa numerica exata no topo da aba amarela (Orbs, Diamonds, Moons...)
        m_numInput = TextInput::create(322.f, "Enter exact number (e.g. 50000)...");
        m_numInput->setFilter("0123456789");
        m_numInput->setString("1000");
        m_numInput->setScale(0.85f);
        m_numInput->setPosition({278.f, sz.height - 47.f});
        m_numInput->setCallback([this](std::string const& txt) {
            m_statAmount = txt.empty() ? "0" : txt;
        });
        m_mainLayer->addChild(m_numInput);

        // Painel direito centralizado dentro do quadro
        auto panel = CCScale9Sprite::create("square02_001.png");
        panel->setColor({8, 8, 12});
        panel->setOpacity(115);
        panel->setContentSize({322.f, 194.f});
        panel->setPosition({278.f, 105.f});
        m_mainLayer->addChild(panel);

        m_scroll = ScrollLayer::create({318.f, 190.f});
        m_scroll->setPosition({119.f, 10.f});
        m_mainLayer->addChild(m_scroll);

        applyThemeVisuals();
        rebuildList();
        return true;
    }

    int parseInputAmount() {
        try { return std::max(0, std::stoi(m_statAmount)); }
        catch (...) { return 0; }
    }

    void onTab(CCObject* s) { m_tab = s->getTag(); rebuildList(); }
    void onToggle(CCObject* s) { auto t = static_cast<CCMenuItemToggler*>(s); m7SetB(t->getID(), !t->isToggled()); }
    void onSetExactStat(CCObject* s) {
        auto b = static_cast<CCMenuItemSpriteExtra*>(s);
        if (auto gsm = GameStatsManager::sharedState()) {
            int val = parseInputAmount();
            gsm->setStat(b->getID().c_str(), val);
            if (auto gm = GameManager::sharedState()) gm->save(true);
            FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
            Notification::create(fmt::format("Set exact value: {}", val), NotificationIcon::Success)->show();
        }
        rebuildList();
    }
    void onAddExactStat(CCObject* s) {
        auto b = static_cast<CCMenuItemSpriteExtra*>(s);
        m7ModStat(b->getID(), parseInputAmount());
        rebuildList();
    }
    void onPickTheme(CCObject* s) { m7SetTheme(s->getTag()); applyThemeVisuals(); rebuildList(); }
    void onCycleOpacity(CCObject*) {
        std::vector<int> ops = {245, 210, 175, 130, 85, 50};
        int cur = m7Opacity(), nxt = 175;
        for (int i = 0; i < 6; i++) if (std::abs(cur - ops[i]) < 15) { nxt = ops[(i + 1) % 6]; break; }
        m7SetOpacity(nxt); applyThemeVisuals(); rebuildList();
    }
    void onChooseImage(CCObject*) {
        m7SetBgImg("m7_bg.png");
        applyThemeVisuals();
        Notification::create("Loaded m7_bg.png from GD folder!", NotificationIcon::Info)->show();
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
        this->setSwallowsTouches(true); // Impede que o cubo pule ao clicar ou arrastar!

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
        delete r;
        return nullptr;
    }
};
