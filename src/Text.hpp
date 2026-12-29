#pragma once
// ゲームに依存しない文字列処理（照合と日本語の折り返し）

#include <string>
#include <string_view>

namespace ja {

// 色タグ(<cg> や </c>)を除き、小文字にして、改行や連続する空白を1つにまとめる
inline std::string normalize(std::string_view in) {
    std::string out;
    bool space = false;
    for (size_t i = 0; i < in.size(); ++i) {
        char c = in[i];
        if (c == '<') {
            auto end = in.find('>', i);
            if (end != std::string_view::npos && end - i <= 6) {
                i = end;
                continue;
            }
        }
        if (c == ' ' || c == '\n' || c == '\r' || c == '\t') {
            space = !out.empty();
            continue;
        }
        if (space) {
            out += ' ';
            space = false;
        }
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        out += c;
    }
    return out;
}

// 全角を1、半角を0.55として maxWidth で折り返す。英単語は途中で切らない。
inline std::string wrap(std::string_view in, float maxWidth) {
    auto isKinsoku = [](std::string_view t) {
        return t == "、" || t == "。" || t == "）" || t == "」" || t == "："
            || t == ")" || t == "." || t == ",";
    };

    std::string out;
    float width = 0.f;
    size_t i = 0;
    while (i < in.size()) {
        auto c = static_cast<unsigned char>(in[i]);
        if (c == '\n') {
            out += '\n';
            width = 0.f;
            ++i;
            continue;
        }

        size_t len = 1;
        float w = 0.55f;
        if (c >= 0x80) {
            // UTF-8 の1文字
            len = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
            w = 1.f;
        }
        else if (c != ' ') {
            // 半角の単語はまとめて扱う
            while (i + len < in.size()) {
                auto n = static_cast<unsigned char>(in[i + len]);
                if (n >= 0x80 || n == ' ' || n == '\n') break;
                ++len;
            }
            w = 0.55f * len;
        }

        auto token = in.substr(i, len);
        i += len;

        if (width > 0.f && width + w > maxWidth && !isKinsoku(token)) {
            out += '\n';
            width = 0.f;
            if (token == " ") continue;
        }
        out += token;
        width += w;
    }
    return out;
}

} // namespace ja
