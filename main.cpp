#define LANG_ES 1

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <matjson.hpp>
#include <vector>
#include <string>
#include <algorithm>
#include <cctype>

using namespace geode::prelude;

// Configuracion del repositorio en GitHub
static const std::string GH_OWNER = "gael2ian2-blip";
static const std::string GH_REPO  = "StartPos-Finder";
static const std::string GH_PATH  = "database.json";
// GitHub Actions reemplaza esto automaticamente usando el secreto DB_TOKEN:
static const std::string GH_TOKEN = "PEGA_TU_TOKEN_AQUI";

#if LANG_ES
    #define TXT_TAB_ROBTOP    "Niveles RobTop"
    #define TXT_TAB_POPULAR   "Mas Populares"
    #define TXT_TAB_RECENT    "Recientes"
    #define TXT_TAB_DEMONLIST "Demonlist"
    #define TXT_REVIEW_BTN    "Revisar"
    #define TXT_MOD_TITLE     "Moderacion"
    #define TXT_UNDER_REVIEW  "Tu nivel esta en revision"
    #define TXT_CONFIRM_ASK   "Quieres Ir Al Nivel?"
    #define TXT_YES           "Si"
    #define TXT_NO            "No"
    #define TXT_SUBMIT_TITLE  "Enviar Nivel StartPos"
    #define TXT_LEVEL_NAME    "Nombre del nivel"
    #define TXT_LEVEL_ID      "ID del nivel"
    #define TXT_SEND          "Enviar"
    #define TXT_SENT_BY       "{} a mandado nivel"
    #define TXT_ACCEPT        "Aceptar"
    #define TXT_DECLINE       "Declinar"
    #define TXT_NO_PENDING    "No hay niveles pendientes por revisar."
    #define TXT_ERR_LOAD      "No se pudo cargar el nivel. Revisa tu conexion o el ID."
    #define TXT_ERR_FIELDS    "Escribe un nombre y un ID valido."
#else
    #define TXT_TAB_ROBTOP    "RobTop Levels"
    #define TXT_TAB_POPULAR   "Most Popular"
    #define TXT_TAB_RECENT    "Recent"
    #define TXT_TAB_DEMONLIST "Demonlist"
    #define TXT_REVIEW_BTN    "Review"
    #define TXT_MOD_TITLE     "Moderation"
    #define TXT_UNDER_REVIEW  "Your level is under review"
    #define TXT_CONFIRM_ASK   "Do you want to go to the level?"
    #define TXT_YES           "Yes"
    #define TXT_NO            "No"
    #define TXT_SUBMIT_TITLE  "Submit StartPos Level"
    #define TXT_LEVEL_NAME    "Level name"
    #define TXT_LEVEL_ID      "Level ID"
    #define TXT_SEND          "Send"
    #define TXT_SENT_BY       "{} sent a level"
    #define TXT_ACCEPT        "Accept"
    #define TXT_DECLINE       "Decline"
    #define TXT_NO_PENDING    "No pending levels to review."
    #define TXT_ERR_LOAD      "Could not load the level. Check your connection or ID."
    #define TXT_ERR_FIELDS    "Enter a valid level name and ID."
#endif

struct StartPosLevel {
    std::string name;
    int id;
    std::string author = "RobTop";
    int views = 0;
};

// Niveles oficiales de RobTop + SubZero
static const std::vector<StartPosLevel> ROBTOP_LEVELS = {
    {"Stereo Madness StartPos", 89238359},
    {"Back On Track StartPos", 108450901},
    {"Polargeist StartPos", 130867122},
    {"Dry Out StartPos", 128611896},
    {"Base After Base StartPos", 94664459},
    {"Can't Let Go StartPos", 117872090},
    {"Jumper StartPos", 118616114},
    {"Time Machine StartPos", 117791095},
    {"Cycles StartPos", 105376710},
    {"xStep StartPos", 112797670},
    {"Clutterfunk StartPos", 95715150},
    {"Theory of Everything StartPos", 129026792},
    {"Electroman Adventures StartPos", 117947819},
    {"Clubstep StartPos", 94633050},
    {"Electrodynamix StartPos", 96279876},
    {"Hexagon Force StartPos", 92270584},
    {"Blast Processing StartPos", 122980179},
    {"Theory of Everything 2 StartPos", 111952995},
    {"Geometrical Dominator StartPos", 123978816},
    {"Deadlocked StartPos", 107151083},
    {"Fingerdash StartPos", 81987907},
    {"Dash StartPos", 113861546},
    {"Press Start StartPos", 123934593},
    {"Nock Em StartPos", 154312143}
};

