#include "CaveScenery.h"
#include "CaveMesh.h"
#include "CaveEncounter.h"
#include "MineProps.h"

namespace CaveScenery
{
    namespace
    {
        const FVector Up(0,0,1);
        const FVector2D Crystals[] = { {-688,235}, {-465,-562}, {744,-290}, {415,620} };
        const FVector2D Lanterns[] = { {-568,467}, {657,68}, {-163,-613} };

        // Distance to the playable octagon. Rocks overlap its edge to break the silhouette.
        float Margin(FVector2D P)
        {
            const float X = FMath::Abs(P.X), Y = FMath::Abs(P.Y);
            return FMath::Min3(825.f-X, 690.f-Y, (1280.f-X-Y)*.7071f);
        }

        FColor GroundColor(FVector P, const FCaveEncounter& Game)
        {
            const FVector2D XY(P);
            const float Veins = FMath::PerlinNoise2D(XY / 182.f)
                + .4f * FMath::PerlinNoise2D(XY / 44.f);
            float Light = FMath::Clamp(.32f + Margin(XY) / 280.f, .08f, 1.f);
            for (const auto& Obstacle : Game.Pillars)
            {
                const FVector2D Offset = XY - Obstacle.Position;
                Light *= FMath::Clamp((Offset.Size()-Obstacle.Radius+24.f) / 105.f, .22f, 1.f);
                const FVector2D Shadow = Offset - FVector2D(72,-30);
                Light *= FMath::Clamp(Shadow.Size() / 148.f, .25f, 1.f);
            }
            FVector RGB = FVector(64,68,80) * ((1.f+.25f*Veins)*Light);
            auto LightPool = [&](FVector2D Center, float Radius, FVector Tint)
            {
                const float Amount = FMath::Max(0.f, 1.f - FVector2D::Distance(XY, Center) / Radius);
                RGB += Tint * (Amount * Amount);
            };
            if (Game.bChapter)
            {
                // Long, pale veins across the walking floor. Leave the strongest values to
                // the miner, the warning paint and the working equipment.
                const float Seam = FMath::PerlinNoise2D(FVector2D(XY.X/225.f,(XY.Y+.28f*XY.X)/26.f));
                RGB = FVector(53,61,64) * (Light * (1.f + .34f*Veins + .13f*Seam));
                for (FVector2D C : Crystals) LightPool(C,215,FVector(1,23,27));
                LightPool(Lanterns[0],285,FVector(117,69,24));
                LightPool(Lanterns[1],269,FVector(87,44,12));
                LightPool(Lanterns[2],242,FVector(86,50,21));
                LightPool(Game.Exit,412,FVector(158,82,28));
                LightPool(FVector2D(ShaftNine::Siding()),230,FVector(53,24,16));
                LightPool(FVector2D(ShaftNine::Anchor(EProp::Rail)),210,FVector(57,42,18));
                LightPool(FVector2D(ShaftNine::Anchor(EProp::Switch)),221,FVector(80,48,20));
                LightPool(FVector2D(ShaftNine::Anchor(EProp::Radio)),215,FVector(16,54,49));
                for (EProp Prop : {EProp::Rail,EProp::Chest,EProp::Switch,EProp::Radio})
                {
                    const FVector2D Offset = XY - FVector2D(ShaftNine::Anchor(Prop)) - FVector2D(19,-8);
                    RGB *= FMath::Clamp((Offset*FVector2D(.65f,1.f)).Size()/81.f,.26f,1.f);
                }
                return FColor(uint8(RGB.X), uint8(RGB.Y), uint8(RGB.Z), 0);
            }
            for (FVector2D C : Crystals) LightPool(C, 245, FVector(2,83,83));
            for (FVector2D L : Lanterns) LightPool(L, 254, FVector(139,71,16));
            LightPool(Game.Exit, 382, FVector(143,72,17));
            return FColor(uint8(RGB.X), uint8(RGB.Y), uint8(RGB.Z), 0);
        }

