#include <utility>
#include <vector>
#include "raylib.h"
#include "raymath.h"

#if defined(PLATFORM_WEB)
  #include <emscripten/emscripten.h>
#endif

Camera2D camera = {};

struct projectile{
    float r;
    Vector2 PreviousPosition;
    Vector2 Position;
    float blastRadius;
    float baseDamage;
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
    Vector2 PreviousPosition;
    float r;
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

void UpdateEnemies(std::vector<enemy>& es, float dt){
    std::erase_if(es, [](const enemy& e) { return e.health <= 0.0f; });

    for(auto& e : es){
        Vector2 nextPos = Vector2Add(Vector2Add(e.Position, Vector2Subtract(e.Position, e.PreviousPosition)), Vector2Scale({0.5f, 0.0f}, dt*dt));
        e.PreviousPosition = e.Position;
        e.Position = nextPos;
    }
};

void DrawEnemies(std::vector<enemy>& es){
    BeginMode2D(camera);
        for(auto& e: es){
            DrawPoly(e.Position, e.type + 2, e.r, 0.0f, RED);
        }
    EndMode2D();
};

void UpdateTowers(std::vector<tower>& ts, std::vector<projectile>& ps, std::vector<enemy>& es, modifiers mods, float dt){
    // firing loop
    for(auto& t : ts){
        float effectiveCooldown = (t.timeBetweenShots * (1.0f - mods.percentTimeBetweenShotsDec));
        if(t.timeSinceLastShot <= effectiveCooldown){
            t.timeSinceLastShot += dt;
            continue;
        }
        if(t.timeSinceLastShot > effectiveCooldown){
            t.timeSinceLastShot = 0.0f;
            t.Projectile.PreviousPosition = t.Position;
            t.Projectile.Position = Vector2Add(t.Position, { t.projectileSpeed * cosf(t.Rotation), t.projectileSpeed * sinf(t.Rotation) });
            ps.push_back(t.Projectile);
        }
    }

    for(auto& t : ts){
        int closestEnemy = -1;
        for(int i = 0; i < es.size(); i++){
            Vector2 diff = Vector2Subtract(es[i].Position, t.Position);
            float length = Vector2Length(diff);
            if(length < t.range){
                closestEnemy = i;
            };
        }

        if(closestEnemy == -1) continue;

        Vector2 diff = Vector2Subtract(t.Position, es[closestEnemy].Position);
        float diffAngle = atan2f(diff.y, diff.x);
        if(diffAngle > t.Rotation){
            t.Rotation += t.RotationRate * dt;
            continue;
        }
        if(diffAngle < t.Rotation){
            t.Rotation -= t.RotationRate * dt;
            continue;
        }
    }
};

std::vector<enemy> enemies;
std::vector<tower> towers;
std::vector<projectile> projectiles;
modifiers playerModifiers;

void UpdateDrawFrame(void){
    float dt = GetFrameTime();
    float maxDt = 0.004f;

    while(dt > maxDt){
        UpdateEnemies(enemies, maxDt);
        UpdateTowers(towers, projectiles, enemies, playerModifiers, maxDt);
        dt -= maxDt;
    }
    if(dt > 0.0f){
        UpdateEnemies(enemies, maxDt);
        UpdateTowers(towers, projectiles, enemies, playerModifiers, dt);
    }
    BeginDrawing();
        ClearBackgound(RAYWHITE);
        DrawEnemies(enemies);
    EndDrawing();
};

int main(void) {

    InitWindow(1200, 900, "Explorer");

    camera.target = { 10.0f, 20.0f };
    camera.offset = { 400.0f, 225.0f };
    camera.rotation = 0.0f;
    camera.zoom = 50.0f;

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