// Top 10 Demonlist StartPos
static const std::vector<StartPosLevel> DEMONLIST_LEVELS = {
    {"#1 GRIEF StartPos", 109846614},
    {"#2 Artemis 13 StartPos", 148677686},
    {"#3 Society StartPos", 140708270},
    {"#4 Thinking Space II StartPos", 119589958},
    {"#5 Amethyst StartPos", 120037269},
    {"#6 Flamewall StartPos", 126326451},
    {"#7 Tidal Wave StartPos", 110866635},
    {"#8 Green Bullet StartPos", 143781107},
    {"#9 ORBIT StartPos", 129526440},
    {"#10 Antarctic Lights StartPos", 145196525}
};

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

static bool isModeratorUser() {
    std::string user = GJAccountManager::sharedState()->m_username;
    std::transform(user.begin(), user.end(), user.begin(), ::tolower);
    return user == "gael7soy" || user == "ian5soy";
}

class LevelOpenerHelper : public CCNode, public OnlineListDelegate {
protected:
    int m_targetID = 0;

public:
    static LevelOpenerHelper* get() {
        static LevelOpenerHelper* instance = nullptr;
        if (!instance) {
            instance = new LevelOpenerHelper();
            instance->retain();
        }
        return instance;
    }

    void openLevel(int levelID) {
        auto glm = GameLevelManager::sharedState();
        if (auto saved = glm->getSavedLevel(levelID)) {
            auto scene = LevelInfoLayer::scene(saved, false);
            CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.5f, scene));
            return;
        }
        m_targetID = levelID;
        glm->m_onlineListDelegate = this;
        auto searchObj = GJSearchObject::create(SearchType::Search, numToString(levelID));
        glm->getOnlineLevels(searchObj);
    }

    void loadListFinished(CCArray* levels, char const*) override {
        GameLevelManager::sharedState()->m_onlineListDelegate = nullptr;
        if (levels && levels->count() > 0) {
            if (auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(0))) {
                auto scene = LevelInfoLayer::scene(level, false);
                CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.5f, scene));
                return;
            }
        }
        FLAlertLayer::create("StartPos Finder", TXT_ERR_LOAD, "OK")->show();
    }

    void loadListFailed(char const*) override {
        GameLevelManager::sharedState()->m_onlineListDelegate = nullptr;
        FLAlertLayer::create("StartPos Finder", TXT_ERR_LOAD, "OK")->show();
    }

    void setupPageInfo(gd::string, char const*) override {}
};

// Ventana de revision exclusiva para Gael7Soy e Ian5Soy
class ModReviewPopup : public geode::Popup {
protected:
    std::vector<StartPosLevel> m_pending;
    std::function<void(int, bool)> m_onDecision;
    size_t m_index = 0;
    CCLabelBMFont* m_headerLabel = nullptr;
    CCLabelBMFont* m_nameLabel = nullptr;
    CCLabelBMFont* m_idLabel = nullptr;

