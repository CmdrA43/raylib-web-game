#include <utility>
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
};

struct enemy{
    Vector2 Position;
    Vector2 PreviousPosition;
    float r;
    float health;
    float value;
};

struct modifiers{
    float percentBaseInc;
    float percentBlastRadiusInc;
    float percentTimeBetweenShotsDec;
    float percentRangeInc;
    float baseValueInc;
};

void UpdateEnemies(std::vector<enemy>& es, float dt){
    std::erase_if(es, [](const enemy& e) { return e.health <= 0.0f; });

    for(auto& e : es){
        Vector2 nextPos = Vector2Add(Vector2Add(e.Position, Vector2Subtract(e.position, e.PreviousPosition)), Vector2Scale({0.5f, 0.0f}, dt*dt));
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

std::vector<enemy> enemies;

void UpdateDrawFrame(void){
    float dt = GetFrameTime();
    float maxDt = 0.04f;

    while(dt > maxDt){
        UpdateEnemies(enemies, maxDt);
        dt -= maxDt;
    }
    if(dt > 0.0f){
        updateEnemies(enemies, maxDt);
    }
    DrawEnemies(enemies);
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
