#include <vector>
#include <utility>
#include "raylib.h"
#include "raymath.h"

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



struct lineVectorSprite {
    std::vector<Vector2> nodes;
    std::vector<Vector2> prevNodes;
    std::vector<Color> colors; // color per node
    std::vector<std::pair<int, int>> connections;
    std::vector<float> restLengths;
    std::vector<float> strength;
    std::vector<float> stroke;
    std::vector<float> invMass; // can move or not
};

void initLineVectorSprite(lineVectorSprite& sprite, Vector2 spawnPos, int centralNode){
    sprite.prevNodes.resize(sprite.nodes.size());
    sprite.invMass.resize(sprite.nodes.size(), 1.0f);
    sprite.invMass[centralNode] = 0.0f;

    for (size_t i = 0; i < sprite.nodes.size(); i++) {
        sprite.nodes[i] = Vector2Add(sprite.nodes[i], spawnPos);
        sprite.prevNodes[i] = sprite.nodes[i];
    }

    sprite.restLengths.clear();
    for (const auto& conn : sprite.connections) {
        float dist = Vector2Distance(sprite.nodes[conn.first], sprite.nodes[conn.second]);
        sprite.restLengths.push_back(dist);
    }
};

void DrawLineVectorSprite(const lineVectorSprite& s, int centralNode) {
    for (size_t c = 0; c < s.connections.size(); c++) {
        Vector2 a = s.nodes[s.connections[c].first];
        Vector2 b = s.nodes[s.connections[c].second];
        DrawLineEx(a, b, s.stroke[c], s.colors[c]);
        DrawCircleV(b, s.stroke[c] * 0.5f, s.colors[c]);
    }
    DrawCircleV(s.nodes[centralNode], 0.22f, s.colors[0]); 
}

struct Player{
    lineVectorSprite vectors;
    int centralNode;
    float currentTimeAccum;
    float maxDt = 0.04f;
    PhysicsComponent physics;
};

Player player = {};
Camera2D camera = {};


void updatePlayer(Player& player){
    const maxDt = 0.004f;
    float dt = GetFrameTime();
    player.vectors.nodes[player.centralNode] = player.physics.positionCurrent;
    player.currentTimeAccum += dt;
    if(player.currentTimeAccum > maxDt){
        player.currentTimeAccum -= maxDt;
        //updatePhysics(player.physics&);
        DrawLineVectorSprite(player.lineVectorSprite, player.centralNode);
    };
};

void UpdateDrawFrame(void) {
    float dt = GetFrameTime();
    float speed = 250.0f;

    camera.target = player.physics.positionCurrent;

    player.currentTimeAccum += dt;
    if(player.currentTimeAccum > player.maxDt){
        player.currentTimeAccum -= player.maxDt;
        //updatePhysics(player.physics&);
    };

    BeginDrawing();
        ClearBackground(DARKGREEN);
        BeginMode2D(camera);
            DrawLineVectorSprite(player.lineVectorSprite, player.centralNode);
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

    player.vectors.nodes.push_back(Vector2 {0.1f, -0.25f}); // knees
    player.vectors.nodes.push_back(Vector2 {-0.1f, -0.25f});

    player.vectors.nodes.push_back(Vector2 {0.1f, -0.5f}); // feet
    player.vectors.nodes.push_back(Vector2 {-0.1f, -0.5f});


    player.vectors.connections.push_back({0, 1});
    player.vectors.connections.push_back({1, 2});
    player.vectors.connections.push_back({2, 3});
    player.vectors.connections.push_back({3, 4});
    player.vectors.connections.push_back({0, 5});
    player.vectors.connections.push_back({0, 6});
    player.vectors.connections.push_back({5, 7});
    player.vectors.connections.push_back({6, 8});

    player.vectors.stroke.push_back(0.12);
    player.vectors.stroke.push_back(0.10);
    player.vectors.stroke.push_back(0.08);
    player.vectors.stroke.push_back(0.06);
    player.vectors.stroke.push_back(0.04);
    player.vectors.stroke.push_back(0.02);
    player.vectors.stroke.push_back(0.07);
    player.vectors.stroke.push_back(0.07);
    player.vectors.stroke.push_back(0.04);
    player.vectors.stroke.push_back(0.04);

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
    camera.zoom = 40.0f;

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
