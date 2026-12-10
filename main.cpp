#include "raylib.h"

#if defined(PLATFORM_WEB)
  #include <emscripten/emscripten.h>
#endif

Vector2 playerPos = { 400.0f, 225.0f };
Camera2D Camera = { 0 };
#include "raylib.h"

#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h>
#endif

Vector2 playerPos = { 400.0f, 225.0f };
Camera2D camera = { 0 };

void UpdateDrawFrame(void) {
    float dt = GetFrameTime();
    float speed = 250.0f;

    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) playerPos.y -= speed * dt;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) playerPos.y += speed * dt;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) playerPos.x -= speed * dt;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) playerPos.x += speed * dt;

    camera.target = playerPos;

    BeginDrawing();
        ClearBackground(DARKGREEN);
        BeginMode2D(camera);
            for (int x = -2000; x <= 2000; x += 100) DrawLine(x, -2000, x, 2000, LIME);
            for (int y = -2000; y <= 2000; y += 100) DrawLine(-2000, y, 2000, y, LIME);
            
            DrawCircleV(playerPos, 20.0f, GOLD);
        EndMode2D();

        DrawText("WASD / Arrows to Explore", 15, 15, 20, WHITE);
    EndDrawing();
}

int main(void) {
    InitWindow(800, 450, "Explorer");

    camera.target = playerPos;
    camera.offset = (Vector2){ 400.0f, 225.0f };
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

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