        void Floor(FCaveMesh& M, FRandomStream& R, const FCaveEncounter& Game)
        {
            // Irregular triangulation keeps the ground continuous across pools of light.
            auto Point = [](int32 I, int32 J)
            {
                FRandomStream Jitter(37 + I*907 + J*379);
                return FVector(I*33.f + Jitter.FRandRange(-11,11), J*33.f + Jitter.FRandRange(-11,11), -.8f);
            };
            for (int32 X = -38; X < 38; ++X)
            {
                for (int32 Y = -30; Y < 30; ++Y)
                {
                    const FVector A = Point(X,Y), B = Point(X+1,Y);
                    const FVector C = Point(X+1,Y+1), D = Point(X,Y+1);
                    const FColor CA = GroundColor(A,Game), CB = GroundColor(B,Game);
                    const FColor CC = GroundColor(C,Game), CD = GroundColor(D,Game);
                    M.Face(A,B,C,CA,CB,CC);
                    M.Face(A,C,D,CA,CC,CD);
                }
            }

            // Fissures, scree and thin plates of exposed bedrock.
            for (int32 I=0; I<170; ++I)
            {
                FVector P(R.FRandRange(-838,838),R.FRandRange(-680,680),-.4f);
                const FVector Line = FVector(1,.22f,0).RotateAngleAxis(R.FRandRange(-54,54),Up);
                const int32 Count = R.RandRange(3,10);
                for (int32 J=0; J<Count; ++J)
                {
                    const FVector Q = P + Line * R.FRandRange(6,23) + FVector(0,R.FRandRange(-13,13),0);
                    const FColor Ink = GroundColor(P,Game);
                    const FColor Dark(Ink.R*.55f,Ink.G*.55f,Ink.B*.55f,0);
                    M.Face(P,Q,P+FVector(0,2,0), Dark,Ink,Dark);
                    P = Q;
                }
            }
            for (int32 I=0; I<1280; ++I)
            {
                FVector P(R.FRandRange(-847,847),R.FRandRange(-712,712),-.35f);
                const float Size = R.FRandRange(1.3f,9);
                const FVector Long = FVector(Size*1.6f,0,0).RotateAngleAxis(R.FRandRange(-60,45),Up);
                const FColor Ink = GroundColor(P,Game);
                const FColor Light = FCaveMesh::Paint(Ink.ToPackedARGB(),R.FRandRange(.60f,1.22f));
                M.Face(P-Long,P+Long,P+FVector(0,Size,0),Ink,Light,Light);
            }
        }

        // Each stack has its own leaning spine with chipped horizontal strata.
        void Basalt(FCaveMesh& M, FRandomStream& R, FVector Base, float W, float D, float Height, uint32 Rock,
            bool bSlate = false)
        {
            constexpr int32 Sides = 7;
            constexpr float Widths[] = { 1.f, .94f, .8f, .74f, .45f };
            constexpr float Levels[] = { -.09f, .19f, .69f, .83f, 1.f };
            const FVector Lean(R.FRandRange(-.39f,.39f)*W, R.FRandRange(-.4f,.02f)*D, 0);
            FVector Prev[Sides], Ring[Sides];
            const float Spin = R.FRandRange(-.4f,.4f);
            for (int32 L=0; L<5; ++L)
            {
                const float F = Levels[L];
                for (int32 I=0; I<Sides; ++I)
                {
                    const float A = Spin + (2.f*PI/Sides)*I + R.FRandRange(-.11f,.11f);
                    const float Rad = Widths[L] * R.FRandRange(.8f,1.16f);
                    Ring[I] = Base + Lean*F + FVector(FMath::Cos(A)*Rad*W, FMath::Sin(A)*Rad*D,
                        Height*(F + R.FRandRange(-.065f,.065f)));
                }
                if (L>0)
                {
                    for (int32 I=0; I<Sides; ++I)
                    {
                        const int32 J = (I+1)%Sides;
                        const float Value = R.FRandRange(.89f,1.13f) * (L == 1 ? .65f : 1.f);
                        const uint32 Ink = FCaveMesh::Paint(Rock,Value).ToPackedARGB();
                        M.Tri(Prev[I],Prev[J],Ring[I],Ink);
                        M.Tri(Prev[J],Ring[J],Ring[I],Ink);
                        if (bSlate && L==2 && Height>90.f && (I+J)%3!=0)
                        {
                            // Chipped slate bedding. Follow the actual two triangles across a face
                            // so each pale lip reads immediately above its recessed joint.
                            const float T = .34f+.12f*FMath::Sin(Base.X*.14f + I*.6f);
                            const FVector Out = ((Ring[I]+Ring[J])*.5f-Base).GetSafeNormal2D()*1.5f;
                            const FVector Left = FMath::Lerp(Prev[I],Ring[I],T)+Out;
                            const FVector Split = FMath::Lerp(Prev[J],Ring[I],T)+Out;
                            const FVector Right = FMath::Lerp(Prev[J],Ring[J],T)+Out;
                            M.Tri(Left,Split,Split-Up*5,FCaveMesh::Paint(Rock,.42f).ToPackedARGB());
                            M.Tri(Right,Split,Split-Up*5,FCaveMesh::Paint(Rock,.42f).ToPackedARGB());
                            M.Tri(Left,Split,Split+Up*2,FCaveMesh::Paint(Rock,1.12f).ToPackedARGB());
                        }
                        if (L==4)
                        {
                            M.Tri(Ring[I],Ring[J],Base+Lean+Up*Height*1.08f,Rock);
                        }
                    }
                }
                for (int32 I=0; I<Sides; ++I) Prev[I]=Ring[I];
            }
        }

