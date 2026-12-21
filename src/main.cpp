#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <matjson.hpp>
#include <algorithm>
#include <cctype>

using namespace geode::prelude;

#define LANG_ES 1

#if LANG_ES
    #define STR_TITLE "StartPos Finder"
    #define STR_TAB_ROBTOP "Niveles RobTop"
    #define STR_TAB_POPULAR "Mas Populares"
    #define STR_TAB_RECENT "Recientes"
    #define STR_TAB_DEMONLIST "Demonlist"
    #define STR_BTN_REVIEW "Revisar"
    #define STR_BTN_VIEW "View"
    #define STR_CONFIRM_TITLE "Abrir Nivel"
    #define STR_CONFIRM_MSG "Estas seguro de abrir el nivel?"
    #define STR_YES "Si"
    #define STR_NO "No"
    #define STR_SUBMIT_TITLE "Subir Nivel StartPos"
    #define STR_SUBMIT_PLACEHOLDER "ID del Nivel..."
    #define STR_SUBMIT_BTN "Enviar"
    #define STR_IN_REVIEW "Tu nivel esta en revision"
    #define STR_NO_LEVELS "No hay niveles aun"
    #define STR_LOADING "Cargando..."
    #define STR_MOD_SENT " a mandado nivel"
    #define STR_MOD_ACCEPT "Aceptar"
    #define STR_MOD_DECLINE "Declinar"
    #define STR_MOD_EMPTY "No hay niveles pendientes de revision."
    #define STR_ERR_ID "Ingresa un ID valido (solo numeros)."
    #define STR_ERR_DOWNLOAD "No se pudo descargar el nivel."
#else
    #define STR_TITLE "StartPos Finder"
    #define STR_TAB_ROBTOP "RobTop Levels"
    #define STR_TAB_POPULAR "Most Popular"
    #define STR_TAB_RECENT "Recent"
    #define STR_TAB_DEMONLIST "Demonlist"
    #define STR_BTN_REVIEW "Review"
    #define STR_BTN_VIEW "View"
    #define STR_CONFIRM_TITLE "Open Level"
    #define STR_CONFIRM_MSG "Are you sure you want to open the level?"
    #define STR_YES "Yes"
    #define STR_NO "No"
    #define STR_SUBMIT_TITLE "Submit StartPos Level"
    #define STR_SUBMIT_PLACEHOLDER "Level ID..."
    #define STR_SUBMIT_BTN "Submit"
    #define STR_IN_REVIEW "Your level is under review"
    #define STR_NO_LEVELS "No levels yet"
    #define STR_LOADING "Loading..."
    #define STR_MOD_SENT " has submitted a level"
    #define STR_MOD_ACCEPT "Accept"
    #define STR_MOD_DECLINE "Decline"
    #define STR_MOD_EMPTY "No levels pending review."
    #define STR_ERR_ID "Enter a valid numeric ID."
    #define STR_ERR_DOWNLOAD "Could not download the level."
#endif

static const std::string GITHUB_REPO = "gael2ian2-blip/StartPos-Finder";
static const std::string GITHUB_FILE_PATH = "database.json";
static const std::string GITHUB_TOKEN = "PEGA_TU_TOKEN_AQUI";

struct StartPosEntry {
    int id = 0;
    std::string name;
    std::string author;
    int views = 0;
};

static std::vector<StartPosEntry> g_approvedLevels;
static std::vector<StartPosEntry> g_pendingLevels;
static std::string g_dbSha = "";
static bool g_userHasPending = false;

