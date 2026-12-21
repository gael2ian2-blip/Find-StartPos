#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <matjson.hpp>
#include <algorithm>
#include <cctype>

using namespace geode::prelude;

#ifndef LANG_ES
#define LANG_ES 1
#endif

#define TXT(es, en) (LANG_ES ? es : en)

struct LevelEntry {
    int id;
    std::string name;
    int views = 0;
    std::string author = "";
};

static std::vector<LevelEntry> g_robtopLevels = {
    {89238359, "Stereo Madness StartPos", 0, "RobTop"},
    {108450901, "Back On Track StartPos", 0, "RobTop"},
    {130867122, "Polargeist StartPos", 0, "RobTop"},
    {104527825, "Dry Out StartPos", 0, "RobTop"},
    {94664459, "Base After Base StartPos", 0, "RobTop"},
    {82675224, "Cant Let Go StartPos", 0, "RobTop"},
    {118616114, "Jumper StartPos", 0, "RobTop"},
    {117791095, "Time Machine StartPos", 0, "RobTop"},
    {105376710, "Cycles StartPos", 0, "RobTop"},
    {112797670, "xStep StartPos", 0, "RobTop"},
    {95715150, "Clutterfunk StartPos", 0, "RobTop"},
    {129026792, "Theory of Everything StartPos", 0, "RobTop"},
    {117947819, "Electroman Adventures StartPos", 0, "RobTop"},
    {94633050, "Clubstep StartPos", 0, "RobTop"},
    {96279876, "Electrodynamix StartPos", 0, "RobTop"},
    {92270584, "Hexagon Force StartPos", 0, "RobTop"},
    {122980179, "Blast Processing StartPos", 0, "RobTop"},
    {111952995, "TOE 2 StartPos", 0, "RobTop"},
    {94547807, "Geometrical Dominator StartPos", 0, "RobTop"},
    {107151083, "Deadlocked StartPos", 0, "RobTop"},
    {81987907, "Fingerdash StartPos", 0, "RobTop"},
    {113861546, "Dash StartPos", 0, "RobTop"},
    {123934593, "Press Start StartPos", 0, "SubZero"},
    {154312143, "Nock Em StartPos", 0, "SubZero"}
};

static std::vector<LevelEntry> g_demonlistLevels = {
    {109846614, "#1 GRIEF StartPos", 0, "Demonlist"},
    {148677686, "#2 Artemis 13 StartPos", 0, "Demonlist"},
    {140708270, "#3 Society StartPos", 0, "Demonlist"},
    {119589958, "#4 Thinking Space II StartPos", 0, "Demonlist"},
    {120037269, "#5 Amethyst StartPos", 0, "Demonlist"},
    {126326451, "#6 Flamewall StartPos", 0, "Demonlist"},
    {110866635, "#7 Tidal Wave StartPos", 0, "Demonlist"},
    {143781107, "#8 Green Bullet StartPos", 0, "Demonlist"},
    {129526440, "#9 ORBIT StartPos", 0, "Demonlist"},
    {145196525, "#10 Antarctic Lights StartPos", 0, "Demonlist"}
};

static std::vector<LevelEntry> g_communityLevels = {};
static std::vector<LevelEntry> g_pendingLevels = {};

static const std::string GITHUB_API_URL = std::string("https://api.github.") + "com/repos/gael2ian2-blip/Find-StartPos/" + "contents/database.json";
static const std::string GITHUB_TOKEN = "PEGA_TU_TOKEN_AQUI";

static bool isModerator() {
    auto acc = GJAccountManager::sharedState();
    if (!acc) return false;
    std::string user = acc->m_username;
    for (auto& c : user) c = std::tolower(c);
    return (user == "gael7soy" || user == "ian5soy");
}

class ConfirmPlayPopup : public geode::Popup, public LevelManagerDelegate {
protected:
    LevelEntry m_entry;
    std::function<void()> m_onConfirm;
    LoadingCircle* m_loading = nullptr;

