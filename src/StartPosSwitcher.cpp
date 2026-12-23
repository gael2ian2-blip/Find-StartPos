#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/UILayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <algorithm>
#include <cctype>
#include <vector>
#include <string>

using namespace geode::prelude;

#ifndef LANG_ES
#define LANG_ES 1
#endif

static std::string trSp(const std::string& es, const std::string& en) {
#if LANG_ES == 1
    return es;
#else
    return en;
#endif
}

struct LevelEntry {
    int id = 0;
    std::string name;
    std::string author;
    int views = 0;
    bool isRobTop = false;
};

extern const std::vector<LevelEntry> g_robtopLevels;
extern const std::vector<LevelEntry> g_demonlistLevels;
extern std::vector<LevelEntry> g_approvedLevels;
extern void openFindStartPosMainPopup();

static bool g_switcherEnabled = true;
static bool g_hideArrows = false;
static bool g_skipZeroStart = false;
static bool g_showPercent = true;

static std::string toLowerSp(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

class $modify(EclipseStylePlayLayer, PlayLayer) {
    struct Fields {
        std::vector<StartPosObject*> m_startPosList;
        int m_currentIdx = 0;
        CCLabelBMFont* m_label = nullptr;
        CCLabelBMFont* m_percentLabel = nullptr;
        CCMenuItemSpriteExtra* m_leftBtn = nullptr;
        CCMenuItemSpriteExtra* m_rightBtn = nullptr;
        CCMenu* m_uiMenu = nullptr;
    };

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();

        m_fields->m_startPosList.clear();
        if (m_objects) {
            for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                if (auto* sp = typeinfo_cast<StartPosObject*>(obj)) {
                    m_fields->m_startPosList.push_back(sp);
                }
            }
        }

        std::sort(m_fields->m_startPosList.begin(), m_fields->m_startPosList.end(), [](StartPosObject* a, StartPosObject* b) {
            return a->getPositionX() < b->getPositionX();
        });

        if (m_fields->m_startPosList.empty()) return;

        m_fields->m_currentIdx = 0;
        if (m_startPosObject) {
            for (size_t i = 0; i < m_fields->m_startPosList.size(); i++) {
                if (m_fields->m_startPosList[i] == m_startPosObject) {
                    m_fields->m_currentIdx = static_cast<int>(i) + 1;
                    break;
                }
            }
        }

        setupEclipseUI();
        updateSwitcherUI();
    }

    void setupEclipseUI() {
        if (m_fields->m_uiMenu) return;
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setContentSize(winSize);
        menu->setZOrder(100);
        this->addChild(menu);
        m_fields->m_uiMenu = menu;

        float posY = 20.f;
        float centerX = winSize.width / 2.f;

        auto lbl = CCLabelBMFont::create("0/0", "bigFont.fnt");
        lbl->setScale(0.46f);
        lbl->setOpacity(175);
        lbl->setPosition({centerX, posY});
        menu->addChild(lbl);
        m_fields->m_label = lbl;

        auto leftLbl = CCLabelBMFont::create("<", "bigFont.fnt");
        leftLbl->setScale(0.54f);
        leftLbl->setOpacity(175);
        auto leftBtn = CCMenuItemSpriteExtra::create(
            leftLbl,
            this,
            menu_selector(EclipseStylePlayLayer::onPrevStartPos)
        );
        leftBtn->setPosition({centerX - 46.f, posY});
        menu->addChild(leftBtn);
        m_fields->m_leftBtn = leftBtn;

        auto rightLbl = CCLabelBMFont::create(">", "bigFont.fnt");
        rightLbl->setScale(0.54f);
        rightLbl->setOpacity(175);
        auto rightBtn = CCMenuItemSpriteExtra::create(
            rightLbl,
            this,
            menu_selector(EclipseStylePlayLayer::onNextStartPos)
        );
        rightBtn->setPosition({centerX + 46.f, posY});
        menu->addChild(rightBtn);
        m_fields->m_rightBtn = rightBtn;

        auto pctLbl = CCLabelBMFont::create("0.00%", "bigFont.fnt");
        pctLbl->setScale(0.42f);
        pctLbl->setOpacity(175);
        pctLbl->setAnchorPoint({0.f, 0.5f});
        pctLbl->setPosition({centerX + 64.f, posY});
        menu->addChild(pctLbl);
        m_fields->m_percentLabel = pctLbl;
    }

    float getCurrentStartPosPercent() {
        if (m_fields->m_currentIdx <= 0 || m_fields->m_currentIdx > static_cast<int>(m_fields->m_startPosList.size())) {
            return 0.0f;
        }
        auto* sp = m_fields->m_startPosList[m_fields->m_currentIdx - 1];
        if (!sp || m_levelLength <= 0.f) return 0.0f;
        float pct = (sp->getPositionX() / m_levelLength) * 100.0f;
        return std::clamp(pct, 0.0f, 100.0f);
    }

    void updateSwitcherUI() {
        if (!m_fields->m_label) return;
        int total = static_cast<int>(m_fields->m_startPosList.size());
        m_fields->m_label->setString(fmt::format("{}/{}", m_fields->m_currentIdx, total).c_str());

        if (m_fields->m_uiMenu) {
            m_fields->m_uiMenu->setVisible(g_switcherEnabled);
        }
        if (m_fields->m_leftBtn) {
            m_fields->m_leftBtn->setVisible(!g_hideArrows);
        }
        if (m_fields->m_rightBtn) {
            m_fields->m_rightBtn->setVisible(!g_hideArrows);
        }
        if (m_fields->m_percentLabel) {
            m_fields->m_percentLabel->setVisible(g_showPercent);
            float pct = getCurrentStartPosPercent();
            m_fields->m_percentLabel->setString(fmt::format("{:.2f}%", pct).c_str());

            float centerX = CCDirector::sharedDirector()->getWinSize().width / 2.f;
            float offsetX = g_hideArrows ? 36.f : 64.f;
            m_fields->m_percentLabel->setPosition({centerX + offsetX, 20.f});
        }
    }

    void switchStartPos(int step) {
        if (!g_switcherEnabled || m_fields->m_startPosList.empty()) return;

        int total = static_cast<int>(m_fields->m_startPosList.size());
        if (g_skipZeroStart) {
            int idx0 = (m_fields->m_currentIdx <= 0) ? 0 : (m_fields->m_currentIdx - 1);
            idx0 = (idx0 + step + total) % total;
            m_fields->m_currentIdx = idx0 + 1;
        } else {
            int count = total + 1;
            m_fields->m_currentIdx = (m_fields->m_currentIdx + step + count) % count;
        }

        StartPosObject* target = nullptr;
        if (m_fields->m_currentIdx > 0) {
            target = m_fields->m_startPosList[m_fields->m_currentIdx - 1];
        }

        m_startPosObject = target;
        if (m_isPracticeMode) {
            this->resetLevelFromStart();
        } else {
            this->resetLevel();
        }

        updateSwitcherUI();
    }

    void resetToZeroPercent() {
        if (m_fields->m_startPosList.empty()) return;
        m_fields->m_currentIdx = 0;
        m_startPosObject = nullptr;
        if (m_isPracticeMode) {
            this->resetLevelFromStart();
        } else {
            this->resetLevel();
        }
        updateSwitcherUI();
    }

    void onPrevStartPos(CCObject*) {
        switchStartPos(-1);
    }

    void onNextStartPos(CCObject*) {
        switchStartPos(1);
    }
};

