#include <utility>
#include "raylib.h"
#include "raymath.h"
#include "vectorSprite.h"

#if defined(PLATFORM_WEB)
  #include <emscripten/emscripten.h>
#endif

struct PhysicsComponent{
    Vector2 positionCurrent;
    Vector2 positionPrevious;
    Vector2 velocityCurrent;
    Vector2 velocityPrevious;
    Vector2 acceleration;
    float mass;
};

struct Player{
    lineVectorSprite vectors;
    int centralNode;
    float currentTimeAccum;
    float maxDt = 0.04f;
    PhysicsComponent physics;
};

Player player = {};
Camera2D camera = {};

void UpdatePlayer(Player& player, float dt, Vector2 gravity) {
    PhysicsComponent& p = player.physics;
    Vector2 halfVel = Vector2Add(p.velocityCurrent, Vector2Scale(p.acceleration, 0.5f * dt));
    p.positionPrevious = p.positionCurrent;
    p.positionCurrent = Vector2Add(p.positionCurrent, Vector2Scale(halfVel, dt));
    
    Vector2 newAccel = gravity; 
    p.velocityPrevious = p.velocityCurrent;
    p.velocityCurrent = Vector2Add(halfVel, Vector2Scale(newAccel, 0.5f * dt));
    p.acceleration = newAccel;

    lineVectorSprite& s = player.vectors;
    float damping = 0.96f;

    for (size_t i = 0; i < s.nodes.size(); i++) {
        if (s.invMass[i] == 0.0f) continue;

        Vector2 vel = Vector2Scale(Vector2Subtract(s.nodes[i], s.prevNodes[i]), damping);
        s.prevNodes[i] = s.nodes[i];
        s.nodes[i] = Vector2Add(s.nodes[i], Vector2Add(vel, Vector2Scale(gravity, dt * dt)));
    }

    s.nodes[player.centralNode] = p.positionCurrent;

    for (int iter = 0; iter < 4; iter++) {
        for (size_t c = 0; c < s.connections.size(); c++) {
            int idxA = s.connections[c].first;
            int idxB = s.connections[c].second;

            float wA = s.invMass[idxA];
            float wB = s.invMass[idxB];
            float wSum = wA + wB;
            if (wSum == 0.0f) continue;

            Vector2 delta = Vector2Subtract(s.nodes[idxB], s.nodes[idxA]);
            float currentDist = Vector2Length(delta);
            if (currentDist < 0.0001f) continue;

            float diff = (currentDist - s.restLengths[c]) / currentDist;
            Vector2 correction = Vector2Scale(delta, diff * s.strength[c]);

            s.nodes[idxA] = Vector2Add(s.nodes[idxA], Vector2Scale(correction, wA / wSum));
            s.nodes[idxB] = Vector2Subtract(s.nodes[idxB], Vector2Scale(correction, wB / wSum));
        }
    }
}

void UpdateDrawFrame(void) {
    float dt = GetFrameTime();
    float speed = 250.0f;

    player.currentTimeAccum += dt;
    while(player.currentTimeAccum >= player.maxDt){
        player.currentTimeAccum -= player.maxDt;
        UpdatePlayer(player, player.maxDt, {0.0f, 9.8f});
    };
    
    float alpha = player.currentTimeAccum / player.maxDt;
    camera.target = Vector2Lerp(player.physics.positionPrevious, player.physics.positionCurrent, alpha);

    BeginDrawing();
        ClearBackground(DARKGREEN);
        BeginMode2D(camera);
            DrawLineVectorSprite(player.vectors);
        EndMode2D();

        DrawText("WASD / Arrows to Explore", 15, 15, 20, WHITE);
    EndDrawing();
}

int main(void) {
    player.centralNode = 0;

    player.vectors.nodes.push_back(Vector2 {0.0f, 0.0f}); // body

    player.vectors.nodes.push_back(Vector2 {0.5f, 0.0f}); // tail
    player.vectors.nodes.push_back(Vector2 {0.9f, 0.0f});
    player.vectors.nodes.push_back(Vector2 {1.2f, 0.0f});
    player.vectors.nodes.push_back(Vector2 {1.4f, 0.0f});

    player.vectors.nodes.push_back(Vector2 {0.1f, 0.25f}); // knees
    player.vectors.nodes.push_back(Vector2 {-0.1f, 0.25f});

    player.vectors.nodes.push_back(Vector2 {0.1f, 0.5f}); // feet
    player.vectors.nodes.push_back(Vector2 {-0.1f, 0.5f});


    player.vectors.connections.push_back({0, 1});
    player.vectors.connections.push_back({1, 2});
    player.vectors.connections.push_back({2, 3});
    player.vectors.connections.push_back({3, 4});
    player.vectors.connections.push_back({0, 5});
    player.vectors.connections.push_back({0, 6});
    player.vectors.connections.push_back({5, 7});
    player.vectors.connections.push_back({6, 8});

    player.vectors.stroke.push_back(0.16);
    player.vectors.stroke.push_back(0.10);
    player.vectors.stroke.push_back(0.08);
    player.vectors.stroke.push_back(0.06);
    player.vectors.stroke.push_back(0.04);
    player.vectors.stroke.push_back(0.07);
    player.vectors.stroke.push_back(0.07);
    player.vectors.stroke.push_back(0.04);
    player.vectors.stroke.push_back(0.04);

    player.vectors.invMass.push_back(0.0f);
    player.vectors.invMass.push_back(0.5f);
    player.vectors.invMass.push_back(0.4f);
    player.vectors.invMass.push_back(0.3f);
    player.vectors.invMass.push_back(0.2f);
    player.vectors.invMass.push_back(0.25f);
    player.vectors.invMass.push_back(0.25f);
    player.vectors.invMass.push_back(0.125f);
    player.vectors.invMass.push_back(0.125f);

    player.vectors.colors.push_back(RAYWHITE);
    player.vectors.colors.push_back(RAYWHITE);
    player.vectors.colors.push_back(RAYWHITE);
    player.vectors.colors.push_back(RAYWHITE);
    player.vectors.colors.push_back(RAYWHITE);
    player.vectors.colors.push_back(RAYWHITE);
    player.vectors.colors.push_back(RAYWHITE);
    player.vectors.colors.push_back(RAYWHITE);

    initLineVectorSprite(player.vectors, player.physics.positionCurrent, player.centralNode);

    InitWindow(800, 450, "Explorer");

    camera.target = player.physics.positionCurrent;
    camera.offset = (Vector2){ 400.0f, 225.0f };
    camera.rotation = 0.0f;
    camera.zoom = 80.0f;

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