static const std::vector<StartPosEntry> ROBTOP_LEVELS = {
    {89238359, "Stereo Madness StartPos", "RobTop", 0},
    {108450901, "Back On Track StartPos", "RobTop", 0},
    {130867122, "Polargeist StartPos", "RobTop", 0},
    {128611896, "Dry Out StartPos", "RobTop", 0},
    {128412277, "Base After Base StartPos", "RobTop", 0},
    {106761771, "Cant Let Go StartPos", "RobTop", 0},
    {132118898, "Jumper StartPos", "RobTop", 0},
    {127700163, "Time Machine StartPos", "RobTop", 0},
    {127700072, "Cycles StartPos", "RobTop", 0},
    {128326500, "xStep StartPos", "RobTop", 0},
    {128611906, "Clutterfunk StartPos", "RobTop", 0},
    {127907271, "Theory of Everything StartPos", "RobTop", 0},
    {128611924, "Electroman Adventures StartPos", "RobTop", 0},
    {128611942, "Clubstep StartPos", "RobTop", 0},
    {127671195, "Electrodynamix StartPos", "RobTop", 0},
    {128611960, "Hexagon Force StartPos", "RobTop", 0},
    {132506157, "Blast Processing StartPos", "RobTop", 0},
    {128412516, "Theory of Everything 2 StartPos", "RobTop", 0},
    {128611986, "Geometrical Dominator StartPos", "RobTop", 0},
    {127892602, "Deadlocked StartPos", "RobTop", 0},
    {128612011, "Fingerdash StartPos", "RobTop", 0},
    {128612026, "Dash StartPos", "RobTop", 0},
    {123934593, "Press Start StartPos", "SubZero", 0},
    {154312143, "Nock Em StartPos", "SubZero", 0}
};

static const std::vector<StartPosEntry> DEMONLIST_LEVELS = {
    {109846614, "#1 GRIEF StartPos", "Demonlist", 0},
    {148677686, "#2 Artemis 13 StartPos", "Demonlist", 0},
    {140708270, "#3 Society StartPos", "Demonlist", 0},
    {119589958, "#4 Thinking Space II StartPos", "Demonlist", 0},
    {120037269, "#5 Amethyst StartPos", "Demonlist", 0},
    {126326451, "#6 Flamewall StartPos", "Demonlist", 0},
    {110866635, "#7 Tidal Wave StartPos", "Demonlist", 0},
    {143781107, "#8 Green Bullet StartPos", "Demonlist", 0},
    {129526440, "#9 ORBIT StartPos", "Demonlist", 0},
    {145196525, "#10 Antarctic Lights StartPos", "Demonlist", 0}
};

static bool isModerator() {
    auto am = GJAccountManager::sharedState();
    if (!am) return false;
    std::string user = am->m_username;
    std::transform(user.begin(), user.end(), user.begin(), ::tolower);
    return user == "gael7soy" || user == "ian5soy";
}

