#include <utility>
#include <vector>
#include <algorithm>
#include <cfloat>
#include <queue>
#include <climits>
#include "raylib.h"
#include "raymath.h"

#if defined(PLATFORM_WEB)
  #include <emscripten/emscripten.h>
#endif

#define MAP_WIDTH 200
#define MAP_HEIGHT 100
int map[MAP_HEIGHT][MAP_WIDTH] = {};
int flowScaleFactor = 4;
Vector2 flowField[MAP_HEIGHT/4][MAP_WIDTH/4] = {};

Camera2D camera = {};

struct projectile{
    float r;
    Vector2 Acceleration;
    Vector2 Velocity;
    Vector2 Position;
    float blastRadius;
    float baseDamage;
    bool active;
};

struct tower{
    Vector2 Position;
    int cost;
    projectile Projectile;
    float projectileSpeed;
    float timeBetweenShots;
    float timeSinceLastShot;
    int type;
    float range;
    float Rotation;
    float RotationRate; // radians per second
};

struct enemy{
    Vector2 Position;
    Vector2 Velocity;
    float rCollision; // use for rendering
    float health;
    float value;
    int type;
};

struct modifiers{
    float percentBaseDamageInc;
    float percentBlastRadiusInc;
    float percentTimeBetweenShotsDec;
    float percentRangeInc;
    float baseEnemyValueInc;
};

void BuildFlowField(int goalX, int goalY) {
    const int INF = 1000000;
    static int dist[MAP_HEIGHT][MAP_WIDTH];
    static int tileCost[MAP_HEIGHT][MAP_WIDTH];

    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            dist[y][x] = INF;
            tileCost[y][x] = (map[y][x] >= 2) ? INF : (10 + map[y][x] * 5);
        }
    }

    for (int y = 1; y < MAP_HEIGHT - 1; y++) {
        for (int x = 1; x < MAP_WIDTH - 1; x++) {
            if (tileCost[y][x] >= INF) continue;
            if (tileCost[y-1][x] >= INF || tileCost[y+1][x] >= INF ||
                tileCost[y][x-1] >= INF || tileCost[y][x+1] >= INF) {
                tileCost[y][x] += 15;
            }
        }
    }

    using Node = std::pair<int, std::pair<int, int>>;
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;

    dist[goalY][goalX] = 0;
    pq.push({0, {goalX, goalY}});

    const int dx[8] = { 1, -1, 0,  0,  1,  1, -1, -1 };
    const int dy[8] = { 0,  0, 1, -1,  1, -1,  1, -1 };
    const int stepMult[8] = { 10, 10, 10, 10, 14, 14, 14, 14 };

    while (!pq.empty()) {
        auto [d, pos] = pq.top();
        pq.pop();
        int x = pos.first, y = pos.second;

        if (d > dist[y][x]) continue;

        for (int i = 0; i < 8; i++) {
            int nx = x + dx[i];
            int ny = y + dy[i];
            if (nx < 0 || ny < 0 || nx >= MAP_WIDTH || ny >= MAP_HEIGHT) continue;
            if (tileCost[ny][nx] >= INF) continue;

            if (i >= 4 && (tileCost[y][nx] >= INF || tileCost[ny][x] >= INF)) continue;

            int newDist = d + (tileCost[ny][nx] * stepMult[i]) / 10;
            if (newDist < dist[ny][nx]) {
                dist[ny][nx] = newDist;
                pq.push({newDist, {nx, ny}});
            }
        }
    }

    int flowH = MAP_HEIGHT / flowScaleFactor;
    int flowW = MAP_WIDTH / flowScaleFactor;

    for (int fy = 0; fy < flowH; fy++) {
        for (int fx = 0; fx < flowW; fx++) {
            Vector2 sumDir = { 0.0f, 0.0f };

            for (int oy = 0; oy < flowScaleFactor; oy++) {
                for (int ox = 0; ox < flowScaleFactor; ox++) {
                    int x = fx * flowScaleFactor + ox;
                    int y = fy * flowScaleFactor + oy;
                    if (dist[y][x] >= INF) continue;

                    int bestDist = dist[y][x];
                    Vector2 bestDir = { 0.0f, 0.0f };

                    for (int i = 0; i < 8; i++) {
                        int nx = x + dx[i];
                        int ny = y + dy[i];
                        if (nx < 0 || ny < 0 || nx >= MAP_WIDTH || ny >= MAP_HEIGHT) continue;
                        if (dist[ny][nx] < bestDist) {
                            bestDist = dist[ny][nx];
                            bestDir = Vector2Normalize({ (float)dx[i], (float)dy[i] });
                        }
                    }
                    sumDir = Vector2Add(sumDir, bestDir);
                }
            }

            flowField[fy][fx] = (Vector2LengthSqr(sumDir) > 0.0001f)
                ? Vector2Normalize(sumDir)
                : Vector2{ 0.0f, 0.0f };
        }
    }
}

