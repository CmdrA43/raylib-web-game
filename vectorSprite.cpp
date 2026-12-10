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

void DrawLineVectorSprite(const lineVectorSprite& s, int centralNode) {
    for (size_t c = 0; c < s.connections.size(); c++) {
        Vector2 a = s.nodes[s.connections[c].first];
        Vector2 b = s.nodes[s.connections[c].second];
        DrawLineEx(a, b, s.stroke[c], s.colors[c]);
        DrawCircleV(b, s.stroke[c] * 0.5f, s.colors[c]);
    }
    DrawCircleV(s.nodes[centralNode], 0.22f, s.colors[0]); 
};