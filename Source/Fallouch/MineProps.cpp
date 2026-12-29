#include "MineProps.h"
#include "CaveScenery.h"
#include "CaveMesh.h"
#include "CaveEncounter.h"

namespace CaveScenery
{
    namespace
    {
        constexpr uint32 Tar = 0x171c1e;
        constexpr uint32 Iron = 0x3c4748;
        constexpr uint32 Steel = 0x777e79;
        constexpr uint32 Rust = 0x713925;
        constexpr uint32 Brass = 0xc98d46;
        constexpr uint32 Ivory = 0xe9d7a2;
        constexpr uint32 Enamel = 0x355d5e;
        constexpr uint32 Yellow = 0xf29d35;
        constexpr uint32 Red = 0xc64426;
        constexpr uint32 GreenLight = 0x567cfdac;
        constexpr uint32 AmberLight = 0x53ffb544;
        const FVector XAxis(1,0,0), Front(0,1,0), Vertical(0,0,1);
        const FVector SidingMouth(ShaftNine::Siding()+FVector2D(0,122),0);

        FVector BaseOf(EProp Prop)
        {
            return FVector(FVector2D(ShaftNine::Anchor(Prop)),0);
        }

        // A stepped rim catches the light even on a dial small enough to read as a single dot.
        void Dial(FCaveMesh& M, FVector P, float Radius, uint32 Ink)
        {
            M.Rod(P,P+Front*4,Radius+3,Radius+2,Tar,10);
            M.Rod(P+Front*4,P+Front*7,Radius+2,Radius,Brass,10);
            M.Rod(P+Front*7,P+Front*9,Radius,Radius*.9f,Ink,10);
        }

        void Cord(FCaveMesh& M, FVector A, FVector B, float Sag, float Radius, uint32 Ink)
        {
            FVector P = A;
            for (int32 I=1; I<=10; ++I)
            {
                const float T = I*.1f;
                const FVector Q = FMath::Lerp(A,B,T)-Vertical*(4.f*T*(1.f-T)*Sag);
                M.Rod(P,Q,Radius,Radius,Ink,5);
                P=Q;
            }
        }

        void Caution(FCaveMesh& M, FVector Center, int32 Count, uint32 Paint)
        {
            M.Box(Center,FVector(Count*24,9,19),Tar);
            for (int32 I=0; I<Count; ++I)
            {
                const FVector P = Center + FVector((I-.5f*(Count-1))*24,5,0);
                M.Box(P,FVector(11,3,18),Paint,FRotator(-32,0,0));
            }
        }

