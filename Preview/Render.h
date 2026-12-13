#pragma once
#include <algorithm>
#include <array>
#include <cstring>
#include <map>
#include <vector>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "Performance.h"

namespace View
{
using namespace RusStreet;
inline Vector3 V(Point p)
{
    return {p.x, p.z, p.y};
}
inline Color rgb(Tint c, unsigned char a = 255)
{
    return {(unsigned char)(c >> 16), (unsigned char)(c >> 8), (unsigned char)c, a};
}
inline Color darker(Tint c, float m)
{
    Color v = rgb(c);
    return {static_cast<unsigned char>(v.r * m), static_cast<unsigned char>(v.g * m),
            static_cast<unsigned char>(v.b * m), 255};
}
inline Point origin(float yaw, Point pos, Point offset)
{
    return {pos.x + std::cos(yaw) * offset.x - std::sin(yaw) * offset.y,
            pos.y + std::sin(yaw) * offset.x + std::cos(yaw) * offset.y, pos.z + offset.z};
}
const char *Vertex = R"shader(#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
out vec3 p;
out vec3 n;
out vec3 paint;
void main(){
    p=vertexPosition;n=vertexNormal;paint=vertexColor.rgb;
    gl_Position=mvp*vec4(vertexPosition,1.0);
}
)shader";
const char *Fragment = R"shader(#version 330
in vec3 p;
in vec3 n;
in vec3 paint;
uniform vec3 eye;
uniform float dusk;
out vec4 color;
float hash(vec2 p){return fract(sin(dot(p,vec2(19.27,61.11)))*13234.3);}
float noise(vec2 p){
 vec2 q=floor(p),a=fract(p);a=a*a*(3.-2.*a);
 return mix(mix(hash(q),hash(q+vec2(1,0)),a.x),mix(hash(q+vec2(0,1)),hash(q+vec2(1,1)),a.x),a.y);
}
void main(){
 vec3 nor=normalize(n),view=normalize(eye-p);
 float distanceToEye=length(eye-p);
 float key=max(0.,dot(nor,normalize(vec3(-.47,.55,-.64))));
 vec3 light=mix(vec3(.65,.69,.78),vec3(.30,.36,.51),dusk)+vec3(.57,.40,.23)*key;
 float sky=.35+.5*nor.y;
 vec3 base=paint*light+.026*sky;
 vec2 uv=abs(nor.y)>.5?p.xz:vec2(abs(nor.x)>.5?p.z:p.x,p.y);
 float grain=hash(floor(uv*95.));
 if (p.y<.09 && nor.y>.3) {
   float wet=smoothstep(.44,.74,noise(p.xz*.83)+.12*noise(p.xz*4.));
   float shine=pow(1.-max(dot(nor,view),0.),3.);
   base=base*(.89+grain*.16)+mix(vec3(.35,.44,.51),vec3(.67,.53,.4),noise(p.xz*.2))*shine*(.16+wet*.65);
   if(p.x>-18.||p.x<-36.)base*=.9+.1*smoothstep(.0,.022,min(fract(p.x*1.4),fract(p.z*1.4)));
 } else {
   base*=.93+.07*noise(uv*1.7)+.075*grain;
   if(paint.r>.9&&paint.g>.66&&paint.b<.63) base+=vec3(.22,.14,.067)*(1.+dusk);
   if(paint.b>paint.r+.12&&paint.b>.42)base=mix(base,vec3(.61,.69,.74),.15+.12*noise(uv*.4));
 }
 if(p.y<4.0&&((p.x>=8.&&p.x<=26.&&p.z<-14.&&p.z>=-27.)||(p.x>13.&&p.x<30.&&p.z>15.&&p.z<29.)||(p.x>39.&&p.x<57.&&p.z>-12.&&p.z<6.)))base=base*vec3(1.1,1.,.82)+vec3(.17,.095,.04);
 vec3 mist=mix(vec3(.82,.80,.74),vec3(.39,.42,.52),dusk);
 color=vec4(mix(base,mist,1.-exp(-.013*max(0.,distanceToEye-5.))),1.);
}
)shader";
struct Surface
{
    std::vector<float> vertex, normal;
    std::vector<unsigned char> rgba;
    void append(const Mesh &mesh, const Part &part)
    {
        Vector3 scale = V(part.size), off = V(part.location);
        float r = part.roll * DEG2RAD, s = std::sin(r), c = std::cos(r);
        if (part.shape == Shape::Post)
            off.y -= scale.y * .5f;
        Color shade = rgb(part.color);
        int count = mesh.triangleCount * 3;
        for (int i = 0; i < count; i++)
        {
            int k = (mesh.indices ? mesh.indices[i] : i) * 3;
            const float *point = mesh.vertices + k;
            const float *nor = mesh.normals + k;
            float x = point[0] * scale.x, z = point[2] * scale.z;
            vertex.insert(vertex.end(), {off.x + x * c - z * s, off.y + point[1] * scale.y, off.z + x * s + z * c});
            normal.insert(normal.end(), {nor[0] * c - nor[2] * s, nor[1], nor[0] * s + nor[2] * c});
            rgba.insert(rgba.end(), {shade.r, shade.g, shade.b, shade.a});
        }
    }
    template <class T> static T *copy(const std::vector<T> &data)
    {
        void *ptr = MemAlloc(static_cast<unsigned int>(data.size() * sizeof(T)));
        std::memcpy(ptr, data.data(), data.size() * sizeof(T));
        return (T *)ptr;
    }
    Mesh build()
    {
        Mesh m{};
        m.vertexCount = int(vertex.size() / 3);
        m.triangleCount = m.vertexCount / 3;
        m.vertices = copy(vertex);
        m.normals = copy(normal);
        m.colors = copy(rgba);
        m.texcoords = (float *)MemAlloc(m.vertexCount * 2 * sizeof(float));
        std::memset(m.texcoords, 0, m.vertexCount * 2 * sizeof(float));
        UploadMesh(&m, false);
        return m;
    }
};
struct Block
{
    Plan plan;
    std::vector<Mesh> sections;
    Material material{};
    Shader shader{};
    std::vector<Part> obstacles;
    std::vector<std::pair<Sign, RenderTexture2D>> signs;
    void bake(Font font)
    {
        shader = LoadShaderFromMemory(Vertex, Fragment);
        material = LoadMaterialDefault();
        material.shader = shader;
        Mesh shapes[] = {GenMeshCube(1, 1, 1), GenMeshSphere(.5f, 5, 8), GenMeshCylinder(.5f, 1, 9)};
        Surface surface;
        for (const Part &part : plan.parts)
        {
            if (part.solid)
                obstacles.push_back(part);
            surface.append(shapes[int(part.shape)], part);
            if (surface.vertex.size() > 185000)
            {
                sections.push_back(surface.build());
                surface = Surface();
            }
        }
        if (!surface.vertex.empty())
            sections.push_back(surface.build());
        for (auto shape : shapes)
            UnloadMesh(shape);
        for (const auto &item : plan.signs)
        {
            int w = int(MeasureTextEx(font, item.text.c_str(), 48, 1).x) + 10;
            auto tex = LoadRenderTexture(w, 64);
            BeginTextureMode(tex);
            ClearBackground(BLANK);
            DrawTextEx(font, item.text.c_str(), {5, 8}, 48, 1, rgb(item.color));
            EndTextureMode();
            SetTextureFilter(tex.texture, TEXTURE_FILTER_BILINEAR);
            signs.push_back({item, tex});
        }
    }
    bool passable(Point p, bool open, float radius = .26f) const
    {
        if (!open && std::abs(p.x - 44) < radius + .09f && std::abs(p.y + 3) < 1.05f)
            return false;
        for (const Part &piece : obstacles)
        {
            if (std::abs(p.x - piece.location.x) < piece.size.x * .5f + radius &&
                std::abs(p.y - piece.location.y) < piece.size.y * .5f + radius)
                return false;
        }
        return std::abs(p.x) < 199.5f && std::abs(p.y) < 199.5f;
    }
    void paint(const Camera3D &camera, float dusk)
    {
        SetShaderValue(shader, GetShaderLocation(shader, "eye"), &camera.position, SHADER_UNIFORM_VEC3);
        SetShaderValue(shader, GetShaderLocation(shader, "dusk"), &dusk, SHADER_UNIFORM_FLOAT);
        for (const auto &mesh : sections)
            DrawMesh(mesh, material, MatrixIdentity());
        for (auto &pair : signs)
        {
            const auto &sign = pair.first;
            auto tex = pair.second.texture;
            float angle = sign.facing * DEG2RAD;
            Vector3 axis = {std::cos(angle), 0, std::sin(angle)}, p = V(sign.location);
            if (Vector3DotProduct(axis, Vector3Subtract(camera.position, p)) < 0 ||
                Vector3Distance(camera.position, p) > 87)
                continue;
            Camera3D face = camera;
            face.position = Vector3Add(p, axis);
            face.target = p;
            face.up = {0, 1, 0};
            DrawBillboardRec(face, tex, {0, 0, (float)tex.width, -(float)tex.height}, p,
                             {sign.height * tex.width / tex.height, sign.height}, WHITE);
        }
    }
    void clear()
    {
        for (auto &m : sections)
            UnloadMesh(m);
        for (auto &t : signs)
            UnloadRenderTexture(t.second);
        UnloadMaterial(material);
    }
};
inline void person(Point pos, float angle, int index, float now, float gait, float stride, float jaw, float round,
                   bool point, bool carrying, bool seated, bool luggage)
{
    Performance pose(index, now, gait, stride, jaw, round, point, carrying, seated, luggage);
    DrawCylinder({pos.x, .036f, pos.y}, .35f, .35f, .005f, 20, {24, 26, 29, 69});
    float s = Cast[index].female ? .953f : 1;
    for (const auto &piece : pose.pieces)
    {
        Vector3 a = V(piece.a), b = V(piece.b), center = Vector3Scale(Vector3Add(a, b), .5f);
        const float h = Vector3Distance(a, b);
        const auto axis = Vector3Normalize(Vector3Subtract(b, a));
        const float theta = std::acos(Clamp(axis.y, -1.f, 1.f)) * RAD2DEG;
        rlPushMatrix();
        rlTranslatef(pos.x, pos.z, pos.y);
        rlRotatef(-angle * RAD2DEG, 0, 1, 0);
        rlScalef(s, s, s);
        rlTranslatef(center.x, center.y, center.z);
        if (theta > .01f && theta < 179.99f)
            rlRotatef(theta, axis.z, 0, -axis.x);
        rlScalef(piece.width * .5f, h * .525f, piece.depth * .5f);
        // Curved cross sections retain volume as the knees, head and elbows move.
        for (int j = 0; j < 8; j++)
        {
            const float r0 = PI * j / 8.f, r1 = PI * (j + 1) / 8;
            rlBegin(RL_TRIANGLES);
            for (int k = 0; k < 10; k++)
            {
                float u0 = k * PI / 5.f, u1 = (k + 1) * PI / 5.f;
                auto vertex = [&](float v, float u) {
                    float x = std::sin(v) * std::cos(u), y = std::cos(v), z = std::sin(v) * std::sin(u);
                    Color c = darker(piece.color, .79f + .19f * y - .06f * z);
                    rlColor4ub(c.r, c.g, c.b, 255);
                    rlVertex3f(x, y, z);
                };
                vertex(r0, u0);
                vertex(r0, u1);
                vertex(r1, u0);
                vertex(r1, u0);
                vertex(r0, u1);
                vertex(r1, u1);
            }
            rlEnd();
        }
        rlPopMatrix();
    }
    if (carrying)
        DrawCubeV(V(origin(angle, pos, {.4f, 0, 1.21f})), {.41f, .35f, .54f}, rgb(0xb48e58));
}
inline void vehicle(int i, float now)
{
    Point p = Traffic(i, now);
    bool tram = i == 0;
    const Tint colors[] = {0x247b9e, 0xc4a853, 0x9d4740, 0x5c6c74, 0xd8d9d3, 0x3e505e, 0xc5b586};
    auto part = [&](float x, float y, float z, float w, float d, float h, Tint tint) {
        DrawCube({p.x + x, z, p.y + y}, w, h, d, rgb(tint));
    };
    float width = tram ? 2.4f : 1.85f, length = tram ? 14.f : 4.1f;
    part(0, 0, tram ? 1.7f : .65f, width, length, tram ? 2.7f : .83f, colors[i % 7]);
    part(0, 0, tram ? 2.f : 1.3f, width + .03f, tram ? length + .02f : 2.35f, tram ? 1.19f : .56f, 0x394b56);
    part(0, 0, tram ? 3.11f : 1.59f, width - .04f, tram ? length : 2.28f, .1f, 0x9aabad);
    if (tram)
    {
        for (int j = -6; j <= 6; j += 2)
            part(0, j, 2, width + .07f, .11f, 1.23f, Cream);
        DrawCylinderEx({p.x, 3.15f, p.y}, {p.x, 5.43f, p.y + 1.8f}, .043f, .043f, 6, rgb(Metal));
    }
    for (float x : {-.68f, .68f})
    {
        part(x, length * .5f + .01f, .74f, .4f, .08f, .22f, Light);
        part(x, -length * .5f - .01f, .74f, .4f, .08f, .21f, Red);
    }
    for (float y : {-length * .32f, length * .32f})
        DrawCylinderEx({p.x - width * .52f, .34f, p.y + y}, {p.x + width * .52f, .34f, p.y + y}, .33f, .33f, 14,
                       rgb(0x242b31));
}
} // namespace View