static std::string getCurrentUsername() {
    auto am = GJAccountManager::sharedState();
    if (am && !std::string(am->m_username).empty()) {
        return am->m_username;
    }
    return "Player";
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
        if (c == '\n' || c == '\r') continue;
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

static void saveDatabaseToGitHub(std::function<void(bool)> callback = nullptr) {
    if (GITHUB_TOKEN.empty() || GITHUB_TOKEN == "PEGA_TU_TOKEN_AQUI") {
        if (callback) callback(false);
        return;
    }

    matjson::Value root = matjson::Value::object();
    matjson::Value approvedArr = matjson::Value::array();
    for (const auto& item : g_approvedLevels) {
        matjson::Value obj = matjson::Value::object();
        obj["id"] = item.id;
        obj["name"] = item.name;
        obj["author"] = item.author;
        obj["views"] = item.views;
        approvedArr.push(obj);
    }
    matjson::Value pendingArr = matjson::Value::array();
    for (const auto& item : g_pendingLevels) {
        matjson::Value obj = matjson::Value::object();
        obj["id"] = item.id;
        obj["name"] = item.name;
        obj["author"] = item.author;
        obj["views"] = item.views;
        pendingArr.push(obj);
    }
    root["approved"] = approvedArr;
    root["pending"] = pendingArr;

    std::string jsonStr = root.dump(2);
    std::string encoded = base64Encode(jsonStr);

    matjson::Value payload = matjson::Value::object();
    payload["message"] = "Update StartPos database";
    payload["content"] = encoded;
    if (!g_dbSha.empty()) {
        payload["sha"] = g_dbSha;
    }

    std::string url = fmt::format("https://api.github.com/repos/{}/contents/{}", GITHUB_REPO, GITHUB_FILE_PATH);
    auto req = web::WebRequest();
    req.header("Authorization", fmt::format("Bearer {}", GITHUB_TOKEN));
    req.header("Accept", "application/vnd.github+json");
    req.header("User-Agent", "StartPos-Finder-Geode");
    req.bodyJSON(payload);

    async::spawn(req.put(url), [callback](web::WebResponse res) {
        if (res.ok()) {
            auto jsonRes = res.json();
            if (jsonRes.isOk()) {
                auto data = jsonRes.unwrap();
                if (data.contains("content") && data["content"].contains("sha")) {
                    g_dbSha = data["content"]["sha"].asString().unwrapOr(g_dbSha);
                }
            }
            if (callback) callback(true);
        } else {
            if (callback) callback(false);
        }
    });
}

static void fetchDatabaseFromGitHub(std::function<void(bool)> callback = nullptr) {
    std::string url = fmt::format("https://api.github.com/repos/{}/contents/{}", GITHUB_REPO, GITHUB_FILE_PATH);
    auto req = web::WebRequest();
    if (!GITHUB_TOKEN.empty() && GITHUB_TOKEN != "PEGA_TU_TOKEN_AQUI") {
        req.header("Authorization", fmt::format("Bearer {}", GITHUB_TOKEN));
    }
    req.header("Accept", "application/vnd.github+json");
    req.header("User-Agent", "StartPos-Finder-Geode");

    async::spawn(req.get(url), [callback](web::WebResponse res) {
        if (!res.ok()) {
            if (callback) callback(false);
            return;
        }
        auto jsonRes = res.json();
        if (!jsonRes.isOk()) {
            if (callback) callback(false);
            return;
        }
        auto data = jsonRes.unwrap();
        g_dbSha = data["sha"].asString().unwrapOr("");
        std::string encoded = data["content"].asString().unwrapOr("");
        std::string decoded = base64Decode(encoded);

        auto parsedRes = matjson::parse(decoded);
        if (!parsedRes.isOk()) {
            if (callback) callback(false);
            return;
        }
        auto db = parsedRes.unwrap();

        std::vector<StartPosEntry> localPending;
        std::string me = getCurrentUsername();
        for (const auto& p : g_pendingLevels) {
            if (p.author == me) localPending.push_back(p);
        }

        g_approvedLevels.clear();
        g_pendingLevels.clear();

        if (db.contains("approved") && db["approved"].isArray()) {
            for (const auto& item : db["approved"].asArray().unwrap()) {
                StartPosEntry entry;
                entry.id = item["id"].asInt().unwrapOr(0);
                entry.name = item["name"].asString().unwrapOr("Unknown");
                entry.author = item["author"].asString().unwrapOr("Unknown");
                entry.views = item["views"].asInt().unwrapOr(0);
                if (entry.id > 0) g_approvedLevels.push_back(entry);
            }
        }
        if (db.contains("pending") && db["pending"].isArray()) {
            for (const auto& item : db["pending"].asArray().unwrap()) {
                StartPosEntry entry;
                entry.id = item["id"].asInt().unwrapOr(0);
                entry.name = item["name"].asString().unwrapOr("Unknown");
                entry.author = item["author"].asString().unwrapOr("Unknown");
                entry.views = item["views"].asInt().unwrapOr(0);
                if (entry.id > 0) g_pendingLevels.push_back(entry);
            }
        }

        for (const auto& lp : localPending) {
            bool alreadyInApproved = false;
            bool alreadyInPending = false;
            for (const auto& a : g_approvedLevels) if (a.id == lp.id) alreadyInApproved = true;
            for (const auto& p : g_pendingLevels) if (p.id == lp.id) alreadyInPending = true;
            if (!alreadyInApproved && !alreadyInPending) {
                g_pendingLevels.push_back(lp);
            }
        }

        bool foundMyPending = false;
        for (const auto& p : g_pendingLevels) {
            if (p.author == me) {
                foundMyPending = true;
                break;
            }
        }
        g_userHasPending = foundMyPending;

        if (callback) callback(true);
    });
}

class LevelOpener : public LevelManagerDelegate {
protected:
    LoadingCircle* m_circle = nullptr;
    int m_targetId = 0;

public:
    static void open(int levelID) {
        auto opener = new LevelOpener();
        opener->m_targetId = levelID;
        opener->m_circle = LoadingCircle::create();
        opener->m_circle->setParentLayer(CCDirector::sharedDirector()->getRunningScene());
        opener->m_circle->setFade(true);
        opener->m_circle->show();

        auto glm = GameLevelManager::sharedState();
        glm->m_levelManagerDelegate = opener;
        auto searchObj = GJSearchObject::create(SearchType::Search, std::to_string(levelID));
        glm->getOnlineLevels(searchObj);
    }

    void loadLevelsFinished(CCArray* levels, char const* key, int type) override {
        cleanup();
        if (levels && levels->count() > 0) {
            if (auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(0))) {
                auto scene = LevelInfoLayer::scene(level, false);
                CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.5f, scene));
                delete this;
                return;
            }
        }
        FLAlertLayer::create("Error", STR_ERR_DOWNLOAD, "OK")->show();
        delete this;
    }

    void loadLevelsFailed(char const* key, int type) override {
        cleanup();
        FLAlertLayer::create("Error", STR_ERR_DOWNLOAD, "OK")->show();
        delete this;
    }

    void setupPageInfo(gd::string info, char const* key) override {}

    void cleanup() {
        auto glm = GameLevelManager::sharedState();
        if (glm->m_levelManagerDelegate == this) {
            glm->m_levelManagerDelegate = nullptr;
        }
        if (m_circle) {
            m_circle->fadeAndRemove();
            m_circle = nullptr;
        }
    }
};