    bool init(std::vector<StartPosLevel> pending, std::function<void(int, bool)> onDecision) {
        if (!Popup::init(330.f, 220.f)) return false;

        m_pending = std::move(pending);
        m_onDecision = std::move(onDecision);
        this->setTitle(TXT_MOD_TITLE);

        auto winSize = m_mainLayer->getContentSize();

        auto card = CCScale9Sprite::create("square02b_001.png");
        card->setColor({0, 0, 0});
        card->setOpacity(110);
        card->setContentSize({270.f, 155.f});
        card->setPosition({winSize.width / 2.f, winSize.height / 2.f - 10.f});
        m_mainLayer->addChild(card);

        m_headerLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_headerLabel->setScale(0.5f);
        m_headerLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f + 48.f});
        m_mainLayer->addChild(m_headerLabel);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        auto viewSpr = ButtonSprite::create("View", "goldFont.fnt", "GJ_button_04.png", 0.8f);
        viewSpr->setScale(0.65f);
        auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(ModReviewPopup::onView));
        viewBtn->setPosition({winSize.width / 2.f, winSize.height / 2.f + 16.f});
        menu->addChild(viewBtn);

        m_nameLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_nameLabel->setScale(0.45f);
        m_nameLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f - 14.f});
        m_mainLayer->addChild(m_nameLabel);

        m_idLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_idLabel->setScale(0.45f);
        m_idLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f - 34.f});
        m_mainLayer->addChild(m_idLabel);

        auto acceptSpr = ButtonSprite::create(TXT_ACCEPT, "goldFont.fnt", "GJ_button_01.png", 0.8f);
        acceptSpr->setScale(0.7f);
        auto acceptBtn = CCMenuItemSpriteExtra::create(acceptSpr, this, menu_selector(ModReviewPopup::onAccept));
        acceptBtn->setPosition({winSize.width / 2.f - 65.f, winSize.height / 2.f - 66.f});
        menu->addChild(acceptBtn);

        auto declineSpr = ButtonSprite::create(TXT_DECLINE, "goldFont.fnt", "GJ_button_06.png", 0.8f);
        declineSpr->setScale(0.7f);
        auto declineBtn = CCMenuItemSpriteExtra::create(declineSpr, this, menu_selector(ModReviewPopup::onDecline));
        declineBtn->setPosition({winSize.width / 2.f + 65.f, winSize.height / 2.f - 66.f});
        menu->addChild(declineBtn);

        this->refreshCard();
        return true;
    }

    void refreshCard() {
        if (m_pending.empty() || m_index >= m_pending.size()) {
            this->onClose(nullptr);
            FLAlertLayer::create("StartPos Finder", TXT_NO_PENDING, "OK")->show();
            return;
        }
        const auto& item = m_pending[m_index];
        m_headerLabel->setString(fmt::format(TXT_SENT_BY, item.author).c_str());
        m_headerLabel->limitLabelWidth(250.f, 0.5f, 0.2f);
        m_nameLabel->setString(item.name.c_str());
        m_nameLabel->limitLabelWidth(250.f, 0.45f, 0.2f);
        m_idLabel->setString(fmt::format("ID: {}", item.id).c_str());
    }

    void onView(CCObject*) {
        if (m_index < m_pending.size()) {
            LevelOpenerHelper::get()->openLevel(m_pending[m_index].id);
        }
    }

    void onAccept(CCObject*) {
        if (m_index < m_pending.size()) {
            int id = m_pending[m_index].id;
            m_pending.erase(m_pending.begin() + m_index);
            if (m_onDecision) m_onDecision(id, true);
            this->refreshCard();
        }
    }

    void onDecline(CCObject*) {
        if (m_index < m_pending.size()) {
            int id = m_pending[m_index].id;
            m_pending.erase(m_pending.begin() + m_index);
            if (m_onDecision) m_onDecision(id, false);
            this->refreshCard();
        }
    }

