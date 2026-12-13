#pragma once
#include <cstdint>
#include <cmath>
#include <string>
#include <vector>

namespace RusStreet
{
using Tint = std::uint32_t;
struct Point
{
    float x, y, z;
};
enum class Shape
{
    Box,
    Round,
    Post
};
struct Part
{
    Point location, size;
    Tint color;
    Shape shape;
    bool solid;
    float roll;
};
struct Sign
{
    Point location;
    float facing, height;
    std::string text;
    Tint color;
};
struct Resident
{
    const char *id;
    const char *name;
    Point home;
    Tint coat, hair;
    bool female;
};
inline const Resident Cast[] = {
    {"player", "Вы", {-47, 0, 0}, 0x45576b, 0x392c27, false},
    {"lena", "Лена", {18, -22, 0}, 0xad6041, 0x60311e, true},
    {"timur", "Тимур", {8, 7, 0}, 0xd3a43c, 0x272128, false},
    {"sonya", "Соня", {22, 21, 0}, 0x6e5685, 0x8a492e, true},
    {"nina", "Нина", {-42, 3, 0}, 0x9a735d, 0x968c83, true},
    {"petr", "Пётр", {-16, 9, 0}, 0x405049, 0x41342e, false},
    {"vera", "Вера", {25, 18, 0}, 0x517b70, 0x3a271f, true},
    {"olga", "Ольга", {-10, -5, 0}, 0xb49175, 0xbc8957, true},
    {"maxim", "Максим", {34, -2, 0}, 0x475371, 0x262222, false},
};
struct Interaction
{
    const char *id;
    const char *name;
    Point point;
};
inline const Interaction Actions[] = {
    {"door", "Открыть дверь · 开门", {43.7f, -3, 0}},    {"drop", "Оставить чемодан · 放下行李", {47, -2, 0}},
    {"rest", "Спать до утра · 休息到明早", {54, -7, 0}}, {"seat", "Сесть / встать · 落座 / 起身", {17, 21, 0}},
    {"pickup", "Взять коробку · 搬货", {9, 2, 0}},       {"unload", "Отдать коробку · 交货", {18, -21, 0}},
    {"shoot", "Снять концерт · 拍摄舞台", {24, 25, 0}},  {"tram", "Трамвай · 乘车 55 ₽", {-16, 12, 0}},
    {"tram", "Обратно · 返程 55 ₽", {-16, 130, 0}},      {"locker", "Шкаф · 查看物品", {51, 2, 0}}};
inline float Range(Point a, Point b)
{
    float x = a.x - b.x, y = a.y - b.y;
    return std::sqrt(x * x + y * y);
}
inline constexpr Tint Glass = 0x55727e, Stone = 0xbdafa0, Wood = 0x79533b, Metal = 0x37444b, Cream = 0xebd9b6,
                      Light = 0xffdb93, Red = 0xc53828, Green = 0x2e635a;
class Plan
{
    unsigned int seed = 124567;
    float random()
    {
        seed = seed * 1664525u + 1013904223u;
        return ((seed >> 8) & 65535) / 65535.f;
    }