class ModReviewPopup : public geode::Popup {
protected:
    std::function<void()> m_onUpdated;

    bool init(std::function<void()> onUpdated) {
        if (!Popup::init(360.f, 220.f)) return false;
        m_onUpdated = onUpdated;
        this->setTitle("Moderacion - StartPos Finder");
        refreshCard();
        return true;
    }

    void refreshCard() {
        m_mainLayer->removeChildByID("review-card-node");

        auto container = CCNode::create();
        container->setID("review-card-node");
        container->setContentSize(m_mainLayer->getContentSize());
        m_mainLayer->addChild(container);

        auto size = m_mainLayer->getContentSize();

        if (g_pendingLevels.empty()) {
            auto emptyLbl = CCLabelBMFont::create(STR_MOD_EMPTY, "bigFont.fnt");
            emptyLbl->setScale(0.45f);
            emptyLbl->setPosition({size.width / 2.f, size.height / 2.f - 10.f});
            container->addChild(emptyLbl);
            return;
        }

        auto entry = g_pendingLevels.front();

        auto headerStr = fmt::format("{}{}", entry.author, STR_MOD_SENT);
        auto headerLbl = CCLabelBMFont::create(headerStr.c_str(), "goldFont.fnt");
        headerLbl->setScale(0.65f);
        headerLbl->setPosition({size.width / 2.f, size.height - 62.f});
        container->addChild(headerLbl);

        auto infoStr = fmt::format("{} (ID: {})", entry.name, entry.id);
        auto infoLbl = CCLabelBMFont::create(infoStr.c_str(), "bigFont.fnt");
        infoLbl->setScale(0.45f);
        infoLbl->setPosition({size.width / 2.f, size.height / 2.f + 5.f});
        container->addChild(infoLbl);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        container->addChild(menu);

        auto viewSpr = ButtonSprite::create(STR_BTN_VIEW, "goldFont.fnt", "GJ_button_01.png", 0.7f);
        viewSpr->setScale(0.75f);
        auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(ModReviewPopup::onView));
        viewBtn->setPosition({size.width / 2.f - 95.f, 48.f});
        menu->addChild(viewBtn);

        auto accSpr = ButtonSprite::create(STR_MOD_ACCEPT, "goldFont.fnt", "GJ_button_01.png", 0.7f);
        accSpr->setScale(0.75f);
        auto accBtn = CCMenuItemSpriteExtra::create(accSpr, this, menu_selector(ModReviewPopup::onAccept));
        accBtn->setPosition({size.width / 2.f, 48.f});
        menu->addChild(accBtn);