        void Rubble(FCaveMesh& M, FRandomStream& R, FVector Center, float Radius, float Scale, int32 Count)
        {
            for (int32 I=0; I<Count; ++I)
            {
                const float F = R.FRand();
                const FVector P = Center + FVector(F*Radius,0,0).RotateAngleAxis(R.FRandRange(0,360),Up);
                const float Size = Scale * (.2f + R.FRand()) * (1.f - .83f*F);
                M.Ball(P, FVector(Size*1.2f, Size, Size*R.FRandRange(.45f,1.4f)),
                    I%3==0 ? 0x585965 : 0x373f52, 5, 3, FRotator(0,I*65.f,0));
            }
        }

        void Walls(FCaveMesh& M, FRandomStream& R, const FCaveEncounter& Game)
        {
            const FVector2D Corners[] = { {-590,-690}, {590,-690}, {825,-455}, {825,455},
                {590,690}, {-590,690}, {-825,455}, {-825,-455}, {-590,-690} };
            for (int32 Edge=0; Edge<8; ++Edge)
            {
                const FVector2D Line = Corners[Edge+1] - Corners[Edge];
                const FVector2D Outside = FVector2D(Line.Y,-Line.X).GetSafeNormal();
                for (int32 Row=0; Row<=3; ++Row)
                {
                    const float Spacing = Row == 0 ? 44.f : 86.f;
                    for (float S=0; S<Line.Size(); S+=R.FRandRange(.58f,1.3f)*Spacing)
                    {
                        const FVector2D Wall = Corners[Edge] + S * Line.GetSafeNormal();
                        if (!Edge && FMath::Abs(Wall.X - Game.Exit.X) < 142.f) continue;
                        const FVector P(Wall + Outside*(Row*98.f+R.FRandRange(-4,28)), 0);
                        const float Cut = FMath::Clamp((520.f-Wall.Y)/556.f,.09f,1.f);
                        const float Rise = (Row == 0 ? 128.f : 306.f + Row*45.f)*Cut;
                        const uint32 Colors[] = { 0x444b58, 0x30374a, 0x1e2333, 0x10131e };
                        const uint32 Slate[] = { 0x353e45, 0x252c31, 0x161a20, 0x0b0c10 };
                        const float W = Spacing*R.FRandRange(.8f,1.84f);
                        Basalt(M,R,P,W,W*1.25f,Rise*R.FRandRange(.47f,1.33f),
                            Game.bChapter ? Slate[Row] : Colors[Row],Game.bChapter);
                        if (Row==0) Rubble(M,R,P,105,24,11);
                    }
                }
            }
            for (const auto& Pillar : Game.Pillars)
            {
                const FVector P(Pillar.Position,0);
                Rubble(M,R,P,178,38,95);
                Basalt(M,R,P,Pillar.Radius,Pillar.Radius,103.f,Game.bChapter ? 0x373f42 : 0x424958,Game.bChapter);
                for (int32 I=0; I<6; ++I)
                {
                    const FVector Base = P + FVector(Pillar.Radius*.56f,0,0).RotateAngleAxis(60.f*I,Up);
                    Basalt(M,R,Base,38,38,R.FRandRange(74,201),Game.bChapter ? 0x444e56 : 0x526074,Game.bChapter);
                }
                Basalt(M,R,P,64,61,P.X<0 ? 277.f : 208.f,Game.bChapter ? 0x566166 : 0x667184,Game.bChapter);
            }
        }

