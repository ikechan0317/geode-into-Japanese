// GDのメニューの英語を日本語にする（試験版）
// 画面を作った後に文字を調べ、辞書と完全一致したものだけ置き換える
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/modify/VideoOptionsLayer.hpp>
#include <Geode/modify/MoreOptionsLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>

#include <algorithm>
#include <string>
#include <unordered_map>

using namespace geode::prelude;

namespace {

std::unordered_map<std::string, std::string> const& dictionary() {
    static auto const map = [] {
        std::unordered_map<std::string, std::string> out;
        auto res = file::readJson(Mod::get()->getResourcesDir() / "menu.json");
        if (res.isErr()) {
            log::error("menu.json を読み込めません: {}", res.unwrapErr());
            return out;
        }
        auto json = res.unwrap();
        for (auto const& item : json) {
            auto en = item["en"].asString().unwrapOr("");
            auto ja = item["ja"].asString().unwrapOr("");
            if (!en.empty() && !ja.empty()) out.emplace(en, ja);
        }
        return out;
    }();
    return map;
}

void translateTree(CCNode* node) {
    if (!node) return;

    if (auto label = typeinfo_cast<CCLabelBMFont*>(node)) {
        std::string const english = label->getString();
        auto it = dictionary().find(english);
        if (it != dictionary().end()) {
            // 元の大きさからはみ出さないように縮める
            auto const before = label->getContentSize();
            auto const scaleX = label->getScaleX();
            auto const scaleY = label->getScaleY();
            label->setFntFile("japanese.fnt"_spr);
            label->setString(it->second.c_str());
            auto const after = label->getContentSize();
            if (after.width > 0.f && after.height > 0.f) {
                auto const fit = std::min({
                    1.f, before.width / after.width, before.height / after.height
                });
                label->setScaleX(scaleX * fit);
                label->setScaleY(scaleY * fit);
            }
        }
        else if (!english.empty() && Mod::get()->getSettingValue<bool>("log-missing")) {
            log::info("未翻訳(メニュー): {}", english);
        }
        return;
    }

    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
        translateTree(child);
    }
}

void translateScreen(CCNode* screen) {
    if (Mod::get()->getSettingValue<bool>("translate-menu")) translateTree(screen);
}

} // namespace

class $modify(JapaneseMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        translateScreen(this);
        return true;
    }
};

class $modify(JapanesePauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        translateScreen(this);
    }
};

class $modify(JapaneseEditorPauseLayer, EditorPauseLayer) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorPauseLayer::init(layer)) return false;
        translateScreen(this);
        return true;
    }
};

class $modify(JapaneseOptionsLayer, OptionsLayer) {
    void customSetup() {
        OptionsLayer::customSetup();
        translateScreen(this);
    }
};

class $modify(JapaneseVideoOptionsLayer, VideoOptionsLayer) {
    bool init() {
        if (!VideoOptionsLayer::init()) return false;
        translateScreen(this);
        return true;
    }
};

class $modify(JapaneseMoreOptionsLayer, MoreOptionsLayer) {
    bool init() {
        if (!MoreOptionsLayer::init()) return false;
        translateScreen(this);
        return true;
    }
};

class $modify(JapaneseEndLevelLayer, EndLevelLayer) {
    void customSetup() {
        EndLevelLayer::customSetup();
        translateScreen(this);
    }
};
