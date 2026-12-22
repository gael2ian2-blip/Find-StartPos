#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/UILayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <algorithm>
#include <vector>

using namespace geode::prelude;

// Estado global del StartPos Switcher estilo Eclipse
static bool g_switcherEnabled = true;

class $modify(EclipseStylePlayLayer, PlayLayer) {
    struct Fields {
        std::vector<StartPosObject*> m_startPosList;
        int m_currentIdx = 0; // 0 = inicio normal, 1..N = StartPos
        CCLabelBMFont* m_label = nullptr;
        CCMenu* m_uiMenu = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        // Recolectar todos los StartPosObject del nivel ordenados por X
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

        // Si el nivel no tiene StartPos, no mostramos nada (igual que Eclipse)
        if (m_fields->m_startPosList.empty()) return true;

        // Detectar cuál StartPos está activo actualmente al entrar al nivel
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
        updateSwitcherLabel();
        return true;
    }

    void setupEclipseUI() {
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setContentSize(winSize);
        menu->setZOrder(100);
        menu->setVisible(g_switcherEnabled);
        this->addChild(menu);
        m_fields->m_uiMenu = menu;

        float posY = 18.f;
        float centerX = winSize.width / 2.f;

        // Texto central "1/5" limpio y semi-transparente como Eclipse
        auto lbl = CCLabelBMFont::create("0/0", "bigFont.fnt");
        lbl->setScale(0.38f);
        lbl->setOpacity(150);
        lbl->setPosition({centerX, posY});
        menu->addChild(lbl);
        m_fields->m_label = lbl;

        // Flecha izquierda "<" (táctil para Android / clic en PC)
        auto leftLbl = CCLabelBMFont::create("<", "bigFont.fnt");
        leftLbl->setScale(0.45f);
        leftLbl->setOpacity(150);
        auto leftBtn = CCMenuItemSpriteExtra::create(
            leftLbl,
            this,
            menu_selector(EclipseStylePlayLayer::onPrevStartPos)
        );
        leftBtn->setPosition({centerX - 38.f, posY});
        menu->addChild(leftBtn);

        // Flecha derecha ">"
        auto rightLbl = CCLabelBMFont::create(">", "bigFont.fnt");
        rightLbl->setScale(0.45f);
        rightLbl->setOpacity(150);
        auto rightBtn = CCMenuItemSpriteExtra::create(
            rightLbl,
            this,
            menu_selector(EclipseStylePlayLayer::onNextStartPos)
        );
        rightBtn->setPosition({centerX + 38.f, posY});
        menu->addChild(rightBtn);
    }

    void updateSwitcherLabel() {
        if (!m_fields->m_label) return;
        int total = static_cast<int>(m_fields->m_startPosList.size());
        m_fields->m_label->setString(fmt::format("{}/{}", m_fields->m_currentIdx, total).c_str());
        if (m_fields->m_uiMenu) {
            m_fields->m_uiMenu->setVisible(g_switcherEnabled);
        }
    }

    void switchStartPos(int step) {
        if (!g_switcherEnabled || m_fields->m_startPosList.empty()) return;

        int total = static_cast<int>(m_fields->m_startPosList.size());
        int count = total + 1; // Incluye 0 (inicio normal) + los N StartPos
        m_fields->m_currentIdx = (m_fields->m_currentIdx + step + count) % count;

        StartPosObject* target = nullptr;
        if (m_fields->m_currentIdx > 0) {
            target = m_fields->m_startPosList[m_fields->m_currentIdx - 1];
        }

        // Aplicar StartPos y reiniciar intento al instante sin lag
        this->setStartPosObject(target);
        if (m_isPracticeMode) {
            this->resetLevelFromStart();
        } else {
            this->resetLevel();
        }

        updateSwitcherLabel();
    }

    void onPrevStartPos(CCObject*) {
        switchStartPos(-1);
    }

    void onNextStartPos(CCObject*) {
        switchStartPos(1);
    }
};

// Soporte de teclas Q y E en PC (igual que Eclipse por defecto)
class $modify(EclipseStyleUILayer, UILayer) {
    void keyDown(enumKeyCodes key) {
        UILayer::keyDown(key);
        if (!g_switcherEnabled) return;

        if (auto* pl = typeinfo_cast<EclipseStylePlayLayer*>(PlayLayer::get())) {
            if (key == KEY_Q) {
                pl->onPrevStartPos(nullptr);
            } else if (key == KEY_E) {
                pl->onNextStartPos(nullptr);
            }
        }
    }
};

// Botón rápido en el menú de Pausa para activar/desactivar el Switcher
class $modify(EclipseStylePauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setContentSize(winSize);
        this->addChild(menu, 10);

        auto spr = CCSprite::createWithSpriteFrameName("edit_eStartPosBtn_001.png");
        spr->setScale(0.65f);
        spr->setOpacity(g_switcherEnabled ? 255 : 110);

        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(EclipseStylePauseLayer::onToggleSwitcher)
        );
        btn->setPosition({winSize.width - 36.f, 36.f});
        menu->addChild(btn);
    }

    void onToggleSwitcher(CCObject* sender) {
        g_switcherEnabled = !g_switcherEnabled;
        if (auto* btn = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
            if (auto* spr = typeinfo_cast<CCSprite*>(btn->getNormalImage())) {
                spr->setOpacity(g_switcherEnabled ? 255 : 110);
            }
        }
        if (auto* pl = typeinfo_cast<EclipseStylePlayLayer*>(PlayLayer::get())) {
            pl->updateSwitcherLabel();
        }
        Notification::create(
            g_switcherEnabled ? "StartPos Switcher: ON" : "StartPos Switcher: OFF",
            NotificationIcon::Info
        )->show();
    }
};
