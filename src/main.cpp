code = """#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/GeodeUI.hpp>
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

static const std::vector<LevelEntry> g_robtopLevels = {
    { 89238359,  "Stereo Madness StartPos", "Inrusane", 0, true },
    { 108450901, "Back On Track StartPos", "BobertPlays", 0, true },
    { 130867122, "Polargeist StartPos", "Ayden123kin", 0, true },
    { 104527825, "Dry Out StartPos", "DarthMauve", 0, true },
    { 94664459,  "Base After Base StartPos", "Bluwyn", 0, true },
    { 82675224,  "Cant Let Go StartPos", "Chee2y", 0, true },
    { 118616114, "Jumper StartPos", "1BigJ", 0, true },
    { 117791095, "Time Machine StartPos", "Ncozeli", 0, true },
    { 105376710, "Cycles StartPos", "Neoflyx", 0, true },
    { 112797670, "xStep StartPos", "ninjaskull5050", 0, true },
    { 95715150,  "Clutterfunk StartPos", "Omaclintock", 0, true },
    { 129026792, "Theory of Everything StartPos", "Petek1702", 0, true },
    { 117947819, "Electroman Adventures StartPos", "nameoff5002", 0, true },
    { 94633050,  "Clubstep StartPos", "Skyfish924", 0, true },
    { 96279876,  "Electrodynamix StartPos", "Misteee", 0, true },
    { 92270584,  "Hexagon Force StartPos", "snail1132", 0, true },
    { 122980179, "Blast Processing StartPos", "Asianmoon", 0, true },
    { 111952995, "TOE 2 StartPos", "popoikterrr", 0, true },
    { 94547807,  "Geometrical Dominator StartPos", "Reuploaded", 0, true },
    { 107151083, "Deadlocked StartPos", "oboco", 0, true },
    { 81987907,  "Fingerdash StartPos", "VladAntonov", 0, true },
    { 113861546, "Dash StartPos", "quan1614", 0, true },
    { 123934593, "Press Start StartPos", "JoshRblxReview", 0, true },
    { 154312143, "Nock Em StartPos", "Gael7Soy", 0, true },
    { 123934032, "Power Trip StartPos", "JoshRblxReview", 0, true }
};

static const std::vector<LevelEntry> g_demonlistLevels = {
    { 109846614, "#1 Grief StartPos", "qqqre", 0, true },
    { 148677686, "#2 Artemis 13 StartPos", "TheRealWasgini", 0, true },
    { 140708270, "#3 Society StartPos", "DavidGuada", 0, true },
    { 119589958, "#4 Thinking Space II StartPos", "Dreamflowerr", 0, true },
    { 120037269, "#5 Amethyst StartPos", "GustamboFN30hz", 0, true },
    { 126326481, "#6 Flamewall StartPos", "FishUnboxing", 0, true },
    { 110866635, "#7 Tidal Wave StartPos", "Kismoc", 0, true },
    { 143781107, "#8 Green Bullet StartPos", "Zialex", 0, true },
    { 129526440, "#9 Orbit StartPos", "TTHelios", 0, true },
    { 145196525, "#10 Antarctic Lights StartPos", "ZkayGD", 0, true }
};

static std::vector<LevelEntry> g_approvedLevels;
static std::vector<LevelEntry> g_pendingLevels;
static std::string g_dbSha = "";

static const std::string GITHUB_API_URL = std::string("https://") + "api." + "github.com/repos/gael2ian2-blip/Find-StartPos/contents/database.json";
static const std::string GITHUB_RAW_URL = std::string("https://") + "raw." + "githubusercontent.com/gael2ian2-blip/Find-StartPos/main/database.json";
static const std::string GITHUB_TOKEN = "PEGA_TU_TOKEN_AQUI";

static std::string toLowerStr(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

static std::string getCurrentPlayerName() {
    if (auto am = GJAccountManager::sharedState()) {
        std::string user = am->m_username;
        if (!user.empty()) return user;
    }
    if (auto gm = GameManager::sharedState()) {
        std::string name = gm->m_playerName;
        if (!name.empty()) return name;
    }
    return "Player";
}

static bool isModerator() {
    std::string lower = toLowerStr(getCurrentPlayerName());
    return (lower == "gael7soy" || lower == "ian5soy");
}

static std::string base64Encode(const std::string& in) {
    static const char* b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    int val = 0, valb = -6;
    for (unsigned char c : in) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            out.push_back(b64[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) out.push_back(b64[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');
    return out;
}

static std::string base64Decode(const std::string& in) {
    static const std::string b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::vector<int> T(256, -1);
    for (int i = 0; i < 64; i++) T[b64[i]] = i;
    std::string out;
    int val = 0, valb = -8;
    for (unsigned char c : in) {
        if (T[c] == -1) continue;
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
        for (auto& item : root["approved"].asArray().unwrap()) {
            LevelEntry e;
            e.id = item["id"].asInt().unwrapOr(0);
            e.name = item["name"].asString().unwrapOr("StartPos Level");
            e.author = item["author"].asString().unwrapOr("Player");
            e.views = item["views"].asInt().unwrapOr(0);
            e.isRobTop = false;
            if (e.id > 0) g_approvedLevels.push_back(e);
        }
    }

    g_pendingLevels.clear();
    if (root.contains("pending") && root["pending"].isArray()) {
        for (auto& item : root["pending"].asArray().unwrap()) {
            LevelEntry e;
            e.id = item["id"].asInt().unwrapOr(0);
            e.name = item["name"].asString().unwrapOr("StartPos Level");
            e.author = item["author"].asString().unwrapOr("Player");
            e.views = item["views"].asInt().unwrapOr(0);
            e.isRobTop = false;
            if (e.id > 0) g_pendingLevels.push_back(e);
        }
    }
}

static std::string serializeDatabaseJson() {
    matjson::Value root = matjson::Value::object();
    matjson::Value appArr = matjson::Value::array();
    for (const auto& e : g_approvedLevels) {
        matjson::Value obj = matjson::Value::object();
        obj["id"] = e.id;
        obj["name"] = e.name;
        obj["author"] = e.author;
        obj["views"] = e.views;
        appArr.push(obj);
    }
    matjson::Value pendArr = matjson::Value::array();
    for (const auto& e : g_pendingLevels) {
        matjson::Value obj = matjson::Value::object();
        obj["id"] = e.id;
        obj["name"] = e.name;
        obj["author"] = e.author;
        obj["views"] = e.views;
        pendArr.push(obj);
    }
    root["approved"] = appArr;
    root["pending"] = pendArr;
    return root.dump(2);
}

static void saveDatabaseToGitHub(std::function<void(bool)> onDone = nullptr) {
    if (GITHUB_TOKEN.empty() || GITHUB_TOKEN == "PEGA_TU_TOKEN_AQUI") {
        if (onDone) onDone(false);
        return;
    }

    auto sendPut = [onDone](const std::string& sha) {
        matjson::Value body = matjson::Value::object();
        body["message"] = "Update Find StartPos database.json";
        body["content"] = base64Encode(serializeDatabaseJson());
        if (!sha.empty()) body["sha"] = sha;

        web::WebRequest req;
        req.header("Authorization", "Bearer " + GITHUB_TOKEN);
        req.header("User-Agent", "FindStartPos-GeodeMod");
        req.header("Accept", "application/vnd.github+json");
        req.bodyString(body.dump());

        async::spawn(req.put(GITHUB_API_URL), [onDone](web::WebResponse res) {
            bool ok = res.ok();
            if (ok) {
                auto j = res.json();
                if (j.isOk() && j.unwrap().contains("content") && j.unwrap()["content"].contains("sha")) {
                    g_dbSha = j.unwrap()["content"]["sha"].asString().unwrapOr(g_dbSha);
                }
            }
            if (onDone) onDone(ok);
        });
    };

    if (!g_dbSha.empty()) {
        sendPut(g_dbSha);
    } else {
        web::WebRequest req;
        req.header("Authorization", "Bearer " + GITHUB_TOKEN);
        req.header("User-Agent", "FindStartPos-GeodeMod");
        req.header("Accept", "application/vnd.github+json");
        async::spawn(req.get(GITHUB_API_URL), [sendPut](web::WebResponse res) {
            std::string sha = "";
            if (res.ok()) {
                auto j = res.json();
                if (j.isOk() && j.unwrap().contains("sha")) {
                    sha = j.unwrap()["sha"].asString().unwrapOr("");
                    g_dbSha = sha;
                }
            }
            sendPut(sha);
        });
    }
}

static void fetchDatabaseFromGitHub(std::function<void()> onLoaded = nullptr) {
    if (!GITHUB_TOKEN.empty() && GITHUB_TOKEN != "PEGA_TU_TOKEN_AQUI") {
        web::WebRequest req;
        req.header("Authorization", "Bearer " + GITHUB_TOKEN);
        req.header("User-Agent", "FindStartPos-GeodeMod");
        req.header("Accept", "application/vnd.github+json");
        async::spawn(req.get(GITHUB_API_URL), [onLoaded](web::WebResponse res) {
            if (res.ok()) {
                auto j = res.json();
                if (j.isOk()) {
                    auto root = j.unwrap();
                    if (root.contains("sha")) g_dbSha = root["sha"].asString().unwrapOr("");
                    if (root.contains("content")) {
                        std::string encoded = root["content"].asString().unwrapOr("");
                        parseDatabaseJson(base64Decode(encoded));
                    }
                }
            }
            if (onLoaded) onLoaded();
        });
    } else {
        web::WebRequest req;
        req.header("User-Agent", "FindStartPos-GeodeMod");
        async::spawn(req.get(GITHUB_RAW_URL), [onLoaded](web::WebResponse res) {
            if (res.ok()) {
                auto str = res.string();
                if (str.isOk()) parseDatabaseJson(str.unwrap());
            }
            if (onLoaded) onLoaded();
        });
    }
}

static void openLevelInGD(const LevelEntry& entry) {
    if (!entry.isRobTop) {
        for (auto& lvl : g_approvedLevels) {
            if (lvl.id == entry.id) {
                lvl.views++;
                break;
            }
        }
        saveDatabaseToGitHub();
    }

    auto searchObj = GJSearchObject::create(SearchType::Search, std::to_string(entry.id));
    auto browserLayer = LevelBrowserLayer::create(searchObj);
    auto scene = CCScene::create();
    scene->addChild(browserLayer);
    CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.3f, scene));
}

class SubmitLevelPopup : public Popup {
protected:
    TextInput* m_idInput = nullptr;
    TextInput* m_nameInput = nullptr;

    bool init(float width, float height) {
        if (!Popup::init(width, height)) return false;

        this->setTitle(tr("Enviar Nivel StartPos", "Submit StartPos Level"));
        auto winSize = m_mainLayer->getContentSize();

        auto idLabel = CCLabelBMFont::create(tr("ID del Nivel:", "Level ID:").c_str(), "goldFont.fnt");
        idLabel->setScale(0.55f);
        idLabel->setPosition({winSize.width / 2.f, winSize.height - 58.f});
        m_mainLayer->addChild(idLabel);

        m_idInput = TextInput::create(210.f, "Ej: 103065622", "bigFont.fnt");
        m_idInput->setFilter("0123456789");
        m_idInput->setMaxCharCount(12);
        m_idInput->setPosition({winSize.width / 2.f, winSize.height - 86.f});
        m_mainLayer->addChild(m_idInput);

        auto nameLabel = CCLabelBMFont::create(tr("Nombre del Nivel:", "Level Name:").c_str(), "goldFont.fnt");
        nameLabel->setScale(0.55f);
        nameLabel->setPosition({winSize.width / 2.f, winSize.height - 122.f});
        m_mainLayer->addChild(nameLabel);

        m_nameInput = TextInput::create(210.f, tr("Ej: Bloodbath StartPos", "Ex: Bloodbath StartPos").c_str(), "bigFont.fnt");
        m_nameInput->setMaxCharCount(32);
        m_nameInput->setPosition({winSize.width / 2.f, winSize.height - 150.f});
        m_mainLayer->addChild(m_nameInput);

        auto sendSpr = ButtonSprite::create(tr("Enviar", "Submit").c_str(), "goldFont.fnt", "GJ_button_01.png", 0.8f);
        auto sendBtn = CCMenuItemSpriteExtra::create(sendSpr, this, menu_selector(SubmitLevelPopup::onSubmit));
        sendBtn->setPosition({0.f, -76.f});
        m_buttonMenu->addChild(sendBtn);

        return true;
    }

    void onSubmit(CCObject*) {
        std::string idStr = m_idInput->getString();
        std::string nameStr = m_nameInput->getString();

        if (idStr.empty() || nameStr.empty()) {
            FLAlertLayer::create(
                tr("Error", "Error").c_str(),
                tr("Por favor escribe el ID y el nombre del nivel.", "Please enter both the Level ID and Name.").c_str(),
                "OK"
            )->show();
            return;
        }

        int lvlId = std::atoi(idStr.c_str());
        if (lvlId <= 0) return;

        LevelEntry entry;
        entry.id = lvlId;
        entry.name = nameStr;
        entry.author = getCurrentPlayerName();
        entry.views = 0;
        entry.isRobTop = false;

        g_pendingLevels.push_back(entry);
        saveDatabaseToGitHub([](bool ok) {
            if (ok) {
                Notification::create(tr("Nivel enviado a revision!", "Level sent for review!"), NotificationIcon::Success)->show();
            } else {
                Notification::create(tr("Guardado local (revisa DB_TOKEN)", "Saved locally (check DB_TOKEN)"), NotificationIcon::Warning)->show();
            }
        });

        this->onClose(nullptr);
    }

public:
    static SubmitLevelPopup* create() {
        auto ret = new SubmitLevelPopup();
        if (ret && ret->init(280.f, 220.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class ReviewLevelsPopup : public Popup {
protected:
    CCNode* m_listContainer = nullptr;
    CCLabelBMFont* m_pageLabel = nullptr;
    int m_page = 0;
    std::function<void()> m_onUpdated;

    bool init(float width, float height) {
        if (!Popup::init(width, height)) return false;

        this->setTitle(tr("Niveles Pendientes", "Pending Levels"));
        auto winSize = m_mainLayer->getContentSize();

        auto bg = CCScale9Sprite::create("square02b_001.png");
        bg->setColor({20, 10, 40});
        bg->setOpacity(190);
        bg->setContentSize({350.f, 165.f});
        bg->setPosition({winSize.width / 2.f, winSize.height / 2.f - 4.f});
        m_mainLayer->addChild(bg);

        m_listContainer = CCNode::create();
        m_listContainer->setPosition({winSize.width / 2.f, winSize.height / 2.f - 4.f});
        m_mainLayer->addChild(m_listContainer, 5);

        auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        prevSpr->setScale(0.6f);
        auto prevBtn = CCMenuItemSpriteExtra::create(prevSpr, this, menu_selector(ReviewLevelsPopup::onPrevPage));
        prevBtn->setPosition({-80.f, -104.f});
        m_buttonMenu->addChild(prevBtn);

        auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        nextSpr->setFlipX(true);
        nextSpr->setScale(0.6f);
        auto nextBtn = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(ReviewLevelsPopup::onNextPage));
        nextBtn->setPosition({80.f, -104.f});
        m_buttonMenu->addChild(nextBtn);

        m_pageLabel = CCLabelBMFont::create("1 / 1", "goldFont.fnt");
        m_pageLabel->setScale(0.5f);
        m_pageLabel->setPosition({winSize.width / 2.f, 21.f});
        m_mainLayer->addChild(m_pageLabel, 5);

        refreshPending();
        return true;
    }

    void refreshPending() {
        m_listContainer->removeAllChildrenWithCleanup(true);

        int total = static_cast<int>(g_pendingLevels.size());
        int perPage = 4;
        int totalPages = std::max(1, (total + perPage - 1) / perPage);
        if (m_page >= totalPages) m_page = totalPages - 1;
        if (m_page < 0) m_page = 0;

        m_pageLabel->setString(fmt::format("{} / {}", m_page + 1, totalPages).c_str());

        if (total == 0) {
            auto emptyLbl = CCLabelBMFont::create(tr("No hay niveles pendientes", "No pending levels").c_str(), "bigFont.fnt");
            emptyLbl->setScale(0.45f);
            emptyLbl->setPosition({0.f, 0.f});
            m_listContainer->addChild(emptyLbl);
            return;
        }

        int startIdx = m_page * perPage;
        int endIdx = std::min(startIdx + perPage, total);

        for (int i = startIdx; i < endIdx; i++) {
            int rowIdx = i - startIdx;
            float y = 55.f - rowIdx * 37.f;
            const auto& entry = g_pendingLevels[i];

            auto rowBg = CCScale9Sprite::create("square02b_001.png");
            rowBg->setColor({45, 20, 85});
            rowBg->setOpacity(220);
            rowBg->setContentSize({336.f, 32.f});
            rowBg->setPosition({0.f, y});
            m_listContainer->addChild(rowBg);

            auto titleLbl = CCLabelBMFont::create(fmt::format("{} (ID: {})", entry.name, entry.id).c_str(), "bigFont.fnt");
            titleLbl->limitLabelWidth(185.f, 0.36f, 0.2f);
            titleLbl->setAnchorPoint({0.f, 0.5f});
            titleLbl->setPosition({-160.f, y + 5.f});
            m_listContainer->addChild(titleLbl);

            auto authorLbl = CCLabelBMFont::create(fmt::format("By: {}", entry.author).c_str(), "goldFont.fnt");
            authorLbl->setScale(0.35f);
            authorLbl->setAnchorPoint({0.f, 0.5f});
            authorLbl->setPosition({-160.f, y - 7.f});
            m_listContainer->addChild(authorLbl);

            auto menu = CCMenu::create();
            menu->setPosition({0.f, 0.f});
            m_listContainer->addChild(menu);

            auto playSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
            playSpr->setScale(0.32f);
            auto playBtn = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(ReviewLevelsPopup::onTestLevel));
            playBtn->setTag(i);
            playBtn->setPosition({62.f, y});
            menu->addChild(playBtn);

            auto okSpr = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
            okSpr->setScale(0.65f);
            auto okBtn = CCMenuItemSpriteExtra::create(okSpr, this, menu_selector(ReviewLevelsPopup::onApprove));
            okBtn->setTag(i);
            okBtn->setPosition({105.f, y});
            menu->addChild(okBtn);

            auto noSpr = CCSprite::createWithSpriteFrameName("GJ_deleteIcon_001.png");
            noSpr->setScale(0.65f);
            auto noBtn = CCMenuItemSpriteExtra::create(noSpr, this, menu_selector(ReviewLevelsPopup::onReject));
            noBtn->setTag(i);
            noBtn->setPosition({145.f, y});
            menu->addChild(noBtn);
        }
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

    void onPrevPage(CCObject*) {
        if (m_page > 0) {
            m_page--;
            refreshPending();
        }
    }

    void onNextPage(CCObject*) {
        m_page++;
        refreshPending();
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
    int m_currentPage = 0;
    CCLabelBMFont* m_categoryLabel = nullptr;
    CCLabelBMFont* m_pageLabel = nullptr;
    CCNode* m_rowsContainer = nullptr;
    CCMenuItemSpriteExtra* m_prevPageBtn = nullptr;
    CCMenuItemSpriteExtra* m_nextPageBtn = nullptr;

    bool init(float width, float height) {
        if (!Popup::init(width, height)) return false;

        this->setTitle("Find StartPos");
        auto winSize = m_mainLayer->getContentSize();

        auto plusSpr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        plusSpr->setScale(0.75f);
        auto plusBtn = CCMenuItemSpriteExtra::create(plusSpr, this, menu_selector(FindStartPosPopup::onOpenSubmit));
        plusBtn->setPosition({winSize.width / 2.f - 28.f, winSize.height / 2.f - 26.f});
        m_buttonMenu->addChild(plusBtn);

        m_categoryLabel = CCLabelBMFont::create("Geometry Dash", "goldFont.fnt");
        m_categoryLabel->setScale(0.72f);
        m_categoryLabel->setPosition({winSize.width / 2.f, winSize.height - 46.f});
        m_mainLayer->addChild(m_categoryLabel, 5);

        auto boxBg = CCScale9Sprite::create("square02b_001.png");
        boxBg->setColor({32, 10, 62});
        boxBg->setOpacity(215);
        boxBg->setContentSize({375.f, 178.f});
        boxBg->setPosition({winSize.width / 2.f, winSize.height / 2.f - 8.f});
        m_mainLayer->addChild(boxBg, 1);

        m_rowsContainer = CCNode::create();
        m_rowsContainer->setPosition({winSize.width / 2.f, winSize.height / 2.f - 8.f});
        m_mainLayer->addChild(m_rowsContainer, 5);

        auto leftCatSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        leftCatSpr->setScale(0.85f);
        auto leftCatBtn = CCMenuItemSpriteExtra::create(leftCatSpr, this, menu_selector(FindStartPosPopup::onPrevCategory));
        leftCatBtn->setPosition({-208.f, -8.f});
        m_buttonMenu->addChild(leftCatBtn);

        auto rightCatSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        rightCatSpr->setFlipX(true);
        rightCatSpr->setScale(0.85f);
        auto rightCatBtn = CCMenuItemSpriteExtra::create(rightCatSpr, this, menu_selector(FindStartPosPopup::onNextCategory));
        rightCatBtn->setPosition({208.f, -8.f});
        m_buttonMenu->addChild(rightCatBtn);

        auto prevPgSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        prevPgSpr->setScale(0.52f);
        m_prevPageBtn = CCMenuItemSpriteExtra::create(prevPgSpr, this, menu_selector(FindStartPosPopup::onPrevPage));
        m_prevPageBtn->setPosition({-65.f, -114.f});
        m_buttonMenu->addChild(m_prevPageBtn);

        auto nextPgSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        nextPgSpr->setFlipX(true);
        nextPgSpr->setScale(0.52f);
        m_nextPageBtn = CCMenuItemSpriteExtra::create(nextPgSpr, this, menu_selector(FindStartPosPopup::onNextPage));
        m_nextPageBtn->setPosition({65.f, -114.f});
        m_buttonMenu->addChild(m_nextPageBtn);

        m_pageLabel = CCLabelBMFont::create("1 / 1", "goldFont.fnt");
        m_pageLabel->setScale(0.48f);
        m_pageLabel->setPosition({winSize.width / 2.f, 21.f});
        m_mainLayer->addChild(m_pageLabel, 5);

        if (isModerator()) {
            auto revSpr = ButtonSprite::create(tr("Revisar", "Review").c_str(), "goldFont.fnt", "GJ_button_06.png", 0.55f);
            auto revBtn = CCMenuItemSpriteExtra::create(revSpr, this, menu_selector(FindStartPosPopup::onOpenReview));
            revBtn->setPosition({-165.f, -114.f});
            m_buttonMenu->addChild(revBtn);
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
        if (!m_rowsContainer) return;
        m_rowsContainer->removeAllChildrenWithCleanup(true);

        if (m_currentCategory == 0) {
            m_categoryLabel->setString("Geometry Dash");
        } else if (m_currentCategory == 1) {
            m_categoryLabel->setString("Demonlist");
        } else if (m_currentCategory == 2) {
            m_categoryLabel->setString(tr("Mas Populares", "Most Popular").c_str());
        } else {
            m_categoryLabel->setString(tr("Recientes", "Recent").c_str());
        }

        auto items = getCurrentItems();
        int total = static_cast<int>(items.size());
        int perPage = 5;
        int totalPages = std::max(1, (total + perPage - 1) / perPage);

        if (m_currentPage >= totalPages) m_currentPage = totalPages - 1;
        if (m_currentPage < 0) m_currentPage = 0;

        m_pageLabel->setString(fmt::format("{} / {}", m_currentPage + 1, totalPages).c_str());
        m_prevPageBtn->setVisible(m_currentPage > 0);
        m_nextPageBtn->setVisible(m_currentPage < totalPages - 1);

        if (total == 0) {
            auto emptyLbl = CCLabelBMFont::create(tr("No hay niveles aqui todavia", "No levels here yet").c_str(), "bigFont.fnt");
            emptyLbl->setScale(0.46f);
            emptyLbl->setPosition({0.f, 0.f});
            m_rowsContainer->addChild(emptyLbl);
            return;
        }

        std::string currentUserLower = toLowerStr(getCurrentPlayerName());
        int startIdx = m_currentPage * perPage;
        int endIdx = std::min(startIdx + perPage, total);

        for (int i = startIdx; i < endIdx; i++) {
            int rowIdx = i - startIdx;
            float y = 68.f - rowIdx * 34.f;
            const auto& entry = items[i];

            auto rowBg = CCScale9Sprite::create("square02b_001.png");
            rowBg->setColor({52, 20, 95});
            rowBg->setOpacity(210);
            rowBg->setContentSize({360.f, 30.f});
            rowBg->setPosition({0.f, y});
            m_rowsContainer->addChild(rowBg);

            auto nameLbl = CCLabelBMFont::create(entry.name.c_str(), "bigFont.fnt");
            nameLbl->limitLabelWidth(215.f, 0.42f, 0.22f);
            nameLbl->setAnchorPoint({0.f, 0.5f});
            nameLbl->setPosition({-170.f, entry.isRobTop ? y : y + 4.f});
            m_rowsContainer->addChild(nameLbl);

            if (!entry.isRobTop) {
                auto subLbl = CCLabelBMFont::create(
                    fmt::format("By {} | {} views", entry.author, entry.views).c_str(),
                    "goldFont.fnt"
                );
                subLbl->setScale(0.32f);
                subLbl->setAnchorPoint({0.f, 0.5f});
                subLbl->setPosition({-170.f, y - 7.f});
                m_rowsContainer->addChild(subLbl);
            }

            auto rowMenu = CCMenu::create();
            rowMenu->setPosition({0.f, 0.f});
            m_rowsContainer->addChild(rowMenu);

            auto viewSpr = ButtonSprite::create("View", "goldFont.fnt", "GJ_button_01.png", 0.58f);
            auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(FindStartPosPopup::onViewLevel));
            viewBtn->setTag(entry.id);
            viewBtn->setPosition({142.f, y});
            rowMenu->addChild(viewBtn);

            bool isCreator = (!entry.isRobTop && !entry.author.empty() && toLowerStr(entry.author) == currentUserLower);
            if ((m_currentCategory == 2 || m_currentCategory == 3) && isCreator) {
                auto trashSpr = CCSprite::createWithSpriteFrameName("GJ_trashBtn_001.png");
                trashSpr->setScale(0.52f);
                auto trashBtn = CCMenuItemSpriteExtra::create(trashSpr, this, menu_selector(FindStartPosPopup::onDeleteOwnLevel));
                trashBtn->setTag(entry.id);
                trashBtn->setPosition({95.f, y});
                rowMenu->addChild(trashBtn);
            }
        }
    }

    void onPrevCategory(CCObject*) {
        m_currentCategory = (m_currentCategory + 3) % 4;
        m_currentPage = 0;
        refreshList();
    }

    void onNextCategory(CCObject*) {
        m_currentCategory = (m_currentCategory + 1) % 4;
        m_currentPage = 0;
        refreshList();
    }

    void onPrevPage(CCObject*) {
        if (m_currentPage > 0) {
            m_currentPage--;
            refreshList();
        }
    }

    void onNextPage(CCObject*) {
        m_currentPage++;
        refreshList();
    }

    void onViewLevel(CCObject* sender) {
        int id = sender->getTag();
        auto items = getCurrentItems();
        for (const auto& entry : items) {
            if (entry.id == id) {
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
                break;
            }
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