        // Old drainage works, a pipe hanger and the high-water scale inside the last ring of rock.
        void PumpWall(FCaveMesh& M)
        {
            for (int32 I=0; I<5; ++I)
            {
                const FVector P(-560+153*I,-662,0);
                M.Box(P+Vertical*125,FVector(23,24,257),0x574339);
                M.Box(P+Vertical*228,FVector(39,35,16),Iron);
                for (int32 H : {30,165,204})
                {
                    M.Box(P+Vertical*H,FVector(29,31,9),Tar);
                    M.Box(P+Vertical*H+Front*17,FVector(5,5,5),Steel);
                }
                if (I==0) continue;
                const FVector Top = P+FVector(0,24,245);
                Cord(M,Top-XAxis*153,Top,I%2 ? 31 : 48,3,Tar);
                Cord(M,Top-XAxis*153,Top,19,2,0x76513a);
            }
            for (int32 J=0; J<2; ++J)
            {
                const FVector End(67-41*J,-621,134+46*J);
                const FVector Inlet=End-XAxis*632;
                const uint32 Body = J ? 0x564138 : 0x345055;
                const float R = J ? 9.f : 14.f;
                M.Rod(Inlet-Front*117,Inlet,R,R,Body,9);
                M.Ball(Inlet,FVector(R+3),Iron,7,4);
                M.Rod(End,Inlet,R,R,Body,9);
                M.Rod(End,FVector(End.X,End.Y,0),R,R,Body,9);
                M.Ball(End,FVector(R+3),Iron,7,4);
                for (int32 I=0; I<=6; ++I)
                {
                    const FVector P = End-XAxis*(20+I*99);
                    M.Rod(P,P+XAxis*10,R+4,R+4,0x2a2928);
                    M.Rod(P,P+XAxis*3,R+5,R+5,0x887155);
                }
            }
            // Oxidised valve wheel with open spokes.
            const FVector Hub(-307,-591,134);
            M.Rod(Hub-Front*36,Hub,12,10,Tar);
            for (int32 I=0; I<12; ++I)
            {
                const FVector A = XAxis.RotateAngleAxis(I*30.f,Front)*31;
                const FVector B = XAxis.RotateAngleAxis((I+1)*30.f,Front)*31;
                M.Rod(Hub+A,Hub+B,4,4,0x963c29,5);
                if (I%3==0) M.Rod(Hub,Hub+A,2,2,Rust,5);
            }
            M.Box(FVector(-534,-611,63),FVector(43,19,126),0x554634);
            for (int32 I=0; I<9; ++I)
            {
                const FVector P(-527,-599,32+I*11);
                M.Box(P,FVector(I%4 ? 12 : 26,3,3),0xa19c89);
            }
            M.Box(FVector(-543,-599,76),FVector(5,4,96),0x8e866f);

            // Salt water has seeped out of the worn valve. Echo the pipe colour and the
            // light at the far chest in broken streaks on the shallow puddle.
            FRandomStream Ripple(494);
            const FVector Drain=Hub-Vertical*134;
            FVector Previous;
            for (int32 I=0; I<=36; ++I)
            {
                const FVector Rim=FVector(135,0,0).RotateAngleAxis(I*10.f,Vertical)
                    * FVector(1,.52f,1) * Ripple.FRandRange(.83f,1.08f);
                const FVector Point=Drain+Front*54+Rim;
                const FColor Depth=M.Paint(0x1d3033);
                const FColor Shore=M.Paint(0x303731);
                if (I>0) M.Face(Drain+Front*54,Previous,Point,Depth,Shore,Shore);
                Previous=Point;
            }
            for (int32 I=0; I<24; ++I)
            {
                const FVector A=Drain+FVector(Ripple.FRandRange(-80,79),Ripple.FRandRange(22,99),.7f);
                const uint32 Ink=A.X>-252 ? 0x866035 : I%3 ? 0x37484a : 0x576364;
                M.Tri(A,A+XAxis*Ripple.FRandRange(8,28),A+Front*Ripple.FRandRange(2,7),Ink);
            }
        }

        void DangerLine(FCaveMesh& M)
        {
            FRandomStream Wear(743);
            // The centre of each stripe is the same threshold the encounter checks.
            for (int32 I=-16; I<=16; ++I)
            {
                const FVector At(I*47,ShaftNine::DangerY,0);
                const float Length = Wear.FRandRange(18,31);
                M.Box(At,FVector(46,27,.7f),0x212324);
                M.Box(At+Vertical*.7f,FVector(Length,17,1),I%3 ? 0xcc9036 : 0xa97736,FRotator(0,-24,0));
                for (int32 J=0; J<4; ++J)
                {
                    const FVector Scar(Wear.FRandRange(-15,15),Wear.FRandRange(-11,11),1.4f);
                    M.Box(At+Scar,FVector(Wear.FRandRange(3,10),3,.4f),0x3b4142,FRotator(0,27,0));
                }
            }
            // The right sign stands just inside the siding, clear of the cart and rock overhang.
            for (float X : {-765.f,590.f})
            {
                const FVector Foot(X,ShaftNine::DangerY,0);
                M.Rod(Foot,Foot+Vertical*92,6,6,Rust);
                const FVector P = Foot+Vertical*76;
                M.Box(P,FVector(49,6,49),Tar,FRotator(45,0,0));
                M.Box(P+Front*4,FVector(42,4,42),Yellow,FRotator(45,0,0));
                M.Box(P+FVector(0,7,6),FVector(7,3,21),Tar);
                M.Box(P+FVector(0,7,-12),FVector(7,3,7),Tar);
            }
        }

