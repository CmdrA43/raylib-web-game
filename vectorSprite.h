#ifndef VECTOR_SPRITE_H
#define VECTOR_SPRITE_H

#include <vector>
#include <utility>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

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

void initLineVectorSprite(lineVectorSprite& sprite, Vector2 spawnPos, int centralNode);
void DrawLineVectorSprite(const lineVectorSprite& s);

#endif