class StartPosSettingsPopup : public Popup {
protected:
    int m_page = 0;
    CCNode* m_pageContainer = nullptr;
    CCLabelBMFont* m_pageLbl = nullptr;

    bool init(float width, float height) {
        if (!Popup::init(width, height)) return false;

        this->setTitle("StartPos Options");
        auto winSize = m_mainLayer->getContentSize();

        auto navMenu = CCMenu::create();
        navMenu->setPosition({0.f, 0.f});
        navMenu->setContentSize(winSize);
        m_mainLayer->addChild(navMenu, 25);

        auto leftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        leftSpr->setScale(0.75f);
        auto leftBtn = CCMenuItemSpriteExtra::create(leftSpr, this, menu_selector(StartPosSettingsPopup::onPrevPage));
        leftBtn->setPosition({-18.f, winSize.height / 2.f});
        navMenu->addChild(leftBtn);

        auto rightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        rightSpr->setFlipX(true);
        rightSpr->setScale(0.75f);
        auto rightBtn = CCMenuItemSpriteExtra::create(rightSpr, this, menu_selector(StartPosSettingsPopup::onNextPage));
        rightBtn->setPosition({winSize.width + 18.f, winSize.height / 2.f});
        navMenu->addChild(rightBtn);

        auto boxBg = CCScale9Sprite::create("square02b_001.png");
        boxBg->setColor({32, 10, 62});
        boxBg->setOpacity(215);
        boxBg->setContentSize({335.f, 175.f});
        boxBg->setPosition({winSize.width / 2.f, winSize.height / 2.f - 6.f});
        m_mainLayer->addChild(boxBg, 1);

        m_pageContainer = CCNode::create();
        m_pageContainer->setPosition({winSize.width / 2.f, winSize.height / 2.f - 6.f});
        m_mainLayer->addChild(m_pageContainer, 5);

        m_pageLbl = CCLabelBMFont::create("1 / 2", "goldFont.fnt");
        m_pageLbl->setScale(0.45f);
        m_pageLbl->setPosition({winSize.width / 2.f, 18.f});
        m_mainLayer->addChild(m_pageLbl, 5);

        refreshPage();
        return true;
    }

