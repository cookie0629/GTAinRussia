#pragma once
#include "StreetPlan.h"

namespace RusStreet
{
// Skeletal reference pose for collision, gesture and camera tests before a MetaHuman is assembled.
struct PosePiece
{
    Point a, b;
    float width, depth;
    Tint color;
};
struct Performance
{
    std::vector<PosePiece> pieces;
    void limb(Point start, Point end, float w, float d, Tint color)
    {
        pieces.push_back({start, end, w, d, color});
    }
    void oval(float x, float y, float z, float length, float width, float height, Tint color)
    {
        limb({x, y, z - height * .5f}, {x, y, z + height * .5f}, length, width, color);
    }
    Performance(int id, float now, float gait, float speed, float jaw, float round, bool indicate, bool carrying,
                bool sitting, bool luggage)
    {
        const auto &person = Cast[id];
        const float walk = std::sin(gait) * speed;
        const float hip = sitting ? .53f : .946f + .03f * std::abs(walk);
        const float breath = std::sin(now * 2.32f + id) * .006f;
        const float shoulders = hip + .484f + breath;
        const float eyes = shoulders + .207f;
        const Tint skin = id == 2 ? 0xb97c5c : 0xe1ae8b;
        const Tint coat = person.coat, pants = id == 1 ? 0x493839 : 0x313b49;
        const bool apron = id == 1 || id == 6;
        const float width = person.female ? .36f : .404f;
        oval(0, 0, hip + .024f, .251f, .343f, .29f, pants);
        oval(0, 0, hip + .218f, .292f, width, .586f, coat);
        oval(.006f, 0, shoulders - .088f, .278f, width + .05f, .303f, coat);
        oval(0, 0, shoulders + .049f, .117f, .115f, .195f, skin);
        oval(0, 0, shoulders, .243f, .289f, .093f, id == 3 ? 0xd4b6a0 : 0x303b40);
        if (apron)
            oval(.127f, 0, hip + .146f, .066f, .345f, .56f, 0x38584c);
        for (float side : {-1.f, 1.f})
        {
            const float step = side * walk;
            const float lift = speed * std::fmax(0.f, side * std::cos(gait)) * .12f;
            const float ankle = sitting ? .43f : step * .292f;
            Point knee = {sitting ? .428f : .065f + step * .15f + lift, .095f * side,
                          sitting ? .55f : .508f + .58f * lift};
            limb({.0f, .083f * side, hip + .078f}, knee, .182f, .177f, pants);
            limb({knee.x, knee.y, knee.z + .081f}, {ankle, knee.y, .041f + lift}, .141f, .123f, pants);
            oval(ankle + .05f, knee.y, .072f + lift, .265f, .136f, .134f, 0x292627);
            oval(ankle + .05f, knee.y, .028f + lift, .272f, .138f, .052f, 0x726453);
            const float swing = -.29f * step;
            const bool pointing = indicate && side > 0;
            const bool holding = luggage && side > 0;
            Point armRoot = {0, width * .46f * side, shoulders + .022f};
            Point elbow = {pointing  ? .31f
                           : holding ? -.1f
                                     : swing * .45f,
                           side * (width * .53f + .048f), shoulders - (pointing ? .02f : .26f)};
            Point hand = {pointing   ? .626f
                          : carrying ? .37f
                          : holding  ? -.15f
                                     : swing + .096f,
                          side * .245f,
                          shoulders - (pointing   ? .05f
                                       : carrying ? .235f
                                                  : .529f)};
            limb(armRoot, elbow, .158f, .147f, coat);
            limb({elbow.x, elbow.y, elbow.z + .051f}, hand, .115f, .126f, coat);
            oval(hand.x, hand.y, hand.z - .023f, .093f, .069f, .136f, skin);
            if (pointing)
                limb(hand, {hand.x + .12f, hand.y, hand.z}, .028f, .025f, skin);
            // Face and gaze
            oval(.001f, .084f * side, eyes - .018f, .046f, .032f, .062f, skin);
            float blink = std::fmod(now + id * .9f, 3.8f) < .115f ? .002f : .012f;
            oval(.106f, .035f * side, eyes, .012f, .039f, blink, 0xf9e9d7);
            oval(.113f, .036f * side, eyes, .005f, .012f, blink, 0x362b28);
            oval(.105f, .036f * side, eyes + .019f, .011f, .048f, .007f, person.hair);
            oval(-.027f, .078f * side, eyes + .016f, .118f, .034f, .135f, person.hair);
        }
        oval(0, 0, eyes + .004f, .218f, .179f, .258f, skin);
        oval(.038f, 0, eyes - .055f, .155f, .149f, .153f, skin);
        oval(.113f, 0, eyes - .023f, .037f, .031f, .058f, skin);
        oval(.116f, 0, eyes - .074f, .012f, .055f - .02f * round, .011f + jaw * .036f, 0x7b3e35);
        oval(-.027f, 0, eyes + .072f, .216f, .199f, .148f, person.hair);
        oval(-.081f, 0, eyes + .012f, .089f, .18f, .204f, person.hair);
        if (person.female)
            oval(-.101f, 0, eyes - .067f, .102f, .207f, id == 3 ? .348f : .219f, person.hair);
        if (id == 1)
            oval(-.144f, 0, eyes + .046f, .125f, .122f, .124f, person.hair);
        if (id == 2)
        {
            oval(0, 0, eyes + .112f, .232f, .227f, .12f, 0x3c5261);
            oval(.116f, 0, eyes + .079f, .147f, .192f, .021f, 0x31424f);
        }
        if (id == 3)
            for (float y : {-.102f, .102f})
                oval(-.002f, y, eyes - .014f, .083f, .045f, .102f, 0x303941);
        if (id == 0 || id == 2)
        {
            oval(-.185f, 0, hip + .273f, .21f, .367f, .512f, id ? 0xb48333 : 0x303a36);
            oval(-.263f, 0, hip + .207f, .084f, .303f, .246f, id ? 0xe1b552 : 0x52634e);
            for (float side : {-1.f, 1.f})
                limb({-.06f, .155f * side, shoulders + .04f}, {.09f, .155f * side, hip + .09f}, .12f, .05f, 0x39382d);
        }
        if (luggage)
        {
            limb({-.15f, .246f, shoulders - .53f}, {-.41f, .25f, .35f}, .028f, .033f, Metal);
            oval(-.455f, .25f, .339f, .321f, .346f, .615f, 0x8b5035);
            for (float y : {.1f, .38f})
                oval(-.491f, y, .055f, .096f, .075f, .106f, Metal);
        }
    }
};
inline Point Traffic(int index, float time)
{
    const bool tram = index == 0;
    const int dir = index % 2 == 0 ? 1 : -1;
    return {tram ? -28.84f : (dir > 0 ? -33.2f : -20.7f),
            dir * (std::fmod(time * (tram ? 7.f : 10.f) + index * 37.f + 175.f, 390.f) - 195.f), 0};
}
inline bool indoor(Point p)
{
    return (p.x >= 8 && p.x <= 26 && p.y <= -14 && p.y >= -27) ||
           (p.x >= 13 && p.x <= 30 && p.y >= 15 && p.y <= 29) || (p.x >= 39 && p.x <= 57 && p.y >= -12 && p.y <= 6);
}
} // namespace RusStreet
