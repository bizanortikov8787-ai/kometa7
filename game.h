// Комета-7. Глава 1: «Первый костюм». Вся логика и графика игры.
#pragma once
#include <cmath>
#include <cwchar>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>

// Эти две функции даёт main.cpp
void drawText(float x, float y, const wchar_t* s);
float textWidth(const wchar_t* s);

enum { K_ENTER = 13, K_SHIFT = 16, K_SPACE = 32, K_MOUSE = 1 };
struct Input { bool down[256] = {}, hit[256] = {}; float mx = 0, my = 0; };

const float PI = 3.14159265f;
struct V { float x, y, z; };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float len(V a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
inline float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
inline float smooth(float t) { t = clamp01(t); return t * t * (3 - 2 * t); }
inline float rnd(float a, float b) { return a + (b - a) * (std::rand() / (float)RAND_MAX); }
struct Col { float r, g, b; };
const Col WHITE{.89f, .93f, .98f}, MINT{.30f, .91f, .76f}, DARK{.09f, .15f, .25f}, STEEL{.34f, .40f, .50f},
    CYAN{.49f, .95f, 1.f}, SKIN{.94f, .74f, .56f}, HOODIE{.85f, .48f, .20f}, JEANS{.17f, .21f, .31f},
    HAIR{.25f, .16f, .10f}, GOLD{1.f, .83f, .36f}, RED{.91f, .27f, .43f};

// Куб с простым освещением граней; glow = светится сам
inline void box(float x, float y, float z, float w, float h, float d, Col c, bool glow = false) {
    float a = x - w / 2, b = x + w / 2, e = y - h / 2, f = y + h / 2, g = z - d / 2, k = z + d / 2;
    auto s = [&](float m) { if (glow) m = 1; glColor3f(c.r * m, c.g * m, c.b * m); };
    glBegin(GL_QUADS);
    s(1.0f);  glVertex3f(a, f, g); glVertex3f(a, f, k); glVertex3f(b, f, k); glVertex3f(b, f, g);
    s(.45f);  glVertex3f(a, e, g); glVertex3f(b, e, g); glVertex3f(b, e, k); glVertex3f(a, e, k);
    s(.85f);  glVertex3f(a, e, k); glVertex3f(b, e, k); glVertex3f(b, f, k); glVertex3f(a, f, k);
    s(.62f);  glVertex3f(a, e, g); glVertex3f(a, f, g); glVertex3f(b, f, g); glVertex3f(b, e, g);
    s(.74f);  glVertex3f(b, e, g); glVertex3f(b, f, g); glVertex3f(b, f, k); glVertex3f(b, e, k);
    s(.55f);  glVertex3f(a, e, g); glVertex3f(a, e, k); glVertex3f(a, f, k); glVertex3f(a, f, g);
    glEnd();
}

struct Pose { float armL = 0, armR = 0, spreadL = 0, spreadR = 0, legL = 0, legR = 0, lean = 0, bob = 0, head = 0, wings = 0; };
inline Pose mix(Pose a, Pose b, float t) {
    float* p = &a.armL; float* q = &b.armL;
    for (int i = 0; i < 10; i++) p[i] += (q[i] - p[i]) * t;
    return a;
}

struct Building { float x, z, w, d, h; Col c; };
struct Spark { V p, v; float t; Col c; };
struct Shot { V p, v; float t; bool enemy; };
struct Drone { V p, home; int hp; float cd, ph, flash; };

enum Stage { TITLE, INTRO, PARTS, RETURN, SUITUP, RINGS, FIGHT, BOSS, WIN, LOSE };

struct Game {
    Stage stage = TITLE, retry = FIGHT;
    V pos{0, 0, 6}, vel{0, 0, 0};
    float yaw = PI, camYaw = PI, camPitch = .25f, time = 0, st = 0, walk = 0, cool = 0, aim = 0, land = 0, hurt = 0, shake = 0;
    int hp = 100, line = 0, ring = 0;
    bool suit = false, paused = false, flying = false, quit = false;
    Pose pose;
    std::vector<Building> city; std::vector<Spark> sparks; std::vector<Shot> shots; std::vector<Drone> drones;
    V parts[3] = {{38, 1, 2}, {-2, 1, -40}, {-38, 1, 20}};
    bool got[3] = {false, false, false};
    V rings[6] = {{0, 12, -18}, {20, 18, -36}, {40, 26, -10}, {18, 32, 24}, {-22, 24, 30}, {-30, 14, -4}};

    Game() {
        std::srand(7);
        for (int i = -4; i <= 4; i++) for (int j = -4; j <= 4; j++) {
            if (std::abs(i) + std::abs(j) < 2 || (i == 0 || j == 0)) continue;
            Col c[] = {{.29f, .33f, .47f}, {.36f, .31f, .49f}, {.25f, .38f, .46f}, {.42f, .35f, .41f}};
            city.push_back({i * 18.f, j * 18.f, rnd(6, 9), rnd(6, 9), rnd(5, 20), c[std::rand() % 4]});
        }
    }
    void go(Stage s) { stage = s; st = 0; line = 0; shots.clear(); }
    void burst(V p, Col c, int n, float force = 9) {
        for (int i = 0; i < n; i++) sparks.push_back({p, {rnd(-force, force), rnd(-force * .5f, force), rnd(-force, force)}, rnd(.3f, .9f), c});
    }
    void spawnDrones(int n, bool boss) {
        drones.clear();
        for (int i = 0; i < n; i++) {
            float a = i * 2 * PI / n;
            V h = boss ? V{0, 22, -28} : V{std::cos(a) * 26, 12.f + (i % 3) * 5, std::sin(a) * 26};
            drones.push_back({h + V{0, 30, 0}, h, boss ? 60 : 3, rnd(2, 4), a, 0});
        }
    }
    const Building* inside(float x, float z) const {
        for (auto& b : city) if (std::fabs(x - b.x) < b.w / 2 + .7f && std::fabs(z - b.z) < b.d / 2 + .7f) return &b;
        return nullptr;
    }

    // Диалоги: пары «кто говорит, что говорит»
    std::vector<std::pair<const wchar_t*, const wchar_t*>> talk() const {
        if (stage == INTRO) return {
            {L"Искра", L"Макс, проснись! Над городом чужие дроны."},
            {L"Макс", L"Дедушкин костюм... «Комета». Он же разобран!"},
            {L"Искра", L"Три детали разбросало по городу: ядро, крылья и шлем."},
            {L"Макс", L"Значит, соберу. Показывай, где они."}};
        if (stage == WIN) return {
            {L"Искра", L"Матка роя уничтожена. Город спасён!"},
            {L"Макс", L"Это ведь не всё, да?"},
            {L"Искра", L"Сигнал шёл с Луны. Продолжение в главе 2."}};
        return {};
    }

    void update(float dt, Input& in) {
        if (in.hit[27] && stage != TITLE) paused = !paused;
        if (paused) { if (in.hit['Q']) quit = true; return; }
        time += dt; st += dt;
        for (auto& s : sparks) { s.t -= dt; s.v.y -= 12 * dt; s.p = s.p + s.v * dt; }
        sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.t <= 0; }), sparks.end());
        hurt = std::max(0.f, hurt - dt); shake = std::max(0.f, shake - dt * 2);
        if (stage == TITLE) { camYaw = PI + std::sin(time * .3f) * .6f; animate(dt, 0); if (in.hit[K_ENTER]) { go(INTRO); camYaw = PI; } return; }
        if (stage == INTRO || stage == WIN) {
            animate(dt, 0);
            if (in.hit[K_ENTER] || in.hit[K_SPACE]) {
                if (++line >= (int)talk().size()) { if (stage == INTRO) go(PARTS); else { *this = Game(); } }
            }
            return;
        }
        if (stage == LOSE) { if (in.hit[K_ENTER]) { hp = 100; pos = {0, 0, 6}; vel = {0, 0, 0}; go(retry); spawnDrones(retry == BOSS ? 1 : 6, retry == BOSS); } return; }
        if (stage == SUITUP) { suitScene(dt); return; }

        camYaw -= in.mx * .003f; camPitch = std::max(-.9f, std::min(1.1f, camPitch + in.my * .0025f));
        float f = (float)in.down['W'] - (float)in.down['S'], r = (float)in.down['D'] - (float)in.down['A'];
        float n = std::max(1.f, std::sqrt(f * f + r * r)), sn = std::sin(camYaw), cs = std::cos(camYaw);
        V dir{(sn * f - cs * r) / n, 0, (cs * f + sn * r) / n};
        if (suit && in.hit['F']) { flying = !flying; if (flying) { vel.y = 10; burst(pos, CYAN, 30, 6); } }
        float speed = flying ? (in.down[K_SHIFT] ? 34.f : 18.f) : (in.down[K_SHIFT] ? 14.f : 8.f);
        float k = clamp01(dt * (flying ? 3.f : 12.f));
        vel.x += (dir.x * speed - vel.x) * k; vel.z += (dir.z * speed - vel.z) * k;
        if (flying) { float up = (float)in.down[K_SPACE] - (float)in.down['C']; vel.y += (up * 14 - vel.y) * clamp01(dt * 4); }
        else { vel.y -= 28 * dt; }
        float nx = std::max(-85.f, std::min(85.f, pos.x + vel.x * dt)), nz = std::max(-85.f, std::min(85.f, pos.z + vel.z * dt));
        const Building* b = inside(nx, pos.z); if (!b || pos.y >= b->h - .05f) pos.x = nx; else vel.x = 0;
        b = inside(pos.x, nz); if (!b || pos.y >= b->h - .05f) pos.z = nz; else vel.z = 0;
        b = inside(pos.x, pos.z); float floor = b && pos.y >= b->h - .5f ? b->h : 0;
        float fall = vel.y;
        pos.y = std::min(60.f, pos.y + vel.y * dt);
        if (pos.y <= floor) {
            pos.y = floor; vel.y = 0;
            if (fall < -9) { land = .5f; shake = .35f; burst(pos, suit ? CYAN : STEEL, 24, 7); }
            if (flying && fall < -2) flying = false;
            if (!flying && in.down[K_SPACE]) vel.y = 11;
        }
        bool grounded = pos.y <= floor + .05f;
        if (aim > 0) yaw = camYaw; else if (f || r) yaw = std::atan2(dir.x, dir.z);
        float hs = std::sqrt(vel.x * vel.x + vel.z * vel.z);
        if (grounded) walk += hs * dt * 1.15f;
        cool -= dt; aim -= dt; land -= dt;
        if (suit && in.down[K_MOUSE] && cool <= 0) fire();
        animate(dt, grounded ? hs : -1);
        if (flying && std::rand() % 2) for (int s : {-1, 1}) sparks.push_back({pos + V{std::cos(yaw) * .3f * s, .1f, -std::sin(yaw) * .3f * s}, {rnd(-1, 1), rnd(-7, -3), rnd(-1, 1)}, .35f, CYAN});

        V chest = pos + V{0, 1.8f, 0};
        if (stage == PARTS) {
            int count = 0;
            for (int i = 0; i < 3; i++) {
                if (!got[i] && len(parts[i] - chest) < 2.6f) { got[i] = true; burst(parts[i], GOLD, 50); }
                count += got[i];
            }
            if (count == 3) go(RETURN);
        } else if (stage == RETURN && len(pos) < 3 && in.hit['E']) { go(SUITUP); pos = {0, 0, 0}; vel = {0, 0, 0}; yaw = 0; }
        else if (stage == RINGS && len(rings[ring] - chest) < 4) {
            burst(rings[ring], MINT, 40);
            if (++ring == 6) { go(FIGHT); spawnDrones(6, false); }
        }
        if (stage == FIGHT || stage == BOSS) combat(dt);
    }

    void fire() {
        cool = .18f; aim = .45f; yaw = camYaw;
        V from = pos + V{-std::cos(yaw) * .85f, 2.2f, std::sin(yaw) * .85f};
        V to = pos + V{std::sin(camYaw) * std::cos(camPitch) * 50, 3 - std::sin(camPitch) * 50, std::cos(camYaw) * std::cos(camPitch) * 50};
        float best = .93f; V look = to - from; look = look * (1 / len(look));
        for (auto& d : drones) { V q = d.p - from; float l = len(q); V u = q * (1 / l); float dot = u.x * look.x + u.y * look.y + u.z * look.z; if (dot > best && l < 70) { best = dot; to = d.p; } }
        V v = to - from; shots.push_back({from, v * (80 / len(v)), 1.2f, false});
        burst(from, CYAN, 4, 3);
    }

    void combat(float dt) {
        V chest = pos + V{0, 1.8f, 0}; bool boss = stage == BOSS;
        for (auto& d : drones) {
            d.ph += dt; d.flash -= dt;
            V want = d.home + V{std::sin(d.ph * .8f) * (boss ? 22.f : 7.f), std::sin(d.ph * 1.7f) * 3, std::cos(d.ph * .6f) * (boss ? 10.f : 7.f)};
            d.p = d.p + (want - d.p) * clamp01(dt * 1.5f);
            if ((d.cd -= dt) <= 0) {
                d.cd = boss ? (d.hp < 30 ? .8f : 1.4f) : rnd(2.2f, 4);
                for (int i = boss ? -2 : 0; i <= (boss ? 2 : 0); i++) { V v = chest - d.p + V{i * 3.f, 0, i * 2.f}; shots.push_back({d.p, v * (24 / len(v)), 4, true}); }
            }
        }
        for (auto& s : shots) {
            s.t -= dt; s.p = s.p + s.v * dt;
            if (s.enemy) { if (len(s.p - chest) < 1.3f) { s.t = 0; hp -= 8; hurt = .35f; shake = .3f; burst(s.p, RED, 14); } }
            else for (auto& d : drones) if (s.t > 0 && d.hp > 0 && len(s.p - d.p) < (boss ? 4.f : 1.8f)) { s.t = 0; d.hp--; d.flash = .1f; burst(s.p, GOLD, 8, 5); if (d.hp <= 0) burst(d.p, GOLD, boss ? 220 : 50, boss ? 20.f : 10.f); }
        }
        shots.erase(std::remove_if(shots.begin(), shots.end(), [](const Shot& s) { return s.t <= 0; }), shots.end());
        drones.erase(std::remove_if(drones.begin(), drones.end(), [](const Drone& d) { return d.hp <= 0; }), drones.end());
        if (hp <= 0) { retry = stage; go(LOSE); }
        else if (drones.empty()) { if (boss) { go(WIN); flying = false; pos.y = 0; pos = {0, 0, 6}; yaw = 0; camYaw = PI; camPitch = .2f; } else { hp = 100; go(BOSS); spawnDrones(1, true); } }
    }

    // Сцена переодевания: подъём, сборка деталей, вспышка, поза героя
    void suitScene(float dt) {
        camYaw = PI + std::min(0.f, st - 6.8f) * .9f; camPitch = .12f;
        pos.y = st < 5.2f ? smooth(st / 1.2f) * 2.2f : 2.2f * (1 - smooth((st - 5.2f) / .35f));
        Pose p;
        if (st < 5.2f) { p.spreadL = p.spreadR = 55 * smooth(st); p.head = -12; p.legL = -6; p.legR = 6; }
        else if (st < 6.3f) { p.lean = 28; p.legL = -55; p.legR = 35; p.armL = -35; p.armR = 40; p.bob = -.5f; p.wings = 1; }
        else { p.armR = -165; p.spreadL = 25; p.wings = 1; p.head = -8; }
        pose = mix(pose, p, clamp01(dt * 9));
        if (st < 4.6f && std::rand() % 3 == 0) { float a = st * 9; sparks.push_back({{std::cos(a) * 3, 0, std::sin(a) * 3}, {0, rnd(5, 11), 0}, .8f, CYAN}); }
        if (st >= 4.6f && st - dt < 4.6f) burst({0, 4, 0}, CYAN, 160, 14);
        if (st >= 5.5f && st - dt < 5.5f) { shake = .8f; burst({0, .2f, 0}, MINT, 120, 15); }
        if (st > 8) { suit = true; go(RINGS); camYaw = PI; camPitch = .15f; yaw = PI; }
    }

    // speed < 0 значит персонаж в воздухе
    void animate(float dt, float speed) {
        Pose p;
        if (flying) {
            float fast = clamp01(std::sqrt(vel.x * vel.x + vel.z * vel.z) / 30);
            p.lean = fast * 72; p.armL = p.armR = 25 * fast; p.spreadL = p.spreadR = 20 - 10 * fast;
            p.legL = 8 + std::sin(time * 3) * 5; p.legR = -4 - std::sin(time * 3) * 5; p.head = -fast * 55; p.wings = 1; p.bob = std::sin(time * 2.5f) * .15f * (1 - fast);
        } else if (speed < 0) { p.armL = -140; p.armR = -35; p.legL = -40; p.legR = 18; p.spreadL = p.spreadR = 15; }
        else if (speed > .6f) {
            float a = std::sin(walk) * std::min(55.f, speed * 5);
            p.legL = a; p.legR = -a; p.armL = -a; p.armR = a; p.lean = speed * 1.1f; p.bob = std::fabs(std::cos(walk)) * .12f;
        } else { float s = std::sin(time * 2); p.spreadL = p.spreadR = 4 + s * 2; p.bob = s * .03f; p.head = std::sin(time * .7f) * 4; }
        if (stage == WIN) { p.armR = -165 + std::sin(time * 6) * 12; p.spreadL = 30; p.wings = 1; p.bob = std::fabs(std::sin(time * 3)) * .25f; }
        if (land > 0) { p.bob = -land; p.legL = -45; p.legR = 30; p.lean = 25; p.armL = p.armR = -20; }
        if (aim > 0) { p.armR = -90 + camPitch * 50; p.head = camPitch * 25; }
        pose = mix(pose, p, clamp01(dt * 12));
    }

    // ---------- Рисование ----------
    // Деталь костюма: прилетает по спирали во время сцены переодевания
    void armor(int order, float x, float y, float z, float w, float h, float d, Col c, bool glow = false) {
        float t = suit ? 1 : stage == SUITUP ? smooth((st - 1.0f - order * .36f) / .7f) : 0;
        if (t <= 0) return;
        float e = 1 - t;
        glPushMatrix(); glTranslatef(x, y, z);
        glRotatef(e * 540, 0, 1, 0); glTranslatef(e * (order % 2 ? 7.f : -7.f), e * 3, e * 4); glRotatef(e * 360, 1, 0, 1);
        bool flash = stage == SUITUP && t < 1;
        box(0, 0, 0, w, h, d, flash ? CYAN : c, glow || flash);
        glPopMatrix();
    }
    void hero() {
        glPushMatrix(); glTranslatef(pos.x, pos.y + pose.bob, pos.z); glRotatef(yaw * 180 / PI, 0, 1, 0);
        glTranslatef(0, 1.2f, 0); glRotatef(pose.lean, 1, 0, 0); glTranslatef(0, -1.2f, 0);
        for (int s : {-1, 1}) {          // ноги
            glPushMatrix(); glTranslatef(s * .29f, 1.2f, 0); glRotatef(s < 0 ? pose.legR : pose.legL, 1, 0, 0);
            box(0, -.55f, 0, .48f, 1.15f, .48f, JEANS); box(0, -1.1f, .06f, .5f, .2f, .6f, DARK);
            int o = s < 0 ? 0 : 1;
            armor(o, 0, -.32f, 0, .6f, .6f, .6f, STEEL); armor(o + 2, 0, -.92f, .03f, .66f, .62f, .68f, WHITE);
            armor(o + 2, 0, -.82f, .39f, .3f, .22f, .05f, MINT, true);
            if (flying) { float l = rnd(.4f, .9f) + len(vel) * .02f; box(0, -1.25f - l / 2, 0, .3f, l, .3f, CYAN, true); box(0, -1.25f - l * .3f, 0, .16f, l * .6f, .16f, {1, 1, 1}, true); }
            glPopMatrix();
        }
        box(0, 1.82f, 0, 1.1f, 1.25f, .58f, HOODIE);
        armor(6, 0, 1.98f, 0, 1.28f, .92f, .76f, WHITE); armor(5, 0, 1.34f, 0, 1.16f, .34f, .68f, STEEL);
        armor(7, -.28f, 2.14f, .41f, .46f, .12f, .06f, MINT, true); armor(7, .28f, 2.14f, .41f, .46f, .12f, .06f, MINT, true);
        armor(8, 0, 1.95f, -.54f, .8f, 1.0f, .34f, STEEL);
        for (int s : {-1, 1}) {          // крылья раскрываются в полёте
            float open = suit ? pose.wings : smooth((st - 5.2f) / .6f);
            glPushMatrix(); glTranslatef(s * .35f, 2.25f, -.72f); glRotatef(s * (-70 + 90 * open), 0, 0, 1); glRotatef(s * 22 * open, 0, 1, 0);
            armor(9, s * .85f, 0, 0, 1.7f, .26f, .1f, MINT); armor(9, s * .7f, -.28f, 0, 1.25f, .2f, .08f, WHITE); armor(9, s * .5f, -.52f, 0, .85f, .16f, .06f, STEEL);
            armor(9, s * 1.76f, 0, 0, .14f, .26f, .12f, CYAN, true);
            glPopMatrix();
        }
        for (int s : {-1, 1}) {          // руки (s=-1 правая)
            glPushMatrix(); glTranslatef(s * .8f, 2.35f, 0); glRotatef(s * (s < 0 ? pose.spreadR : pose.spreadL), 0, 0, 1); glRotatef(s < 0 ? pose.armR : pose.armL, 1, 0, 0);
            box(0, -.5f, 0, .43f, 1.15f, .43f, HOODIE); box(0, -1.17f, 0, .38f, .24f, .38f, SKIN);
            int o = s < 0 ? 10 : 11;
            armor(o, s * .04f, -.02f, 0, .72f, .46f, .72f, MINT); armor(o, 0, -.85f, 0, .6f, .68f, .6f, WHITE);
            armor(o, 0, -.55f, 0, .62f, .08f, .62f, CYAN, true);
            if (s < 0 && aim > .35f) box(0, -1.5f, 0, .34f, .34f, .34f, CYAN, true);
            glPopMatrix();
        }
        glPushMatrix(); glTranslatef(0, 2.5f, 0); glRotatef(pose.head, 1, 0, 0);
        box(0, .43f, 0, .8f, .8f, .8f, SKIN); box(0, .87f, -.04f, .86f, .18f, .86f, HAIR); box(0, .55f, -.4f, .86f, .5f, .1f, HAIR);
        for (int s : {-1, 1}) box(s * .18f, .48f, .41f, .12f, std::fmod(time, 3.5f) < .12f ? .03f : .15f, .03f, DARK);
        box(0, .23f, .41f, .3f, .06f, .03f, {.55f, .23f, .23f});
        armor(12, 0, .46f, 0, .98f, .98f, .98f, WHITE); armor(12, 0, .99f, -.05f, .2f, .12f, .8f, MINT);
        armor(13, 0, .49f, .5f, .76f, .26f, .06f, DARK); armor(13, 0, .5f, .535f, .62f, .07f, .02f, CYAN, true);
        armor(13, -.53f, .45f, 0, .1f, .3f, .3f, MINT); armor(13, .53f, .45f, 0, .1f, .3f, .3f, MINT);
        glPopMatrix(); glPopMatrix();
    }

    void world() {
        box(0, -.5f, 0, 200, 1, 200, {.17f, .33f, .28f});
        for (int i = -4; i <= 4; i++) { box(i * 18.f + 9, .02f, 0, 4, .02f, 180, {.16f, .18f, .26f}); box(0, .04f, i * 18.f + 9, 180, .02f, 4, {.16f, .18f, .26f}); }
        for (auto& b : city) {
            box(b.x, b.h / 2, b.z, b.w, b.h, b.d, b.c); box(b.x, b.h + .15f, b.z, b.w + .4f, .3f, b.d + .4f, DARK);
            for (float y = 2; y < b.h - 1; y += 3) { box(b.x, y, b.z, b.w + .08f, .9f, b.d * .65f, {.85f, .71f, .4f}, true); box(b.x, y, b.z, b.w * .65f, .9f, b.d + .08f, {.85f, .71f, .4f}, true); }
        }
        box(0, .08f, 0, 5, .1f, 5, STEEL);       // площадка мастерской
        float glow = stage == RETURN || stage == SUITUP ? .7f + .3f * std::sin(time * 6) : .4f;
        for (int s : {-1, 1}) { box(s * 2.5f, .16f, 0, .2f, .1f, 5.2f, {MINT.r * glow, MINT.g * glow, MINT.b * glow}, true); box(0, .16f, s * 2.5f, 5.2f, .1f, .2f, {MINT.r * glow, MINT.g * glow, MINT.b * glow}, true); }
        if (stage == RETURN) for (int i = 0; i < 12; i++) box(0, 3 + i * 3.f + std::fmod(time * 3, 3.f), 0, .3f, 1.4f, .3f, MINT, true);
        if (stage == PARTS) for (int i = 0; i < 3; i++) if (!got[i]) {
            glPushMatrix(); glTranslatef(parts[i].x, 1.6f + std::sin(time * 3 + i) * .3f, parts[i].z); glRotatef(time * 90, 0, 1, 0);
            if (i == 0) { box(0, 0, 0, .8f, .8f, .8f, CYAN, true); box(0, 0, 0, 1.2f, .2f, 1.2f, STEEL); }
            if (i == 1) { box(.7f, 0, 0, 1.2f, .25f, .1f, MINT); box(-.7f, 0, 0, 1.2f, .25f, .1f, MINT); }
            if (i == 2) { box(0, 0, 0, .9f, .9f, .9f, WHITE); box(0, 0, .47f, .7f, .22f, .06f, CYAN, true); }
            glPopMatrix();
            for (int j = 0; j < 14; j++) box(parts[i].x, 4 + j * 2.5f, parts[i].z, .25f, 1.2f, .25f, GOLD, true);
        }
        if (stage == RINGS) for (int i = ring; i < 6; i++) {
            glPushMatrix(); glTranslatef(rings[i].x, rings[i].y, rings[i].z); glRotatef(time * 30, 0, 1, 0);
            for (int j = 0; j < 16; j++) { float a = j * PI / 8; box(std::cos(a) * 3.2f, std::sin(a) * 3.2f, 0, .7f, .7f, .5f, i == ring ? GOLD : STEEL, i == ring); }
            glPopMatrix();
        }
        for (auto& d : drones) {
            float s = stage == BOSS ? 3.2f : 1;
            glPushMatrix(); glTranslatef(d.p.x, d.p.y, d.p.z); glRotatef(std::atan2(pos.x - d.p.x, pos.z - d.p.z) * 180 / PI, 0, 1, 0); glScalef(s, s, s);
            Col c = d.flash > 0 ? Col{1, 1, 1} : stage == BOSS ? Col{.45f, .25f, .72f} : RED;
            box(0, 0, 0, 1.6f, .8f, 1.5f, c, d.flash > 0); box(0, 0, .77f, .55f, .3f, .05f, GOLD, true);
            for (int a : {-1, 1}) { box(a * 1.2f, .15f, 0, .8f, .15f, .25f, STEEL); glPushMatrix(); glTranslatef(a * 1.6f, .35f, 0); glRotatef(time * 900, 0, 1, 0); box(0, 0, 0, 1.4f, .05f, .14f, WHITE); glPopMatrix(); }
            glPopMatrix();
        }
        for (auto& s : shots) box(s.p.x, s.p.y, s.p.z, .45f, .45f, .45f, s.enemy ? RED : CYAN, true);
        for (auto& s : sparks) { float q = .08f + s.t * .22f; box(s.p.x, s.p.y, s.p.z, q, q, q, s.c, true); }
        for (int i = 0; i < 150; i++) { float a = i * 2.4f, y = 25 + (i * 37 % 80); box(std::cos(a) * 130, y, std::sin(a) * 130, .5f, .5f, .5f, WHITE, true); }
    }

    void center(int w, float y, const wchar_t* s) { drawText((w - textWidth(s)) / 2, y, s); }
    void rect(float x, float y, float w, float h, float r, float g, float b, float a) {
        glColor4f(r, g, b, a); glBegin(GL_QUADS); glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h); glEnd();
    }

    void render(int w, int h) {
        glViewport(0, 0, w, h); glClearColor(.07f, .11f, .22f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST); glDisable(GL_BLEND);
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        double n = .3, t = n * .55, a = (double)w / h;
        glFrustum(-t * a, t * a, -t, t, n, 500);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        float dist = stage == SUITUP ? 8.5f - smooth((st - 5.5f) / 1.5f) * 1.5f : stage == INTRO || stage == WIN || stage == TITLE ? 7.5f : flying ? 11.f : 9.f;
        float look = pos.y + (stage == TITLE ? 2.9f : 2.6f);
        float cy = std::max(.5f, look + std::sin(camPitch) * dist), hz = std::cos(camPitch) * dist;
        float ex = pos.x - std::sin(camYaw) * hz, ez = pos.z - std::cos(camYaw) * hz;
        float sx = rnd(-1, 1) * shake * .35f, sy = rnd(-1, 1) * shake * .35f;
        glTranslatef(sx, sy, 0);
        glRotatef(std::atan2(cy - look, hz) * 180 / PI, 1, 0, 0); glRotatef(180 - camYaw * 180 / PI, 0, 1, 0); glTranslatef(-ex, -cy, -ez);
        GLfloat fog[] = {.07f, .11f, .22f, 1};
        glEnable(GL_FOG); glFogi(GL_FOG_MODE, GL_LINEAR); glFogfv(GL_FOG_COLOR, fog); glFogf(GL_FOG_START, 60); glFogf(GL_FOG_END, 200);
        world(); hero();

        // Интерфейс поверх 3D
        glDisable(GL_DEPTH_TEST); glDisable(GL_FOG); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, w, h, 0, -1, 1); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        if (hurt > 0) rect(0, 0, w, h, .9f, .1f, .2f, hurt);
        if (stage == SUITUP) {
            rect(0, 0, w, h * .1f, 0, 0, 0, 1); rect(0, h * .9f, w, h * .1f, 0, 0, 0, 1);
            if (st > 4.5f && st < 5.3f) rect(0, 0, w, h, .8f, 1, 1, 1 - std::fabs(st - 4.7f) / .6f);
            glColor3f(.3f, .91f, .76f); center(w, h * .96f, st < 4.6f ? L"СБОРКА КОСТЮМА..." : L"КОСТЮМ «КОМЕТА» АКТИВИРОВАН");
        }
        if (stage == TITLE) {
            rect(0, h * .72f, w, h * .22f, 0, 0, 0, .65f);
            glColor3f(.3f, .91f, .76f); center(w, h * .78f, L"КОМЕТА-7");
            glColor3f(1, 1, 1); center(w, h * .84f, L"Глава 1: Первый костюм"); center(w, h * .90f, L"Нажми Enter");
        }
        auto lines = talk();
        if (line < (int)lines.size()) {
            rect(w * .08f, h * .74f, w * .84f, h * .2f, 0, 0, 0, .75f);
            glColor3f(1, .83f, .36f); drawText(w * .11f, h * .80f, lines[line].first);
            glColor3f(1, 1, 1); drawText(w * .11f, h * .86f, lines[line].second);
            glColor3f(.6f, .7f, .8f); drawText(w * .11f, h * .91f, L"Enter: дальше");
        }
        const wchar_t* goal = nullptr; std::wstring s;
        if (stage == PARTS) s = L"Найди детали костюма: " + std::to_wstring(got[0] + got[1] + got[2]) + L" из 3. Иди к золотым лучам.";
        if (stage == RETURN) s = len(pos) < 3 ? L"Нажми E, чтобы надеть костюм" : L"Вернись на площадку с зелёным лучом";
        if (stage == RINGS) s = L"Нажми F и пролети сквозь кольца: " + std::to_wstring(ring) + L" из 6";
        if (stage == FIGHT) s = L"Сбей дронов. Осталось: " + std::to_wstring(drones.size());
        if (stage == BOSS) s = L"Уничтожь матку роя!";
        if (!s.empty()) goal = s.c_str();
        if (goal) {
            rect(16, 16, textWidth(goal) + 24, 40, 0, 0, 0, .65f); glColor3f(1, 1, 1); drawText(28, 43, goal);
            glColor3f(.75f, .82f, .9f);
            drawText(20, h - 20.f, suit ? L"WASD: движение   F: полёт   Пробел/C: выше/ниже   Shift: ускорение   Левая кнопка мыши: огонь   Esc: пауза" : L"WASD: движение   Мышь: камера   Shift: бег   Пробел: прыжок   Esc: пауза");
        }
        if (stage == FIGHT || stage == BOSS || stage == RINGS) {
            rect(16, 68, 304, 20, 0, 0, 0, .65f); rect(18, 70, 3.f * std::max(0, hp), 16, .3f, .91f, .76f, 1);
            if (stage == BOSS && !drones.empty()) { rect(w * .25f, 100, w * .5f, 18, 0, 0, 0, .65f); rect(w * .25f, 100, w * .5f * drones[0].hp / 60.f, 18, .91f, .27f, .43f, 1); }
            if (suit && stage != RINGS) { rect(w / 2.f - 10, h / 2.f - 1, 20, 2, 1, 1, 1, .8f); rect(w / 2.f - 1, h / 2.f - 10, 2, 20, 1, 1, 1, .8f); }
        }
        if (stage == LOSE) { rect(0, 0, w, h, 0, 0, 0, .7f); glColor3f(1, .4f, .5f); center(w, h * .45f, L"Костюм повреждён"); glColor3f(1, 1, 1); center(w, h * .55f, L"Enter: попробовать снова"); }
        if (paused) { rect(0, 0, w, h, 0, 0, 0, .7f); glColor3f(1, 1, 1); center(w, h * .45f, L"ПАУЗА"); center(w, h * .55f, L"Esc: продолжить      Q: выйти"); }
    }
};
