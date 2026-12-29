#include "CaveMesh.h"
#include "ProceduralMeshComponent.h"

void FCaveMesh::Clear()
{
    Vertices.Reset();
    Colors.Reset();
    Indices.Reset();
}

FColor FCaveMesh::Paint(uint32 Color, float Value)
{
    auto Channel = [Value](uint32 Bits)
    {
        return uint8(FMath::Clamp((Bits & 255) * Value, 0.f, 255.f));
    };
    return FColor(Channel(Color >> 16), Channel(Color >> 8), Channel(Color), Color >> 24);
}

void FCaveMesh::Face(FVector A, FVector B, FVector C, FColor CA, FColor CB, FColor CC)
{
    const int32 Index = Vertices.Num();
    Vertices.Add(A);
    Vertices.Add(B);
    Vertices.Add(C);
    Colors.Add(CA);
    Colors.Add(CB);
    Colors.Add(CC);
    // M_Stone is two-sided. Reverse the mathematical winding for UE.
    Indices.Add(Index);
    Indices.Add(Index + 2);
    Indices.Add(Index + 1);
}

void FCaveMesh::Facet(FVector A, FVector B, FVector C, uint32 Color, FVector Outward)
{
    FVector N = ((B - A) ^ (C - A)).GetSafeNormal();
    if ((N | Outward) < 0.f)
    {
        N *= -1.f;
    }
    if (Yaw != 0.f)
    {
        N = N.RotateAngleAxis(Yaw, FVector::UpVector);
    }
    const float Key = FMath::Max(0.f, N | FVector(-.61f, .29f, .73f));
    const float Rim = FMath::Max(0.f, N | FVector(.6f, -.7f, .38f));
    const float Value = .52f + .62f * Key + .35f * FMath::Pow(Rim, 4.f) + .18f * N.Z;
    const FColor Ink = Paint(Color, Color >> 24 ? 1.f : Value * LightScale);
    Face(A, B, C, Ink, Ink, Ink);
}

void FCaveMesh::Tri(FVector A, FVector B, FVector C, uint32 Color)
{
    Facet(A, B, C, Color, FVector(0, .82f, .57f));
}

void FCaveMesh::Box(FVector Center, FVector FullSize, uint32 Color, FRotator Rotation)
{
    const FQuat Q = Rotation.Quaternion();
    const FVector X = Q.GetAxisX() * FullSize.X * .5f;
    const FVector Y = Q.GetAxisY() * FullSize.Y * .5f;
    const FVector Z = Q.GetAxisZ() * FullSize.Z * .5f;
    auto Side = [&](FVector Axis, FVector U, FVector V)
    {
        const FVector P = Center + Axis;
        Facet(P-U-V, P+U-V, P+U+V, Color, Axis);
        Facet(P-U-V, P+U+V, P-U+V, Color, Axis);
    };
    Side(X, Y, Z);
    Side(-X, Z, Y);
    Side(Y, Z, X);
    Side(-Y, X, Z);
    Side(Z, X, Y);
    Side(-Z, Y, X);
}

void FCaveMesh::Rod(FVector A, FVector B, float RadiusA, float RadiusB, uint32 Color, int32 Sides)
{
    const FVector Axis = (B - A).GetSafeNormal();
    FVector U, V;
    Axis.FindBestAxisVectors(U, V);
    FVector Prev = U;
    for (int32 I = 1; I <= Sides; ++I)
    {
        const float Angle = 2.f * PI * I / Sides;
        const FVector Next = U * FMath::Cos(Angle) + V * FMath::Sin(Angle);
        const FVector A0 = A + Prev * RadiusA, A1 = A + Next * RadiusA;
        const FVector B0 = B + Prev * RadiusB, B1 = B + Next * RadiusB;
        if (RadiusA > 0.f)
        {
            Facet(A0, A1, B1, Color, Next + Prev);
            Facet(A, A1, A0, Color, -Axis);
        }
        if (RadiusB > 0.f)
        {
            Facet(B1, B0, A0, Color, Next + Prev);
            Facet(B, B0, B1, Color, Axis);
        }
        Prev = Next;
    }
}

void FCaveMesh::Ball(FVector Center, FVector Radii, uint32 Color, int32 Sides, int32 Rings, FRotator Rotation)
{
    const FQuat Q = Rotation.Quaternion();
    auto Point = [&](int32 I, int32 J)
    {
        const float T = PI * I / Rings;
        const float A = 2.f * PI * J / Sides;
        const FVector N(FMath::Cos(A) * FMath::Sin(T), FMath::Sin(A) * FMath::Sin(T), FMath::Cos(T));
        return Center + Q.RotateVector(Radii * N);
    };
    for (int32 I = 0; I < Rings; ++I)
    {
        FVector A = Point(I, 0), B = Point(I+1, 0);
        for (int32 J = 1; J <= Sides; ++J)
        {
            const FVector C = Point(I, J), D = Point(I+1, J);
            if (I != 0)
            {
                Facet(A, B, C, Color, B-Center);
            }
            if (I != Rings-1)
            {
                Facet(B, D, C, Color, C-Center);
            }
            A = C;
            B = D;
        }
    }
}

void FCaveMesh::Upload(UProceduralMeshComponent& Component, bool bUpdate) const
{
    const FProcMeshSection* Old = Component.GetProcMeshSection(0);
    if (bUpdate && Old && Old->ProcVertexBuffer.Num() == Vertices.Num())
    {
        Component.UpdateMeshSection(0, Vertices, {}, {}, Colors, {});
    }
    else
    {
        Component.CreateMeshSection(0, Vertices, Indices, {}, {}, Colors, {}, false);
    }
}
