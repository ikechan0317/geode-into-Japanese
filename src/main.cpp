#include <Geode/Geode.hpp>
#include <Geode/modify/FLAlertLayer.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "Text.hpp"

using namespace geode::prelude;

namespace {

// resources/ja.json を最初の1回だけ読み込む
std::vector<std::pair<std::string, std::string>> const& translations() {
    static auto const list = [] {
        std::vector<std::pair<std::string, std::string>> out;
        auto res = file::readJson(Mod::get()->getResourcesDir() / "ja.json");
        if (res.isErr()) {
            log::error("ja.json を読み込めません: {}", res.unwrapErr());
            return out;
        }
        auto json = res.unwrap();
        for (auto const& item : json) {
            auto en = item["en"].asString().unwrapOr("");
            auto text = item["ja"].asString().unwrapOr("");
            if (!en.empty() && !text.empty()) out.emplace_back(en, text);
        }
        return out;
    }();
    return list;
}

// 英語の説明の書き出しが一致する訳を返す（複数あれば長い方）
std::string findTranslation(std::string const& desc) {
    auto const text = ja::normalize(desc);
    std::string const* best = nullptr;
    size_t bestLen = 0;
    for (auto const& [en, translated] : translations()) {
        if (en.size() > bestLen && text.starts_with(en)) {
            best = &translated;
            bestLen = en.size();
        }
    }
    return best ? *best : std::string();
}

// 日本語訳を表示するポップアップ
// GDのビットマップフォントには日本語が無いので、端末のフォントで描く(CCLabelTTF)
class JapanesePopup : public Popup {
protected:
    bool init(std::string const& title, std::string const& text) {
        if (!Popup::init(400.f, 270.f)) return false;

        this->setTitle(title.empty() ? std::string("Info") : title);

        auto const size = CCSize { 360.f, 200.f };
        auto const fontSize = std::clamp(
            static_cast<float>(Mod::get()->getSettingValue<int64_t>("font-size")), 9.f, 20.f
        );

        auto back = CCLayerColor::create({ 0, 0, 0, 100 }, size.width + 10.f, size.height + 10.f);
        back->ignoreAnchorPointForPosition(false);
        m_mainLayer->addChildAtPosition(back, Anchor::Center, { 0.f, -14.f });

        auto const wrapped = ja::wrap(text, (size.width - 12.f) / fontSize);
        auto label = CCLabelTTF::create(
            wrapped.c_str(), "sans-serif", fontSize, CCSize { 0.f, 0.f }, kCCTextAlignmentLeft
        );
        if (!label) return false;

        // 端末のフォントが想定より広い場合は縮めて収める
        auto const raw = label->getContentSize();
        auto const scale = std::min(1.f, (size.width - 8.f) / std::max(raw.width, 1.f));
        label->setScale(scale);

        auto const height = std::max(size.height, raw.height * scale + 8.f);
        auto scroll = ScrollLayer::create(size);
        scroll->m_contentLayer->setContentSize({ size.width, height });
        label->setAnchorPoint({ 0.f, 1.f });
        label->setPosition({ 4.f, height - 4.f });
        scroll->m_contentLayer->addChild(label);
        m_mainLayer->addChildAtPosition(scroll, Anchor::Center, { 0.f, -14.f });
        scroll->scrollToTop();

        return true;
    }

public:
    static JapanesePopup* create(std::string const& title, std::string const& text) {
        auto ret = new JapanesePopup();
        if (ret->init(title, text)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

} // namespace

// トリガーの「i」ボタンなどで出る説明は、すべて FLAlertLayer を通る
class $modify(JapaneseAlertLayer, FLAlertLayer) {
    struct Fields {
        std::string title;
        std::string japanese;
    };

    bool init(
        FLAlertLayerProtocol* delegate, char const* title, std::string desc,
        char const* btn1, char const* btn2, float width, bool scroll,
        float height, float textScale
    ) {
        std::string const english = desc;

        if (!FLAlertLayer::init(delegate, title, desc, btn1, btn2, width, scroll, height, textScale)) {
            return false;
        }

        // エディターの中の、ボタンが1つの説明ポップアップだけが対象
        if (btn2 || !LevelEditorLayer::get() || !m_buttonMenu) return true;

        auto japanese = findTranslation(english);
        if (japanese.empty()) {
            if (Mod::get()->getSettingValue<bool>("log-missing")) {
                log::info("未翻訳: [{}] {}", title ? title : "", english);
            }
            return true;
        }

        m_fields->title = title ? title : "";
        m_fields->japanese = std::move(japanese);
        this->addJapaneseButton();
        return true;
    }

    void addJapaneseButton() {
        auto children = m_buttonMenu->getChildren();
        if (!children || children->count() == 0) return;
        auto ok = static_cast<CCNode*>(children->objectAtIndex(0));

        auto sprite = ButtonSprite::create("JP");
        sprite->setScale(.7f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(JapaneseAlertLayer::onJapanese)
        );
        button->setPosition({
            ok->getPositionX() + ok->getScaledContentSize().width / 2.f
                + button->getScaledContentSize().width / 2.f + 10.f,
            ok->getPositionY()
        });
        button->setID("japanese-button"_spr);
        m_buttonMenu->addChild(button);
    }

    void onJapanese(CCObject*) {
        this->openJapanese();
    }

    void openJapanese() {
        if (auto popup = JapanesePopup::create(m_fields->title, m_fields->japanese)) {
            popup->show();
        }
    }

    void show() {
        FLAlertLayer::show();
        if (!m_fields->japanese.empty() && Mod::get()->getSettingValue<bool>("auto-show")) {
            this->openJapanese();
        }
    }
};
