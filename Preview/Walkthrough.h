#pragma once
#include "Interface.h"
#include <fstream>
#include <chrono>
#include <thread>
#include <cstdlib>

namespace QA
{
using namespace Life;
// Drives the packaged client through the real pipe, WebSocket and SQLite without cloud calls.
inline int walkthrough(View::Block &block, const std::string &file)
{
    std::ofstream report(file);
    if (!std::getenv("GAME_DATA_DIR") || !std::getenv("CITY_DAILY_USD") ||
        std::string(std::getenv("CITY_DAILY_USD")) != "0")
        return 5;
    if (!LocalHost::Open())
        return 6;
    auto waitFor = [](Session &s) {
        for (int i = 0; i < 1000; i++)
        {
            s.read();
            if (s.ready && !s.busy)
                return;
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
        }
        throw std::runtime_error(s.status);
    };
    for (auto &a : block.plan.parts)
        if (a.solid)
            block.obstacles.push_back(a);
    int result = 0;
    try
    {
        Session s;
        waitFor(s);
        if (s.state["day"] != 1 || s.state["revision"].get<int>() > 1)
            throw std::runtime_error("expected fresh test save");
        auto at = [&](float x, float y) {
            if (s.actor)
                s.dismiss();
            Point dest{x, y, 0};
            if (!block.passable(dest, s.flag("homeOpen")))
                throw std::runtime_error("blocked target");
            s.player = dest;
            s.nearest();
            report << x << " " << y << " " << s.target << " " << s.action << "\n";
        };
        auto send = [&](const std::string &kind, const std::string &target = "") {
            auto rev = s.state.at("revision");
            s.request(kind, target);
            waitFor(s);
            if (s.state.at("revision") == rev)
                throw std::runtime_error(s.status);
            report << s.state.at("revision") << " " << s.line << "\n";
        };
        auto meet = [&](int npc) {
            if (s.target != npc)
                throw std::runtime_error("wrong target");
            s.actor = npc;
            send("start");
        };
        auto speak = [&](const char *line) {
            s.typed = line;
            send("talk");
        };
        auto use = [&](const std::string &item) {
            if (s.action < 0 || Actions[s.action].id != item)
                throw std::runtime_error("wrong action");
            send(item == "rest" ? "rest" : "interact", item);
        };
        at(-42, 2);
        meet(4);
        speak("Как пройти к восьмому дому?");
        at(18, -20);
        meet(1);
        speak("Можно забрать ключи?");
        speak("Дайте хлеб, пожалуйста.");
        speak("Вам помочь с коробками?");
        speak("Сегодня не могу. Помогу завтра.");
        at(21, 21);
        meet(3);
        speak("Я люблю фотографировать.");
        at(43, -3);
        use("door");
        at(47, -2);
        use("drop");
        at(54, -7);
        use("rest");
        LocalHost::Close();
        Json before = s.state;
        if (!LocalHost::Open())
            return 6;
        s = Session();
        waitFor(s);
        if (s.state != before || s.state.at("day") != 2 || s.city.at("photo") != "invited")
            throw std::runtime_error("restart lost progress");
        at(18, -20);
        meet(1);
        if (s.line.find("обещали") == std::string::npos)
            throw std::runtime_error("missed overnight promise");
        speak("Я сам отнесу коробки в магазин.");
        at(9, 2);
        use("pickup");
        at(18, -20);
        use("unload");
        at(29, 8);
        meet(3);
        speak("Да, я могу снять концерт.");
        at(24, 25);
        use("shoot");
        at(25, 23);
        meet(3);
        speak("Вот фотографии с концерта.");
        if (s.city["photo"] != "paid" || s.state["cargo"] != "done")
            throw std::runtime_error("missing completion");
        report << "PASS day=" << s.state["day"] << " balance=" << s.state["money"] << "\n";
    }
    catch (const std::exception &ex)
    {
        report << "FAILED " << ex.what() << "\n";
        result = 7;
    }
    LocalHost::Close();
    return result;
}
} // namespace QA
