#include "CaveFigures.h"
#include "CaveMesh.h"

namespace CaveFigures
{
    constexpr uint32 Rubber = 0x18202B;
    constexpr uint32 Gunmetal = 0x374555;
    constexpr uint32 Steel = 0xA8BDC3;
    constexpr uint32 Brass = 0xF5AF4C;
    constexpr uint32 Lamp = 0x78FFF9C1;
    constexpr uint32 Canvas = 0x29839A;
    constexpr uint32 Leather = 0x743E2D;

    static void RivetGun(FCaveMesh& Mesh, FVector Breech, FRotator Rotation)
    {
        const FVector Axis = Rotation.Vector();
        const FVector Up = Rotation.RotateVector(FVector::UpVector);
        // Padded stock, brass receiver, magazine and a ribbed heat shield.
        Mesh.Box(Breech - Axis*19, FVector(25, 9, 10), Leather, Rotation);
        Mesh.Box(Breech - Axis*30, FVector(5, 11, 12), Rubber, Rotation);
        Mesh.Box(Breech, FVector(25, 12, 14), Gunmetal, Rotation);
        Mesh.Box(Breech + Axis*3 + Up*3, FVector(14, 14, 9), Brass, Rotation);
        Mesh.Box(Breech - Axis*4 + Up*8, FVector(8, 6, 4), Rubber, Rotation);
        Mesh.Box(Breech + Axis*9 - Up*11, FVector(10, 9, 14), Steel, Rotation + FRotator(-14, 0, 0));
        Mesh.Rod(Breech + Axis*12, Breech + Axis*60, 5, 4, Gunmetal);
        Mesh.Rod(Breech + Axis*13, Breech + Axis*34, 7, 6, Leather);
        for (int32 X = 35; X <= 45; X += 5)
        {
            Mesh.Rod(Breech + Axis*X, Breech + Axis*(X+2), 6, 6, Steel);
        }
        Mesh.Rod(Breech + Axis*53, Breech + Axis*60, 6, 6, Rubber);
        Mesh.Rod(Breech + Axis*55, Breech + Axis*58, 6.5f, 6.5f, Brass);
    }

