#include "vectorSprite.h"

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

void DrawLineVectorSprite(const lineVectorSprite& s) {
    rlBegin(RL_TRIANGLES);
    for (size_t c = 0; c < s.connections.size(); c++) {
        int idxA = s.connections[c].first;
        int idxB = s.connections[c].second;

        Vector2 a = s.nodes[idxA];
        Vector2 b = s.nodes[idxB];
        float rA = s.stroke[idxA] * 0.5f;
        float rB = s.stroke[idxB] * 0.5f;
        Color colA = s.colors[idxA];
        Color colB = s.colors[idxB];

        Vector2 delta = Vector2Subtract(b, a);
        float len = Vector2Length(delta);

        if (len > 0.0001f) {
            Vector2 dir = Vector2Scale(delta, 1.0f / len);
            Vector2 perp = { -dir.y, dir.x };

            Vector2 aLeft  = Vector2Add(a, Vector2Scale(perp, rA));
            Vector2 aRight = Vector2Subtract(a, Vector2Scale(perp, rA));
            Vector2 bLeft  = Vector2Add(b, Vector2Scale(perp, rB));
            Vector2 bRight = Vector2Subtract(b, Vector2Scale(perp, rB));

            rlColor4ub(colA.r, colA.g, colA.b, colA.a);
            rlVertex2f(aLeft.x, aLeft.y);
            rlVertex2f(aRight.x, aRight.y);
            rlColor4ub(colB.r, colB.g, colB.b, colB.a);
            rlVertex2f(bLeft.x, bLeft.y);

            rlColor4ub(colB.r, colB.g, colB.b, colB.a);
            rlVertex2f(bLeft.x, bLeft.y);
            rlColor4ub(colA.r, colA.g, colA.b, colA.a);
            rlVertex2f(aRight.x, aRight.y);
            rlColor4ub(colB.r, colB.g, colB.b, colB.a);
            rlVertex2f(bRight.x, bRight.y);
        }
    }
    rlEnd();

    for (size_t i = 0; i < s.nodes.size(); i++) {
        DrawCircleV(s.nodes[i], s.stroke[i] * 0.5f, s.colors[i]);
    }
}