        void Rails(FCaveMesh& M,FVector Start,FVector End,int32 Ties)
        {
            const FVector Axis=(End-Start).GetSafeNormal();
            const FVector Side=Axis^Vertical;
            const FRotator Rot=Side.Rotation();
            for (int32 I=0; I<Ties; ++I)
            {
                const FVector P=FMath::Lerp(Start,End,float(I+.5f)/Ties);
                M.Box(P+Vertical*2,FVector(131,18,6),I%2 ? 0x503b2e : 0x634635,Rot);
                for (float S : {-1.f,1.f})
                {
                    const FVector Plate=P+Side*(S*41)+Vertical*6;
                    M.Box(Plate,FVector(28,14,4),Iron,Rot);
                    M.Box(Plate+Side*(11*S)+Vertical*3,FVector(5,6,5),Steel,Rot);
                }
            }
            for (float S : {-1.f,1.f})
            {
                const FVector Off = Side*(S*41.f)+Vertical*10;
                M.Rod(Start+Off,End+Off,7,7,0x624536,6);
                M.Rod(Start+Off+Vertical*6,End+Off+Vertical*6,3,3,0xa2977d,6);
            }
        }

        void SignalRail(FCaveMesh& M)
        {
            const FVector P = BaseOf(EProp::Rail);
            const FVector Tail=P+FVector(-95,171,0);
            const FVector Head=P+FVector(74,-133,0);
            Rails(M,Tail,Head,7);
            FRandomStream R(765);
            for (FVector End : {Tail,Head})
            {
                for (int32 I=0; I<36; ++I)
                {
                    const FVector Offset(R.FRandRange(-96,96),R.FRandRange(-35,35),2);
                    const float Size=R.FRandRange(7,22);
                    M.Ball(End+Offset,FVector(Size*1.35f,Size,.7f*Size),
                        I%3 ? 0x303838 : 0x4d5653,5,3);
                }
            }
            // A field-built six-way annunciator clamped across the sleeper.
            M.Box(P+Vertical*26,FVector(171,43,20),Tar);
            M.Box(P+Vertical*39,FVector(167,35,24),Enamel);
            M.Box(P+Vertical*53,FVector(171,32,5),Steel);
            for (int32 I=0; I<6; ++I)
            {
                const FVector Foot=P+FVector(-65+26*I,0,54);
                M.Rod(Foot,Foot+Vertical*7,12,10,Tar);
                M.Rod(Foot+Vertical*7,Foot+Vertical*10,10,9,Brass);
                M.Rod(Foot+Vertical*33,Foot+Vertical*38,10,7,Iron);
            }
            for (float S : {-1.f,1.f})
            {
                const FVector Bolt=P+FVector(S*76,19,39);
                M.Rod(Bolt,Bolt+Front*4,4,4,Brass,6);
            }
        }

        void SignalLights(FCaveMesh& M,int32 Pulses,float PulseGlow)
        {
            const FVector P=BaseOf(EProp::Rail);
            for (int32 I=0; I<6; ++I)
            {
                const FVector Tube=P+FVector(-65+26*I,0,64);
                const bool bLit=I<Pulses;
                const uint32 Glow=I==Pulses-1 ? uint32(FMath::Clamp(PulseGlow,0.f,1.f)*188)<<24 : 0;
                M.Rod(Tube,Tube+Vertical*23,8,8,bLit ? (0x38ffb444+Glow) : 0x253034,8);
                M.Box(Tube+FVector(0,8,11),FVector(4,3,15),bLit ? 0xc1ffda81 : 0x697573);
            }
        }