    void Miner(FCaveMesh& Mesh, float Time, float Stride, float Attack, bool bMelee)
    {
        // A short drive into the shell, then a slower return to the ready position.
        // Swing the padded stock forward and down, keeping both hands fixed on the gun.
        const float Shot = bMelee ? 0.f : Attack;
        const float Phase = bMelee ? FMath::Min((1.f-Attack)/.4f, Attack/.6f) : 0.f;
        const float Strike = FMath::SmoothStep(0.f, 1.f, Phase);
        const FRotator Weapon(22*Strike, -119*Strike, 0);
        const FRotator Twist(0, -29*Strike, 0);
        const float Swing = FMath::Sin(Stride);
        const float Step = FMath::Min(Stride, 1.f);
        const float Breath = FMath::Sin(2.6f * Time);
        const FVector Hips(12*Strike, 0, -3*FMath::Abs(Swing) - 10*Strike);
        const FVector Torso = Hips + FVector(9*Strike - 2*Shot, 0, 1.3f*Breath - 3*Strike);
        const FVector Breech = Torso + FVector(28 - 5*Shot + 15*Strike, 10 - 30*Strike, 119 - 13*Strike);
        for (float S : {-1.f, 1.f})
        {
            const float Reach = Swing * S;
            const float Lift = FMath::Max(0.f, S * FMath::Cos(Stride)) * Step;
            const FVector Hip = Hips + FVector(0, 10 * S, 83);
            const float Lunge = S < 0.f ? Strike : 0.f;
            const FVector Knee = Hips + FVector(8 + 14*Reach + 19*Lunge, (14 + 5*Strike)*S, 46 + 10*Lift);
            const FVector Foot(31*Reach - 6*S*(1-Step) + 26*Lunge, (15 + 6*Lunge)*S,
                9 + 12*Lift + 20*Lunge*(1-Lunge));
            Mesh.Rod(Hip, Knee, 12, 9, 0x304356);
            Mesh.Rod(Knee, Foot, 9, 6, Rubber);
            Mesh.Ball(Knee + FVector(3, 0, 0), FVector(10, 10, 12), Gunmetal, 7, 4);
            Mesh.Rod(Foot, FMath::Lerp(Foot, Knee, 0.46f), 8, 10, 0x4C3431);
            Mesh.Box(Foot + FVector(4, 0, -2), FVector(28, 16, 11), Rubber);
            Mesh.Box(Foot + FVector(13, 0, 0), FVector(11, 16, 9), Gunmetal);

            const FVector Shoulder = Torso + Twist.RotateVector(FVector(1, 21*S, 125));
            const FVector Hand = Breech + Weapon.RotateVector(S > 0 ? FVector(-6, 1, -8) : FVector(19, -4, -5));
            FVector Elbow = Torso + (S > 0 ? FVector(3, 29, 100) : FVector(24, -23, 106));
            if (Strike > 0.f)
            {
                // Bend the two arm segments down and out from the shoulder-to-grip line.
                const FVector Half = (Hand-Shoulder)*.5f;
                const FVector Bend = FVector::VectorPlaneProject(FVector(0, S, -1), Half.GetSafeNormal()).GetSafeNormal();
                const float Height = FMath::Sqrt(FMath::Max(0.f, 30.f*30.f - Half.SizeSquared()));
                Elbow = FMath::Lerp(Elbow, Shoulder + Half + Bend*Height, Strike);
            }
            Mesh.Rod(Shoulder, Elbow, 11, 8, Canvas);
            Mesh.Ball(Shoulder, FVector(12, 11, 11), 0x54B3B7, 7, 4);
            Mesh.Rod(FMath::Lerp(Shoulder, Elbow, 0.25f), FMath::Lerp(Shoulder, Elbow, 0.43f), 12, 11, Brass);
            Mesh.Ball(Elbow, FVector(9, 9, 9), 0x195464, 7, 3);
            Mesh.Rod(Elbow, Hand, 9, 6, Canvas);
            Mesh.Ball(Hand, FVector(8, 8, 8), Leather, 7, 4);
        }

        Mesh.Ball(Hips + FVector(0, 0, 83), FVector(15, 22, 14), 0x354B5B);
        Mesh.Ball(Torso + FVector(1, 0, 112), FVector(18, 24, 31), Canvas, 8, 5, Twist);
        Mesh.Box(Hips + FVector(0, 0, 92), FVector(32, 44, 9), Leather);
        Mesh.Box(Hips + FVector(17, 0, 92), FVector(4, 10, 8), Brass);
        Mesh.Box(Hips + FVector(0, -23, 87), FVector(19, 11, 17), 0xA76134);
        auto OnJacket = [&](FVector Offset) { return Torso + Twist.RotateVector(Offset); };
        Mesh.Box(OnJacket(FVector(-19, 0, 112)), FVector(19, 34, 41), 0x574039, Twist);
        Mesh.Box(OnJacket(FVector(-29, 0, 107)), FVector(8, 27, 21), 0xA56442, Twist);
        Mesh.Rod(OnJacket(FVector(-22, -22, 129)), OnJacket(FVector(-22, 22, 129)), 9, 9, 0xBC864B);
        for (float S : {-1.f, 1.f})
        {
            Mesh.Rod(OnJacket(FVector(-22, 9*S, 129)), OnJacket(FVector(-22, 14*S, 129)), 10, 10, Leather);
            Mesh.Box(OnJacket(FVector(14, 11*S, 116)), FVector(6, 5, 35), Leather, Twist);
        }

        // The scarf trails over one shoulder, leaving the bedroll visible from behind.
        const FVector Head = Torso + FVector(4, 0, 151);
        Mesh.Ball(Head - FVector(2, 0, 14), FVector(21, 21, 10), 0xFF8F27);
        Mesh.Rod(Head + FVector(-10, -13, -12),
                 Head + FVector(-34 - 6 * Swing, -24, -33 + 3 * Breath), 8, 5, 0xF36423, 5);
        Mesh.Ball(Head, FVector(15, 15, 16), Leather);
        Mesh.Ball(Head + FVector(7, 0, 2), FVector(11, 16, 8), 0x0B2639);
        Mesh.Box(Head + FVector(16, 0, 3), FVector(3, 19, 3), 0x66D5E4);
        Mesh.Ball(Head + FVector(13, 0, -6), FVector(6, 9, 6), Gunmetal, 7, 4);
        Mesh.Ball(Head + FVector(0, 0, 10), FVector(17, 17, 14), 0xEF9F34, 10, 5);
        Mesh.Rod(Head + FVector(0, 0, 6), Head + FVector(0, 0, 9), 20, 20, Brass, 12);
        Mesh.Rod(Head + FVector(0, 0, 9), Head + FVector(0, 0, 14), 17, 17, Rubber, 12);
        Mesh.Rod(Head + FVector(13, 0, 13), Head + FVector(18, 0, 13), 7, 7, Gunmetal, 9);
        Mesh.Rod(Head + FVector(18, 0, 13), Head + FVector(19, 0, 13), 5, 5, Lamp, 9);
        RivetGun(Mesh, Breech, Weapon);
    }