    bool init(LevelEntry entry, std::function<void()> onConfirm) {
        if (!Popup::init(280.f, 150.f)) return false;
        m_entry = entry;
        m_onConfirm = onConfirm;

        this->setTitle(TXT("Confirmar Nivel", "Confirm Level"));

        auto label = CCLabelBMFont::create(
            fmt::format("{}\n{}", TXT("Quieres abrir:", "Do you want to open:"), m_entry.name).c_str(),
            "bigFont.fnt"
        );
        label->setScale(0.42f);
        label->setAlignment(kCCTextAlignmentCenter);
        label->setPosition({m_size.width / 2.f, m_size.height / 2.f + 10.f});
        m_mainLayer->addChild(label);

        auto yesSpr = ButtonSprite::create(TXT("Si", "Yes"), "goldFont.fnt", "GJ_button_01.png", 0.8f);
        auto yesBtn = CCMenuItemSpriteExtra::create(yesSpr, this, menu_selector(ConfirmPlayPopup::onYes));
        yesBtn->setPosition({-55.f, -45.f});

        auto noSpr = ButtonSprite::create("No", "goldFont.fnt", "GJ_button_06.png", 0.8f);
        auto noBtn = CCMenuItemSpriteExtra::create(noSpr, this, menu_selector(ConfirmPlayPopup::onNo));
        noBtn->setPosition({55.f, -45.f});

        auto menu = CCMenu::create();
        menu->setPosition({m_size.width / 2.f, m_size.height / 2.f});
        menu->addChild(yesBtn);
        menu->addChild(noBtn);
        m_mainLayer->addChild(menu);

        return true;
    }

    void onYes(CCObject*) {
        if (m_onConfirm) m_onConfirm();

        m_loading = LoadingCircle::create();
        m_loading->setParentLayer(m_mainLayer);
        m_loading->show();

        auto glm = GameLevelManager::sharedState();
        glm->m_levelManagerDelegate = this;
        auto searchObj = GJSearchObject::create(SearchType::Search, std::to_string(m_entry.id));
        glm->getOnlineLevels(searchObj);
    }

    void loadLevelsFinished(CCArray* levels, char const* key, int type) override {
        auto glm = GameLevelManager::sharedState();
        if (glm->m_levelManagerDelegate == this) {
            glm->m_levelManagerDelegate = nullptr;
        }
        if (m_loading) {
            m_loading->fadeAndRemove();
            m_loading = nullptr;
        }

        if (levels && levels->count() > 0) {
            auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(0));
            this->onClose(nullptr);
            CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.5f, LevelInfoLayer::scene(level, false)));
        } else {
            FLAlertLayer::create(
                "Error",
                TXT("No se pudo encontrar el nivel en los servidores.", "Could not find the level on the servers."),
                "OK"
            )->show();
        }
    }

    void loadLevelsFailed(char const* key, int type) override {
        auto glm = GameLevelManager::sharedState();
        if (glm->m_levelManagerDelegate == this) {
            glm->m_levelManagerDelegate = nullptr;
        }
        if (m_loading) {
            m_loading->fadeAndRemove();
            m_loading = nullptr;
        }
        FLAlertLayer::create(
            "Error",
            TXT("Error de conexion al descargar el nivel.", "Connection error while downloading the level."),
            "OK"
        )->show();
    }

    void onNo(CCObject*) {
        this->onClose(nullptr);
    }