void UpdateEnemies(std::vector<enemy>& es, float dt){
    std::erase_if(es, [](const enemy& e) { return e.health <= 0.0f; });

    const float speed = 5.0f;

    for (auto& e : es) {
        int fx = Clamp((int)(e.Position.x / flowScaleFactor), 0, (MAP_WIDTH / flowScaleFactor) - 1);
        int fy = Clamp((int)(e.Position.y / flowScaleFactor), 0, (MAP_HEIGHT / flowScaleFactor) - 1);

        Vector2 desiredVel = Vector2Scale(flowField[fy][fx], speed);
        
        e.Velocity = Vector2Lerp(e.Velocity, desiredVel, Clamp(10.0f * dt, 0.0f, 1.0f));
        e.Position = Vector2Add(e.Position, Vector2Scale(e.Velocity, dt));
    }

    for (size_t i = 0; i < es.size(); ++i) {
        for (size_t j = i + 1; j < es.size(); ++j) {
            Vector2 diff = Vector2Subtract(es[i].Position, es[j].Position);
            float dist = Vector2Length(diff);
            float minDist = es[i].rCollision + es[j].rCollision;

            if (dist < minDist && dist > 0.0001f) {
                Vector2 push = Vector2Scale(diff, ((minDist - dist) * 0.5f) / dist);
                es[i].Position = Vector2Add(es[i].Position, push);
                es[j].Position = Vector2Subtract(es[j].Position, push);
            }
        }
    }

    for (auto& e : es) {
        int gx = (int)e.Position.x;
        int gy = (int)e.Position.y;
        int range = (int)e.rCollision + 1;

        for (int y = std::max(0, gy - range); y <= std::min(MAP_HEIGHT - 1, gy + range); ++y) {
            for (int x = std::max(0, gx - range); x <= std::min(MAP_WIDTH - 1, gx + range); ++x) {
                if (map[y][x] < 2) continue;

                float cx = Clamp(e.Position.x, (float)x, (float)(x + 1));
                float cy = Clamp(e.Position.y, (float)y, (float)(y + 1));
                Vector2 diff = Vector2Subtract(e.Position, { cx, cy });
                float dist = Vector2Length(diff);

                if (dist < e.rCollision && dist > 0.0001f) {
                    Vector2 normal = Vector2Scale(diff, 1.0f / dist);
                    e.Position = Vector2Add(e.Position, Vector2Scale(normal, e.rCollision - dist));

                    float inwardSpeed = Vector2DotProduct(e.Velocity, normal);
                    if (inwardSpeed < 0.0f) {
                        e.Velocity = Vector2Subtract(e.Velocity, Vector2Scale(normal, inwardSpeed));
                    }
                }
            }
        }
    }
};

void DrawEnemies(std::vector<enemy>& es){
    BeginMode2D(camera);
        for(auto& e: es){
            DrawPoly(e.Position, e.type + 2, e.rCollision, 0.0f, RED);
        }
    EndMode2D();
};

void UpdateTowers(std::vector<tower>& ts, std::vector<projectile>& ps, std::vector<enemy>& es, modifiers mods, float dt){
    // aiming loop
    for(auto& t : ts){
        int closestEnemy = -1;
        float shortest = 100.0f;
        for(int i = 0; i < es.size(); i++){
            Vector2 diff = Vector2Subtract(es[i].Position, t.Position);
            float length = Vector2Length(diff);
            if(length < (t.range * (mods.percentRangeInc + 1)) && length < shortest){
                closestEnemy = i;
                shortest = length;
            };
        }

        if(closestEnemy == -1) continue;

        Vector2 diff = Vector2Subtract(t.Position, es[closestEnemy].Position);
        float diffAngle = atan2f(diff.y, diff.x);
        float angleDiff = Wrap(diffAngle - t.Rotation, -PI, PI);
        float maxStep = t.RotationRate * dt;
        if (fabsf(angleDiff) > maxStep) {
            t.Rotation += (angleDiff > 0 ? 1.0f : -1.0f) * maxStep;
            continue;
        }
        t.Rotation = diffAngle;
    }

    // firing loop
    for(auto& t : ts){
        float effectiveCooldown = (t.timeBetweenShots * (1.0f - mods.percentTimeBetweenShotsDec));
        if(t.timeSinceLastShot <= effectiveCooldown){
            t.timeSinceLastShot += dt;
            continue;
        }
        if(t.timeSinceLastShot > effectiveCooldown){
            t.timeSinceLastShot = 0.0f;
            t.Projectile.Position = Vector2Add(t.Position, { cosf(t.Rotation), sinf(t.Rotation) });
            t.Projectile.Velocity = { t.projectileSpeed * cosf(t.Rotation), t.projectileSpeed * sinf(t.Rotation)};
            t.Projectile.active = true;
            ps.push_back(t.Projectile);
        }
    }
};