    static void CrawlerLeg(FCaveMesh& Mesh, FVector Body, float Side, int32 Pair, float Stride, float Death)
    {
        // Middle legs move with the opposite side's front and rear legs.
        const float Phase = Side * (Pair == 0 ? -1.f : 1.f);
        const float Reach = Phase * FMath::Sin(Stride) * (1 - Death);
        const float Lift = FMath::Max(0.f, Phase * FMath::Cos(Stride)) * FMath::Min(Stride, 1.f) * (1 - Death);
        const FVector Hip = Body + FVector(24 * Pair, 23 * Side, -9);
        const FVector Knee = Body + FVector(49 * Pair + 7 * Reach, (63 + 13 * Death) * Side,
                                             13 + 19 * Lift - 32 * Death);
        const FVector Toe(70 * Pair + 25 * Reach, (92 - 9 * FMath::Abs(Pair) + 10 * Death) * Side, 1 + 15 * Lift);
        const FVector Ankle = FMath::Lerp(Knee, Toe, 0.62f) + FVector(-8 * Pair, 7 * Side, 0);
        Mesh.Rod(Hip, Knee, 10, 7, 0x4A2226, 6);
        Mesh.Rod(FMath::Lerp(Hip, Knee, 0.22f), Knee, 12, 8, 0xA34126, 6);
        Mesh.Ball(Knee, FVector(10, 9, 9), 0x371D27, 6, 3);
        Mesh.Rod(Knee, Ankle, 9, 5, 0x793123, 6);
        Mesh.Rod(Knee, Knee + FVector(6 * Pair, 12 * Side, 8), 6, 1, 0xE9944C, 5);
        Mesh.Rod(Ankle, Toe, 6, 1, 0x271A24, 5);
    }

