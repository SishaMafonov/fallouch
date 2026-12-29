#pragma once

#include "CoreMinimal.h"

class UProceduralMeshComponent;

// Faceted geometry. Units are cm. Pigments use 0xRRGGBB with an optional high byte for glow.
struct FCaveMesh
{
    void Ball(FVector Center, FVector Radii, uint32 Color, int32 Sides = 8, int32 Rings = 5,
        FRotator Rotation = FRotator::ZeroRotator);
    void Rod(FVector A, FVector B, float RadiusA, float RadiusB, uint32 Color, int32 Sides = 7);
    void Box(FVector Center, FVector FullSize, uint32 Color, FRotator Rotation = FRotator::ZeroRotator);
    void Tri(FVector A, FVector B, FVector C, uint32 Color);

    void Upload(UProceduralMeshComponent& Component, bool bUpdate = false) const;
    void Clear();
    static FColor Paint(uint32 Color, float Value = 1.f);
    void Face(FVector A, FVector B, FVector C, FColor CA, FColor CB, FColor CC);

    // Keep the key light fixed in world space when a model turns.
    float Yaw = 0.f;
    float LightScale = 1.f;

private:
    void Facet(FVector A, FVector B, FVector C, uint32 Color, FVector Outward);

    TArray<FVector> Vertices;
    TArray<FColor> Colors;
    TArray<int32> Indices;
};