        void PayStation(FCaveMesh& M)
        {
            const FVector P=BaseOf(EProp::Chest);
            for (float S : {-1.f,1.f})
            {
                const FVector Post=P+FVector(S*62,-33,0);
                M.Box(Post+Vertical*63,FVector(10,12,126),0x6a4830);
                M.Box(Post+Vertical*43,FVector(14,15,12),Iron);
            }

            // The fresh ALL OUT stencil contradicts the tags on the rack beneath it.
            const FVector Board=P+FVector(0,-29,113);
            M.Box(Board,FVector(148,13,57),0x543a2c);
            M.Box(Board+Front*7,FVector(137,4,36),0xd3c59f);
            const uint8 Letters[][5] = {
                {2,5,7,5,5},{4,4,4,4,7},{4,4,4,4,7},
                {7,5,5,5,7},{5,5,5,5,7},{7,2,2,2,2}
            };
            for (int32 I=0; I<6; ++I)
            {
                for (int32 Row=0; Row<5; ++Row)
                {
                    for (int32 Bit=0; Bit<3; ++Bit)
                    {
                        if (!(Letters[I][Row] & (4>>Bit))) continue;
                        const FVector Offset(-59+20*I+(I>=3 ? 8 : 0)+Bit*5,10,12-Row*6);
                        M.Box(Board+Offset,FVector(5,3,6),Tar);
                    }
                }
                const FVector Hook=Board+FVector(-50+I*20,3,-33);
                M.Rod(Hook,Hook+Front*10,3,3,Brass);
            }
            M.Box(P+Vertical*23,FVector(120,71,47),0x623b27);
            M.Box(P+Vertical*47,FVector(116,67,3),0x231f1c);
            for (float S : {-1.f,1.f})
            {
                M.Box(P+FVector(S*44,0,23),FVector(9,74,45),Iron);
                M.Box(P+FVector(S*44,39,12),FVector(4,4,4),Ivory);
            }
            M.Box(P+FVector(0,37,24),FVector(37,3,30),Ivory);
            M.Box(P+FVector(0,39,24),FVector(13,4,17),Brass);
            const FVector Lantern=P+FVector(77,-45,122);
            M.Rod(Lantern,Lantern+Vertical*23,10,9,AmberLight);
            M.Rod(Lantern+Vertical*23,Lantern+Vertical*30,14,7,Iron);
            M.Rod(Lantern-Vertical*4,Lantern,12,12,Iron);
        }

        void PayLid(FCaveMesh& M,bool bOpen)
        {
            const FRotator Tilt(0,0,bOpen ? -24.f : 0.f);
            const FVector P=BaseOf(EProp::Chest)+FVector(0,-34,51);
            M.Box(P+Tilt.RotateVector(Front*35),FVector(125,72,8),0x9b5b34,Tilt);
            for (float S : {-1.f,1.f})
            {
                M.Box(P+Tilt.RotateVector(FVector(S*44,35,0)),FVector(10,75,11),Steel,Tilt);
            }
            for (int32 I=0; I<6; ++I)
            {
                const FVector Tag=P+FVector(-50+I*20,19,21);
                if (!bOpen)
                {
                    M.Box(Tag,FVector(12,4,19),Brass,FRotator(I%2 ? 8 : -6,0,0));
                    M.Box(Tag+Front*3,FVector(8,3,6),Ivory);
                }
            }
        }