public:
    static ModReviewPopup* create(std::vector<StartPosLevel> pending, std::function<void(int, bool)> onDecision) {
        auto ret = new ModReviewPopup();
        if (ret->init(std::move(pending), std::move(onDecision))) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// Ventana del boton "+" para mandar nivel a revision
class SubmitLevelPopup : public geode::Popup {
protected:
    TextInput* m_nameInput = nullptr;
    TextInput* m_idInput = nullptr;
    std::function<void(std::string, int)> m_onSubmit;

    bool init(std::function<void(std::string, int)> onSubmit) {
        if (!Popup::init(300.f, 195.f)) return false;

        m_onSubmit = std::move(onSubmit);
        this->setTitle(TXT_SUBMIT_TITLE);

        auto winSize = m_mainLayer->getContentSize();

        m_nameInput = TextInput::create(240.f, TXT_LEVEL_NAME);
        m_nameInput->setPosition({winSize.width / 2.f, winSize.height / 2.f + 22.f});
        m_mainLayer->addChild(m_nameInput);

        m_idInput = TextInput::create(240.f, TXT_LEVEL_ID);
        m_idInput->setCommonFilter(CommonFilter::Uint);
        m_idInput->setPosition({winSize.width / 2.f, winSize.height / 2.f - 18.f});
        m_mainLayer->addChild(m_idInput);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu);

        auto sendSpr = ButtonSprite::create(TXT_SEND, "goldFont.fnt", "GJ_button_01.png", 0.8f);
        sendSpr->setScale(0.75f);
        auto sendBtn = CCMenuItemSpriteExtra::create(sendSpr, this, menu_selector(SubmitLevelPopup::onSend));
        sendBtn->setPosition({winSize.width / 2.f, winSize.height / 2.f - 62.f});
        menu->addChild(sendBtn);

        return true;
    }

    void onSend(CCObject*) {
        std::string name = m_nameInput->getString();
        std::string idStr = m_idInput->getString();
        int id = geode::utils::numFromString<int>(idStr).unwrapOr(0);

        if (name.empty() || id <= 0) {
            FLAlertLayer::create("StartPos Finder", TXT_ERR_FIELDS, "OK")->show();
            return;
        }

        if (m_onSubmit) m_onSubmit(name, id);
        this->onClose(nullptr);
    }

public:
    static SubmitLevelPopup* create(std::function<void(std::string, int)> onSubmit) {
        auto ret = new SubmitLevelPopup();
        if (ret->init(std::move(onSubmit))) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// Ventana principal StartPos Finder
class StartPosPopup : public geode::Popup {
protected:
    enum class Tab { RobTop, Popular, Recent, Demonlist };
    Tab m_currentTab = Tab::RobTop;

    ScrollLayer* m_scroll = nullptr;
    CCLabelBMFont* m_reviewBanner = nullptr;
    CCMenuItemSpriteExtra* m_tabRobTopBtn = nullptr;
    CCMenuItemSpriteExtra* m_tabPopularBtn = nullptr;
    CCMenuItemSpriteExtra* m_tabRecentBtn = nullptr;
    CCMenuItemSpriteExtra* m_tabDemonlistBtn = nullptr;

    std::vector<StartPosLevel> m_approvedLevels;
    std::vector<StartPosLevel> m_pendingLevels;
    std::string m_fileSha;

    async::TaskHolder<web::WebResponse> m_fetchListener;
    async::TaskHolder<web::WebResponse> m_pushListener;

    bool init() {
        if (!Popup::init(450.f, 265.f)) return false;

        this->setTitle("StartPos Finder");
        auto winSize = m_mainLayer->getContentSize();

        this->loadLocalPending();

        // Banner superior: "Tu nivel esta en revision"
        m_reviewBanner = CCLabelBMFont::create(TXT_UNDER_REVIEW, "goldFont.fnt");
        m_reviewBanner->setScale(0.45f);
        m_reviewBanner->setPosition({winSize.width / 2.f + 50.f, winSize.height - 46.f});
        m_reviewBanner->setVisible(Mod::get()->getSavedValue<bool>("has-level-in-review", false));
        m_mainLayer->addChild(m_reviewBanner);

        // Caja de la lista principal a la derecha
        float listW = 285.f;
        float listH = 165.f;
        float listCenterX = winSize.width / 2.f + 55.f;
        float listCenterY = winSize.height / 2.f - 10.f;

        auto bg = CCScale9Sprite::create("square02b_001.png");
        bg->setColor({0, 0, 0});
        bg->setOpacity(115);
        bg->setContentSize({listW, listH});
        bg->setPosition({listCenterX, listCenterY});
        bg->setZOrder(1);
        m_mainLayer->addChild(bg);

        m_scroll = ScrollLayer::create({listW - 10.f, listH - 10.f});
        m_scroll->setPosition({listCenterX - (listW - 10.f) / 2.f, listCenterY - (listH - 10.f) / 2.f});
        m_scroll->setZOrder(2);
        m_scroll->m_cutContent = true;
        m_mainLayer->addChild(m_scroll);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setZOrder(10);
        m_mainLayer->addChild(menu);

        // 4 Pestanas a la izquierda (igual que el diseno)
        float tabX = 72.f;
        m_tabRobTopBtn    = this->createTabButton(TXT_TAB_ROBTOP, Tab::RobTop, {tabX, winSize.height / 2.f + 46.f});
        m_tabPopularBtn   = this->createTabButton(TXT_TAB_POPULAR, Tab::Popular, {tabX, winSize.height / 2.f + 12.f});
        m_tabRecentBtn    = this->createTabButton(TXT_TAB_RECENT, Tab::Recent, {tabX, winSize.height / 2.f - 22.f});
        m_tabDemonlistBtn = this->createTabButton(TXT_TAB_DEMONLIST, Tab::Demonlist, {tabX, winSize.height / 2.f - 56.f});

        menu->addChild(m_tabRobTopBtn);
        menu->addChild(m_tabPopularBtn);
        menu->addChild(m_tabRecentBtn);
        menu->addChild(m_tabDemonlistBtn);

        // Boton "+" limpio abajo a la derecha
        auto plusSpr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        plusSpr->setScale(0.68f);
        auto plusBtn = CCMenuItemSpriteExtra::create(plusSpr, this, menu_selector(StartPosPopup::onPlusClicked));
        plusBtn->setPosition({winSize.width - 26.f, 24.f});
        menu->addChild(plusBtn);

        // Boton de revision exclusivo para Gael7Soy e Ian5Soy
        if (isModeratorUser()) {
            auto modSpr = ButtonSprite::create(TXT_REVIEW_BTN, "goldFont.fnt", "GJ_button_05.png", 0.8f);
            modSpr->setScale(0.46f);
            auto modBtn = CCMenuItemSpriteExtra::create(modSpr, this, menu_selector(StartPosPopup::onOpenReview));
            modBtn->setPosition({tabX, 24.f});
            menu->addChild(modBtn);
        }

        this->populateList();
        this->fetchDatabaseFromGitHub();
        return true;
    }

    CCMenuItemSpriteExtra* createTabButton(const char* text, Tab tab, CCPoint pos) {
        auto spr = ButtonSprite::create(text, "goldFont.fnt", "GJ_button_04.png", 0.8f);
        spr->setScale(0.42f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(StartPosPopup::onTabSelected));
        btn->setTag(static_cast<int>(tab));
        btn->setPosition(pos);
        return btn;
    }

    void onTabSelected(CCObject* sender) {
        m_currentTab = static_cast<Tab>(sender->getTag());
        this->populateList();
    }

    void populateList() {
        m_scroll->m_contentLayer->removeAllChildrenWithCleanup(true);

        std::vector<StartPosLevel> listToShow;
        if (m_currentTab == Tab::RobTop) {
            listToShow = ROBTOP_LEVELS;
        } else if (m_currentTab == Tab::Demonlist) {
            listToShow = DEMONLIST_LEVELS;
        } else if (m_currentTab == Tab::Recent) {
            listToShow = m_approvedLevels;
            std::reverse(listToShow.begin(), listToShow.end());
        } else {
            listToShow = m_approvedLevels;
            std::sort(listToShow.begin(), listToShow.end(), [](const StartPosLevel& a, const StartPosLevel& b) {
                return a.views > b.views;
            });
        }

        float viewWidth = m_scroll->getContentSize().width;
        float viewHeight = m_scroll->getContentSize().height;
        float rowHeight = 34.f;
        float bottomPadding = 24.f;
        float totalHeight = std::max(viewHeight, rowHeight * static_cast<float>(listToShow.size()) + bottomPadding);
        m_scroll->m_contentLayer->setContentSize({viewWidth, totalHeight});

        for (size_t i = 0; i < listToShow.size(); ++i) {
            const auto& lvl = listToShow[i];
            float yPos = totalHeight - (rowHeight * i) - (rowHeight / 2.f);

            auto infoStr = fmt::format("{} ID:{}", lvl.name, lvl.id);
            auto infoLabel = CCLabelBMFont::create(infoStr.c_str(), "bigFont.fnt");
            infoLabel->setScale(0.32f);
            infoLabel->setAnchorPoint({0.f, 0.5f});
            infoLabel->setPosition({8.f, yPos});
            infoLabel->limitLabelWidth(195.f, 0.32f, 0.14f);
            m_scroll->m_contentLayer->addChild(infoLabel);

            auto rowMenu = CCMenu::create();
            rowMenu->setPosition({0.f, 0.f});
            m_scroll->m_contentLayer->addChild(rowMenu);

            auto viewSpr = ButtonSprite::create("View", "goldFont.fnt", "GJ_button_01.png", 0.8f);
            viewSpr->setScale(0.52f);

            auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(StartPosPopup::onViewClicked));
            viewBtn->setTag(lvl.id);
            viewBtn->setPosition({viewWidth - 34.f, yPos});
            rowMenu->addChild(viewBtn);
        }

        m_scroll->moveToTop();
    }

    void onViewClicked(CCObject* sender) {
        int levelID = sender->getTag();

        geode::createQuickPopup(
            "StartPos Finder",
            TXT_CONFIRM_ASK,
            TXT_NO, TXT_YES,
            [this, levelID](auto, bool btn2) {
                if (btn2) {
                    this->incrementLevelViews(levelID);
                    LevelOpenerHelper::get()->openLevel(levelID);
                }
            }
        );
    }

    void saveLocalPending() {
        matjson::Value arr = matjson::Value::array();
        for (const auto& p : m_pendingLevels) {
            arr.push(matjson::makeObject({
                {"name", p.name},
                {"id", p.id},
                {"author", p.author}
            }));
        }
        Mod::get()->setSavedValue("local-pending-levels", arr.dump());
    }

    void loadLocalPending() {
        std::string raw = Mod::get()->getSavedValue<std::string>("local-pending-levels", "[]");
        if (auto parsed = matjson::parse(raw)) {
            auto arr = parsed.unwrap();
            if (arr.isArray()) {
                m_pendingLevels.clear();
                for (const auto& item : arr.asArray().unwrap()) {
                    m_pendingLevels.push_back({
                        item["name"].asString().unwrapOr(""),
                        static_cast<int>(item["id"].asInt().unwrapOr(0)),
                        item["author"].asString().unwrapOr("Player"),
                        0
                    });
                }
            }
        }
    }

    void onPlusClicked(CCObject*) {
        SubmitLevelPopup::create([this](std::string name, int id) {
            std::string author = GJAccountManager::sharedState()->m_username;
            if (author.empty()) author = "Player";

            m_pendingLevels.push_back({name, id, author, 0});
            this->saveLocalPending();

            Mod::get()->setSavedValue("has-level-in-review", true);
            if (m_reviewBanner) m_reviewBanner->setVisible(true);

            this->saveDatabaseToGitHub();

            if (isModeratorUser()) {
                this->onOpenReview(nullptr);
            }
        })->show();
    }

    void onOpenReview(CCObject*) {
        if (m_pendingLevels.empty()) {
            FLAlertLayer::create("StartPos Finder", TXT_NO_PENDING, "OK")->show();
            return;
        }

        ModReviewPopup::create(m_pendingLevels, [this](int levelID, bool accepted) {
            auto it = std::find_if(m_pendingLevels.begin(), m_pendingLevels.end(), [levelID](const StartPosLevel& l) {
                return l.id == levelID;
            });
            if (it != m_pendingLevels.end()) {
                if (accepted) {
                    m_approvedLevels.push_back(*it);
                }
                m_pendingLevels.erase(it);
                this->saveLocalPending();

                if (m_pendingLevels.empty()) {
                    Mod::get()->setSavedValue("has-level-in-review", false);
                    if (m_reviewBanner) m_reviewBanner->setVisible(false);
                }

                this->populateList();
                this->saveDatabaseToGitHub();
            }
        })->show();
    }

    void incrementLevelViews(int levelID) {
        bool changed = false;
        for (auto& lvl : m_approvedLevels) {
            if (lvl.id == levelID) {
                lvl.views += 1;
                changed = true;
                break;
            }
        }
        if (changed) {
            this->saveDatabaseToGitHub();
        }
    }

    void fetchDatabaseFromGitHub() {
        std::string url = fmt::format("https://api.github.com/repos/{}/{}/contents/{}", GH_OWNER, GH_REPO, GH_PATH);
        auto req = web::WebRequest();
        req.userAgent("StartPosFinder-GeodeMod");
        if (GH_TOKEN != "PEGA_TU_TOKEN_AQUI") {
            req.header("Authorization", fmt::format("Bearer {}", GH_TOKEN));
        }

        m_fetchListener.spawn(
            req.get(url),
            [this](web::WebResponse res) {
                if (!res.ok()) return;
                auto jsonRes = res.json();
                if (!jsonRes) return;
                auto root = jsonRes.unwrap();

                m_fileSha = root["sha"].asString().unwrapOr("");
                std::string encoded = root["content"].asString().unwrapOr("");
                std::string decoded = base64Decode(encoded);

                auto dbRes = matjson::parse(decoded);
                if (!dbRes) return;
                auto db = dbRes.unwrap();

                m_approvedLevels.clear();
                if (db["approved"].isArray()) {
                    for (const auto& item : db["approved"].asArray().unwrap()) {
                        m_approvedLevels.push_back({
                            item["name"].asString().unwrapOr(""),
                            static_cast<int>(item["id"].asInt().unwrapOr(0)),
                            item["author"].asString().unwrapOr("Player"),
                            static_cast<int>(item["views"].asInt().unwrapOr(0))
                        });
                    }
                }

                if (db["pending"].isArray()) {
                    auto remotePending = db["pending"].asArray().unwrap();
                    if (!remotePending.empty()) {
                        m_pendingLevels.clear();
                        for (const auto& item : remotePending) {
                            m_pendingLevels.push_back({
                                item["name"].asString().unwrapOr(""),
                                static_cast<int>(item["id"].asInt().unwrapOr(0)),
                                item["author"].asString().unwrapOr("Player"),
                                0
                            });
                        }
                        this->saveLocalPending();
                    }
                }

                if (m_currentTab == Tab::Recent || m_currentTab == Tab::Popular) {
                    this->populateList();
                }

                if (isModeratorUser() && !m_pendingLevels.empty()) {
                    this->onOpenReview(nullptr);
                }
            }
        );
    }

    void saveDatabaseToGitHub() {
        if (GH_TOKEN == "PEGA_TU_TOKEN_AQUI" || m_fileSha.empty()) return;

        matjson::Value db = matjson::makeObject({
            {"pending", matjson::Value::array()},
            {"approved", matjson::Value::array()}
        });

        for (const auto& p : m_pendingLevels) {
            db["pending"].push(matjson::makeObject({
                {"name", p.name},
                {"id", p.id},
                {"author", p.author}
            }));
        }

        for (const auto& a : m_approvedLevels) {
            db["approved"].push(matjson::makeObject({
                {"name", a.name},
                {"id", a.id},
                {"author", a.author},
                {"views", a.views}
            }));
        }

        std::string encodedContent = base64Encode(db.dump());
        matjson::Value payload = matjson::makeObject({
            {"message", "Update StartPos Finder database"},
            {"content", encodedContent},
            {"sha", m_fileSha}
        });

        std::string url = fmt::format("https://api.github.com/repos/{}/{}/contents/{}", GH_OWNER, GH_REPO, GH_PATH);
        auto req = web::WebRequest();
        req.userAgent("StartPosFinder-GeodeMod");
        req.header("Authorization", fmt::format("Bearer {}", GH_TOKEN));
        req.bodyJSON(payload);

        m_pushListener.spawn(
            req.put(url),
            [this](web::WebResponse res) {
                if (res.ok()) {
                    if (auto jsonRes = res.json()) {
                        auto root = jsonRes.unwrap();
                        m_fileSha = root["content"]["sha"].asString().unwrapOr(m_fileSha);
                    }
                }
            }
        );
    }

public:
    static StartPosPopup* create() {
        auto ret = new StartPosPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(StartPosMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (auto bottomMenu = this->getChildByID("bottom-menu")) {
            auto spr = CircleButtonSprite::createWithSpriteFrameName(
                "edit_eStartPosBtn_001.png",
                1.f,
                CircleBaseColor::Green,
                CircleBaseSize::MediumAlt
            );

            auto btn = CCMenuItemSpriteExtra::create(
                spr,
                this,
                menu_selector(StartPosMenuLayer::onStartPosFinder)
            );
            btn->setID("startpos-finder-btn"_spr);

            bottomMenu->addChild(btn);
            bottomMenu->updateLayout();
        }

        return true;
    }

    void onStartPosFinder(CCObject*) {
        StartPosPopup::create()->show();
    }
};
