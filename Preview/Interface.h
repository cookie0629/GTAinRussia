#pragma once
#include "Render.h"
#include "Session.h"
#include <cstdio>
#include <set>

namespace UI
{
using namespace View;
using Life::Session;
const Color Ink = {15, 24, 31, 219}, Paper = {250, 242, 222, 255}, Teal = {135, 219, 203, 255},
            Gold = {250, 199, 114, 255}, Muted = {196, 205, 205, 255};
struct Overlay
{
    Font font{}, cyr{};
    Font face(const std::string &text) const
    {
        for (size_t i = 0; i < text.size(); ++i)
        {
            auto byte = (unsigned char)text[i];
            if (byte >= 0xe3)
                return font;
        }
        return cyr;
    }
    float width = 0, height = 0;
    std::set<int> alphabet;
    void learn(const std::string &sample)
    {
        int count = 0;
        int *codes = LoadCodepoints(sample.c_str(), &count);
        for (int i = 0; i < count; i++)
            alphabet.insert(codes[i]);
        UnloadCodepoints(codes);
    }
    void bake()
    {
        if (font.texture.id)
            UnloadFont(font);
        std::vector<int> glyphs(alphabet.begin(), alphabet.end());
        font = LoadFontEx("C:/Windows/Fonts/simhei.ttf", 42, glyphs.data(), int(glyphs.size()));
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
        std::vector<int> latin;
        for (auto code : alphabet)
            if (code < 0x3000)
                latin.push_back(code);
        cyr = LoadFontEx("C:/Windows/Fonts/arial.ttf", 48, latin.data(), int(latin.size()));
        SetTextureFilter(cyr.texture, TEXTURE_FILTER_BILINEAR);
    }
    void init()
    {
        for (int i = 32; i < 127; i++)
            alphabet.insert(i);
        for (int i = 0x400; i < 0x460; i++)
            alphabet.insert(i);
        learn("₽ › • – · — «» … 〈〉 ✓ → ↑ ↓ ← × 〇");
        char *words = LoadFileText("glyphs.txt");
        if (words)
        {
            learn(words);
            UnloadFileText(words);
        }
        bake();
    }
    float text(const std::string &s, float x, float y, float size, Color tint = Paper, float maxWidth = 0)
    {
        Font typeface = face(s);
        if (typeface.texture.id == cyr.texture.id)
        {
            const float w = MeasureTextEx(cyr, s.c_str(), size, .45f).x;
            if (maxWidth > 0 && w > maxWidth)
                size *= maxWidth / w;
            DrawTextEx(cyr, s.c_str(), {x, y}, size, .45f, tint);
            return w;
        }
        // Choose fonts per script run, including mixed subtitles and prices.
        std::vector<std::pair<bool, std::string>> pieces;
        for (size_t i = 0; i < s.size();)
        {
            int len = 0, code = GetCodepointNext(s.c_str() + i, &len);
            bool han = code >= 0x3000;
            if (pieces.empty() || pieces.back().first != han)
                pieces.push_back({han, {}});
            pieces.back().second.append(s, i, len);
            i += len;
        }
        float w = 0;
        for (auto &p : pieces)
            w += MeasureTextEx(p.first ? font : cyr, p.second.c_str(), size, .45f).x;
        if (maxWidth > 0 && w > maxWidth)
            size *= maxWidth / w;
        for (auto &p : pieces)
        {
            Font f = p.first ? font : cyr;
            DrawTextEx(f, p.second.c_str(), {x, y}, size, .45f, tint);
            x += MeasureTextEx(f, p.second.c_str(), size, .45f).x;
        }
        return w;
    }
    void plate(float x, float y, float w, float h, Color color = Ink)
    {
        DrawRectangleRounded({x, y, w, h}, .09f, 6, color);
    }
    void lines(const std::string &s, float x, float y, float maxW, float size, Color tint, int count = 2)
    {
        std::string segment;
        int n = 0;
        int *codes = LoadCodepoints(s.c_str(), &n);
        for (int i = 0; i < n; i++)
        {
            int l = 0;
            const char *c = CodepointToUTF8(codes[i], &l);
            segment.append(c, l);
            if (MeasureTextEx(face(s), segment.c_str(), size, 1).x > maxW - size * 1.3f)
            {
                auto pos = segment.find_last_of(" ");
                if (pos == std::string::npos || pos < segment.size() / 2)
                    pos = segment.size();
                text(segment.substr(0, pos), x, y, size, tint, maxW);
                y += size * 1.28f;
                segment.erase(0, std::min(pos + 1, segment.size()));
                if (--count <= 0)
                    break;
            }
        }
        if (count > 0 && !segment.empty())
            text(segment, x, y, size, tint, maxW);
        UnloadCodepoints(codes);
    }
    void map(const Session &s, bool large, float yaw)
    {
        float w = large ? std::min(height - 100, width - 86) : 176;
        float x = large ? (width - w) * .5f : 23, y = large ? (height - w) * .5f : height - w - 24;
        plate(x - 3, y - 3, w + 6, w + 6);
        BeginScissorMode((int)x, (int)y, (int)w, (int)w);
        DrawRectangle((int)x, (int)y, (int)w, (int)w, {51, 70, 73, 255});
        float scale = large ? w / 203 : 1.95f;
        auto point = [&](float a, float b) {
            return Vector2{x + w / 2 + (a - (large ? 0 : s.player.x)) * scale,
                           y + w / 2 + (b - (large ? 45 : s.player.y)) * scale};
        };
        auto block = [&](float a, float b, float dx, float dy, Color col) {
            DrawRectangleV(point(a, b), {dx * scale, dy * scale}, col);
        };
        block(-36, -200, 18, 400, {116, 132, 134, 255});
        for (float rx : {-29.f, -25.f})
            block(rx, -200, .58f, 400, Ink);
        for (float my : {-26.f, 3.f})
            block(-5.5f, my, 11, 23, Muted);
        block(8, -27, 18, 13, Muted);
        block(13, 15, 17, 14, Muted);
        block(39, -12, 18, 18, Muted);
        for (int i = 0; i < 4; i++)
        {
            auto loc = point(-53.f + i * 29, 53);
            DrawRectangleV(loc, {20 * scale, 34 * scale}, {78, 97, 99, 255});
        }
        for (float by : {11.f, 130.f})
            DrawCircleV(point(-16, by), 4, Gold);
        if (large)
        {
            for (auto marker : std::vector<std::pair<Point, std::string>>{{{-49, -6, 0}, "Метро"},
                                                                          {{11, -34, 0}, "Продукты"},
                                                                          {{39, -20, 0}, "Дом 8"},
                                                                          {{14, 30, 0}, "Кафе"},
                                                                          {{-14, 126, 0}, "Парк"}})
            {
                Vector2 loc = point(marker.first.x, marker.first.y);
                text(marker.second, loc.x, loc.y, 17);
            }
        }
        for (int i = 1; i <= 3; i++)
        {
            const auto pos = point(s.actors[i].x, s.actors[i].y);
            DrawCircleV(pos, large ? 6 : 3, i == 1 ? Gold : Teal);
        }
        Vector2 center = point(s.player.x, s.player.y);
        auto arrow = [&](float angle, float r) {
            return Vector2{center.x + std::cos(angle) * r, center.y + std::sin(angle) * r};
        };
        DrawTriangle(arrow(yaw, 10), arrow(yaw - 2.43f, 8), arrow(yaw + 2.43f, 8), WHITE);
        if (large)
            text("СВЕТЛОГРАД    /    M  返回", x + 18, y + 15, 21);
        EndScissorMode();
    }
    void phone(const Session &s)
    {
        float w = std::min(740.f, width - 58), h = std::min(570.f, height - 58), x = (width - w) * .5f,
              y = (height - h) * .5f;
        plate(x, y, w, h, {17, 29, 37, 247});
        text("СВЕТЛОГРАД     /     手机", x + 22, y + 22, 24);
        const char *tabs[] = {"消息", "关系", "任务", "背包", "银行", "兼职", "词本"};
        for (int i = 0; i < 7; i++)
            text(std::to_string(i + 1) + " " + tabs[i], x + 21 + i * (w - 30) / 7, y + 78, 17,
                 i == s.page ? Gold : Muted);
        std::vector<std::string> list;
        if (s.page == 0)
        {
            list.push_back("Виктор · Ключи у Лены в магазине. Вход со двора.");
            for (const auto &v : s.city["invitations"])
                list.push_back(v.get<std::string>());
        }
        else if (s.page == 1)
        {
            for (int i = 1; i <= 3; i++)
            {
                std::string person = Cast[i].name;
                auto &bonds = s.city["bonds"];
                if (!bonds.contains(Cast[i].id))
                {
                    list.push_back(person + "    尚未认识");
                    continue;
                }
                auto &b = bonds[Cast[i].id];
                list.push_back(person + "    信任 " + b["trust"].dump() + "   好感 " + b["affection"].dump() +
                               "   尊重 " + b["respect"].dump());
                for (auto &fact : b["facts"])
                    list.push_back("  «" + fact.get<std::string>() + "»");
            }
        }
        else if (s.page == 2)
        {
            for (const auto &item : s.state["journal"])
                list.push_back("День " + item.at("day").dump() + "    " + item.at("text").get<std::string>());
            std::reverse(list.begin(), list.end());
        }
        else if (s.page == 3)
        {
            for (const auto &item : s.state["collections"])
                list.push_back(item.get<std::string>());
            const auto &bag = s.city["inventory"];
            for (auto it = bag.begin(); it != bag.end(); ++it)
                list.push_back(it.key() + "  ×  " + it.value().dump());
        }
        else if (s.page == 4)
        {
            list.push_back("Баланс    " + s.state["money"].dump() + " ₽");
            for (const auto &item : s.state["journal"])
            {
                std::string row = item.at("text");
                if (row.find("₽") != std::string::npos)
                    list.push_back(row);
            }
        }
        else if (s.page == 5)
        {
            list.push_back("Лена   /   Подмена в магазине    " + s.state["xp"]["retail"].dump());
            list.push_back("Тимур   /   Курьер    " + s.state["xp"]["delivery"].dump());
            list.push_back("Соня   /   Фотограф на концерте    " + s.state["xp"]["culture"].dump());
            list.push_back("第二天起，向本人询问  «У вас есть для меня работа?»");
        }
        else
        {
            for (auto &w : s.city["words"])
            {
                list.push_back(w.at("ru").get<std::string>());
                list.push_back(w.at("zh").get<std::string>());
            }
            if (list.empty())
                list.push_back("交谈时按 B，收藏对方刚刚说过的话。");
        }
        int start = std::min(s.scroll, std::max(0, int(list.size()) - 1));
        for (int i = start; i < int(list.size()) && i - start < (h - 170) / 40; i++)
            text(list[i], x + 22, y + 126 + (i - start) * 40, 20, Paper, w - 44);
        text("1–7  切换页面     滚轮  浏览     Tab  返回", x + 22, y + h - 40, 16, Muted);
    }
    void draw(const Session &s, float yaw)
    {
        width = (float)GetScreenWidth();
        height = (float)GetScreenHeight();
        if (!s.ready)
        {
            text(s.status, 38, height - 86, 24);
            return;
        }
        long time = s.state["minute"];
        char clock[20];
        std::snprintf(clock, sizeof(clock), "%02ld:%02ld", time / 60, time % 60);
        if (!s.actor && !s.menu)
        {
            map(s, false, yaw);
            plate(width - 300, 22, 278, 58);
            text("ДЕНЬ " + s.state["day"].dump() + "    " + clock, width - 282, 41, 19, Paper, 140);
            text(s.state["money"].dump() + " ₽", width - 123, 40, 20, Gold, 88);
            std::string objective = "从拱门进入院子，左转找列娜拿钥匙";
            if (s.state["key"] == true)
                objective = s.flag("dropped") ? "去卧室休息，或看看手机消息" : "去八号楼开门，放下行李";
            if (s.state["day"].get<int>() > 1)
                objective = "找街坊聊聊今天的兼职";
            if (s.city["photo"] == "booked")
                objective = "去咖啡馆的舞台前拍照";
            if (s.city["photo"] == "taken")
                objective = "把照片交给索尼娅";
            if (s.state["cargo"] == "referred")
                objective = "去院里向季穆尔解释地址";
            if (s.flag("collecting"))
                objective = s.flag("carrying") ? "把箱子送到收银台" : "去拱门东侧搬纸箱";
            plate(22, 22, 352, 76);
            text("СВЕТЛОГРАД  /  БАСМАННАЯ", 39, 35, 17, Teal);
            text(objective, 39, 62, 19, Paper, 318);
            if (s.action >= 0 || s.target)
            {
                std::string info =
                    s.action >= 0 ? Actions[s.action].name : std::string("Поговорить   ") + Cast[s.target].name;
                plate(width * .5f - 168, height - 107, 336, 48);
                text("E    " + info, width * .5f - 149, height - 94, 21, Gold, 299);
            }
            text("Tab  手机     M  地图     F  留言     Esc  设置", width - 415, height - 43, 16, WHITE, 390);
        }
        if (s.actor && !s.menu)
        {
            const float pane = std::min(970.f, width - 48), left = (width - pane) * .5f;
            const float y = height - (s.hints && !s.write ? 315 : 207);
            plate(left, y, pane, height - y - 22);
            text(Cast[s.actor].name, left + 23, y + 14, 24, Gold);
            text(std::string("L  ") + std::array<const char *, 4>{"A2", "B1", "B2", "C1"}[s.level] +
                     "     T  译文     R  重听     G  语速     B  收藏",
                 left + pane - 420, y + 20, 16, Muted, 400);
            lines(s.line, left + 23, y + 49, pane - 46, 22, Paper);
            if (s.translation && !s.zh.empty())
                text(s.zh, left + 23, y + 105, 18, Teal, pane - 46);
            else if (!s.heard.empty())
                text("Вы  ·  " + s.heard, left + 23, y + 105, 17, Muted, pane - 46);
            if (s.write)
                text(s.typed + "|", left + 23, y + 130, 19, Gold, pane - 46);
            else if (s.hints && !s.cards.empty())
            {
                int start = std::max(0, s.selection - 2);
                for (int i = start; i < std::min(start + 3, (int)s.cards.size()); i++)
                {
                    auto &card = s.cards[i];
                    text((i == s.selection ? "› " : "  ") + card[s.level ? "cue" : "ru"].get<std::string>() + "   " +
                             card["zh"].get<std::string>(),
                         left + 23, y + 139 + (i - start) * 34, 18, i == s.selection ? Gold : Muted, pane - 46);
                }
            }
            std::string controls =
                s.recording ? "正在听俄语 · 松开 V 发送"
                : s.busy    ? "正在回应…"
                : s.write   ? "Enter  发送     Esc  取消输入"
                            : "V  按住说话     Enter  打字     H  提示     ↑↓  选择     空格  编辑     Esc  离开";
            text(controls, left + 22, height - 54, 16, Teal, pane - 46);
        }
        if (s.menu)
            DrawRectangle(0, 0, (int)width, (int)height, {5, 10, 18, 105});
        if (s.menu == 1)
            phone(s);
        if (s.menu == 2)
            map(s, true, yaw);
        if (s.menu == 3)
        {
            float x = width * .5f - 285, y = height * .5f - 198;
            plate(x, y, 570, 396);
            text("俄区生活    /    СВЕТЛОГРАД", x + 25, y + 25, 26, Gold);
            text("WASD  行走     Shift  快走     鼠标  视角", x + 25, y + 91, 19);
            text("E  互动     Tab  手机     M  地图     F  留言", x + 25, y + 133, 19);
            text("F1  测试云服务     F11  全屏切换", x + 25, y + 175, 19);
            if (s.canImport)
                text("I  导入旧存档", x + 25, y + 216, 19, Gold);
            if (!s.usage.empty())
                text("今日云端估算   $" + s.usage.at("estimatedUSD").dump() + "   /   $" +
                         s.usage.at("limitUSD").dump(),
                     x + 25, y + 252, 18, Muted, 510);
            text("Esc  继续游戏     Q  保存并退出", x + 25, y + 321, 19, Teal);
        }
        if (GetTime() < s.statusUntil && !s.status.empty())
        {
            float w = std::min(width - 60, 720.f);
            plate((width - w) / 2, 105, w, 49);
            text(s.status, (width - w) / 2 + 17, 119, 19, Paper, w - 34);
        }
    }
};
} // namespace UI
