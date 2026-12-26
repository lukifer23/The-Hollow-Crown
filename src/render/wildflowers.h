#pragma once
// Within one 16 m terrain cell, keep the heads chosen while the grass
// was drawn. Both flower meshes need exactly the same rooted positions.
typedef struct {
    float x, y, z, height;
    Color color;
} Blossom;
typedef struct {
    Blossom heads[102];
    int count;
} Flowers;
void fieldFlowers(Flowers *row, int area, int x, int z);
void distantFlowers(const Flowers *row);