    void addRowBg(float y) {
        auto row = CCScale9Sprite::create("square02b_001.png");
        row->setColor({52, 20, 95});
        row->setOpacity(215);
        row->setContentSize({322.f, 30.f});
        row->setPosition({0.f, y});
        m_pageContainer->addChild(row);
    }

    void addRowLabel(const std::string& text, float y) {
        auto lbl = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        lbl->limitLabelWidth(225.f, 0.38f, 0.20f);
        lbl->setAnchorPoint({0.f, 0.5f});
        lbl->setPosition({-152.f, y});
        m_pageContainer->addChild(lbl);
    }

CCSprite* makeCheckSprite(bool active) {
return CCSprite::createWithSpriteFrameName(active ? "GJ_completesIcon_001.png" : "GJ_deleteIcon_001.png");
}
void refreshPage() {
m_pageContainer->removeAllChildrenWithCleanup(true);
m_pageLbl->setString(fmt::format("{} / 2", m_page + 1).c_str());
auto menu = CCMenu::create();
menu->setPosition({0.f, 0.f});
m_pageContainer->addChild(menu, 10);
float ys[5] = { 68.f, 34.f, 0.f, -34.f, -68.f };
if (m_page == 1) {
// 1. Mostrar porcentaje del StartPos
addRowBg(ys[0]);
addRowLabel(trSp("Mostrar porcentaje exacto", "Show exact percentage"), ys[0]);
auto pctSpr = makeCheckSprite(g_showPercent);
pctSpr->setScale(0.65f);
auto pctBtn = CCMenuItemSpriteExtra::create(pctSpr, this, menu_selector(StartPosSettingsPopup::onToggleShowPercent));
pctBtn->setPosition({132.f, ys[0]});
menu->addChild(pctBtn);
return;
}
// 1. StartPos Switcher
addRowBg(ys[0]);
addRowLabel("StartPos Switcher", ys[0]);
auto swSpr = makeCheckSprite(g_switcherEnabled);
swSpr->setScale(0.65f);
auto swBtn = CCMenuItemSpriteExtra::create(swSpr, this, menu_selector(StartPosSettingsPopup::onToggleSwitcher));
swBtn->setPosition({132.f, ys[0]});
menu->addChild(swBtn);
// 2. Ir al nivel StartPos que estas jugando
addRowBg(ys[1]);
addRowLabel(trSp("Ir al nivel StartPos actual", "Go to current StartPos level"), ys[1]);
auto goSpr = ButtonSprite::create(trSp("Ir", "Go").c_str(), "goldFont.fnt", "GJ_button_01.png", 0.55f);
auto goBtn = CCMenuItemSpriteExtra::create(goSpr, this, menu_selector(StartPosSettingsPopup::onGoToCurrentStartPos));
goBtn->setPosition({132.f, ys[1]});
menu->addChild(goBtn);
// 3. Menu de StartPos -> Ir
addRowBg(ys[2]);
addRowLabel(trSp("Menu de StartPos", "StartPos Menu"), ys[2]);
auto menuSpr = ButtonSprite::create(trSp("Ir", "Go").c_str(), "goldFont.fnt", "GJ_button_01.png", 0.55f);
auto menuBtn = CCMenuItemSpriteExtra::create(menuSpr, this, menu_selector(StartPosSettingsPopup::onOpenMainStartPosMenu));
menuBtn->setPosition({132.f, ys[2]});
menu->addChild(menuBtn);
// 4. Ocultar flechas < >
addRowBg(ys[3]);
addRowLabel(trSp("Ocultar flechas < >", "Hide < > arrows"), ys[3]);
auto arrSpr = makeCheckSprite(g_hideArrows);
arrSpr->setScale(0.65f);
auto arrBtn = CCMenuItemSpriteExtra::create(arrSpr, this, menu_selector(StartPosSettingsPopup::onToggleArrows));
arrBtn->setPosition({132.f, ys[3]});
menu->addChild(arrBtn);
// 5. Saltar inicio 0% al ciclar
addRowBg(ys[4]);
addRowLabel(trSp("Saltar inicio 0% al ciclar", "Skip 0% start when cycling"), ys[4]);
auto skipSpr = makeCheckSprite(g_skipZeroStart);
skipSpr->setScale(0.65f);
auto skipBtn = CCMenuItemSpriteExtra::create(skipSpr, this, menu_selector(StartPosSettingsPopup::onToggleSkipZero));
skipBtn->setPosition({132.f, ys[4]});
menu->addChild(skipBtn);
}
void onPrevPage(CCObject*) {
m_page = (m_page + 1) % 2;
refreshPage();
}
void onNextPage(CCObject*) {
m_page = (m_page + 1) % 2;
refreshPage();
}
void onToggleSwitcher(CCObject*) {
g_switcherEnabled = !g_switcherEnabled;
if (auto* basePl = PlayLayer::get()) {
static_cast<EclipseStylePlayLayer*>(basePl)->updateSwitcherUI();
}
refreshPage();
}
void onToggleArrows(CCObject*) {
g_hideArrows = !g_hideArrows;
if (auto* basePl = PlayLayer::get()) {
static_cast<EclipseStylePlayLayer*>(basePl)->updateSwitcherUI();
}
refreshPage();
}
void onToggleSkipZero(CCObject*) {
g_skipZeroStart = !g_skipZeroStart;
refreshPage();
}
void onToggleShowPercent(CCObject*) {
g_showPercent = !g_showPercent;
if (auto* basePl = PlayLayer::get()) {
static_cast<EclipseStylePlayLayer*>(basePl)->updateSwitcherUI();
}
refreshPage();
}
void onOpenMainStartPosMenu(CCObject*) {
this->onClose(nullptr);
openFindStartPosMainPopup();
}
void onGoToCurrentStartPos(CCObject*) {
auto* pl = PlayLayer::get();
if (!pl || !pl->m_level) return;
std::string currentName = pl->m_level->m_levelName;
std::string lowerCurrent = toLowerSp(currentName);
int foundId = 0;
auto searchInList = [&](const std::vector& list) {
if (foundId > 0) return;
for (const auto& entry : list) {
if (toLowerSp(entry.name).find(lowerCurrent) != std::string::npos) {
foundId = entry.id;
return;
}
}
};
searchInList(g_robtopLevels);
searchInList(g_demonlistLevels);
searchInList(g_approvedLevels);
GJSearchObject* searchObj = nullptr;
if (foundId > 0) {
searchObj = GJSearchObject::create(SearchType::Search, std::to_string(foundId));
} else {
searchObj = GJSearchObject::create(SearchType::Search, currentName + " StartPos");
}
auto browserLayer = LevelBrowserLayer::create(searchObj);
auto scene = CCScene::create();
scene->addChild(browserLayer);
CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.3f, scene));
}
public:
static StartPosSettingsPopup* create() {
auto ret = new StartPosSettingsPopup();
if (ret && ret->init(385.f, 245.f)) {
ret->autorelease();
return ret;
}
CC_SAFE_DELETE(ret);
return nullptr;
}
};
class $modify(EclipseStyleUILayer, UILayer) {
void keyDown(enumKeyCodes key, double timestamp) {
UILayer::keyDown(key, timestamp);
if (!g_switcherEnabled) return;
if (auto* basePl = PlayLayer::get()) {
auto* pl = static_cast<EclipseStylePlayLayer*>(basePl);
if (key == KEY_Q) {
pl->onPrevStartPos(nullptr);
} else if (key == KEY_E) {
pl->onNextStartPos(nullptr);
}
}
}
};
class $modify(EclipseStylePauseLayer, PauseLayer) {
void customSetup() {
PauseLayer::customSetup();
auto menu = CCMenu::create();
menu->setPosition({0.f, 0.f});
menu->setContentSize(CCDirector::sharedDirector()->getWinSize());
this->addChild(menu, 15);
auto spr = CCSprite::createWithSpriteFrameName("edit_eStartPosBtn_001.png");
spr->setScale(0.75f);
auto btn = CCMenuItemSpriteExtra::create(
spr,
this,
menu_selector(EclipseStylePauseLayer::onOpenSettings)
);
btn->setPosition({115.f, 34.f});
menu->addChild(btn);
}
void onOpenSettings(CCObject*) {
StartPosSettingsPopup::create()->show();
}
};