        auto decSpr = ButtonSprite::create(STR_MOD_DECLINE, "goldFont.fnt", "GJ_button_06.png", 0.7f);
        decSpr->setScale(0.75f);
        auto decBtn = CCMenuItemSpriteExtra::create(decSpr, this, menu_selector(ModReviewPopup::onDecline));
        decBtn->setPosition({size.width / 2.f + 95.f, 48.f});
        menu->addChild(decBtn);
    }

    void onView(CCObject*) {
        if (g_pendingLevels.empty()) return;
        int id = g_pendingLevels.front().id;
        this->onClose(nullptr);
        LevelOpener::open(id);
    }

    void onAccept(CCObject*) {
        if (g_pendingLevels.empty()) return;
        StartPosEntry entry = g_pendingLevels.front();
        g_pendingLevels.erase(g_pendingLevels.begin());
        g_approvedLevels.push_back(entry);

        saveDatabaseToGitHub([this](bool) {
            if (m_onUpdated) m_onUpdated();
        });
        if (m_onUpdated) m_onUpdated();
        refreshCard();
    }

    void onDecline(CCObject*) {
        if (g_pendingLevels.empty()) return;
        g_pendingLevels.erase(g_pendingLevels.begin());

        saveDatabaseToGitHub([this](bool) {
            if (m_onUpdated) m_onUpdated();
        });
        if (m_onUpdated) m_onUpdated();
        refreshCard();
    }