    void Crawler(FCaveMesh& Mesh, float Time, float Stride, float Bite, float Death)
    {
        const float Alive = 1 - Death;
        const float Breath = 2.8f * FMath::Sin(Time * 3.2f) * Alive;
        const float Lunge = FMath::Sin(Bite * PI) * Alive;
        const FVector Body(11 * Lunge, 2 * FMath::Sin(Stride) * Alive,
                           55 + Breath + 4 * Lunge - 38 * Death);
        const FVector Head = Body + FVector(53 + 7 * Lunge, 0, -6 - 6 * Lunge);
        const uint32 Rust = Death > 0.5f ? 0x683733 : 0x903b28;
        const uint32 Ridge = Death > 0.5f ? 0x8B5240 : 0xba552f;
        const uint32 Eye = Death > 0 ? 0x312332 : 0x40FFE366;

        Mesh.Ball(Body - FVector(21, 0, 0), FVector(70, 43, 29), 0x3D1D28, 10, 5);
        Mesh.Ball(Body + FVector(21, 0, 8), FVector(36, 42, 29), Rust, 9, 5);
        Mesh.Ball(Head, FVector(27, 32, 24), 0x552127);
        Mesh.Ball(Head + FVector(2, 0, 12), FVector(22, 29, 17), Ridge);
        Mesh.Rod(Head + FVector(14, 0, 15), Head + FVector(34, 0, 5), 10, 2, Rust, 5);
        for (float S : {-1.f, 1.f})
        {
            for (int32 Pair = -1; Pair <= 1; ++Pair)
            {
                CrawlerLeg(Mesh, Body, S, Pair, Stride, Death);
            }

            // Overlapping wing covers with a raised split down the spine.
            const FVector Wing = Body + FVector(-40, 20 * S, 16 - 15 * Death);
            Mesh.Ball(Wing, FVector(56, 30, 35 - 9 * Death), Rust, 9, 5, FRotator(8, 4 * S, 0));
            Mesh.Rod(Wing + FVector(31, -12 * S, 24), Wing + FVector(-12, -14 * S, 32), 7, 5, Ridge);
            Mesh.Rod(Wing + FVector(-12, -14 * S, 32), Wing + FVector(-55, -11 * S, 8), 5, 1, Ridge);
            Mesh.Rod(Wing + FVector(-26, 14 * S, 7), Wing + FVector(-65, 15 * S, 21), 12, 1, Ridge);
            for (int32 I = 0; I < 3; ++I)
            {
                const FVector Vent = Wing + FVector(20 - 18 * I, 24 * S, 16 - 2 * I - 4 * Death);
                Mesh.Rod(Vent, Vent + FVector(-11, 6 * S, -13), 4, 2, 0x51202A, 5);
            }
            const FVector Crest = Body + FVector(15, 23 * S, 21);
            Mesh.Rod(Crest, Crest + FVector(-26, 19 * S, 25 - 22 * Death), 12, 1, Ridge, 5);
            Mesh.Rod(Crest, Crest + FVector(24, 6 * S, -14), 11, 6, Rust);

            // Bright clustered eyes above hooked, inward-closing mandibles.
            const FVector Socket = Head + FVector(16, 21 * S, 5);
            Mesh.Ball(Socket, FVector(9, 10, 11), 0x260F1B, 7, 4);
            Mesh.Ball(Socket + FVector(5, 4 * S, 3), FVector(5, 6, 6), Eye, 6, 4);
            Mesh.Ball(Socket + FVector(-6, 8 * S, 3), FVector(3, 4, 4), Eye, 6, 3);
            const float Spread = 11 * Bite - 19 * Lunge + 13 * Death + Breath;
            const FVector Joint = Head + FVector(9, 22 * S, -9);
            const FVector Jaw = Head + FVector(38, (34 + Spread) * S, -13);
            const FVector Fang = Head + FVector(58, (23 + Spread) * S, -6);
            Mesh.Rod(Joint, Jaw, 11, 8, Rust, 6);
            Mesh.Rod(Jaw, Fang, 9, 6, 0xC67742, 6);
            Mesh.Rod(Fang, Fang + FVector(4, -18 * S, 12), 6, 0.5f, 0xFFE0A1, 5);
            const FVector Feeler = Head + FVector(27, 30 * S, 27 + Breath - 22 * Death);
            Mesh.Rod(Socket, Feeler, 3, 2, 0x692C25, 5);
            Mesh.Rod(Feeler, Feeler + FVector(9, 20 * S, 8 + Breath), 2, 1, 0xDE7536, 5);
        }
    }
}
