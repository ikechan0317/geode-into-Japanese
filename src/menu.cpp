// GDのメニューの英語を日本語にする（試験版）
// 表示中の画面を定期的に調べ、辞書と完全一致した文字だけ置き換える
#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>

#include <algorithm>
#include <cctype>
#include <string>
#include <unordered_map>
#include <unordered_set>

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

// 「Attempts: 12」のような形は項目名だけ訳す
std::string lookup(std::string const& english) {
    auto const& dict = dictionary();
    if (auto it = dict.find(english); it != dict.end()) return it->second;
    auto const colon = english.find(": ");
    if (colon != std::string::npos) {
        if (auto it = dict.find(english.substr(0, colon)); it != dict.end()) {
            return it->second + english.substr(colon);
        }
    }
    return {};
}

// 英字を含む未翻訳の文字を、同じものは1回だけログに出す
bool logMissing(std::string const& text) {
    static std::unordered_set<std::string> seen;
    if (!Mod::get()->getSettingValue<bool>("log-missing")) return false;
    bool const hasAlpha = std::any_of(text.begin(), text.end(), [](unsigned char c) {
        return c < 0x80 && std::isalpha(c);
    });
    bool const ascii = std::all_of(text.begin(), text.end(), [](unsigned char c) { return c < 0x80; });
    return hasAlpha && ascii && seen.insert(text).second;
}

void translateTree(CCNode* node) {
    if (!node || !node->isVisible()) return;
    // 入力欄とゲーム内オブジェクトは調べない
    if (typeinfo_cast<CCTextInputNode*>(node) || typeinfo_cast<CCSpriteBatchNode*>(node)) return;

    if (auto label = typeinfo_cast<CCLabelBMFont*>(node)) {
        std::string const english = label->getString();
        auto const japanese = lookup(english);
        if (!japanese.empty()) {
            // 元の大きさからはみ出さないように縮める
            auto const before = label->getContentSize();
            auto const scaleX = label->getScaleX();
            auto const scaleY = label->getScaleY();
            label->setFntFile("japanese.fnt"_spr);
            label->setString(japanese.c_str());
            auto const after = label->getContentSize();
            if (after.width > 0.f && after.height > 0.f) {
                auto const fit = std::min({
                    1.f, before.width / after.width, before.height / after.height
                });
                label->setScaleX(scaleX * fit);
                label->setScaleY(scaleY * fit);
            }
        }
        else if (logMissing(english)) {
            log::info("未翻訳(メニュー): {}", english);
        }
        return;
    }

    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
        translateTree(child);
    }
}

} // namespace

class $modify(JapaneseScheduler, CCScheduler) {
    void update(float dt) {
        CCScheduler::update(dt);
        static float elapsed = 0.f;
        elapsed += dt;
        if (elapsed < 0.2f) return;
        elapsed = 0.f;
        if (!Mod::get()->getSettingValue<bool>("translate-menu")) return;
        translateTree(CCDirector::sharedDirector()->getRunningScene());
    }
};