  public:
    std::vector<Part> parts;
    std::vector<Sign> signs;
    std::vector<Point> lamps;
    void box(float x, float y, float z, float w, float d, float h, Tint color, bool block = false, float roll = 0)
    {
        parts.push_back({{x, y, z}, {w, d, h}, color, Shape::Box, block, roll});
    }
    void post(float x, float y, float z, float w, float h, Tint color, bool block = false)
    {
        parts.push_back({{x, y, z}, {w, w, h}, color, Shape::Post, block, 0});
    }
    void ball(float x, float y, float z, float w, float d, float h, Tint color)
    {
        parts.push_back({{x, y, z}, {w, d, h}, color, Shape::Round, false, 0});
    }
    void sign(float x, float y, float z, float facing, float size, const std::string &label, Tint color = Cream)
    {
        signs.push_back({{x, y, z}, facing, size, label, color});
    }
    void tree(float x, float y, float scale, Tint leaf)
    {
        post(x, y, 2.2f * scale, .32f * scale, 4.4f * scale, 0x665245, true);
        for (int i = 0; i < 8; i++)
        {
            const float a = i * 2.4f, r = scale * (.6f + random());
            ball(x + r * std::cos(a), y + r * std::sin(a), scale * (3.4f + random() * 2.6f), scale * 2.7f,
                 scale * 2.8f, scale * 3.4f, i % 3 ? leaf : 0x9a8039);
        }
        for (int i = 0; i < 10; i++)
            box(x + random() * 6 - 3, y + random() * 6 - 3, .02f, .12f, .06f, .01f, leaf, false, random() * 180);
    }
    void bench(float x, float y)
    {
        for (float dx : {-.82f, .82f})
            box(x + dx, y, .24f, .12f, .58f, .48f, Metal);
        for (int i = 0; i < 5; i++)
            box(x, y - .27f + i * .133f, .5f, 2.1f, .11f, .07f, Wood, i == 2);
        for (int i = 0; i < 3; i++)
            box(x, y + .33f, .7f + i * .13f, 2.1f, .065f, .105f, Wood);
    }
    void lamp(float x, float y)
    {
        post(x, y, 2.05f, .095f, 4.1f, Metal, true);
        post(x, y, .4f, .22f, .8f, Metal);
        post(x, y, 4.12f, .56f, .12f, Metal);
        ball(x, y, 4.39f, .5f, .5f, .55f, Light);
        post(x, y, 4.7f, .66f, .12f, Metal);
        lamps.push_back({x, y, 4.28f});
    }
    void block(float x, float y, float width, float depth, int floors, Tint stucco, float base = 0)
    {
        float h = floors * 3.3f;
        box(x, y, base + h / 2, width, depth, h, stucco, base < 2);
        box(x, y, base + h + .16f, width + .58f, depth + .58f, .3f, Stone);
        box(x, y, base + h + .41f, width + .32f, depth + .32f, .22f, Metal);
        for (int side : {-1, 1})
            for (int face = 0; face < 2; face++)
            {
                const float length = face ? width : depth;
                float fx = face ? 0.f : side * (width / 2 + .055f), fy = face ? side * (depth / 2 + .055f) : 0.f;
                int columns = int(length / 3.25f);
                for (int i = 0; i < columns; i++)
                {
                    float u = length * ((i + .5f) / columns - .5f);
                    const float cx = x + fx + (face ? u : 0), cy = y + fy + (face ? 0 : u);
                    for (int j = 0; j < floors; j++)
                    {
                        const float z = base + 1.85f + 3.3f * j;
                        box(cx, cy, z, face ? 1.55f : .13f, face ? .13f : 1.55f, 1.92f,
                            (random() > .73f) ? 0xefbb77 : Glass);
                        if (std::abs(cx) + std::abs(cy) < 118)
                        {
                            box(cx, cy, z, face ? .08f : .21f, face ? .21f : .08f, 1.92f, Cream);
                            box(cx, cy, z + .34f, face ? 1.55f : .21f, face ? .21f : 1.55f, .075f, Cream);
                            box(cx, cy, z - 1, face ? 1.8f : .4f, face ? .4f : 1.8f, .13f, Stone);
                            if ((i + j * 5) % 7 == 2 && j > 0)
                            {
                                box(cx, cy, z - 1, face ? 2.6f : 1.9f, face ? 1.9f : 2.6f, .12f, Stone);
                                box(cx + (face ? 0 : side * .9f), cy + (face ? side * .9f : 0), z - .55f,
                                    face ? 2.55f : .1f, face ? .1f : 2.55f, .8f, 0x6b817d);
                            }
                        }
                    }
                }
            }
        box(x, y, base + .28f, width + .12f, depth + .12f, .56f, 0x786f66);
        box(x, y, base + 3.25f, width + .35f, depth + .35f, .19f, Stone);
        box(x + width * .25f, y - depth * .2f, base + h + 1.4f, 1.8f, 2.6f, 2.2f, stucco);
    }
    void storefront(float left, float right, float front, float back, float door, Tint tint, const char *name)
    {
        const float side = back < front ? 1.f : -1.f, center = (left + right) / 2, mid = (front + back) / 2,
                    w = right - left, d = std::abs(front - back);
        block(center, mid, w, d, 3, tint, 4.15f);
        box(center, mid, .005f, w, d, .02f, 0xa28b70);
        box(center, back, 2, w, .3f, 4, tint, true);
        box(center, mid, 4.03f, w, d, .24f, Cream);
        for (float i : {left, right})
            box(i, mid, 2, .32f, d, 4, tint, true);
        for (float x = left + .5f; x < right; x += 1)
        {
            if (std::abs(x - door) < 1.01f)
                continue;
            box(x, front, 1.56f, 1, .18f, 3.15f, Glass, true);
            box(x, front, .36f, 1, .26f, .72f, tint);
            box(x - .5f, front, 1.55f, .095f, .26f, 3.1f, Metal);
            box(x, front, 2.36f, 1, .255f, .08f, Metal);
        }
        box(center, front, 3.61f, w + .05f, .51f, .95f, side > 0 ? Green : 0x823c2f);
        sign(center, front + side * .29f, 3.61f, side * 90, .54f, name);
        for (int i = 0; i < int(w * 2); i++)
            box(left + .25f + i * .5f, front + side * .49f, 3.09f, .497f, 1.2f, .1f,
                i % 2      ? Cream
                : side > 0 ? Green
                           : Red);
        for (float x = left + 2; x < right; x += 4)
            for (float y = mid - 3; y < mid + 4; y += 6)
            {
                post(x, y, 3.72f, .03f, .6f, Metal);
                post(x, y, 3.37f, .61f, .13f, Light);
                lamps.push_back({x, y, 3.15f});
            }
    }
    void shop();
    void cafe();
    void flat();
    void avenue();
    Plan();
};
} // namespace RusStreet
#include "Interiors.inl"
#include "Courtyard.inl"
