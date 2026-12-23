#pragma once

#include <string>
#include <string_view>

// Classification is intentionally pure. No disk access, shell calls or locale
// changes. The caller can give an already available shortcut target as a hint.
namespace desk {
namespace rules {
using View = std::wstring_view;

inline std::wstring lower(std::wstring s) {
    for (auto& c : s)
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c + (L'a' - L'A'));
    return s;
}

inline bool alnumAscii(wchar_t c) {
    return (c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9');
}

// Recognize "演示Agent" and "Agent工具", but not "Pageant" or "EAgentSvc".
// Chinese phrases may be embedded in a longer name.
inline bool word(View s, View keyword) {
    for (auto p = s.find(keyword); p != View::npos; p = s.find(keyword, p + 1)) {
        const auto end = p + keyword.size();
        if (p && alnumAscii(keyword.front()) && alnumAscii(s[p - 1])) continue;
        if (end < s.size() && alnumAscii(keyword.back()) && alnumAscii(s[end])) continue;
        return true;
    }
    return false;
}

inline const wchar_t* byName(View s) {
    static constexpr View games[] = {
        L"游戏", L"加速器", L"穿越火线", L"无畏契约", L"英雄联盟", L"三角洲行动",
        L"绝地求生", L"王者荣耀", L"原神", L"崩坏", L"绝区零", L"永劫无间",
        L"魔兽世界", L"守望先锋", L"炉石传说", L"我的世界", L"反恐精英", L"战网",
        L"steam", L"steamapps", L"steamlibrary", L"wegame", L"epic games",
        L"epicgameslauncher", L"paradox launcher", L"paradoxlauncher",
        L"riot client", L"riot games", L"riotclientservices", L"ea app", L"eadesktop",
        L"ubisoft connect", L"ubisoftconnect", L"uplay", L"battle.net", L"blizzard",
        L"gog galaxy", L"xbox", L"valorant", L"league of legends", L"crossfire",
        L"counter-strike", L"cs2", L"dota", L"dota2", L"minecraft", L"pubg",
        L"fortnite", L"genshin impact", L"rockstar games", L"hoyoplay"
    };
    static constexpr View agents[] = {
        L"agent", L"agents", L"智能体", L"ai", L"人工智能",
        L"chatgpt", L"openai", L"codex", L"claude", L"claudecode",
        L"cc switch", L"cc-switch", L"ccswitch", L"gemini", L"grok", L"antigravity",
        L"deepseek", L"copilot", L"openclaw", L"clawdbot", L"opencode", L"roo code",
        L"workbuddy", L"cursor", L"windsurf", L"trae", L"kiro", L"codebuddy",
        L"ollama", L"lm studio", L"cherry studio", L"cherrystudio", L"chatbox",
        L"perplexity", L"qwen", L"kimi", L"豆包", L"千问", L"腾讯元宝",
        L"aider", L"cline", L"coze", L"扣子", L"manus", L"open webui"
    };
    for (auto key : games) if (word(s, key)) return L"games";
    for (auto key : agents) if (word(s, key)) return L"agent";
    // Short or ambiguous product names need an exact match.
    if (s == L"pi" || s == L"orca") return L"agent";
    if (s == L"lol" || s == L"cf" || s == L"epic") return L"games";
    return nullptr;
}

inline bool runnable(View ext) {
    static constexpr View exts[] = {
        L".lnk", L".url", L".website", L".appref-ms", L".exe", L".com",
        L".msc", L".cmd", L".bat", L".cpl", L".msi", L".appx", L".msix"
    };
    for (auto x : exts) if (x == ext) return true;
    return false;
}

inline const wchar_t* byHint(View s) {
    if (s.empty()) return nullptr;
    static constexpr View schemes[] = {
        L"steam:", L"steamgame:", L"com.epicgames.launcher:", L"uplay:",
        L"battlenet:", L"wegame:", L"xbox:", L"ms-xbox:"
    };
    for (auto scheme : schemes) if (s.substr(0, scheme.size()) == scheme) return L"games";
    if (s.substr(0, 8) == L"https://" || s.substr(0, 7) == L"http://") {
        s.remove_prefix(s.find(L"//") + 2);
        return byName(s.substr(0, s.find_first_of(L"/?#:")));
    }
    if (s.find(L"\\steamapps\\common\\") != View::npos ||
        s.find(L"\\epic games\\") != View::npos) return L"games";
    // A folder like Documents\Codex should not affect unrelated programs.
    const auto sep = s.find_last_of(L"/\\");
    if (sep != View::npos) s.remove_prefix(sep + 1);
    if (!s.empty() && s.back() == L'"') s.remove_suffix(1);
    if (!s.empty() && s.front() == L'"') s.remove_prefix(1);
    const auto dot = s.rfind(L'.');
    if (dot != View::npos && runnable(s.substr(dot))) s = s.substr(0, dot);
    return byName(s);
}
} // namespace rules

inline std::wstring classify(const std::wstring& filename, bool directory,
                             const std::wstring& hint = L"") {
    const auto name = rules::lower(filename);
    rules::View stem(name);
    if (!directory) {
        const auto dot = stem.rfind(L'.');
        if (dot == rules::View::npos || !rules::runnable(stem.substr(dot))) return L"files";
        stem = stem.substr(0, dot);
    }
    if (auto group = rules::byName(stem)) return group;
    if (directory) return L"folders";
    if (auto group = rules::byHint(rules::lower(hint))) return group;
    return L"apps";
}
} // namespace desk
