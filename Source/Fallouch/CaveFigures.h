#pragma once

struct FCaveMesh;

namespace CaveFigures
{
    // Actor-local centimetres. Feet at the origin, facing +X. Stride is a phase in radians.
    // Attack and Bite decay from 1 to 0. Death progresses from 0 to 1.
    void Miner(FCaveMesh& Mesh, float Time, float Stride, float Attack, bool bMelee = false);
    void Crawler(FCaveMesh& Mesh, float Time, float Stride, float Bite, float Death);
}