        void Receiver(FCaveMesh& M)
        {
            const FVector P=BaseOf(EProp::Radio);
            // Salvaged ship radio lashed to a timber bench.
            M.Box(P+Vertical*19,FVector(139,58,39),0x47312a);
            M.Box(P+Vertical*40,FVector(158,72,11),0x916547);
            M.Box(P+Vertical*80,FVector(139,53,70),Tar);
            M.Box(P+FVector(0,3,80),FVector(132,54,64),Enamel);
            for(float S : {-1.f,1.f})
            {
                M.Box(P+FVector(S*60,0,80),FVector(5,57,72),Steel);
            }
            const FVector Horn=P+FVector(-28,31,80);
            M.Rod(Horn,Horn+Front*3,26,26,Tar,12);
            for (int32 I=-2; I<=2; ++I)
            {
                M.Box(Horn+Front*5+Vertical*(8*I),FVector(48-4*FMath::Abs(I),4,3),Steel);
            }
            M.Box(P+FVector(30,31,93),FVector(52,6,25),Tar);
            M.Box(P+FVector(30,35,93),FVector(46,4,18),0x228cccb0);
            for (int32 I=0; I<7; ++I)
            {
                M.Box(P+FVector(12+6*I,38,100),FVector(2,2,I%2 ? 6 : 9),Iron);
            }
            for (int32 X : {15,43}) Dial(M,P+FVector(X,32,63),8,Tar);
            const FVector A=P+FVector(45,-18,116);
            M.Rod(A,A+Vertical*28,7,6,Iron);
            M.Rod(A,A+FVector(22,0,99),3,1.8f,Steel,5);
            M.Ball(A+FVector(22,0,99),FVector(4),Red,5,3);
            // Drape the microphone cord over the worktop.
            const FVector Mic=P+FVector(-76,20,80);
            Cord(M,Horn-Vertical*18,Mic,48,3,Tar);
            M.Rod(Mic-Vertical*17,Mic+Vertical*21,8,7,Tar);
            for (float S : {-1.f,1.f})
            {
                M.Ball(Mic+Vertical*(19*S),FVector(11,10,10),Iron);
            }
            M.Box(P+FVector(0,0,118),FVector(51,9,9),Steel);
        }

        void ReceiverNeedle(FCaveMesh& M,ECall Call)
        {
            const FVector P=BaseOf(EProp::Radio);
            const int32 Tuning=Call==ECall::Public ? 14 : Call==ECall::Private ? 43 : 30;
            M.Box(P+FVector(Tuning,40,93),FVector(4,3,21),Red);
            Dial(M,P+FVector(-51,16,120),6,Call==ECall::None ? AmberLight : GreenLight);
        }

        void Points(FCaveMesh& M)
        {
            const FVector P=BaseOf(EProp::Switch);
            M.Box(P+Vertical*5,FVector(133,76,11),Tar);
            M.Box(P+Vertical*21,FVector(117,66,21),Iron);
            Caution(M,P+FVector(0,32,21),5,Yellow);
            M.Box(P+Vertical*48,FVector(55,46,46),0x974822);
            Dial(M,P+FVector(0,24,58),19,Steel);
            // Mechanical linkage goes around the pillar, following the outside of the tramway.
            const FVector Link[] = {P,FVector(540,422,0),FVector(712,264,0),
                FVector(716,87,0),FVector(787,-53,0),SidingMouth+XAxis*85};
            for (int32 I=1; I<int32(UE_ARRAY_COUNT(Link)); ++I)
            {
                M.Rod(Link[I-1]+Vertical*3,Link[I]+Vertical*3,5,5,Tar,6);
                M.Rod(Link[I-1]+Vertical*7,Link[I]+Vertical*7,2,2,0x95623c,5);
                M.Box(Link[I]+Vertical*4,FVector(14,14,10),Steel);
            }
        }

        void Lever(FCaveMesh& M,bool bPulled)
        {
            const FVector Pivot=BaseOf(EProp::Switch)+FVector(0,36,58);
            const FVector End=Pivot+FVector(bPulled ? -61 : 61,0,93);
            M.Rod(Pivot,End,8,5,Steel);
            M.Rod(Pivot,End*.66f+Pivot*.34f,10,8,Yellow);
            M.Rod(End-Front*15,End+Front*17,15,15,Red,9);
            M.Rod(End+Front*17,End+Front*20,11,11,Ivory,9);
            M.Ball(Pivot,FVector(11),Brass);
        }

        void SidingTrack(FCaveMesh& M)
        {
            Rails(M,SidingMouth-Front*198,SidingMouth+Front*251,11);
            for (float S : {-1.f,1.f})
            {
                const FVector Post=SidingMouth+XAxis*(S*92);
                M.Box(Post+Vertical*63,FVector(21,27,126),0x6d4934);
                for (int32 Z : {20,89,116})
                {
                    M.Box(Post+Vertical*Z,FVector(24,30,9),Iron);
                    M.Box(Post+Vertical*Z+Front*17,FVector(7,4,7),Steel);
                }
            }
        }