        void Lamp(FCaveMesh& M, FVector P)
        {
            M.Rod(P,P+Up*20,13,11,0xacee9331,8);
            for (float S : {-1.f,1.f})
            {
                M.Rod(P+FVector(S*12,4,0),P+FVector(S*12,4,22),1.6f,1.6f,0x31282a);
            }
            M.Rod(P-Up*6,P,14,14,0x675349);
            M.Rod(P+Up*20,P+Up*28,17,7,0x916141);
            M.Ball(P+FVector(0,11,11),FVector(7,3,7),0xffffe47e);
        }

        void Mineral(FCaveMesh& M, FRandomStream& R, FVector P, bool bChapter)
        {
            Rubble(M,R,P,97,26,34);
            for (int32 I=0; I<10; ++I)
            {
                const float Size = R.FRandRange(7,22);
                const FVector Lean = FVector(Size*1.9f,0,0).RotateAngleAxis(I*141.f,Up);
                const FVector Root = P + Lean*.95f;
                const FVector Tip = Root + Lean + Up*R.FRandRange(35,128)*(bChapter ? .46f : 1.f);
                const FVector End = Tip + (Tip-Root).GetSafeNormal()*Size*1.7f;
                const FVector Axis = (End-Root).GetSafeNormal();
                FVector U, V;
                Axis.FindBestAxisVectors(U,V);
                const uint32 Hues[] = {0x154253,0x267d89,0x33b8ae,0x65ccbf,0x2d8191};
                const uint32 Oxide[] = {0x213d40,0x355451,0x426862,0x597971,0x43575c};
                const FColor Base = M.Paint(0x102838);
                for (int32 J=0; J<5; ++J)
                {
                    const FVector A = U.RotateAngleAxis(J*72.f,Axis)*Size;
                    const FVector B = U.RotateAngleAxis((J+1)*72.f,Axis)*Size;
                    const FColor Top = M.Paint(bChapter ? Oxide[(I+J)%5] : Hues[(I+J)%5]);
                    M.Face(Root+A,Root+B,Tip+A,Base,Base,Top);
                    M.Face(Tip+B,Tip+A,Root+B,Top,Top,Base);
                    M.Face(Tip+A,Tip+B,End,Top,Top,M.Paint(bChapter ? 0x87a9a0 : 0x4099ffec));
                }
            }
        }