void UpdateProjectiles(std::vector<projectile>& ps, std::vector<enemy>& es, modifiers mods, float dt){
    for(auto& p : ps){
        Vector2 previousPosition = p.Position;
        p.Velocity = Vector2Add(p.Velocity, Vector2Scale(p.Acceleration, dt));
        p.Position = Vector2Add(p.Position, Vector2Scale(p.Velocity, dt));

        Vector2 diff = Vector2Subtract(p.Position, previousPosition);
        float a = Vector2DotProduct(diff, diff);

        float hitT = 10000.0f;
        enemy* closestEnemy = nullptr;

        for(auto& e : es){
            float combinedRadius = p.r + e.rCollision;
            Vector2 f = Vector2Subtract(previousPosition, e.Position);
            float b = 2.0f * Vector2DotProduct(f, diff);
            float c = Vector2DotProduct(f, f) - combinedRadius * combinedRadius;
            if (c <= 0.0f) {
                if(0.0f < hitT ) { hitT = 0.0f; closestEnemy = &e; }
                continue;
            }

            if (a < 0.000001f) continue;

            float discriminant = b * b - 4.0f * a * c;
            if (discriminant < 0.0f) continue;

            float t = (-b - sqrtf(discriminant)) / (2.0f * a);

            if (t >= 0.0f && t <= 1.0f){
                if(t < hitT){
                    hitT = t;
                    closestEnemy = &e;
                }
            }
        }

        if(closestEnemy != nullptr){
            p.Position = Vector2Lerp(previousPosition, p.Position, hitT);
            closestEnemy->health -= p.baseDamage * (1 + mods.percentBaseDamageInc);
            p.active = false;
        }

        if(p.Position.x > MAP_WIDTH || p.Position.y > MAP_HEIGHT || p.Position.x < 0.0f || p.Position.y < 0.0f){
            p.active = false;
        }
    }
    std::erase_if(ps, [](const projectile& p) { return !p.active; });
};

void DrawTiles(int map[MAP_HEIGHT][MAP_WIDTH]){
    BeginMode2D(camera);
    for(int i = 0; i < MAP_HEIGHT; i++){
        for(int j = 0; j < MAP_WIDTH; j++){
            DrawRectangleV({(float)j, (float)i}, {1.0f, 1.0f}, { static_cast<unsigned char>(64 * map[i][j]), 0, 0, 255 });
        }
    }
    EndMode2D();
};

std::vector<enemy> enemies;
std::vector<tower> towers;
std::vector<projectile> projectiles;
modifiers playerModifiers;

void UpdateDrawFrame(void){
    float dt = GetFrameTime();
    float maxDt = 0.004f;

    while(dt > maxDt){
        UpdateProjectiles(projectiles, enemies, playerModifiers, maxDt);
        UpdateEnemies(enemies, maxDt);
        UpdateTowers(towers, projectiles, enemies, playerModifiers, maxDt);
        dt -= maxDt;
    }
    if(dt > 0.0f){
        UpdateProjectiles(projectiles, enemies, playerModifiers, dt);
        UpdateEnemies(enemies, dt);
        UpdateTowers(towers, projectiles, enemies, playerModifiers, dt);
    }
    BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawTiles(map);
        DrawEnemies(enemies);
    EndDrawing();
};

int main(void) {

    InitWindow(MAP_WIDTH * 6, MAP_HEIGHT * 6, "Tower Defense");

    camera.target = { MAP_WIDTH / 2, MAP_HEIGHT / 2 };
    camera.offset = { (MAP_WIDTH * 6) / 2.0f, (MAP_HEIGHT * 6) / 2.0f };
    camera.rotation = 0.0f;
    camera.zoom = 6.0f;

    Image perlinMap = GenImagePerlinNoise(MAP_WIDTH, MAP_HEIGHT, 3, 3, 4.0f);
    Color *pixels = LoadImageColors(perlinMap);

    for(int i = 0; i < MAP_HEIGHT; i++){
        for(int j = 0; j < MAP_WIDTH; j++){
            map[i][j] = floor((int)pixels[i * MAP_WIDTH + j].r / 64.0f); // 4 different heights
        }
    }

    UnloadImageColors(pixels);
    UnloadImage(perlinMap);

    BuildFlowField(MAP_WIDTH / 2, MAP_HEIGHT / 2);

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        UpdateDrawFrame();
    }
#endif

    CloseWindow();
    return 0;
}
