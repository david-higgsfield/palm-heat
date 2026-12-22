#include "PalmHotelNew.h"

namespace
{
enum EHotelDetailSlot : uint8
{
    HDTrim = 1, HDMint = 2, HDWhite = 3, HDRoomA = 4, HDRoomB = 5, HDRoomC = 6,
    HDFrame = 7, HDCloth = 8, HDWood = 9, HDConcrete = 12
};

constexpr double HDBay = 600., HDWidth = 2400., HDLength = 3000., HDRound = 160.;
constexpr double HDLevel[] = { 0., 450., 820., 1190., 1560., 1930. };

FVector2D HDFacade(int32 Side, double U, double Depth)
{
    switch (Side)
    {
    case 0: return FVector2D(U, Depth);
    case 1: return FVector2D(Depth, U);
    case 2: return FVector2D(HDWidth - Depth, U);
    default: return FVector2D(U, HDLength - Depth);
    }
}
}

void UPalmHotelNew::DesignDetails()
{
    auto Box = [&](double X0, double X1, double Y0, double Y1, double Z0, double Z1,
                   uint8 Slot, int32 Batch, int32 Join = -1)
    {
        return AddBox(ELayer::Fit, FVector(X0, Y0, Z0), FVector(X1, Y1, Z1), Slot, Slot, Slot, Batch, Join);
    };
    auto Strip = [&](int32 Side, double U0, double U1, double D0, double D1, double Z0, double Z1,
                     uint8 Slot, int32 Batch, int32 Join = -1)
    {
        return AddPrism(ELayer::Fit, { HDFacade(Side, U0, D0), HDFacade(Side, U1, D0),
                                      HDFacade(Side, U1, D1), HDFacade(Side, U0, D1) },
                        Z0, Z1, Slot, Slot, Slot, Batch, Join);
    };

    auto DressWindow = [&](int32 Side, int32 Storey, int32 BayIndex, double Left, double Right, int32 Batch)
    {
        const uint32 Hash = uint32(Side * 100 + Storey * 10 + BayIndex + 17) * 2654435761u;
        const uint32 Style = (Hash >> 13) & 15u;
        if (Style == 0u) return;

        const double Head = HDLevel[Storey] + 268.;
        const double Width = Right - Left;
        const double LeftEnd = Left + Width * (.12 + .012 * (Hash & 15u));
        const double RightStart = Right - Width * (.12 + .012 * ((Hash >> 20) & 15u));
        const uint8 Fabric = (Hash & 32u) ? HDCloth : HDWhite;
        auto Curtain = [&](double From, double To)
        {
            int32 Panel = -1;
            for (int32 Fold = 0; Fold < 5; ++Fold)
            {
                const double A = FMath::Lerp(From, To, Fold / 5.);
                const double B = FMath::Lerp(From, To, (Fold + 1) / 5.);
                Panel = AddPrism(ELayer::Fit, { HDFacade(Side, A, 21.), HDFacade(Side, (A + B) * .5, 18.),
                                               HDFacade(Side, B, 21.), HDFacade(Side, B, 22.), HDFacade(Side, A, 22.) },
                                 Head - 176., Head, Fabric, Fabric, Fabric, Batch, Panel);
            }
        };
        Curtain(Left, LeftEnd);
        Curtain(RightStart, Right);
        if (Style <= 4u)
        {
            const double A = LeftEnd + 3., B = RightStart - 3.;
            const int32 Shade = Strip(Side, A, B, 19., 21., Head - 86., Head, HDRoomC, Batch);
            Strip(Side, A, B, 18., 22., Head - 90., Head - 86., HDWood, Batch, Shade);
        }
    };

    auto Balcony = [&](int32 Side, double Mid, double Floor, int32 Batch)
    {
        const double A = Mid - 176., B = Mid + 176.;
        const TArray<FVector2D> Deck = {
            HDFacade(Side, A, -4.), HDFacade(Side, A, -108.), HDFacade(Side, A + 16., -124.),
            HDFacade(Side, B - 16., -124.), HDFacade(Side, B, -108.), HDFacade(Side, B, -4.)
        };
        const int32 Piece = AddPrism(ELayer::Fit, Deck, Floor - 18., Floor - 5., HDTrim, HDTrim, HDWhite, Batch);
        AddPrism(ELayer::Fit, Deck, Floor - 5., Floor, HDWhite, HDConcrete, HDWhite, Batch, Piece);
        auto Rail = [&](double U0, double U1, double D0, double D1, double Lo, double Hi, uint8 Slot)
        {
            Strip(Side, Mid + U0, Mid + U1, D0, D1, Floor + Lo, Floor + Hi, Slot, Batch, Piece);
        };
        for (int32 I = -2; I <= 2; ++I)
            Rail(I * 78. - 3., I * 78. + 3., -112., -106., 0., 100., HDFrame);
        for (int32 Sign : { -1, 1 })
        {
            Rail(Sign * 156. - 3., Sign * 156. + 3., -24., -18., 0., 100., HDFrame);
            Rail(Sign * 12. - 2., Sign * 12. + 2., -112., -106., 0., 100., HDMint);
        }
        for (double Z : { 24., 52., 80. })
        {
            Rail(-163., 163., -116., -112., Z, Z + 4., HDFrame);
            Rail(-163., -159., -112., -18., Z, Z + 4., HDFrame);
            Rail(159., 163., -112., -18., Z, Z + 4., HDFrame);
        }
        Rail(-163., 163., -116., -106., 100., 106., HDWhite);
        Rail(-163., -153., -106., -18., 100., 106., HDWhite);
        Rail(153., 163., -106., -18., 100., 106., HDWhite);
    };

    for (int32 Side = 0; Side < 4; ++Side)
    {
        const int32 Bays = (Side == 1 || Side == 2) ? 5 : 4;
        for (int32 Storey = 1; Storey <= 4; ++Storey)
        {
            const int32 Batch = BatchOf(FString::Printf(TEXT("fit%dq%d"), Side, Storey));
            for (int32 B = 0; B < Bays; ++B)
            {
                const double Left = Side < 3 && B == 0 ? 235. : B * HDBay + 120.;
                const double Right = Side == 0 && B == 3 ? HDWidth - 235. : B * HDBay + 480.;
                DressWindow(Side, Storey, B, Left, Right, Batch);
                if ((Side == 0 && Storey >= 2 && (B == 1 || B == 2)) || (Side == 1 && (B == 1 || B == 3)))
                    Balcony(Side, (Left + Right) * .5, HDLevel[Storey], Batch);
            }
        }
    }

    const int32 EntryBatch = BatchOf(TEXT("fit0q0"));
    for (double Meeting : { 959., 1441. })
    {
        for (int32 Sign : { -1, 1 })
        {
            const double Edge = Meeting + Sign * 118.;
            const double A = Sign < 0 ? Edge : Meeting + .5;
            const double B = Sign < 0 ? Meeting - .5 : Edge;
            const int32 Leaf = Box(A, B, 0., 4., 12., 48., HDFrame, EntryBatch);
            Box(A, A + 7., 0., 4., 48., 238., HDFrame, EntryBatch, Leaf);
            Box(B - 7., B, 0., 4., 48., 238., HDFrame, EntryBatch, Leaf);
            Box(A, B, 0., 4., 238., 248., HDFrame, EntryBatch, Leaf);
            Box(A + 7., B - 7., -1., 0., 19., 41., HDWood, EntryBatch, Leaf);
            Box(A, B, -1., 0., 241., 245., HDMint, EntryBatch, Leaf);
            const double Pull = Meeting + Sign * 5.;
            for (double Z : { 95., 150. })
                Box(Pull - 2., Pull + 2., -8., 0., Z, Z + 4., HDFrame, EntryBatch, Leaf);
            Box(Pull - 2., Pull + 2., -12., -8., 90., 159., HDTrim, EntryBatch, Leaf);
        }
    }

    const int32 BaseBatch = BatchOf(TEXT("plinth"));
    const double StepDepth[] = { 24., 17., 11. };
    const double StepZ[] = { 0., 14., 34., 40. };
    const uint8 StepFinish[] = { HDTrim, HDWhite, HDTrim };
    auto Plinth = [&](int32 Side, double From, double To)
    {
        int32 Piece = -1;
        for (int32 I = 0; I < 3; ++I)
        {
            const double Depth = StepDepth[I];
            const double A = Side == 3 && From == 0. ? -Depth : From;
            const double B = Side == 3 && To == HDWidth ? HDWidth + Depth : To;
            Piece = Strip(Side, A, B, -Depth, -4., StepZ[I], StepZ[I + 1], StepFinish[I], BaseBatch, Piece);
        }
    };
    Plinth(0, HDRound + 3., 720.);
    Plinth(0, 1080., 1320.);
    Plinth(0, 1680., HDWidth - HDRound - 3.);
    for (int32 Side : { 1, 2 })
        for (int32 B = 0; B < 5; ++B)
            Plinth(Side, B == 0 ? HDRound + 3. : B * HDBay + 1.5, B == 4 ? HDLength + 1. : (B + 1) * HDBay - 1.5);
    for (int32 B = 0; B < 4; ++B)
        Plinth(3, B == 0 ? 0. : B * HDBay + 1.5, B == 3 ? HDWidth : (B + 1) * HDBay - 1.5);
    for (int32 Corner = 0; Corner < 2; ++Corner)
    {
        const FVector2D Center(Corner == 0 ? HDRound : HDWidth - HDRound, HDRound);
        const double Start = Corner == 0 ? UE_PI : 1.5 * UE_PI;
        auto Arc = [&](int32 Edge, double Depth)
        {
            const double Angle = Start + .5 * UE_PI * Edge / 9.;
            return Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * (HDRound + Depth);
        };
        int32 Piece = -1;
        for (int32 G = 0; G < 9; ++G)
            for (int32 I = 0; I < 3; ++I)
            {
                const uint8 Finish = StepFinish[I];
                Piece = AddPrism(ELayer::Fit, { Arc(G, 4.), Arc(G, StepDepth[I]),
                                               Arc(G + 1, StepDepth[I]), Arc(G + 1, 4.) },
                                 StepZ[I], StepZ[I + 1], Finish, Finish, Finish, BaseBatch, Piece);
            }
    }

    const int32 RoofBatch = BatchOf(TEXT("roof"));
    const double Roof = HDLevel[5], Terrace = 2246.;
    auto Guard = [&](int32 Side, double Start, double D, int32 Spans)
    {
        for (int32 I = 0; I < Spans; ++I)
        {
            const double A = Start + I * 280., B = A + 280.;
            const int32 Panel = Strip(Side, A, B, D, D + 10., Terrace + 96., Terrace + 102., HDWhite, RoofBatch);
            for (double U : { A + 12., A + 140., B - 12. })
                Strip(Side, U - 3., U + 3., D, D + 6., Terrace, Terrace + 96., HDFrame, RoofBatch, Panel);
            for (double Z : { 24., 50., 76. })
                Strip(Side, A, B, D + 6., D + 10., Terrace + Z, Terrace + Z + 4., HDFrame, RoofBatch, Panel);
        }
    };
    Guard(0, 640., 940., 4);
    Guard(3, 640., HDLength - 2640., 4);
    Guard(1, 950., 640., 6);
    Guard(2, 950., HDWidth - 1760., 6);

    auto Drum = [&](const FVector2D& Center, double Radius, double Lo, double Hi, uint8 Slot, int32 Join = -1)
    {
        TArray<FVector2D> Poly;
        for (int32 I = 0; I < 16; ++I)
        {
            const double Angle = I * UE_PI / 8.;
            Poly.Add(Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
        }
        return AddPrism(ELayer::Fit, Poly, Terrace + Lo, Terrace + Hi, Slot, Slot, Slot, RoofBatch, Join);
    };
    const FVector2D Tank(990., 2050.);
    const int32 Vessel = Drum(Tank, 136., 98., 110., HDFrame);
    for (double X : { Tank.X - 75., Tank.X + 75. })
        for (double Y : { Tank.Y - 75., Tank.Y + 75. })
        {
            Box(X - 16., X + 16., Y - 16., Y + 16., Terrace, Terrace + 12., HDConcrete, RoofBatch, Vessel);
            Box(X - 8., X + 8., Y - 8., Y + 8., Terrace + 12., Terrace + 98., HDFrame, RoofBatch, Vessel);
        }
    for (int32 I = 0; I < 3; ++I)
    {
        const double Z = 110. + I * 65.;
        Drum(Tank, 130., Z, Z + 58., HDWood, Vessel);
        Drum(Tank, 133., Z + 58., Z + 65., HDFrame, Vessel);
    }
    Drum(Tank, 139., 305., 313., HDTrim, Vessel);
    Drum(Tank, 114., 313., 322., HDTrim, Vessel);
    Drum(Tank, 26., 322., 330., HDFrame, Vessel);

    for (int32 I = 0; I < 3; ++I)
    {
        const FVector2D Vent(1330. + 110. * I, 1320.);
        const double Height = 108. + 14. * I;
        const int32 Pipe = Drum(Vent, 32., 0., 10., HDFrame);
        Drum(Vent, 20., 10., Height, HDTrim, Pipe);
        Drum(Vent, 15., Height, Height + 10., HDFrame, Pipe);
        Drum(Vent, 31., Height + 10., Height + 18., HDTrim, Pipe);
    }
    for (int32 I = 0; I < 2; ++I)
    {
        const double X = 250. + I * 210., Y = 1054. + I * 420.;
        int32 Duct = -1;
        for (int32 K = 0; K < 4; ++K)
        {
            const double A = Y + K * 172.;
            Duct = Box(X - 32., X + 32., A, A + 166., Roof + 18., Roof + 76., HDTrim, RoofBatch, Duct);
            Box(X - 38., X + 38., A + 74., A + 92., Roof, Roof + 18., HDConcrete, RoofBatch, Duct);
            if (K < 3)
                Box(X - 35., X + 35., A + 166., A + 172., Roof + 15., Roof + 79., HDFrame, RoofBatch, Duct);
        }
    }

    for (int32 Storey = 1; Storey <= 4; ++Storey)
    {
        const double Floor = HDLevel[Storey];
        const int32 Batch = BatchOf(FString::Printf(TEXT("things%d"), Storey));
        auto RoomDoor = [&](double X, double Y)
        {
            const int32 Leaf = Box(X - 2., X + 2., Y + 1., Y + 94., Floor + 1., Floor + 211., HDWood, Batch);
            for (int32 Sign : { -1, 1 })
            {
                const double Face = X + Sign * 2.5;
                Box(Face - .5, Face + .5, Y + 14., Y + 81., Floor + 22., Floor + 81., HDTrim, Batch, Leaf);
                Box(Face - .5, Face + .5, Y + 14., Y + 81., Floor + 115., Floor + 193., HDTrim, Batch, Leaf);
                const double Stud = X + Sign * 5., Grip = X + Sign * 9.;
                Box(Stud - 3., Stud + 3., Y + 83., Y + 87., Floor + 98., Floor + 102., HDFrame, Batch, Leaf);
                Box(Grip - 1., Grip + 1., Y + 72., Y + 87., Floor + 98., Floor + 102., HDWhite, Batch, Leaf);
            }
        };
        auto Chair = [&](double X, double Y)
        {
            const int32 Seat = Box(X - 25., X + 25., Y - 24., Y + 24., Floor + 35., Floor + 41., HDWood, Batch);
            for (double LegX : { X - 21., X + 21. })
                for (double LegY : { Y - 20., Y + 20. })
                    Box(LegX - 2., LegX + 2., LegY - 2., LegY + 2., Floor, Floor + 35., HDWood, Batch, Seat);
            Box(X - 19., X + 25., Y - 24., Y + 24., Floor + 41., Floor + 47., HDCloth, Batch, Seat);
            Box(X - 25., X - 19., Y - 24., Y + 24., Floor + 41., Floor + 91., HDWood, Batch, Seat);
            Box(X - 19., X - 16., Y - 20., Y + 20., Floor + 57., Floor + 87., HDCloth, Batch, Seat);
        };
        auto Picture = [&](double X, double Y, int32 Facing, int32 Variant)
        {
            const double Frame = X + Facing * 1.5, Paper = X + Facing * 3.5, Ink = X + Facing * 4.25;
            const double Z = Floor + 150.;
            const uint8 Sky[] = { HDRoomA, HDRoomB, HDRoomC };
            const int32 Art = Box(Frame - 1.5, Frame + 1.5, Y - 56., Y + 56., Z - 40., Z + 40., HDWood, Batch);
            Box(Paper - .5, Paper + .5, Y - 51., Y + 51., Z - 35., Z + 35., Sky[Variant % 3], Batch, Art);
            for (int32 I = -2; I <= 2; ++I)
            {
                const double Mid = Y + I * 15.;
                const double Top = Z + 21. - FMath::Abs(I) * 14.;
                const uint8 Color = I == 0 ? HDWhite : FMath::Abs(I) == 1 ? HDMint : HDFrame;
                Box(Ink - .25, Ink + .25, Mid - 7.5, Mid + 7.5, Z - 22., Top, Color, Batch, Art);
            }
            Box(Ink - .25, Ink + .25, Y - 2., Y + 2., Z + 21., Z + 29., HDWhite, Batch, Art);
            Box(Ink - .25, Ink + .25, Y - 44., Y + 44., Z - 28., Z - 25., HDFrame, Batch, Art);
        };
        for (int32 J = 1; J <= 4; ++J)
        {
            const double Y = J * HDBay;
            RoomDoor(900., Y + 250.);
            RoomDoor(1500., Y + 250.);
            Chair(260., Y + 335.);
            Chair(1900., Y + 335.);
            Picture(895., Y + 125., -1, Storey + J);
            Picture(1505., Y + 125., 1, Storey + J + 1);
        }
        for (int32 I = 0; I < 4; ++I)
        {
            Chair(I * HDBay + 200., 560.);
            const double Wall = I < 3 ? (I + 1) * HDBay - 6. : I * HDBay + 6.;
            Picture(Wall, 210., I < 3 ? -1 : 1, Storey + I);
        }
    }
}
