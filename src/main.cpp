#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Scrollbar.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <matjson.hpp>
#include <algorithm>
#include <cctype>
#include <vector>
#include <string>

using namespace geode::prelude;

#ifndef LANG_ES
#define LANG_ES 1
#endif

static std::string tr(const std::string& es, const std::string& en) {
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

static const std::string GITHUB_TOKEN = "PEGA_TU_TOKEN_AQUI";
static const std::string GITHUB_API_URL = "https://github.com";
static const std::string GITHUB_RAW_URL = "https://githubusercontent.com";

extern const std::vector<LevelEntry> g_robtopLevels = {
    {89238359, "Stereo Madness StartPos", "RobTop", 0, true},
    {101150901, "Back On Track StartPos", "RobTop", 0, true},
    {89566341, "Polargeist StartPos", "RobTop", 0, true},
    {90123456, "Dry Out StartPos", "RobTop", 0, true},
    {90456789, "Base After Base StartPos", "RobTop", 0, true},
    {90789123, "Cant Let Go StartPos", "RobTop", 0, true},
    {91123456, "Jumper StartPos", "RobTop", 0, true},
    {91456789, "Time Machine StartPos", "RobTop", 0, true},
    {91789123, "Cycles StartPos", "RobTop", 0, true},
    {92123456, "xStep StartPos", "RobTop", 0, true},
    {92456789, "Clutterfunk StartPos", "RobTop", 0, true},
    {92789123, "Theory of Everything StartPos", "RobTop", 0, true},
    {93123456, "Electroman Adventures StartPos", "RobTop", 0, true},
    {103065622, "Clubstep StartPos", "RobTop", 0, true},
    {93456789, "Electrodynamix StartPos", "RobTop", 0, true},
    {93789123, "Hexagon Force StartPos", "RobTop", 0, true},
    {94123456, "Blast Processing StartPos", "RobTop", 0, true},
    {103065688, "Theory of Everything 2 StartPos", "RobTop", 0, true},
    {94456789, "Geometrical Dominator StartPos", "RobTop", 0, true},
    {103065715, "Deadlocked StartPos", "RobTop", 0, true},
    {94789123, "Fingerdash StartPos", "RobTop", 0, true},
    {98234561, "Dash StartPos", "RobTop", 0, true}
};

extern const std::vector<LevelEntry> g_demonlistLevels = {
    {112233445, "Tidal Wave StartPos", "OniLink", 0, true},
    {108877665, "Acheron StartPos", "ryamu", 0, true},
    {107766554, "Avernus StartPos", "PockeWindfish", 0, true},
    {106655443, "Silent Clubstep StartPos", "TheRealSailent", 0, true},
    {105544332, "Slaughterhouse StartPos", "icedcave", 0, true},
    {104433221, "Kyouki StartPos", "出前", 0, true},
    {103322110, "Abyss of Darkness StartPos", "Exen", 0, true},
    {102211009, "Sakupen Circles StartPos", "Nick24", 0, true},
    {101100998, "Firework StartPos", "Trick", 0, true},
    {100099887, "Tartarus StartPos", "Dolphy", 0, true}
};

std::vector<LevelEntry> g_approvedLevels;
static std::vector<LevelEntry> g_pendingLevels;
static std::string g_dbSha = "";

static std::string toLowerStr(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

static std::string getCurrentPlayerName() {
    if (auto* am = GJAccountManager::sharedState()) {
        std::string name = am->m_username;
        if (!name.empty()) return name;
    }
    if (auto* gm = GameManager::sharedState()) {
        std::string name = gm->m_playerName;
        if (!name.empty()) return name;
    }
    return "Player";
}

static bool isModerator() {
    std::string user = toLowerStr(getCurrentPlayerName());
    return user == "gael7soy" || user == "ian5soy";
}

static std::string base64Encode(const std::string& in) {
    static const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    int val = 0, valb = -6;
    for (unsigned char c : in) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            out.push_back(chars[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) out.push_back(chars[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');
    return out;
}

static std::string base64Decode(const std::string& in) {
    static const std::string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::vector<int> T(256, -1);
    for (int i = 0; i < 64; i++) T[chars[i]] = i;
    std::string out;
    int val = 0, valb = -8;
    for (unsigned char c : in) {
        if (c == '\n' || c == '\r' || c == ' ') continue;
        if (T[c] == -1) break;
        val = (val << 6) + T[c];
        valb += 6;
        if (valb >= 0) {
            out.push_back(char((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    return out;
}
static void parseDatabaseJson(const std::string& jsonStr) {
    auto parsed = matjson::parse(jsonStr);
    if (!parsed.isOk()) return;
    auto root = parsed.unwrap();

    g_approvedLevels.clear();
    if (root.contains("approved") && root["approved"].isArray()) {
        for (const auto& item : root["approved"].asArray().unwrap()) {
            LevelEntry e;
            e.id = static_cast<int>(item["id"].asInt().unwrapOr(0));
            e.name = item["name"].asString().unwrapOr("");
            e.author = item["author"].asString().unwrapOr("Unknown");
            e.views = static_cast<int>(item["views"].asInt().unwrapOr(0));
            e.isRobTop = false;
            if (e.id > 0 && !e.name.empty()) {
                g_approvedLevels.push_back(e);
            }
        }
    }

    g_pendingLevels.clear();
    if (root.contains("pending") && root["pending"].isArray()) {
        for (const auto& item : root["pending"].asArray().unwrap()) {
            LevelEntry e;
            e.id = static_cast<int>(item["id"].asInt().unwrapOr(0));
            e.name = item["name"].asString().unwrapOr("");
            e.author = item["author"].asString().unwrapOr("Unknown");
            e.views = static_cast<int>(item["views"].asInt().unwrapOr(0));
            e.isRobTop = false;
            if (e.id > 0 && !e.name.empty()) {
                g_pendingLevels.push_back(e);
            }
        }
    }
}

static std::string serializeDatabaseJson() {
    matjson::Value root = matjson::Value::object();

    std::vector<matjson::Value> approvedArr;
    for (const auto& e : g_approvedLevels) {
        matjson::Value obj = matjson::Value::object();
        obj["id"] = e.id;
        obj["name"] = e.name;
        obj["author"] = e.author;
        obj["views"] = e.views;
        approvedArr.push_back(obj);
    }

    std::vector<matjson::Value> pendingArr;
    for (const auto& e : g_pendingLevels) {
        matjson::Value obj = matjson::Value::object();
        obj["id"] = e.id;
        obj["name"] = e.name;
        obj["author"] = e.author;
        obj["views"] = e.views;
        pendingArr.push_back(obj);
    }

    root["approved"] = approvedArr;
    root["pending"] = pendingArr;
    return root.dump();
}

static void fetchDatabaseFromGitHub(std::function<void()> onDone = nullptr) {
    auto req = web::WebRequest();
    req.userAgent("FindStartPos-GeodeMod");
    if (!GITHUB_TOKEN.empty() && GITHUB_TOKEN != "PEGA_TU_TOKEN_AQUI") {
        req.header("Authorization", "Bearer " + GITHUB_TOKEN);
    }

    async::spawn(req.get(GITHUB_API_URL), [onDone](web::WebResponse res) {
        if (res.ok()) {
            auto jsonStr = res.string().unwrapOr("");
            auto parsed = matjson::parse(jsonStr);
            if (parsed.isOk()) {
                auto root = parsed.unwrap();
                g_dbSha = root["sha"].asString().unwrapOr("");
                std::string contentB64 = root["content"].asString().unwrapOr("");
                if (!contentB64.empty()) {
                    parseDatabaseJson(base64Decode(contentB64));
                    if (onDone) onDone();
                    return;
                }
            }
        }

        auto rawReq = web::WebRequest();
        rawReq.userAgent("FindStartPos-GeodeMod");
        async::spawn(rawReq.get(GITHUB_RAW_URL), [onDone](web::WebResponse rawRes) {
            if (rawRes.ok()) {
                parseDatabaseJson(rawRes.string().unwrapOr(""));
                if (onDone) onDone();
            }
        });
    });
}

static void saveDatabaseToGitHub(std::function<void(bool)> onDone = nullptr) {
    if (GITHUB_TOKEN.empty() || GITHUB_TOKEN == "PEGA_TU_TOKEN_AQUI") {
        if (onDone) onDone(false);
        return;
    }

    auto doPut = [onDone](const std::string& sha) {
        matjson::Value body = matjson::Value::object();
        body["message"] = "Update levels.json from Find StartPos";
        body["content"] = base64Encode(serializeDatabaseJson());
        if (!sha.empty()) {
            body["sha"] = sha;
        }

        auto putReq = web::WebRequest();
        putReq.userAgent("FindStartPos-GeodeMod");
        putReq.header("Authorization", "Bearer " + GITHUB_TOKEN);
        putReq.header("Accept", "application/vnd.github+json");
        putReq.bodyString(body.dump());

        async::spawn(putReq.put(GITHUB_API_URL), [onDone](web::WebResponse putRes) {
            if (putRes.ok()) {
                auto parsed = matjson::parse(putRes.string().unwrapOr(""));
                if (parsed.isOk()) {
                    auto root = parsed.unwrap();
                    if (root.contains("content") && root["content"].contains("sha")) {
                        g_dbSha = root["content"]["sha"].asString().unwrapOr(g_dbSha);
                    }
                }
                if (onDone) onDone(true);
            } else {
                if (onDone) onDone(false);
            }
        });
    };

    if (!g_dbSha.empty()) {
        doPut(g_dbSha);
        return;
    }

    auto getReq = web::WebRequest();
    getReq.userAgent("FindStartPos-GeodeMod");
    getReq.header("Authorization", "Bearer " + GITHUB_TOKEN);
    async::spawn(getReq.get(GITHUB_API_URL), [doPut, onDone](web::WebResponse getRes) {
        if (getRes.ok()) {
            auto parsed = matjson::parse(getRes.string().unwrapOr(""));
            if (parsed.isOk()) {
                g_dbSha = parsed.unwrap()["sha"].asString().unwrapOr("");
                doPut(g_dbSha);
                return;
            }
        }
        if (onDone) onDone(false);
    });
}

static void openLevelInGD(const LevelEntry& entry) {
    if (!entry.isRobTop) {
        for (auto& item : g_approvedLevels) {
            if (item.id == entry.id) {
                item.views += 1;
                saveDatabaseToGitHub();
                break;
            }
        }
    }

    auto searchObj = GJSearchObject::create(SearchType::Search, std::to_string(entry.id));
    auto browserLayer = LevelBrowserLayer::create(searchObj);
    auto scene = CCScene::create();
    scene->addChild(browserLayer);
    CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.3f, scene));
}
class SubmitLevelPopup : public Popup {
protected:
    TextInput* m_nameInput = nullptr;
    TextInput* m_idInput = nullptr;

    bool init(float width, float height) {
        if (!Popup::init(width, height)) return false;

        this->setTitle(tr("Subir Nivel StartPos", "Submit StartPos Level"));
        auto winSize = m_mainLayer->getContentSize();

        auto nameLbl = CCLabelBMFont::create(tr("Nombre del Nivel:", "Level Name:").c_str(), "goldFont.fnt");
        nameLbl->setScale(0.55f);
        nameLbl->setPosition({winSize.width / 2.f, winSize.height - 55.f});
        m_mainLayer->addChild(nameLbl);

        m_nameInput = TextInput::create(260.f, tr("Ej. Bloodbath StartPos", "e.g. Bloodbath StartPos").c_str(), "bigFont.fnt");
        m_nameInput->setPosition({winSize.width / 2.f, winSize.height - 82.f});
        m_nameInput->setMaxCharCount(40);
        m_mainLayer->addChild(m_nameInput);

        auto idLbl = CCLabelBMFont::create(tr("ID del Nivel:", "Level ID:").c_str(), "goldFont.fnt");
        idLbl->setScale(0.55f);
        idLbl->setPosition({winSize.width / 2.f, winSize.height - 118.f});
        m_mainLayer->addChild(idLbl);

        m_idInput = TextInput::create(260.f, tr("Ej. 10565740", "e.g. 10565740").c_str(), "bigFont.fnt");
        m_idInput->setPosition({winSize.width / 2.f, winSize.height - 145.f});
        m_idInput->setCommonFilter(CommonFilter::Uint);
        m_idInput->setMaxCharCount(12);
        m_mainLayer->addChild(m_idInput);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        auto sendSpr = ButtonSprite::create(tr("Enviar", "Submit").c_str(), "goldFont.fnt", "GJ_button_01.png", 0.8f);
        auto sendBtn = CCMenuItemSpriteExtra::create(sendSpr, this, menu_selector(SubmitLevelPopup::onSubmit));
        sendBtn->setPosition({winSize.width / 2.f, 34.f});
        menu->addChild(sendBtn);

        return true;
    }

    void onSubmit(CCObject*) {
        std::string name = m_nameInput->getString();
        std::string idStr = m_idInput->getString();

        if (name.empty() || idStr.empty()) {
            FLAlertLayer::create(
                "Error",
                tr("Por favor escribe el nombre y el ID del nivel.", "Please enter both the level name and ID."),
                "OK"
            )->show();
            return;
        }

        int id = std::atoi(idStr.c_str());
        if (id <= 0) {
            FLAlertLayer::create("Error", tr("El ID del nivel no es valido.", "Invalid level ID."), "OK")->show();
            return;
        }

        LevelEntry newEntry;
        newEntry.id = id;
        newEntry.name = name;
        newEntry.author = getCurrentPlayerName();
        newEntry.views = 0;
        newEntry.isRobTop = false;

        g_pendingLevels.push_back(newEntry);
        saveDatabaseToGitHub([this](bool ok) {
            if (ok) {
                FLAlertLayer::create(
                    tr("Enviado", "Submitted").c_str(),
                    tr("Tu nivel fue enviado a revision. Un moderador lo revisara pronto.", "Your level was sent for review. A moderator will check it soon."),
                    "OK"
                )->show();
                this->onClose(nullptr);
            } else {
                FLAlertLayer::create(
                    "Error",
                    tr("No se pudo guardar en GitHub. Verifica la conexion o el token.", "Could not save to GitHub. Check connection or token."),
                    "OK"
                )->show();
            }
        });
    }

public:
    static SubmitLevelPopup* create() {
        auto ret = new SubmitLevelPopup();
        if (ret && ret->init(340.f, 225.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class ReviewLevelsPopup : public Popup {
protected:
    ScrollLayer* m_scroll = nullptr;
    std::function<void()> m_onUpdated;

    bool init(float width, float height) {
        if (!Popup::init(width, height)) return false;

        this->setTitle(tr("Niveles Pendientes", "Pending Levels"));
        auto winSize = m_mainLayer->getContentSize();

        auto bg = CCScale9Sprite::create("square02b_001.png");
        bg->setColor({20, 10, 40});
        bg->setOpacity(190);
        bg->setContentSize({350.f, 175.f});
        bg->setPosition({winSize.width / 2.f, winSize.height / 2.f - 10.f});
        m_mainLayer->addChild(bg);

        m_scroll = ScrollLayer::create({344.f, 169.f});
        m_scroll->ignoreAnchorPointForPosition(false);
        m_scroll->setAnchorPoint({0.5f, 0.5f});
        m_scroll->setPosition(bg->getPosition());
        m_mainLayer->addChild(m_scroll, 5);

        refreshPending();
        return true;
    }

    void refreshPending() {
        m_scroll->m_contentLayer->removeAllChildrenWithCleanup(true);

        int total = static_cast<int>(g_pendingLevels.size());
        if (total == 0) {
            m_scroll->m_contentLayer->setContentSize({344.f, 169.f});
            auto emptyLbl = CCLabelBMFont::create(tr("No hay niveles pendientes", "No pending levels").c_str(), "bigFont.fnt");
            emptyLbl->setScale(0.45f);
            emptyLbl->setPosition({172.f, 84.5f});
            m_scroll->m_contentLayer->addChild(emptyLbl);
            m_scroll->moveToTop();
            return;
        }

        float rowHeight = 38.f;
        float totalHeight = std::max(169.f, total * rowHeight + 8.f);
        m_scroll->m_contentLayer->setContentSize({344.f, totalHeight});

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setContentSize({344.f, totalHeight});
        m_scroll->m_contentLayer->addChild(menu, 5);

        for (int i = 0; i < total; i++) {
            float y = totalHeight - 23.f - i * rowHeight;
            const auto& entry = g_pendingLevels[i];

            auto rowBg = CCScale9Sprite::create("square02b_001.png");
            rowBg->setColor({45, 20, 85});
            rowBg->setOpacity(220);
            rowBg->setContentSize({336.f, 33.f});
            rowBg->setPosition({172.f, y});
            m_scroll->m_contentLayer->addChild(rowBg);

            auto titleLbl = CCLabelBMFont::create(fmt::format("{} (ID: {})", entry.name, entry.id).c_str(), "bigFont.fnt");
            titleLbl->limitLabelWidth(185.f, 0.36f, 0.2f);
            titleLbl->setAnchorPoint({0.f, 0.5f});
            titleLbl->setPosition({12.f, y + 6.f});
            m_scroll->m_contentLayer->addChild(titleLbl);

            auto authorLbl = CCLabelBMFont::create(fmt::format("By: {}", entry.author).c_str(), "goldFont.fnt");
            authorLbl->setScale(0.35f);
            authorLbl->setAnchorPoint({0.f, 0.5f});
            authorLbl->setPosition({12.f, y - 7.f});
            m_scroll->m_contentLayer->addChild(authorLbl);

            auto playSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
            playSpr->setScale(0.32f);
            auto playBtn = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(ReviewLevelsPopup::onTestLevel));
            playBtn->setTag(i);
            playBtn->setPosition({234.f, y});
            menu->addChild(playBtn);

            auto okSpr = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
            okSpr->setScale(0.65f);
            auto okBtn = CCMenuItemSpriteExtra::create(okSpr, this, menu_selector(ReviewLevelsPopup::onApprove));
            okBtn->setTag(i);
            okBtn->setPosition({277.f, y});
            menu->addChild(okBtn);

            auto noSpr = CCSprite::createWithSpriteFrameName("GJ_deleteIcon_001.png");
            noSpr->setScale(0.65f);
            auto noBtn = CCMenuItemSpriteExtra::create(noSpr, this, menu_selector(ReviewLevelsPopup::onReject));
            noBtn->setTag(i);
            noBtn->setPosition({317.f, y});
            menu->addChild(noBtn);
        }

        m_scroll->moveToTop();
    }

    void onTestLevel(CCObject* sender) {
        int idx = sender->getTag();
        if (idx >= 0 && idx < static_cast<int>(g_pendingLevels.size())) {
            openLevelInGD(g_pendingLevels[idx]);
        }
    }

    void onApprove(CCObject* sender) {
        int idx = sender->getTag();
        if (idx >= 0 && idx < static_cast<int>(g_pendingLevels.size())) {
            g_approvedLevels.push_back(g_pendingLevels[idx]);
            g_pendingLevels.erase(g_pendingLevels.begin() + idx);
            saveDatabaseToGitHub();
            refreshPending();
            if (m_onUpdated) m_onUpdated();
        }
    }

    void onReject(CCObject* sender) {
        int idx = sender->getTag();
        if (idx >= 0 && idx < static_cast<int>(g_pendingLevels.size())) {
            g_pendingLevels.erase(g_pendingLevels.begin() + idx);
            saveDatabaseToGitHub();
            refreshPending();
            if (m_onUpdated) m_onUpdated();
        }
    }

public:
    static ReviewLevelsPopup* create(std::function<void()> onUpdated) {
        auto ret = new ReviewLevelsPopup();
        ret->m_onUpdated = onUpdated;
        if (ret && ret->init(390.f, 245.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};
class FindStartPosPopup : public Popup {
protected:
    int m_currentCategory = 0;
    CCLabelBMFont* m_categoryLabel = nullptr;
    CCLabelBMFont* m_countLabel = nullptr;
    ScrollLayer* m_scroll = nullptr;
    std::vector<LevelEntry> m_displayedItems;

    bool init(float width, float height) {
        if (!Popup::init(width, height)) return false;

        this->setTitle("Find StartPos");
        auto winSize = m_mainLayer->getContentSize();

        auto uiMenu = CCMenu::create();
        uiMenu->setPosition({0.f, 0.f});
        uiMenu->setContentSize(winSize);
        m_mainLayer->addChild(uiMenu, 25);

        auto plusSpr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        plusSpr->setScale(0.72f);
        auto plusBtn = CCMenuItemSpriteExtra::create(plusSpr, this, menu_selector(FindStartPosPopup::onOpenSubmit));
        plusBtn->setPosition({winSize.width - 28.f, winSize.height - 26.f});
        uiMenu->addChild(plusBtn);

        float catY = winSize.height - 48.f;
        m_categoryLabel = CCLabelBMFont::create("Geometry Dash", "goldFont.fnt");
        m_categoryLabel->setScale(0.70f);
        m_categoryLabel->setPosition({winSize.width / 2.f, catY});
        m_mainLayer->addChild(m_categoryLabel, 5);

        auto leftCatSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        leftCatSpr->setScale(0.65f);
        auto leftCatBtn = CCMenuItemSpriteExtra::create(leftCatSpr, this, menu_selector(FindStartPosPopup::onPrevCategory));
        leftCatBtn->setPosition({winSize.width / 2.f - 115.f, catY});
        uiMenu->addChild(leftCatBtn);

        auto rightCatSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        rightCatSpr->setFlipX(true);
        rightCatSpr->setScale(0.65f);
        auto rightCatBtn = CCMenuItemSpriteExtra::create(rightCatSpr, this, menu_selector(FindStartPosPopup::onNextCategory));
        rightCatBtn->setPosition({winSize.width / 2.f + 115.f, catY});
        uiMenu->addChild(rightCatBtn);

        auto boxBg = CCScale9Sprite::create("square02b_001.png");
        boxBg->setColor({32, 10, 62});
        boxBg->setOpacity(215);
        boxBg->setContentSize({380.f, 172.f});
        boxBg->setPosition({winSize.width / 2.f - 5.f, winSize.height / 2.f - 8.f});
        m_mainLayer->addChild(boxBg, 1);

        m_scroll = ScrollLayer::create({374.f, 166.f});
        m_scroll->ignoreAnchorPointForPosition(false);
        m_scroll->setAnchorPoint({0.5f, 0.5f});
        m_scroll->setPosition(boxBg->getPosition());
        m_mainLayer->addChild(m_scroll, 5);

        auto scrollbar = Scrollbar::create(m_scroll);
        scrollbar->setPosition({winSize.width / 2.f + 195.f, winSize.height / 2.f - 8.f});
        m_mainLayer->addChild(scrollbar, 10);

        m_countLabel = CCLabelBMFont::create("0 niveles", "goldFont.fnt");
        m_countLabel->setScale(0.45f);
        m_countLabel->setPosition({winSize.width / 2.f, 20.f});
        m_mainLayer->addChild(m_countLabel, 5);

        if (isModerator()) {
            auto revSpr = ButtonSprite::create(tr("Revisar", "Review").c_str(), "goldFont.fnt", "GJ_button_06.png", 0.52f);
            auto revBtn = CCMenuItemSpriteExtra::create(revSpr, this, menu_selector(FindStartPosPopup::onOpenReview));
            revBtn->setPosition({55.f, 22.f});
            uiMenu->addChild(revBtn);
        }

        refreshList();
        fetchDatabaseFromGitHub([this]() {
            if (this->getParent()) {
                this->refreshList();
            }
        });

        return true;
    }

    std::vector<LevelEntry> getCurrentItems() {
        std::vector<LevelEntry> items;
        if (m_currentCategory == 0) {
            items = g_robtopLevels;
        } else if (m_currentCategory == 1) {
            items = g_demonlistLevels;
        } else if (m_currentCategory == 2) {
            items = g_approvedLevels;
            std::sort(items.begin(), items.end(), [](const LevelEntry& a, const LevelEntry& b) {
                return a.views > b.views;
            });
        } else {
            items = g_approvedLevels;
            std::reverse(items.begin(), items.end());
        }
        return items;
    }

    void refreshList() {
        if (!m_scroll) return;
        m_scroll->m_contentLayer->removeAllChildrenWithCleanup(true);

        if (m_currentCategory == 0) {
            m_categoryLabel->setString("Geometry Dash");
        } else if (m_currentCategory == 1) {
            m_categoryLabel->setString("Demonlist");
        } else if (m_currentCategory == 2) {
            m_categoryLabel->setString(tr("Mas Populares", "Most Popular").c_str());
        } else {
            m_categoryLabel->setString(tr("Recientes", "Recent").c_str());
        }

        m_displayedItems = getCurrentItems();
        int total = static_cast<int>(m_displayedItems.size());
        m_countLabel->setString(fmt::format("{} {}", total, tr("niveles", "levels")).c_str());

        if (total == 0) {
            m_scroll->m_contentLayer->setContentSize({374.f, 166.f});
            auto emptyLbl = CCLabelBMFont::create(tr("No hay niveles aqui todavia", "No levels here yet").c_str(), "bigFont.fnt");
            emptyLbl->setScale(0.46f);
            emptyLbl->setPosition({187.f, 83.f});
            m_scroll->m_contentLayer->addChild(emptyLbl);
            m_scroll->moveToTop();
            return;
        }

        float rowHeight = 35.f;
        float totalHeight = std::max(166.f, total * rowHeight + 6.f);
        m_scroll->m_contentLayer->setContentSize({374.f, totalHeight});

        auto rowMenu = CCMenu::create();
        rowMenu->setPosition({0.f, 0.f});
        rowMenu->setContentSize({374.f, totalHeight});
        m_scroll->m_contentLayer->addChild(rowMenu, 5);

        std::string currentUserLower = toLowerStr(getCurrentPlayerName());

        for (int i = 0; i < total; i++) {
            float y = totalHeight - 20.f - i * rowHeight;
            const auto& entry = m_displayedItems[i];

            auto rowBg = CCScale9Sprite::create("square02b_001.png");
            rowBg->setColor({52, 20, 95});
            rowBg->setOpacity(210);
            rowBg->setContentSize({366.f, 30.f});
            rowBg->setPosition({187.f, y});
            m_scroll->m_contentLayer->addChild(rowBg);

            auto nameLbl = CCLabelBMFont::create(entry.name.c_str(), "bigFont.fnt");
            nameLbl->limitLabelWidth(215.f, 0.42f, 0.22f);
            nameLbl->setAnchorPoint({0.f, 0.5f});
            nameLbl->setPosition({14.f, entry.isRobTop ? y : y + 4.f});
            m_scroll->m_contentLayer->addChild(nameLbl);

            if (!entry.isRobTop) {
                auto subLbl = CCLabelBMFont::create(
                    fmt::format("By {} | {} views", entry.author, entry.views).c_str(),
                    "goldFont.fnt"
                );
                subLbl->setScale(0.32f);
                subLbl->setAnchorPoint({0.f, 0.5f});
                subLbl->setPosition({14.f, y - 7.f});
                m_scroll->m_contentLayer->addChild(subLbl);
            }

            auto viewSpr = ButtonSprite::create("View", "goldFont.fnt", "GJ_button_01.png", 0.58f);
            auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(FindStartPosPopup::onViewLevel));
            viewBtn->setTag(i);
            viewBtn->setPosition({336.f, y});
            rowMenu->addChild(viewBtn);

            if (!entry.isRobTop && (toLowerStr(entry.author) == currentUserLower || isModerator())) {
                auto delSpr = CCSprite::createWithSpriteFrameName("GJ_deleteIcon_001.png");
                delSpr->setScale(0.55f);
                auto delBtn = CCMenuItemSpriteExtra::create(delSpr, this, menu_selector(FindStartPosPopup::onDeleteOwnLevel));
                delBtn->setTag(entry.id);
                delBtn->setPosition({296.f, y});
                rowMenu->addChild(delBtn);
            }
        }

        m_scroll->moveToTop();
    }

    void onPrevCategory(CCObject*) {
        m_currentCategory = (m_currentCategory + 3) % 4;
        refreshList();
    }

    void onNextCategory(CCObject*) {
        m_currentCategory = (m_currentCategory + 1) % 4;
        refreshList();
    }

    void onViewLevel(CCObject* sender) {
        int idx = sender->getTag();
        if (idx >= 0 && idx < static_cast<int>(m_displayedItems.size())) {
            LevelEntry entry = m_displayedItems[idx];
            geode::createQuickPopup(
                entry.name.c_str(),
                tr("Quieres abrir este nivel StartPos en Geometry Dash?", "Do you want to open this StartPos level in Geometry Dash?"),
                tr("Cancelar", "Cancel").c_str(),
                tr("Abrir", "Open").c_str(),
                [entry](auto*, bool btn2) {
                    if (btn2) {
                        openLevelInGD(entry);
                    }
                }
            );
        }
    }

    void onDeleteOwnLevel(CCObject* sender) {
        int id = sender->getTag();
        geode::createQuickPopup(
            tr("Eliminar Nivel", "Delete Level").c_str(),
            tr("Seguro que quieres eliminar tu nivel de la lista?", "Are you sure you want to delete your level from the list?"),
            tr("Cancelar", "Cancel").c_str(),
            tr("Eliminar", "Delete").c_str(),
            [this, id](auto*, bool btn2) {
                if (btn2) {
                    g_approvedLevels.erase(
                        std::remove_if(g_approvedLevels.begin(), g_approvedLevels.end(), [id](const LevelEntry& e) {
                            return e.id == id;
                        }),
                        g_approvedLevels.end()
                    );
                    saveDatabaseToGitHub([](bool ok) {
                        if (ok) {
                            Notification::create(tr("Nivel eliminado", "Level deleted"), NotificationIcon::Success)->show();
                        }
                    });
                    this->refreshList();
                }
            }
        );
    }

    void onOpenSubmit(CCObject*) {
        SubmitLevelPopup::create()->show();
    }

    void onOpenReview(CCObject*) {
        ReviewLevelsPopup::create([this]() {
            this->refreshList();
        })->show();
    }

public:
    static FindStartPosPopup* create() {
        auto ret = new FindStartPosPopup();
        if (ret && ret->init(455.f, 270.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

void openFindStartPosMainPopup() {
    FindStartPosPopup::create()->show();
}

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto spr = CircleButtonSprite::createWithSpriteFrameName(
            "edit_eStartPosBtn_001.png",
            1.f,
            CircleBaseColor::Green,
            CircleBaseSize::Small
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