public:
    static ConfirmPlayPopup* create(LevelEntry entry, std::function<void()> onConfirm) {
        auto ret = new ConfirmPlayPopup();
        if (ret && ret->init(entry, onConfirm)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class SubmitLevelPopup : public geode::Popup {
protected:
    TextInput* m_idInput = nullptr;
    TextInput* m_nameInput = nullptr;
    std::function<void(LevelEntry)> m_onSubmit;

    bool init(std::function<void(LevelEntry)> onSubmit) {
        if (!Popup::init(300.f, 190.f)) return false;
        m_onSubmit = onSubmit;

        this->setTitle(TXT("Enviar Nivel StartPos", "Submit StartPos Level"));

        m_nameInput = TextInput::create(220.f, TXT("Nombre del nivel", "Level name"));
        m_nameInput->setPosition({m_size.width / 2.f, m_size.height / 2.f + 25.f});
        m_mainLayer->addChild(m_nameInput);

        m_idInput = TextInput::create(220.f, TXT("ID del nivel", "Level ID"));
        m_idInput->setFilter("0123456789");
        m_idInput->setPosition({m_size.width / 2.f, m_size.height / 2.f - 15.f});
        m_mainLayer->addChild(m_idInput);

        auto sendSpr = ButtonSprite::create(TXT("Enviar", "Submit"), "goldFont.fnt", "GJ_button_01.png", 0.8f);
        auto sendBtn = CCMenuItemSpriteExtra::create(sendSpr, this, menu_selector(SubmitLevelPopup::onSend));
        sendBtn->setPosition({0.f, -62.f});

        auto menu = CCMenu::create();
        menu->setPosition({m_size.width / 2.f, m_size.height / 2.f});
        menu->addChild(sendBtn);
        m_mainLayer->addChild(menu);

        return true;
    }

    void onSend(CCObject*) {
        std::string nameStr = m_nameInput->getString();
        std::string idStr = m_idInput->getString();
        if (nameStr.empty() || idStr.empty()) {
            FLAlertLayer::create("Error", TXT("Completa todos los campos.", "Please fill in all fields."), "OK")->show();
            return;
        }

        int lvlId = numFromString<int>(idStr).unwrapOr(0);
        if (lvlId <= 0) return;

        std::string user = "Player";
        if (auto acc = GJAccountManager::sharedState()) {
            if (!acc->m_username.empty()) user = acc->m_username;
        }

        LevelEntry newEntry{lvlId, nameStr, 0, user};
        if (m_onSubmit) m_onSubmit(newEntry);
        this->onClose(nullptr);
    }

public:
    static SubmitLevelPopup* create(std::function<void(LevelEntry)> onSubmit) {
        auto ret = new SubmitLevelPopup();
        if (ret && ret->init(onSubmit)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class ModReviewPopup : public geode::Popup {
protected:
    LevelEntry m_entry;
    std::function<void(bool)> m_onDecision;

    bool init(LevelEntry entry, std::function<void(bool)> onDecision) {
        if (!Popup::init(310.f, 175.f)) return false;
        m_entry = entry;
        m_onDecision = onDecision;

        this->setTitle(TXT("Revision de Nivel", "Level Review"));

        auto msg = fmt::format(
            "{} {}\n{} (ID: {})",
            m_entry.author,
            TXT("a mandado nivel:", "has submitted a level:"),
            m_entry.name,
            m_entry.id
        );
        auto label = CCLabelBMFont::create(msg.c_str(), "bigFont.fnt");
        label->setScale(0.38f);
        label->setAlignment(kCCTextAlignmentCenter);
        label->setPosition({m_size.width / 2.f, m_size.height / 2.f + 15.f});
        m_mainLayer->addChild(label);

        auto viewSpr = ButtonSprite::create("View", "goldFont.fnt", "GJ_button_04.png", 0.7f);
        auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(ModReviewPopup::onView));
        viewBtn->setPosition({-85.f, -52.f});

        auto accSpr = ButtonSprite::create(TXT("Aceptar", "Accept"), "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto accBtn = CCMenuItemSpriteExtra::create(accSpr, this, menu_selector(ModReviewPopup::onAccept));
        accBtn->setPosition({0.f, -52.f});

        auto decSpr = ButtonSprite::create(TXT("Declinar", "Decline"), "goldFont.fnt", "GJ_button_06.png", 0.7f);
        auto decBtn = CCMenuItemSpriteExtra::create(decSpr, this, menu_selector(ModReviewPopup::onDecline));
        decBtn->setPosition({85.f, -52.f});

        auto menu = CCMenu::create();
        menu->setPosition({m_size.width / 2.f, m_size.height / 2.f});
        menu->addChild(viewBtn);
        menu->addChild(accBtn);
        menu->addChild(decBtn);
        m_mainLayer->addChild(menu);

        return true;
    }

    void onView(CCObject*) {
        ConfirmPlayPopup::create(m_entry, nullptr)->show();
    }

    void onAccept(CCObject*) {
        if (m_onDecision) m_onDecision(true);
        this->onClose(nullptr);
    }

    void onDecline(CCObject*) {
        if (m_onDecision) m_onDecision(false);
        this->onClose(nullptr);
    }

public:
    static ModReviewPopup* create(LevelEntry entry, std::function<void(bool)> onDecision) {
        auto ret = new ModReviewPopup();
        if (ret && ret->init(entry, onDecision)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class FindStartPosPopup : public geode::Popup {
protected:
    int m_currentTab = 0;
    CCScale9Sprite* m_listBg = nullptr;
    CCClippingNode* m_clipper = nullptr;
    ScrollLayer* m_scroll = nullptr;
    CCLabelBMFont* m_reviewLabel = nullptr;
    std::string m_fileSha = "";
    async::TaskHolder<web::WebResponse> m_getTask;
    async::TaskHolder<web::WebResponse> m_putTask;

    bool init() {
        if (!Popup::init(440.f, 275.f)) return false;

        this->setTitle("Find StartPos");

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 10);

        auto tab1Spr = ButtonSprite::create(TXT("Niveles RobTop", "RobTop Levels"), "goldFont.fnt", "GJ_button_04.png", 0.52f);
        auto tab1Btn = CCMenuItemSpriteExtra::create(tab1Spr, this, menu_selector(FindStartPosPopup::onTab1));
        tab1Btn->setPosition({72.f, 212.f});
        menu->addChild(tab1Btn);

        auto tab2Spr = ButtonSprite::create(TXT("Mas Populares", "Most Popular"), "goldFont.fnt", "GJ_button_04.png", 0.52f);
        auto tab2Btn = CCMenuItemSpriteExtra::create(tab2Spr, this, menu_selector(FindStartPosPopup::onTab2));
        tab2Btn->setPosition({72.f, 174.f});
        menu->addChild(tab2Btn);

        auto tab3Spr = ButtonSprite::create(TXT("Recientes", "Recent"), "goldFont.fnt", "GJ_button_04.png", 0.52f);
        auto tab3Btn = CCMenuItemSpriteExtra::create(tab3Spr, this, menu_selector(FindStartPosPopup::onTab3));
        tab3Btn->setPosition({72.f, 136.f});
        menu->addChild(tab3Btn);

        auto tab4Spr = ButtonSprite::create("Demonlist", "goldFont.fnt", "GJ_button_04.png", 0.52f);
        auto tab4Btn = CCMenuItemSpriteExtra::create(tab4Spr, this, menu_selector(FindStartPosPopup::onTab4));
        tab4Btn->setPosition({72.f, 98.f});
        menu->addChild(tab4Btn);

        auto plusSpr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        plusSpr->setScale(0.75f);
        auto plusBtn = CCMenuItemSpriteExtra::create(plusSpr, this, menu_selector(FindStartPosPopup::onAddLevel));
        plusBtn->setPosition({m_size.width - 28.f, m_size.height - 28.f});
        menu->addChild(plusBtn);

        m_reviewLabel = CCLabelBMFont::create(TXT("Tu nivel esta en revision", "Your level is under review"), "goldFont.fnt");
        m_reviewLabel->setScale(0.38f);
        m_reviewLabel->setPosition({m_size.width / 2.f + 58.f, 224.f});
        m_reviewLabel->setVisible(!g_pendingLevels.empty());
        m_mainLayer->addChild(m_reviewLabel, 10);

        if (isModerator()) {
            auto modSpr = ButtonSprite::create(TXT("Revisar", "Review"), "goldFont.fnt", "GJ_button_02.png", 0.58f);
            auto modBtn = CCMenuItemSpriteExtra::create(modSpr, this, menu_selector(FindStartPosPopup::onOpenModReview));
            modBtn->setPosition({72.f, 45.f});
            menu->addChild(modBtn);
        }

        float boxW = 275.f;
        float boxH = 185.f;
        float boxCenterX = 282.f;
        float boxCenterY = 118.f;

        m_listBg = CCScale9Sprite::create("square02b_001.png");
        m_listBg->setColor({0, 0, 0});
        m_listBg->setOpacity(110);
        m_listBg->setContentSize({boxW, boxH});
        m_listBg->setPosition({boxCenterX, boxCenterY});
        m_mainLayer->addChild(m_listBg, 1);

        float clipW = boxW - 10.f;
        float clipH = boxH - 10.f;

        auto stencil = CCDrawNode::create();
        CCPoint rect[4] = {
            ccp(0.f, 0.f),
            ccp(clipW, 0.f),
            ccp(clipW, clipH),
            ccp(0.f, clipH)
        };
        ccColor4F white = {1.f, 1.f, 1.f, 1.f};
        stencil->drawPolygon(rect, 4, white, 0, white);

        m_clipper = CCClippingNode::create(stencil);
        m_clipper->setContentSize({clipW, clipH});
        m_clipper->setAnchorPoint({0.5f, 0.5f});
        m_clipper->setPosition({boxCenterX, boxCenterY});
        m_mainLayer->addChild(m_clipper, 5);

        fetchDatabaseFromGitHub();
        refreshList();

        return true;
    }

    void fetchDatabaseFromGitHub() {
        auto req = web::WebRequest();
        req.userAgent("FindStartPos-GeodeMod");
        if (GITHUB_TOKEN != "PEGA_TU_TOKEN_AQUI" && !GITHUB_TOKEN.empty()) {
            req.header("Authorization", fmt::format("Bearer {}", GITHUB_TOKEN));
        }

        m_getTask.spawn(req.get(GITHUB_API_URL), [this](web::WebResponse res) {
            if (!res.ok()) return;
            auto jsonRes = res.json();
            if (!jsonRes.isOk()) return;
            auto root = jsonRes.unwrap();

            if (root.contains("sha")) {
                m_fileSha = root["sha"].asString().unwrapOr("");
            }
            if (root.contains("content")) {
                std::string b64 = root["content"].asString().unwrapOr("");
                b64.erase(std::remove(b64.begin(), b64.end(), '\n'), b64.end());
                auto decoded = ZipUtils::base64URLDecode(b64);
                auto dbJsonRes = matjson::parse(decoded);
                if (dbJsonRes.isOk()) {
                    auto db = dbJsonRes.unwrap();
                    if (db.contains("approved") && db["approved"].isArray()) {
                        g_communityLevels.clear();
                        for (auto& item : db["approved"].asArray().unwrap()) {
                            LevelEntry e;
                            e.id = item["id"].asInt().unwrapOr(0);
                            e.name = item["name"].asString().unwrapOr("");
                            e.views = item["views"].asInt().unwrapOr(0);
                            e.author = item["author"].asString().unwrapOr("");
                            g_communityLevels.push_back(e);
                        }
                    }
                    if (db.contains("pending") && db["pending"].isArray()) {
                        auto remotePending = db["pending"].asArray().unwrap();
                        if (!remotePending.empty()) {
                            g_pendingLevels.clear();
                            for (auto& item : remotePending) {
                                LevelEntry e;
                                e.id = item["id"].asInt().unwrapOr(0);
                                e.name = item["name"].asString().unwrapOr("");
                                e.views = item["views"].asInt().unwrapOr(0);
                                e.author = item["author"].asString().unwrapOr("");
                                g_pendingLevels.push_back(e);
                            }
                        }
                    }
                    if (m_reviewLabel) {
                        m_reviewLabel->setVisible(!g_pendingLevels.empty());
                    }
                    refreshList();
                }
            }
        });
    }

    void saveDatabaseToGitHub() {
        if (GITHUB_TOKEN == "PEGA_TU_TOKEN_AQUI" || GITHUB_TOKEN.empty()) return;

        matjson::Value root = matjson::Value::object();
        matjson::Value appArr = matjson::Value::array();
        for (auto& e : g_communityLevels) {
            matjson::Value obj = matjson::Value::object();
            obj["id"] = e.id;
            obj["name"] = e.name;
            obj["views"] = e.views;
            obj["author"] = e.author;
            appArr.push(obj);
        }
        matjson::Value penArr = matjson::Value::array();
        for (auto& e : g_pendingLevels) {
            matjson::Value obj = matjson::Value::object();
            obj["id"] = e.id;
            obj["name"] = e.name;
            obj["views"] = e.views;
            obj["author"] = e.author;
            penArr.push(obj);
        }
        root["approved"] = appArr;
        root["pending"] = penArr;

        std::string rawStr = root.dump();
        std::string b64 = ZipUtils::base64URLEncode(rawStr);

        matjson::Value body = matjson::Value::object();
        body["message"] = "Update Find StartPos database";
        body["content"] = b64;
        if (!m_fileSha.empty()) body["sha"] = m_fileSha;

        auto req = web::WebRequest();
        req.userAgent("FindStartPos-GeodeMod");
        req.header("Authorization", fmt::format("Bearer {}", GITHUB_TOKEN));
        req.bodyJSON(body);

        m_putTask.spawn(req.put(GITHUB_API_URL), [this](web::WebResponse res) {
            if (res.ok()) {
                fetchDatabaseFromGitHub();
            }
        });
    }

    void refreshList() {
        if (m_scroll) {
            m_scroll->removeFromParent();
            m_scroll = nullptr;
        }
        if (!m_clipper) return;

        float listW = m_clipper->getContentSize().width;
        float listH = m_clipper->getContentSize().height;

        m_scroll = ScrollLayer::create({listW, listH});
        m_scroll->setPosition({0.f, 0.f});
        m_clipper->addChild(m_scroll, 2);

        std::vector<LevelEntry> items;
        if (m_currentTab == 0) {
            items = g_robtopLevels;
        } else if (m_currentTab == 1) {
            items = g_communityLevels;
            std::sort(items.begin(), items.end(), [](const LevelEntry& a, const LevelEntry& b) {
                return a.views > b.views;
            });
        } else if (m_currentTab == 2) {
            items = g_communityLevels;
            std::reverse(items.begin(), items.end());
        } else if (m_currentTab == 3) {
            items = g_demonlistLevels;
        }

        float rowH = 34.f;
        float bottomPad = 14.f;
        float totalH = std::max(listH, items.size() * rowH + bottomPad);
        m_scroll->m_contentLayer->setContentSize({listW, totalH});

        auto listMenu = CCMenu::create();
        listMenu->setPosition({0.f, 0.f});
        listMenu->setContentSize({listW, totalH});
        m_scroll->m_contentLayer->addChild(listMenu, 2);

        for (size_t i = 0; i < items.size(); i++) {
            float y = totalH - (i * rowH) - (rowH / 2.f);
            auto entry = items[i];

            std::string displayText = entry.name;
            if (m_currentTab == 1 || m_currentTab == 2) {
                displayText = fmt::format("{} ({} {})", entry.name, entry.views, TXT("vistas", "views"));
            }

            auto lbl = CCLabelBMFont::create(displayText.c_str(), "bigFont.fnt");
            lbl->setScale(0.34f);
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setPosition({8.f, y});
            if (lbl->getScaledContentSize().width > 185.f) {
                lbl->setScale(0.34f * (185.f / lbl->getScaledContentSize().width));
            }
            m_scroll->m_contentLayer->addChild(lbl, 1);

            auto viewSpr = ButtonSprite::create("View", "goldFont.fnt", "GJ_button_01.png", 0.52f);
            auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(FindStartPosPopup::onViewLevel));
            viewBtn->setTag(entry.id);
            viewBtn->setPosition({listW - 32.f, y});
            listMenu->addChild(viewBtn);
        }

        m_scroll->scrollToTop();
    }

    void onViewLevel(CCObject* sender) {
        int lvlId = sender->getTag();
        LevelEntry found{lvlId, "StartPos Level", 0, ""};

        for (auto& e : g_robtopLevels) {
            if (e.id == lvlId) found = e;
        }
        for (auto& e : g_demonlistLevels) {
            if (e.id == lvlId) found = e;
        }
        for (auto& e : g_communityLevels) {
            if (e.id == lvlId) found = e;
        }

        ConfirmPlayPopup::create(found, [this, lvlId]() {
            bool updated = false;
            for (auto& e : g_communityLevels) {
                if (e.id == lvlId) {
                    e.views++;
                    updated = true;
                }
            }
            if (updated) {
                saveDatabaseToGitHub();
                refreshList();
            }
        })->show();
    }

    void onTab1(CCObject*) { m_currentTab = 0; refreshList(); }
    void onTab2(CCObject*) { m_currentTab = 1; refreshList(); }
    void onTab3(CCObject*) { m_currentTab = 2; refreshList(); }
    void onTab4(CCObject*) { m_currentTab = 3; refreshList(); }

    void onAddLevel(CCObject*) {
        SubmitLevelPopup::create([this](LevelEntry newEntry) {
            g_pendingLevels.push_back(newEntry);
            if (m_reviewLabel) m_reviewLabel->setVisible(true);
            saveDatabaseToGitHub();
            if (isModerator()) {
                onOpenModReview(nullptr);
            }
        })->show();
    }

    void onOpenModReview(CCObject*) {
        if (g_pendingLevels.empty()) {
            FLAlertLayer::create("Find StartPos", TXT("No hay niveles pendientes por revisar.", "No pending levels to review."), "OK")->show();
            return;
        }
        auto pending = g_pendingLevels.front();
        ModReviewPopup::create(pending, [this](bool accepted) {
            if (!g_pendingLevels.empty()) {
                auto item = g_pendingLevels.front();
                g_pendingLevels.erase(g_pendingLevels.begin());
                if (accepted) {
                    g_communityLevels.push_back(item);
                }
                if (m_reviewLabel) {
                    m_reviewLabel->setVisible(!g_pendingLevels.empty());
                }
                saveDatabaseToGitHub();
                refreshList();
            }
        })->show();
    }

public:
    static FindStartPosPopup* create() {
        auto ret = new FindStartPosPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto spr = CircleButtonSprite::createWithSpriteFrameName(
            "edit_eStartPosBtn_001.png",
            1.f,
            CircleBaseColor::Green,
            CircleBaseSize::MediumAlt
        );

        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(MyMenuLayer::onOpenFindStartPos)
        );
        btn->setID("find-startpos-btn"_spr);

        if (auto bottomMenu = this->getChildByID("bottom-menu")) {
            bottomMenu->addChild(btn);
            bottomMenu->updateLayout();
        } else {
            auto menu = CCMenu::create();
            menu->setPosition({284.f, 45.f});
            menu->addChild(btn);
            this->addChild(menu);
        }

        return true;
    }

    void onOpenFindStartPos(CCObject*) {
        FindStartPosPopup::create()->show();
    }
};
