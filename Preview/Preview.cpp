#include "Interface.h"
#include "Walkthrough.h"
#include <fstream>
#include "Ambience.h"

using namespace View;
static Camera3D framing(const Block &block, const Life::Session &session, float yaw, float pitch)
{
    const Point player = session.player;
    const bool inside = indoor(player);
    Point center = {player.x, player.y, 1.49f};
    float reach = inside ? 1.82f : 3.13f;
    Point eye = origin(yaw, center, {-reach, .44f, .46f + pitch * reach});
    Point aim = origin(yaw, center, {4, .47f, -.18f - pitch * 4});
    for (float t = .12f; t <= 1; t += .045f)
    {
        auto test = origin(yaw, center, {-reach * t, .44f * t, (.46f + pitch * reach) * t});
        if (!block.passable(test, session.flag("homeOpen"), .12f) || test.z > (inside ? 2.93f : 7.f) || test.z < .35f)
            break;
        eye = test;
    }
    if (session.actor)
    {
        auto p = session.actors[session.actor];
        const float facing = std::atan2(player.y - p.y, player.x - p.x);
        aim = {p.x, p.y, 1.48f};
        eye = origin(facing, aim, {1.27f, .34f, .13f});
    }
    return {V(eye), V(aim), {0, 1, 0}, session.actor ? 41.f : 61.f, CAMERA_PERSPECTIVE};
}
static void street(Block &block, Life::Session &s, const Camera3D &camera, float yaw, float gait, float speed,
                   float now)
{
    int minute = s.state.at("minute");
    float dusk = Clamp((minute - 970) / 245.f, 0.f, 1.f);
    DrawRectangleGradientV(0, 0, GetScreenWidth(), GetScreenHeight(), rgb(dusk > .7f ? 0x233444 : 0x698ca7),
                           rgb(dusk > .7f ? 0x796557 : 0xf5cc9b));
    BeginMode3D(camera);
    block.paint(camera, dusk);
    if (!s.flag("homeOpen"))
    {
        DrawCube({44, 1.33f, -3}, .1f, 2.66f, 2, rgb(Wood));
        DrawSphere({43.9f, 1.12f, -2.37f}, .057f, rgb(Light));
    }
    if (s.flag("dropped"))
        DrawCube({46.8f, .42f, -1.54f}, .32f, .84f, .59f, rgb(0x895132));
    if (!s.flag("carrying"))
    {
        bool delivered = s.state["cargo"] == "done";
        for (int i = 0; i < 3; i++)
        {
            Vector3 p{delivered ? 15.f : 9.f, .3f + (i == 2 ? .59f : 0.f), (delivered ? -23.f : 2.f) + i % 2 * .68f};
            DrawCubeV(p, {.67f, .59f, .65f}, rgb(0xb58c5a));
            DrawCubeV(p, {.69f, .61f, .1f}, rgb(0xdcb97c));
        }
    }
    for (int i = 0; i < 10; i++)
        vehicle(i, now);
    for (int i = 0; i < 9; i++)
    {
        Point p = i ? s.actors[i] : s.player;
        if (i && Range(p, s.player) > 46.f)
            continue;
        if (i == 0 && s.actor)
            continue;
        if (i == 0 && Vector3Distance(camera.position, V({p.x, p.y, 1.55f})) < .56f)
            continue;
        float heading = i ? (i == 1 ? PI / 2 : i == 2 ? -PI / 2 : PI) : yaw;
        if (i && Range(p, s.player) < 4.f)
            heading = std::atan2(s.player.y - p.y, s.player.x - p.x);
        const bool speaking = i && s.actor == i;
        person(p, heading, i, now, i ? 0 : gait, i ? 0 : speed, speaking ? s.audio.open : 0,
               speaking ? s.audio.round : 0, speaking && s.gesture == "point" && s.gestureUntil > now,
               i == 0 && s.flag("carrying"), i == 0 && s.flag("seat"),
               i == 0 && !s.flag("dropped") && !s.flag("carrying"));
    }
    EndMode3D();
}
static bool audit(Block &block, const std::string &path)
{
    const int side = 800;
    std::vector<bool> seen(side * side);
    std::deque<int> frontier = {400 * side + 306};
    while (!frontier.empty())
    {
        int n = frontier.front();
        frontier.pop_front();
        if (n < 0 || n >= side * side || seen[n])
            continue;
        Point p = {(n % side - 400) * .5f, (n / side - 400) * .5f, 0};
        if (p.x < -53 || p.x > 61 || p.y < -30 || p.y > 136)
            continue;
        seen[n] = true;
        for (int step : {-1, 1, -side, side})
        {
            int m = n + step;
            if (!seen[m] && block.passable({(m % side - 400) * .5f, (m / side - 400) * .5f, 0}, true, .28f))
                frontier.push_back(m);
        }
    }
    std::ofstream file(path);
    file << block.plan.parts.size() << " parts\n";
    auto reached = [&](Point p) {
        for (int y = -3; y <= 3; y++)
            for (int x = -3; x <= 3; x++)
            {
                if (seen[(400 + int(p.y * 2) + y) * side + 400 + int(p.x * 2) + x])
                    return true;
            }
        return false;
    };
    bool ok = true;
    for (auto &a : Actions)
    {
        bool r = reached(a.point);
        file << a.id << " " << r << "\n";
        ok &= r;
    }
    for (auto &p : Cast)
    {
        bool r = reached(p.home);
        file << p.id << " " << r << "\n";
        ok &= r;
    }
    return ok;
}
int main(int argc, char **argv)
{
    Block block;
    if (argc == 3 && std::string(argv[1]) == "--story")
        return QA::walkthrough(block, argv[2]);
    if (argc > 1 && std::string(argv[1]) == "--routes")
    {
        for (const auto &part : block.plan.parts)
            if (part.solid)
                block.obstacles.push_back(part);
        return audit(block, argc > 2 ? argv[2] : "routes.txt") ? 0 : 2;
    }
    bool check = argc > 1 && std::string(argv[1]) == "--check";
    bool benchmark = argc > 1 && std::string(argv[1]) == "--benchmark";
    if (check || benchmark)
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
    else
        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(check ? 1280 : 1920, check ? 720 : 1080, "俄区生活 · Светлоград | Win64 3D");
    SetExitKey(KEY_NULL);
    SetWindowMinSize(960, 600);
    SetTargetFPS(60);
    InitAudioDevice();
    Ambience soundscape;
    AudioStream room{};
    if (IsAudioDeviceReady())
    {
        SetAudioStreamBufferSizeDefault(2048);
        room = LoadAudioStream(24000, 16, 2);
        PlayAudioStream(room);
    }
    if (!check && !benchmark)
        DisableCursor();
    Life::Session s;
    if (!LocalHost::Open())
    {
        CloseWindow();
        return 3;
    }
    UI::Overlay ui;
    ui.init();
    block.bake(ui.cyr);
    Camera3D camera{};
    float yaw = 0, pitch = .045f, gait = 0, saveTime = 0, sim = 0, logAt = 0;
    int rendered = 0, stage = 0;
    std::ofstream report;
    if (check || benchmark)
        report.open(check ? "check.txt" : "frames.csv");
    int phase = -1;
    int frames = 0, slow = 0;
    float worst = 0, windowStart = 0;
    if (benchmark)
        report << "seconds,scene,fps,slowFrames,worstMs,revision\n";
    while (!WindowShouldClose())
    {
        float dt = std::min(.067f, GetFrameTime()), now = (float)GetTime();
        s.read();
        s.nearest();
        if (!check && !benchmark)
            s.keys();
        if (benchmark && s.ready)
        {
            const int part = int(now / 12) % 6;
            if (part != phase && !s.busy)
            {
                if (s.actor)
                    s.dismiss();
                phase = part;
                pitch = .04f;
                if (phase == 0)
                {
                    s.player = {-47, 0, 0};
                    yaw = 0;
                }
                if (phase == 1)
                {
                    s.player = {-12, 0, 0};
                    yaw = 0;
                }
                if (phase == 2)
                {
                    s.player = {16, -15, 0};
                    yaw = -PI * .5f;
                }
                if (phase == 3)
                {
                    s.player = {18, -20, 0};
                    s.actor = 1;
                    s.request("start");
                }
                if (phase == 4)
                {
                    s.player = {20, 16, 0};
                    yaw = PI * .5f;
                }
                if (phase == 5)
                {
                    s.player = {33, -3, 0};
                    yaw = 0;
                }
            }
        }
        if (s.menu == 3 && IsKeyPressed(KEY_Q))
            break;
        if (IsKeyPressed(KEY_F11))
            ToggleBorderlessWindowed();
        float speed = 0;
        if (s.ready && !s.menu && !s.actor)
        {
            if (!check && !benchmark)
            {
                auto motion = GetMouseDelta();
                yaw += motion.x * .0022f;
                pitch = Clamp(pitch + motion.y * .002f, -.32f, .47f);
            }
            float f = float(IsKeyDown(KEY_W) - IsKeyDown(KEY_S)), r = float(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
            if (s.flag("seat"))
                f = r = 0;
            if (benchmark)
            {
                f = 1;
                r = 0;
                float progress = std::fmod(now, 12.f);
                float len[] = {32, 27, 5, 0, 8, 10};
                if (progress > len[std::max(0, phase)] / 2.9f)
                {
                    f = 0;
                    yaw += dt * .49f;
                }
            }
            float magnitude = std::hypot(f, r);
            if (magnitude > .01f)
            {
                speed = IsKeyDown(KEY_LEFT_SHIFT) ? 1.56f : 1.f;
                float pace = dt * speed * 2.9f / magnitude;
                Point to = origin(yaw, s.player, {f * pace, r * pace, 0});
                auto valid = [&](Point target) {
                    for (int i = 1; i < 9; i++)
                        if (Range(s.actors[i], target) < .5f)
                            return false;
                    return block.passable(target, s.flag("homeOpen"));
                };
                if (valid({to.x, s.player.y, 0}))
                    s.player.x = to.x;
                if (valid({s.player.x, to.y, 0}))
                    s.player.y = to.y;
                gait += dt * speed * 8.3f;
                s.walked += dt;
            }
            if (!check && !benchmark)
            {
                sim += dt;
                saveTime += dt;
                if (!s.busy && sim >= 40)
                {
                    s.request("clock");
                    sim = 0;
                }
                else if (!s.busy && s.walked > 0 && saveTime > 3)
                {
                    s.request("walk");
                    saveTime = s.walked = 0;
                }
            }
        }
        if (s.ready)
        {
            Camera3D desired = framing(block, s, yaw, pitch);
            if (!rendered || Vector3Distance(camera.position, desired.position) > 6 || check)
                camera = desired;
            else
            {
                float blend = 1 - std::exp(-dt * (s.actor ? 7.f : 22.f));
                camera.position = Vector3Lerp(camera.position, desired.position, blend);
                camera.target = Vector3Lerp(camera.target, desired.target, blend);
                camera.fovy = Lerp(camera.fovy, desired.fovy, blend);
            }
        }
        BeginDrawing();
        ClearBackground(rgb(0x1f2a35));
        if (s.ready)
        {
            street(block, s, camera, yaw, gait, speed, now);
            if (IsAudioDeviceReady())
            {
                soundscape.update(s.player, yaw, now);
                if (IsAudioStreamProcessed(room))
                {
                    short samples[4096];
                    soundscape.render(samples, 2048, s.actor != 0 || s.menu != 0);
                    UpdateAudioStream(room, samples, 2048);
                }
            }
        }
        ui.draw(s, yaw);
        EndDrawing();
        if (s.ready)
            rendered++;
        if (check && s.ready && !s.busy && rendered > 5)
        {
            const char *filenames[] = {"arrival.png", "yard.png", "store.png", "lena.png", "flat.png"};
            TakeScreenshot(filenames[stage]);
            report << filenames[stage] << " rendered\n";
            report.flush();
            if (++stage == 5)
                break;
            if (stage == 1)
            {
                s.player = {6.5f, 0, 0};
                yaw = -.88f;
            }
            if (stage == 2)
            {
                s.player = {16, -16, 0};
                yaw = -1.27f;
            }
            if (stage == 3)
            {
                s.player = {18, -20, 0};
                s.actor = 1;
                s.statusUntil = 0;
                s.request("start");
            }
            if (stage == 4)
            {
                s.dismiss();
                s.player = {51, -4, 0};
                yaw = -.89f;
            }
            rendered = 1;
        }
        if (benchmark && s.ready)
        {
            if (windowStart == 0)
                windowStart = now;
            frames++;
            slow += GetFrameTime() > .034f;
            worst = std::max(worst, 1000 * GetFrameTime());
            if (now - windowStart >= 1)
            {
                report << now << "," << phase << "," << frames / (now - windowStart) << "," << slow << "," << worst
                       << "," << s.state.at("revision") << "\n";
                report.flush();
                frames = slow = 0;
                worst = 0;
                windowStart = now;
            }
            if (now >= 1800)
                break;
        }
        if ((check || (!s.ready && benchmark)) && now > 35)
        {
            report << "timeout " << s.status << "\n";
            break;
        }
    }
    if (!check && !benchmark && s.ready && !s.busy)
        s.request("walk");
    s.audio.stop();
    if (IsAudioDeviceReady())
        UnloadAudioStream(room);
    block.clear();
    UnloadFont(ui.font);
    UnloadFont(ui.cyr);
    CloseAudioDevice();
    CloseWindow();
    LocalHost::Close();
    return check && stage < 5 ? 4 : 0;
}