        void Tunnel(FCaveMesh& M, FRandomStream& R, FVector P)
        {
            // An abandoned spur curves out of the lit entrance and disappears under shale.
            auto Rail = [P](float T)
            {
                return P + FVector(-T*T*193, T*522-193,0);
            };
            for (int32 I=0; I<14; ++I)
            {
                const float T = I/13.f;
                const FVector Tie = Rail(T);
                const FRotator Rot(0, T*34+R.FRandRange(-4,4), 0);
                M.Box(Tie+Up, FVector(135,17,5), 0x594335, Rot);
                M.Box(Tie+Up*4, FVector(124,4,1), 0x815b40, Rot);
                if (I==0) continue;
                for (float S : {-1.f,1.f})
                {
                    if (I==13 && S>0) break;
                    auto Steel = [Rail,S](float U)
                    {
                        return Rail(U) + FVector(S*42,0,7).RotateAngleAxis(34*U,FVector::UpVector);
                    };
                    const FVector A = Steel(T), B = Steel((I-1)/13.f);
                    M.Rod(A,B,5,5,0x503839,5);
                    M.Rod(A+Up*4,B+Up*4,2,2,0xa38b70,5);
                }
            }
            Rubble(M,R,Rail(1.f),119,16,46);
            for (int32 Depth=0; Depth<3; ++Depth)
            {
                const FVector At = P - FVector(0,Depth*120,0);
                const uint32 Wood = Depth==0 ? 0x975434 : 0x412b2a;
                M.Box(At+Up*186, FVector(284,34,32), Wood);
                for (float S : {-1.f,1.f})
                {
                    const FVector Foot = At+FVector(S*110,0,0);
                    M.Box(Foot+Up*95, FVector(26,30,190),Wood);
                    M.Box(Foot+Up*17, FVector(41,36,32),0x554847);
                    M.Rod(Foot+Up*118,Foot+Up*183-FVector(S*52,0,0),14,14,Wood,5);
                    if (Depth>0) continue;
                    Lamp(M,Foot+FVector(0,22,119));
                    for (int32 Z : {60,112,171,193})
                    {
                        M.Box(Foot+Up*Z,FVector(31,38,7),0x374151);
                        M.Ball(Foot+FVector(0,21,Z),FVector(3,3,3),0xefbc7c,5,3);
                    }
                }
            }

            // Strata above the tunnel mask the back of the timber frames.
            M.Box(P+FVector(0,-120,213),FVector(328,224,29),0x212536);
            for (int32 I=-3; I<=3; ++I)
            {
                const FVector Cap = P + FVector(I*49,R.FRandRange(-132,-78),212);
                Basalt(M,R,Cap,60,67,R.FRandRange(80,202),0x373f51);
            }
            // Hazard stripes and a hand-cut IX plate.
            const FVector Sign = P+FVector(0,23,186);
            M.Box(Sign,FVector(106,7,44),0x202534);
            M.Box(Sign+Up*19,FVector(102,10,3),0xe39442);
            M.Box(Sign-Up*19,FVector(102,10,3),0xe39442);
            for (float S : {-1.f,1.f})
            {
                M.Rod(Sign+FVector(7-S*9,6,-13),Sign+FVector(7+S*9,6,13),3,3,0x23ffa64f);
                for (int32 J=0; J<3; ++J)
                {
                    const FVector A = Sign + FVector(S*(64+J*15),0,-10);
                    M.Box(A+Up*10,FVector(8,3,22),0xe59a50,FRotator(-26,0,0));
                }
            }
            M.Box(Sign+FVector(-15,6,0),FVector(6,4,25),0x23ffa64f);
            M.Box(P+FVector(0,-267,93),FVector(356,20,216),0x0b0b17);
        }

        void Props(FCaveMesh& M, FRandomStream& R, bool bChapter)
        {
            for (FVector2D XY : Crystals)
            {
                if (bChapter && XY.X>700.f) continue; // Clear the siding.
                Mineral(M,R,FVector(XY,0),bChapter);
            }
            for (FVector2D XY : Lanterns)
            {
                if (bChapter && XY.X<-500.f) continue; // The pay chest now has a tally rack.
                const FVector P(XY,0);
                Rubble(M,R,P,83,9,23);
                M.Rod(P,P+Up*95,8,7,0x78503a);
                M.Rod(P+Up*88,P+Up*96,13,13,0x473b3a);
                Lamp(M,P+Up*96);
                // One lamp stands among collapsed planks instead of a chest.
                if (XY.X > 0)
                {
                    for (int32 I=0; I<7; ++I)
                    {
                        const FVector Board = P+FVector(49+I*6,-55+I*15,4+I*4);
                        M.Box(Board,FVector(88,15,7),I%2 ? 0x724539 : 0x996238,
                            FRotator(2.f,I*25.f,6.f));
                    }
                    continue;
                }
                // A sealed supply chest with a banded lid.
                const FVector Crate = P + FVector(-54,-9,24);
                M.Box(Crate,FVector(63,47,45),0x775642);
                M.Box(Crate+Up*21,FVector(66,50,6),0x976444);
                for (int32 S : {-1,1})
                {
                    M.Box(Crate+FVector(19*S,0,0),FVector(7,53,52),0x48515b);
                }
                M.Box(Crate+FVector(0,25,11),FVector(9,4,13),0xe1a14c);
            }
        }
    }

    void Build(FCaveMesh& Mesh, const FCaveEncounter& Game)
    {
        FRandomStream Random(82719);
        Floor(Mesh,Random,Game);
        Walls(Mesh,Random,Game);
        Tunnel(Mesh,Random,FVector(Game.Exit,0));
        Props(Mesh,Random,Game.bChapter);
        if (Game.bChapter) BuildWorkings(Mesh);
    }
}
