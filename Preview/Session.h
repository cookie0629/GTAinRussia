#pragma once
#include "Host.h"
#include "Performance.h"
#include "json.hpp"
#include "raylib.h"
#include <string>
#include <vector>
#include <algorithm>
#include <array>
#include <deque>

using Json = nlohmann::json;
namespace Life
{
using namespace RusStreet;
struct Mouth
{
    float at, open, round;
};
struct Soundtrack
{
    Sound clip{};
    std::vector<unsigned char> bytes;
    std::vector<Mouth> curves;
    float start = 0, open = 0, round = 0;
    float speed = 1;
    bool sound = false, queued = false;
    void stop()
    {
        if (sound)
        {
            StopSound(clip);
            UnloadSound(clip);
        }
        sound = queued = false;
        bytes.clear();
        curves.clear();
        open = round = 0;
    }
    void add(const Json &data)
    {
        std::string encoded = data.at("pcm");
        int n = 0;
        auto *raw = DecodeDataBase64((const unsigned char *)encoded.c_str(), &n);
        if (raw && n > 0)
        {
            bytes.insert(bytes.end(), raw, raw + n);
            queued = true;
        }
        MemFree(raw);
        for (const auto &item : data.at("mouth"))
            curves.push_back({item.at("at"), item.at("open"), item.at("round")});
    }
    void play()
    {
        if (!queued || bytes.empty() || !IsAudioDeviceReady())
            return;
        queued = false;
        Wave wave{(unsigned int)(bytes.size() / 2), 24000, 16, 1, bytes.data()};
        clip = LoadSoundFromWave(wave);
        sound = true;
        SetSoundPitch(clip, speed);
        PlaySound(clip);
        start = (float)GetTime();
    }
    void update()
    {
        if (!sound || !IsSoundPlaying(clip))
        {
            open = round = 0;
            return;
        }
        float at = ((float)GetTime() - start) * speed;
        for (auto &m : curves)
            if (m.at <= at)
            {
                open = m.open;
                round = m.round;
            }
            else
                break;
    }
};
inline std::string area(Point p)
{
    if (p.x >= 8 && p.x <= 26 && p.y >= -27 && p.y <= -14)
        return "store";
    if (p.x >= 13 && p.x <= 30 && p.y >= 15 && p.y <= 29)
        return "cafe";
    if (p.x > 44 && p.x <= 57 && p.y >= -12 && p.y <= 6)
        return "flat";
    if (p.x >= 39 && p.x <= 44 && p.y >= -12 && p.y <= 6)
        return "hall";
    if (p.x < -36)
        return "metro";
    return p.x < 6 ? "street" : "yard";
}
struct Session
{
    Json state, city, cards = Json::array(), usage;
    Point player = Cast[0].home;
    std::array<Point, 9> actors{};
    std::string pending, line, zh, heard, typed, status = "正在连接本机存档…", id, gesture;
    int serial = 0, actor = 0, target = 0, action = -1, level = 0, menu = 0, page = 0, scroll = 0, selection = 0;
    bool busy = false, ready = false, recording = false, write = false, translation = false, hints = true,
         canImport = false;
    float statusUntil = 99999, gestureUntil = 0, walked = 0, elapsed = 0;
    Soundtrack audio;
    Session()
    {
        for (int i = 0; i < 9; i++)
            actors[i] = Cast[i].home;
    }
    bool flag(const char *field) const
    {
        return city.value(field, false);
    }
    void notify(const std::string &text)
    {
        status = text;
        statusUntil = (float)GetTime() + 4;
    }
    void interrupt()
    {
        audio.stop();
        if (busy)
        {
            LocalHost::Send(Json{{"kind", "interrupt"}, {"id", id}}.dump());
            busy = false;
            id.clear();
        }
    }
    void request(const std::string &kind, const std::string &targetName = "", const std::string &pcm = "")
    {
        if (busy || !ready)
            return;
        id = std::to_string((long long)(GetTime() * 1000000)) + "-" + std::to_string(++serial) + "-" +
             std::to_string(GetRandomValue(1, 2000000000));
        Json msg = {
            {"kind", kind}, {"revision", state.at("revision")}, {"id", id}, {"point", {player.x, player.y, 0}}};
        if (actor && (kind == "talk" || kind == "start" || kind == "word" || kind == "level" || kind == "replay"))
            msg["actor"] = Cast[actor].id;
        if (kind == "talk")
        {
            if (!pcm.empty())
                msg["pcm"] = pcm;
            else
                msg["text"] = typed;
        }
        if (kind == "start" || kind == "talk" || kind == "letter" || kind == "replay")
            audio.stop();
        if (!targetName.empty())
            msg["target"] = targetName;
        pending = targetName;
        busy = true;
        LocalHost::Send(msg.dump());
    }
    void read()
    {
        std::string raw;
        while (LocalHost::Poll(raw))
        {
            Json m = Json::parse(raw, nullptr, false);
            if (!m.is_object())
                continue;
            std::string type = m.value("type", "");
            if (type == "health")
            {
                notify("OpenAI   " + m.at("openai").dump() + "     ElevenLabs   " + m.at("eleven").dump() +
                       "     200 = 已连接");
                continue;
            }
            const bool stale = m.contains("id") && m["id"] != id;
            if (m.contains("usage"))
                usage = m["usage"];
            if (m.contains("state") && (!ready || m["state"]["revision"] >= state["revision"]))
            {
                state = m.at("state");
                city = state.at("city");
                for (int i = 1; i < 9; i++)
                {
                    const auto &a = m["actors"][Cast[i].id];
                    actors[i] = {a[0], a[1], a[2]};
                }
                if (type == "ready" || (!stale && pending == "tram" && type == "reply"))
                {
                    player = {city["position"][0], city["position"][1], 0};
                }
                if (!stale && m.contains("cards") && m.contains("actor"))
                    cards = m["cards"];
                canImport = m.value("canImport", false);
                ready = true;
                if (type == "ready")
                {
                    notify("Tab  手机     M  地图     E  交谈 / 互动     F  重听房东留言");
                    if (!canImport && state["revision"] == 0)
                        request("letter");
                }
            }
            if (stale)
                continue;
            if (type == "error")
            {
                busy = false;
                notify(m.value("error", "请重试。"));
                continue;
            }
            if (type == "audio")
            {
                audio.add(m);
                continue;
            }
            if (type == "end")
            {
                busy = false;
                audio.play();
                continue;
            }
            if (type == "reply")
            {
                if (!m.value("reply", "").empty())
                {
                    line = m["reply"];
                    zh = m.value("zh", "");
                    gesture = m.value("gesture", "");
                    gestureUntil = (float)GetTime() + 3;
                    if (!actor)
                        notify(line);
                }
                if (!m.value("heard", "").empty())
                {
                    heard = m["heard"];
                    typed.clear();
                    write = false;
                }
                if (actor)
                    selection = 0;
            }
        }
        audio.update();
    }
    void nearest()
    {
        if (!ready || actor)
            return;
        float best = 3.05f;
        target = 0;
        action = -1;
        for (int i = 1; i < 9; i++)
        {
            float d = Range(player, actors[i]);
            if (d < best && area(player) == area(actors[i]))
            {
                target = i;
                best = d;
            }
        }
        for (int i = 0; i < int(std::size(Actions)); i++)
        {
            std::string key = Actions[i].id;
            if ((key == "pick" || key == "pickup") && (!flag("collecting") || flag("carrying")))
                continue;
            if (key == "unload" && !flag("carrying"))
                continue;
            if (key == "door" && flag("homeOpen"))
                continue;
            if (key == "drop" && flag("dropped"))
                continue;
            if (key == "shoot" && city["photo"] != "booked")
                continue;
            float d = Range(player, Actions[i].point);
            if (d < (key == "unload" ? 3.f : 2.44f) && (d < best || key == "unload" || key == "shoot"))
            {
                action = i;
                best = d;
                target = 0;
            }
        }
        const auto &levels = city.at("sceneLevels");
        std::string lv = levels.value(area(player), "A2");
        level = lv == "C1" ? 3 : lv == "B2" ? 2 : lv == "B1" ? 1 : 0;
    }
    void dismiss()
    {
        if (recording)
        {
            LocalHost::Speech();
            recording = false;
        }
        interrupt();
        actor = 0;
        typed.clear();
        line.clear();
        heard.clear();
        zh.clear();
        write = false;
        translation = false;
        cards = Json::array();
    }
    void keys()
    {
        if (!ready)
            return;
        if (IsKeyPressed(KEY_ESCAPE))
        {
            if (write)
            {
                write = false;
                return;
            }
            if (menu)
            {
                menu = 0;
                return;
            }
            if (actor)
            {
                dismiss();
                return;
            }
            menu = 3;
            return;
        }
        if (recording && (!IsKeyDown(KEY_V) || !IsWindowFocused()))
        {
            recording = false;
            auto speech = LocalHost::Speech();
            if (!speech.empty())
                request("talk", "", speech);
            return;
        }
        if (recording)
            return;
        if (!write && IsKeyPressed(KEY_TAB))
        {
            menu = menu == 1 ? 0 : 1;
            scroll = 0;
            return;
        }
        if (!write && IsKeyPressed(KEY_M))
        {
            menu = menu == 2 ? 0 : 2;
            return;
        }
        if (menu)
        {
            if (menu == 3 && IsKeyPressed(KEY_F1))
                LocalHost::Send(R"({"kind":"health"})");
            if (canImport && IsKeyPressed(KEY_I))
                LocalHost::Send(R"({"kind":"import"})");
            if (menu == 1)
            {
                if (IsKeyPressed(KEY_LEFT))
                    page = (page + 6) % 7;
                if (IsKeyPressed(KEY_RIGHT))
                    page = (page + 1) % 7;
                for (int i = 0; i < 7; i++)
                    if (IsKeyPressed(KEY_ONE + i))
                    {
                        page = i;
                        scroll = 0;
                    }
                scroll = std::max(0, scroll - int(GetMouseWheelMove()));
            }
            return;
        }
        if (!write)
        {
            if (IsKeyPressed(KEY_F))
            {
                interrupt();
                request("letter");
            }
            if (IsKeyPressed(KEY_R))
            {
                interrupt();
                request("replay");
            }
            if (IsKeyPressed(KEY_T))
                translation = !translation;
            if (IsKeyPressed(KEY_B))
                request("word");
            if (IsKeyPressed(KEY_G))
            {
                audio.speed = audio.speed == 1 ? .78f : 1;
                notify(audio.speed == 1 ? "自然语速" : "慢速重听");
                interrupt();
                request("replay");
            }
            if (IsKeyPressed(KEY_H))
                hints = !hints;
            if (IsKeyPressed(KEY_L))
            {
                level = (level + 1) % 4;
                const char *names[] = {"A2", "B1", "B2", "C1"};
                hints = level < 2;
                request("level", names[level]);
                notify(std::string("辅助  ") + names[level]);
            }
        }
        if (!actor)
        {
            if (!busy && IsKeyPressed(KEY_E))
            {
                if (action >= 0)
                {
                    std::string name = Actions[action].id;
                    if (name == "locker")
                    {
                        menu = 1;
                        page = 3;
                        return;
                    }
                    request(name == "rest" ? "rest" : "interact", name);
                }
                else if (target)
                {
                    actor = target;
                    statusUntil = 0;
                    hints = level < 2;
                    line.clear();
                    zh.clear();
                    request("start");
                }
            }
            return;
        }
        if (!write && IsKeyPressed(KEY_V))
        {
            interrupt();
            recording = LocalHost::BeginSpeech();
            if (!recording)
                notify("无法打开麦克风，请检查权限或用 Enter 打字。");
        }
        if (recording)
            return;
        if (IsKeyPressed(KEY_ENTER))
        {
            if (!write)
            {
                interrupt();
                write = true;
                return;
            }
            if (!typed.empty() && !busy)
                request("talk");
            else if (!busy)
                write = false;
            return;
        }
        if (write && !busy)
        {
            for (int code = GetCharPressed(); code > 0; code = GetCharPressed())
            {
                if (code >= 32 && typed.size() < 1000)
                {
                    int size = 0;
                    const char *ch = CodepointToUTF8(code, &size);
                    typed.append(ch, size);
                }
            }
            if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_V))
                typed += LocalHost::Clipboard();
            if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !typed.empty())
            {
                size_t pos = typed.size() - 1;
                while (pos > 0 && ((typed[pos] & 0xc0) == 0x80))
                    pos--;
                typed.resize(pos);
            }
        }
        else if (hints && !cards.empty())
        {
            int count = (int)cards.size();
            if (IsKeyPressed(KEY_UP) || GetMouseWheelMove() > 0)
                selection = (selection + count - 1) % count;
            if (IsKeyPressed(KEY_DOWN) || GetMouseWheelMove() < 0)
                selection = (selection + 1) % count;
            if (IsKeyPressed(KEY_SPACE))
            {
                interrupt();
                typed = cards[selection].at("ru");
                if (level >= 1)
                    typed = typed.substr(0, typed.find(' ') + 1);
                write = true;
            }
        }
    }
};
} // namespace Life