        void SidingBoom(FCaveMesh& M,bool bShut)
        {
            const FVector Pivot=SidingMouth+FVector(-92,21,89);
            const FRotator Rot(bShut ? 0.f : 78.f,0,0);
            const FVector Axis=Rot.Vector();
            M.Box(Pivot+Axis*92,FVector(186,11,21),0x76291e,Rot);
            for (int32 I=0; I<6; ++I)
            {
                M.Box(Pivot+Axis*(21+I*28)+Front*7,FVector(14,5,21),Ivory,Rot);
            }
            Dial(M,Pivot+Front*7,10,bShut ? GreenLight : 0x37ed4622);
        }

        void OreCart(FCaveMesh& M,float T)
        {
            // Moving away from the screen gives the pursuing crawlers room in front of the cart.
            const FVector P=SidingMouth+Front*FMath::Lerp(189.f,-155.f,T);
            M.Box(P+Vertical*41,FVector(98,126,14),Tar);
            M.Box(P+Vertical*51,FVector(91,105,6),0x231e19);
            for (float S : {-1.f,1.f})
            {
                for (float D : {-1.f,1.f})
                {
                    const FVector Hub=P+FVector(S*41,D*43,30);
                    M.Rod(Hub-XAxis*11,Hub+XAxis*11,15,15,Iron);
                    const FVector Strut=P+FVector(S*42,D*52,46);
                    M.Rod(Strut,Strut+FVector(S*16,D*14,61),5,5,Steel,5);
                }
                M.Box(P+FVector(49*S,0,77),FVector(6,125,62),0x613326,FRotator(-14*S,0,0));
                M.Box(P+FVector(0,60*S,77),FVector(112,6,62),0x874329,FRotator(0,0,14*S));
                M.Box(P+FVector(S*57,0,108),FVector(8,142,8),Steel);
                M.Box(P+FVector(0,S*68,108),FVector(120,8,8),Steel);
            }
            for (int32 I=-1; I<=1; ++I)
            {
                M.Box(P+FVector(31*I,65,77),FVector(8,7,56),Iron,FRotator(0,0,14));
            }
            M.Box(P+FVector(0,75,47),FVector(37,18,11),Iron);
            Dial(M,P+FVector(0,72,81),8,0x33ef4521);
        }

        void ExitSignal(FCaveMesh& M,bool bProceed)
        {
            const FVector P=BaseOf(EProp::Exit)+FVector(0,27,222);
            M.Box(P,FVector(83,27,32),Tar);
            for (float S : {-1.f,1.f})
            {
                Dial(M,P+FVector(25*S,14,0),8,bProceed ? GreenLight : 0x33c74321);
            }
            if (bProceed)
            {
                for (float S : {-1.f,1.f})
                {
                    M.Rod(P+FVector(10*S,20,-7),P+FVector(0,20,7),3,3,GreenLight);
                }
            }
            else
            {
                M.Box(P+Front*20,FVector(19,5,5),0x33de4c2b);
            }
        }
    }

    void BuildWorkings(FCaveMesh& Mesh)
    {
        PumpWall(Mesh);
        DangerLine(Mesh);
        SignalRail(Mesh);
        PayStation(Mesh);
        Receiver(Mesh);
        Points(Mesh);
        SidingTrack(Mesh);
    }

    void BuildProps(FCaveMesh& Mesh,const FCaveEncounter& Game,int32 Pulses,float PulseGlow,float CartProgress)
    {
        if (!Game.bChapter) return;
        const bool bShut=Game.Story.Track==ETrack::Diverted;
        SignalLights(Mesh,Pulses,PulseGlow);
        PayLid(Mesh,Game.Story.bTags);
        ReceiverNeedle(Mesh,Game.Story.Call);
        Lever(Mesh,Game.bRetreating || bShut);
        OreCart(Mesh,bShut ? 1.f : CartProgress);
        SidingBoom(Mesh,bShut);
        ExitSignal(Mesh,Game.Story.Call!=ECall::None);
    }
}
