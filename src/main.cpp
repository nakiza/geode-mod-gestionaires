#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class ModListPopup : public Popup {
protected:
    std::vector<std::pair<Mod*, CCMenuItemToggler*>> m_rows;

    bool init() {
        if (!Popup::init(360.f, 270.f)) return false;
        this->setTitle("Supprimer des mods");

        std::vector<Mod*> mods;
        for (auto mod : Loader::get()->getAllMods()) {
            // on ne propose ni Geode, ni ce mod, ni les mods déjà supprimés
            if (mod->isInternal() || mod == Mod::get() || mod->isUninstalled()) continue;
            mods.push_back(mod);
        }
        std::sort(mods.begin(), mods.end(), [](Mod* a, Mod* b) {
            return string::toLower(std::string(a->getName())) < string::toLower(std::string(b->getName()));
        });

        auto scroll = ScrollLayer::create(CCSize{320.f, 180.f});
        scroll->setPosition({20.f, 48.f});
        float rowH = 30.f;
        float height = std::max(180.f, rowH * mods.size());
        scroll->m_contentLayer->setContentSize({320.f, height});

        float y = height - rowH / 2;
        for (auto mod : mods) {
            auto menu = CCMenu::create();
            menu->setPosition({0.f, 0.f});
            auto box = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(ModListPopup::onToggle), .6f
            );
            box->setPosition({18.f, y});
            menu->addChild(box);
            scroll->m_contentLayer->addChild(menu);

            auto label = CCLabelBMFont::create(std::string(mod->getName()).c_str(), "bigFont.fnt");
            label->setAnchorPoint({0.f, .5f});
            label->setPosition({38.f, y});
            label->limitLabelWidth(270.f, .5f, .1f);
            scroll->m_contentLayer->addChild(label);

            m_rows.push_back({mod, box});
            y -= rowH;
        }
        m_mainLayer->addChild(scroll);
        scroll->scrollToTop();

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Supprimer"), this, menu_selector(ModListPopup::onDelete)
        );
        button->setPosition({180.f, 25.f});
        m_buttonMenu->addChild(button);
        return true;
    }

    void onToggle(CCObject*) {}

    void onDelete(CCObject*) {
        std::vector<Mod*> selected;
        for (auto& [mod, box] : m_rows) {
            if (box->isToggled()) selected.push_back(mod);
        }
        if (selected.empty()) {
            FLAlertLayer::create("Info", "Coche au moins un mod.", "OK")->show();
            return;
        }

        createQuickPopup(
            "Confirmer",
            fmt::format(
                "Supprimer {} mod(s) ? Les mods qui en dépendent peuvent ne plus fonctionner.",
                selected.size()
            ),
            "Annuler", "Supprimer",
            [this, self = Ref(this), selected](auto, bool yes) {
                if (!yes) return;
                int errors = 0;
                for (auto mod : selected) {
                    if (auto res = mod->uninstall(); res.isErr()) {
                        log::error("{}: {}", mod->getID(), res.unwrapErr());
                        errors++;
                    }
                }
                this->onClose(nullptr);
                createQuickPopup(
                    "Terminé",
                    fmt::format("{} supprimé(s), {} erreur(s). Redémarrer maintenant ?",
                        selected.size() - errors, errors),
                    "Plus tard", "Redémarrer",
                    [](auto, bool restart) {
                        if (restart) utils::game::restart(true);
                    }
                );
            }
        );
    }

public:
    static ModListPopup* create() {
        auto ret = new ModListPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(ManagerMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Mods X"), this, menu_selector(ManagerMenuLayer::onManager)
        );
        button->setScale(.7f);
        button->m_baseScale = .7f;

        auto menu = CCMenu::create();
        auto size = CCDirector::get()->getWinSize();
        menu->setPosition({55.f, size.height - 60.f});
        menu->addChild(button);
        this->addChild(menu, 10);
        return true;
    }

    void onManager(CCObject*) {
        ModListPopup::create()->show();
    }
};