public:
    static ModReviewPopup* create(std::function<void()> onUpdated) {
        auto ret = new ModReviewPopup();
        if (ret && ret->init(onUpdated)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class SubmitLevelPopup : public geode::Popup, public LevelManagerDelegate {
protected:
    TextInput* m_idInput = nullptr;
    LoadingCircle* m_circle = nullptr;
    std::function<void()> m_onSubmitted;
    int m_pendingId = 0;

    bool init(std::function<void()> onSubmitted) {
        if (!Popup::init(300.f, 175.f)) return false;
        m_onSubmitted = onSubmitted;
        this->setTitle(STR_SUBMIT_TITLE);

        auto size = m_mainLayer->getContentSize();

        m_idInput = TextInput::create(200.f, STR_SUBMIT_PLACEHOLDER, "bigFont.fnt");
        m_idInput->setFilter("0123456789");
        m_idInput->setMaxCharCount(12);
        m_idInput->setPosition({size.width / 2.f, size.height / 2.f + 10.f});
        m_mainLayer->addChild(m_idInput);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        auto subSpr = ButtonSprite::create(STR_SUBMIT_BTN, "goldFont.fnt", "GJ_button_01.png", 0.8f);
        subSpr->setScale(0.8f);
        auto subBtn = CCMenuItemSpriteExtra::create(subSpr, this, menu_selector(SubmitLevelPopup::onSubmit));
        subBtn->setPosition({size.width / 2.f, 38.f});
        menu->addChild(subBtn);

        return true;
    }

    void onSubmit(CCObject*) {
        std::string txt = m_idInput->getString();
        if (txt.empty()) {
            FLAlertLayer::create("Error", STR_ERR_ID, "OK")->show();
            return;
        }
        m_pendingId = geode::utils::numFromString<int>(txt).unwrapOr(0);
        if (m_pendingId <= 0) {
            FLAlertLayer::create("Error", STR_ERR_ID, "OK")->show();
            return;
        }

        m_circle = LoadingCircle::create();
        m_circle->setParentLayer(m_mainLayer);
        m_circle->setFade(true);
        m_circle->show();

        auto glm = GameLevelManager::sharedState();
        glm->m_levelManagerDelegate = this;
        auto searchObj = GJSearchObject::create(SearchType::Search, std::to_string(m_pendingId));
        glm->getOnlineLevels(searchObj);
    }

    void loadLevelsFinished(CCArray* levels, char const* key, int type) override {
        cleanupLoader();
        std::string levelName = fmt::format("StartPos Level {}", m_pendingId);
        if (levels && levels->count() > 0) {
            if (auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(0))) {
                std::string fetched = level->m_levelName;
                if (!fetched.empty()) levelName = fetched;
            }
        }
        finishSubmission(levelName);
    }

    void loadLevelsFailed(char const* key, int type) override {
        cleanupLoader();
        finishSubmission(fmt::format("StartPos Level {}", m_pendingId));
    }

    void setupPageInfo(gd::string info, char const* key) override {}

    void cleanupLoader() {
        auto glm = GameLevelManager::sharedState();
        if (glm->m_levelManagerDelegate == this) {
            glm->m_levelManagerDelegate = nullptr;
        }
        if (m_circle) {
            m_circle->fadeAndRemove();
            m_circle = nullptr;
        }
    }

    void finishSubmission(const std::string& levelName) {
        StartPosEntry entry;
        entry.id = m_pendingId;
        entry.name = levelName;
        entry.author = getCurrentUsername();
        entry.views = 0;

        g_pendingLevels.push_back(entry);
        g_userHasPending = true;

        saveDatabaseToGitHub([](bool) {});

        if (m_onSubmitted) m_onSubmitted();
        this->onClose(nullptr);

        if (isModerator()) {
            if (auto modPop = ModReviewPopup::create(m_onSubmitted)) {
                modPop->show();
            }
        }
    }

    void onClose(CCObject* sender) override {
        cleanupLoader();
        Popup::onClose(sender);
    }

public:
    static SubmitLevelPopup* create(std::function<void()> onSubmitted) {
        auto ret = new SubmitLevelPopup();
        if (ret && ret->init(onSubmitted)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class StartPosFinderPopup : public geode::Popup {
protected:
    int m_currentTab = 0;
    CCScale9Sprite* m_listBg = nullptr;
    ScrollLayer* m_scroll = nullptr;
    CCLabelBMFont* m_statusLabel = nullptr;
    CCMenuItemSpriteExtra* m_tabRobTopBtn = nullptr;
    CCMenuItemSpriteExtra* m_tabPopularBtn = nullptr;
    CCMenuItemSpriteExtra* m_tabRecentBtn = nullptr;
    CCMenuItemSpriteExtra* m_tabDemonlistBtn = nullptr;

    bool init() {
        if (!Popup::init(450.f, 275.f)) return false;

        auto size = m_mainLayer->getContentSize();

        auto title = CCLabelBMFont::create(STR_TITLE, "goldFont.fnt");
        title->setScale(0.75f);
        title->setPosition({size.width / 2.f + 45.f, size.height - 24.f});
        m_mainLayer->addChild(title);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        float tabX = 72.f;

        auto robSpr = ButtonSprite::create(STR_TAB_ROBTOP, "goldFont.fnt", "GJ_button_01.png", 0.6f);
        robSpr->setScale(0.65f);
        m_tabRobTopBtn = CCMenuItemSpriteExtra::create(robSpr, this, menu_selector(StartPosFinderPopup::onSelectTab));
        m_tabRobTopBtn->setTag(0);
        m_tabRobTopBtn->setPosition({tabX, size.height - 65.f});
        menu->addChild(m_tabRobTopBtn);

        auto popSpr = ButtonSprite::create(STR_TAB_POPULAR, "goldFont.fnt", "GJ_button_01.png", 0.6f);
        popSpr->setScale(0.65f);
        m_tabPopularBtn = CCMenuItemSpriteExtra::create(popSpr, this, menu_selector(StartPosFinderPopup::onSelectTab));
        m_tabPopularBtn->setTag(1);
        m_tabPopularBtn->setPosition({tabX, size.height - 98.f});
        menu->addChild(m_tabPopularBtn);

        auto recSpr = ButtonSprite::create(STR_TAB_RECENT, "goldFont.fnt", "GJ_button_01.png", 0.6f);
        recSpr->setScale(0.65f);
        m_tabRecentBtn = CCMenuItemSpriteExtra::create(recSpr, this, menu_selector(StartPosFinderPopup::onSelectTab));
        m_tabRecentBtn->setTag(2);
        m_tabRecentBtn->setPosition({tabX, size.height - 131.f});
        menu->addChild(m_tabRecentBtn);

        auto dlSpr = ButtonSprite::create(STR_TAB_DEMONLIST, "goldFont.fnt", "GJ_button_01.png", 0.6f);
        dlSpr->setScale(0.65f);
        m_tabDemonlistBtn = CCMenuItemSpriteExtra::create(dlSpr, this, menu_selector(StartPosFinderPopup::onSelectTab));
        m_tabDemonlistBtn->setTag(3);
        m_tabDemonlistBtn->setPosition({tabX, size.height - 164.f});
        menu->addChild(m_tabDemonlistBtn);

        if (isModerator()) {
            auto revSpr = ButtonSprite::create(STR_BTN_REVIEW, "goldFont.fnt", "GJ_button_05.png", 0.6f);
            revSpr->setScale(0.65f);
            auto revBtn = CCMenuItemSpriteExtra::create(revSpr, this, menu_selector(StartPosFinderPopup::onOpenModReview));
            revBtn->setPosition({tabX, size.height - 197.f});
            menu->addChild(revBtn);
        }

        auto plusSpr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        plusSpr->setScale(0.55f);
        auto plusBtn = CCMenuItemSpriteExtra::create(plusSpr, this, menu_selector(StartPosFinderPopup::onOpenSubmit));
        plusBtn->setPosition({size.width - 26.f, size.height - 24.f});
        menu->addChild(plusBtn);

        m_statusLabel = CCLabelBMFont::create(STR_IN_REVIEW, "goldFont.fnt");
        m_statusLabel->setScale(0.36f);
        m_statusLabel->setPosition({tabX, 32.f});
        m_statusLabel->setVisible(g_userHasPending);
        m_mainLayer->addChild(m_statusLabel);

        float listW = 285.f;
        float listH = 195.f;
        float listX = 148.f;
        float listY = 38.f;

        m_listBg = CCScale9Sprite::create("square02b_001.png");
        m_listBg->setColor({0, 0, 0});
        m_listBg->setOpacity(115);
        m_listBg->setContentSize({listW, listH});
        m_listBg->setAnchorPoint({0.f, 0.f});
        m_listBg->setPosition({listX, listY});
        m_mainLayer->addChild(m_listBg);

        m_scroll = ScrollLayer::create({listW - 10.f, listH - 10.f});
        m_scroll->setPosition({5.f, 5.f});
        m_scroll->m_cutContent = true;
        m_listBg->addChild(m_scroll);

        updateTabVisuals();
        populateList();

        fetchDatabaseFromGitHub([this](bool ok) {
            if (ok) {
                this->updateStatusLabel();
                if (m_currentTab == 1 || m_currentTab == 2) {
                    this->populateList();
                }
            }
        });

        return true;
    }

    void updateStatusLabel() {
        if (m_statusLabel) {
            m_statusLabel->setVisible(g_userHasPending);
        }
    }

    void updateTabVisuals() {
        auto setBtnActive = [](CCMenuItemSpriteExtra* btn, bool active) {
            if (!btn) return;
            if (auto spr = typeinfo_cast<ButtonSprite*>(btn->getNormalImage())) {
                spr->setColor(active ? ccColor3B{255, 255, 255} : ccColor3B{160, 160, 160});
            }
        };
        setBtnActive(m_tabRobTopBtn, m_currentTab == 0);
        setBtnActive(m_tabPopularBtn, m_currentTab == 1);
        setBtnActive(m_tabRecentBtn, m_currentTab == 2);
        setBtnActive(m_tabDemonlistBtn, m_currentTab == 3);
    }

    void onSelectTab(CCObject* sender) {
        m_currentTab = sender->getTag();
        updateTabVisuals();
        populateList();
    }

    void onOpenSubmit(CCObject*) {
        if (auto pop = SubmitLevelPopup::create([this]() {
            this->updateStatusLabel();
            this->populateList();
        })) {
            pop->show();
        }
    }

    void onOpenModReview(CCObject*) {
        if (auto pop = ModReviewPopup::create([this]() {
            this->updateStatusLabel();
            this->populateList();
        })) {
            pop->show();
        }
    }

    void onClickViewLevel(CCObject* sender) {
        int levelID = sender->getTag();
        geode::createQuickPopup(
            STR_CONFIRM_TITLE,
            STR_CONFIRM_MSG,
            STR_NO, STR_YES,
            [levelID](auto, bool btn2) {
                if (btn2) {
                    for (auto& item : g_approvedLevels) {
                        if (item.id == levelID) {
                            item.views += 1;
                            saveDatabaseToGitHub();
                            break;
                        }
                    }
                    LevelOpener::open(levelID);
                }
            }
        );
    }

    void populateList() {
        auto content = m_scroll->m_contentLayer;
        content->removeAllChildren();

        std::vector<StartPosEntry> items;
        if (m_currentTab == 0) {
            items = ROBTOP_LEVELS;
        } else if (m_currentTab == 1) {
            items = g_approvedLevels;
            std::sort(items.begin(), items.end(), [](const StartPosEntry& a, const StartPosEntry& b) {
                return a.views > b.views;
            });
        } else if (m_currentTab == 2) {
            items = g_approvedLevels;
            std::reverse(items.begin(), items.end());
        } else if (m_currentTab == 3) {
            items = DEMONLIST_LEVELS;
        }

        float viewW = m_scroll->getContentSize().width;
        float viewH = m_scroll->getContentSize().height;

        if (items.empty()) {
            content->setContentSize({viewW, viewH});
            auto emptyLbl = CCLabelBMFont::create(STR_NO_LEVELS, "bigFont.fnt");
            emptyLbl->setScale(0.45f);
            emptyLbl->setPosition({viewW / 2.f, viewH / 2.f});
            content->addChild(emptyLbl);
            m_scroll->moveToTop();
            return;
        }

        float rowH = 34.f;
        float bottomPad = 24.f;
        float totalH = std::max(viewH, items.size() * rowH + bottomPad);
        content->setContentSize({viewW, totalH});

        auto listMenu = CCMenu::create();
        listMenu->setPosition({0.f, 0.f});
        content->addChild(listMenu);

        for (size_t i = 0; i < items.size(); ++i) {
            const auto& entry = items[i];
            float y = totalH - (i * rowH) - (rowH / 2.f);

            std::string lineText = fmt::format("{} ID:{}", entry.name, entry.id);
            auto lbl = CCLabelBMFont::create(lineText.c_str(), "bigFont.fnt");
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setPosition({6.f, y});

            float maxTextW = viewW - 65.f;
            float baseScale = 0.34f;
            lbl->setScale(baseScale);
            if (lbl->getScaledContentSize().width > maxTextW) {
                lbl->setScale(baseScale * (maxTextW / lbl->getScaledContentSize().width));
            }
            content->addChild(lbl);

            auto viewSpr = ButtonSprite::create(STR_BTN_VIEW, "goldFont.fnt", "GJ_button_01.png", 0.5f);
            viewSpr->setScale(0.55f);
            auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(StartPosFinderPopup::onClickViewLevel));
            viewBtn->setTag(entry.id);
            viewBtn->setPosition({viewW - 28.f, y});
            listMenu->addChild(viewBtn);
        }

        m_scroll->moveToTop();
    }

public:
    static StartPosFinderPopup* create() {
        auto ret = new StartPosFinderPopup();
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

        auto spr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
        spr->setScale(0.45f);

        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(MyMenuLayer::onOpenStartPosFinder)
        );
        btn->setID("startpos-finder-btn"_spr);

        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        } else {
            auto newMenu = CCMenu::create();
            newMenu->setPosition({45.f, 45.f});
            newMenu->addChild(btn);
            this->addChild(newMenu);
        }

        return true;
    }

    void onOpenStartPosFinder(CCObject*) {
        if (auto popup = StartPosFinderPopup::create()) {
            popup->show();
        }
    }
};
