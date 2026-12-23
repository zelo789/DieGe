#include "src/classify.h"
#include <cstdio>

int main() {
    struct Case {
        const wchar_t* name;
        bool isDir;
        const wchar_t* group;
        const wchar_t* hint = L"";
    };
    const Case cases[] = {
        {L"英雄联盟.lnk", false, L"games"},
        {L"Demo WeGame.LnK", false, L"games"},
        {L"游戏加速器.lnk", false, L"games"},
        {L"Paradox Launcher v2.lnk", false, L"games"},
        {L"Epic Games Launcher.lnk", false, L"games"},
        {L"Counter-Strike 2.url", false, L"games"},
        {L"SteamLibrary", true, L"games"},
        {L"Portal 2.url", false, L"games", L"steam://rungameid/620"},
        {L"Other.lnk", false, L"games", L"D:\\SteamApps\\common\\Title\\Title.exe"},
        {L"游戏攻略.docx", false, L"files"},
        {L"AI 助手.lnk", false, L"agent"},
        {L"Antigravity.lnk", false, L"agent"},
        {L"CC Switch.lnk", false, L"agent"},
        {L"Claude.lnk", false, L"agent"},
        {L"Gemini.lnk", false, L"agent"},
        {L"Grok.lnk", false, L"agent"},
        {L"ChatGPT.lnk", false, L"agent"},
        {L"Orca.lnk", false, L"agent"},
        {L"演示agent", true, L"agent"},
        {L"Agent示例", true, L"agent"},
        {L"Pi.exe", false, L"agent"},
        {L"Pi Coding Agent.cmd", false, L"agent"},
        {L"Microsoft Copilot.appref-ms", false, L"agent"},
        {L"聊天.url", false, L"agent", L"https://chatgpt.com/"},
        {L"对话.lnk", false, L"agent", L"\"C:\\Program Files\\Codex.exe\""},
        {L"AGENTS.md", false, L"files", L"steam:"},
        {L"Agent 研究报告.PDF", false, L"files"},
        {L"会议纪要.docx", false, L"files"},
        {L"研究材料.pptx", false, L"files"},
        {L"Gemini.lnk.zip", false, L"files"},
        {L"README", false, L"files"},
        {L"resources.pri", false, L"files"},
        {L"资料库", true, L"folders"},
        {L"2024.01.01", true, L"folders"},
        {L"Project.exe", true, L"folders"},
        {L"文本编辑器.lnk", false, L"apps"},
        {L"远程工具.lnk", false, L"apps"},
        {L"Visual Studio Code.lnk", false, L"apps"},
        {L"显示器.EXE", false, L"apps"},
        {L"整理.cmd", false, L"apps"},
        {L"Raspberry Pi Imager.lnk", false, L"apps"},
        {L"SnippingTool.exe", false, L"apps"},
        {L"EpicPen.exe", false, L"apps"},
        {L"Mail.lnk", false, L"apps"},
        {L"Steamroller.exe", false, L"apps"},
        {L"Pageant.lnk", false, L"apps"},
        {L"Orca Slicer.lnk", false, L"apps"},
        {L"浏览器.url", false, L"apps", L"https://example.com/?s=steam"},
        {L"程序.lnk", false, L"apps", L"C:\\Apps\\Codex\\demo\\desk.exe"}
    };
    int failures = 0;
    size_t index = 0;
    for (const auto& t : cases) {
        ++index;
        if (desk::classify(t.name, t.isDir, t.hint) != t.group) {
            std::printf("FAIL case %zu\n", index);
            ++failures;
        }
    }
    std::printf("%zu tests, %d failures\n", index, failures);
    return failures ? 1 : 0;
}
