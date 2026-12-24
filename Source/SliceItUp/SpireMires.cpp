#include "Spire.h"
#include "SpirePaint.h"

// Stretches of floor that hurt: found on some of the middle floors, never the same size twice. Every one can be crossed
// by every hero, the small ones in a single jump and the wide ones over stones.

namespace
{
    constexpr int32 SurgeLength=170, SurgeOn=105;
    // The three painted stones, in the game's own units.
    constexpr float StoneWide[]={72,108,156};
    struct FMireInfo { const TCHAR* Name; int32 Damage; uint32 Deep, Tone, Edge; };
    const FMireInfo& About(int32 Kind)
    {
        static const FMireInfo Info[]={
            {TEXT("LAVA"),11,0x5a1008,0xff5a1c,0xffe08a}, {TEXT("ACID"),9,0x123a10,0x8cf03c,0xe8ffb0}, {TEXT("RED TIDE"),8,0x3a0614,0xc8203c,0xff9aa0},
            {TEXT("BOILING TAR"),6,0x080608,0x3a2c30,0xb08a78}, {TEXT("FREEZING BRINE"),7,0x0c2a4a,0x58b8e8,0xe8faff}, {TEXT("LIVE WATER"),9,0x0a1c48,0x3c6cf0,0xf4f6a0}};
        return Info[FMath::Clamp(Kind,0,5)];
    }
}
bool ASpireController::Mires() const
{
    // The first two floors stay dry, and so does the last stretch of the road.
    const int32 Along=(Depth-1)%SpireRealm::Stops;
    return Along>=2&&Along<=SpireRealm::Stops-2;
}
const FSpireMire* ASpireController::MireAt(float At,float Margin) const
{
    for(const FSpireMire& M:Swamps) if(At>M.A-Margin&&At<M.B+Margin) return &M;
    return nullptr;
}
bool ASpireController::MireFits(float A,float B,bool bWide) const
{
    if(A<700||B>Gate-1500) return false;
    auto Near=[&](float At,float Room){ return At>A-Room&&At<B+Room; };
    auto Over=[&](float L,float R,float Room){ return L<B+Room&&R>A-Room; };
    for(const FSpireMire& M:Swamps) if(Over(M.A,M.B,190)) return false;
    for(const FSpireFight& F:Fights) if(Over(F.A,F.B,70)) return false;
    for(const FSpireShaft& S:Shafts) if((S.Tier==0||S.Tier==-1)&&Over(S.A,S.B,110)) return false;
    for(const FSpireBlock& K:Blocks) if(K.Tier==0&&Over(K.A,K.B,120)) return false;
    for(const FSpirePost& P:Posts) if(Over(P.A,P.B,130)) return false;
    for(const FSpireVent& Hole:Vents) if(Near(Hole.X,110)) return false;
    for(const FSpireDoor& D:Doors) if(FMath::Abs(D.Pos.Y-Floor0)<4&&Near(D.Pos.X,110)) return false;
    for(const FSpireChest& C:Chests) if(FMath::Abs(C.Pos.Y-Floor0)<4&&Near(C.Pos.X,70)) return false;
    if((Fountain&&Near(Fountain,130))||(Stall&&Near(Stall,230))) return false;
    // Low furniture may stand in a wide one as one more foothold, but only with all its feet in it.
    for(const FVector& L:Platforms) if(L.Z<700&&L.Y<Floor0-1&&L.Y>Floor0-(bWide?132:70)&&Over(L.X,L.X+L.Z,bWide?16.f:0.f))
        if(!bWide||L.Y<Floor0-84||L.X<A+34||L.X+L.Z>B-34) return false;
    return true;
}
void ASpireController::BuildMires()
{
    Swamps.Reset(); Stones.Reset();
    if(!Mires()||FMath::FRand()>.68f) return;
    // Two liquids suit each place; a floor gets one of them.
    static const int32 Suits[SpireRealm::Count][2]={{0,3},{4,1},{2,1},{3,5},{4,5},{1,2},{2,5},
        {2,4},{0,3},{5,4},{3,1},{1,0},{3,5},{5,4},{4,3},{1,2},{0,5}};
    const int32 Kind=Suits[Realm()][FMath::RandHelper(2)];
    const float Small[]={46,86,170,300}, Large[]={78,150,270,450};
    const int32 Want=3+FMath::RandHelper(4);
    // The widest look for room first.
    int32 Last=-1, Lead=FMath::FRand()<.6f?3:2;
    for(int32 Try=0;Try<160&&Swamps.Num()<Want;Try++)
    {
        // Tiny, small, medium, big; not the same twice in a row.
        int32 Size=!Swamps.Num()&&Try<70?Lead:FMath::RandHelper(4); if(Size==Last&&Swamps.Num()) Size=(Size+1+FMath::RandHelper(3))%4;
        const float Wide=FMath::FRandRange(Small[Size],Large[Size]), A=FMath::FRandRange(700.f,Gate-1500-Wide), B=A+Wide;
        if(!MireFits(A,B,Size>1)) continue;
        bool bKept=false; for(const float S:Stretches) bKept|=B>S-20&&A<S+StretchLong+20;
        if(bKept) continue;
        Last=Size;
        FSpireMire M; M.A=A; M.B=B; M.Kind=Kind; M.Phase=FMath::RandHelper(SurgeLength); Swamps.Add(M);
        if(Size<2) continue;
        // Whatever already stands in it is a foothold; stones fill the stretches between, so no gap is wider than the
        // shortest single jump.
        TArray<FVector2f> Steps;
        for(const FVector& L:Platforms) if(L.Z<700&&L.Y<Floor0-1&&L.Y>Floor0-86&&L.X>=A&&L.X+L.Z<=B)
        {
            Steps.Add(FVector2f(float(L.X),float(L.X+L.Z)));
            for(int32 At=Steps.Num()-1;At>0&&Steps[At].X<Steps[At-1].X;At--) { const FVector2f Other=Steps[At]; Steps[At]=Steps[At-1]; Steps[At-1]=Other; }
        }
        Steps.Add(FVector2f(B,B));
        float From=A, Up=0;
        for(const FVector2f& To:Steps)
        {
            while(To.X-From>StoneGap)
            {
                float Hop=FMath::FRandRange(62.f,StoneGap-14), Broad=StoneWide[FMath::RandHelper(B-A>300?3:2)];
                float Next=10+FMath::RandHelper(3)*19.f; if(FMath::Abs(Next-Up)<8) Next=Next>40?10.f:Next+19;
                if(From+Hop+Broad>To.X-24) { Broad=StoneWide[0]; Hop=FMath::Max(8.f,(To.X-From-Broad)*.5f); }
                Platforms.Emplace(From+Hop,Floor0-Next,Broad); Stones.Add({From+Hop,From+Hop+Broad,Floor0-Next});
                From+=Hop+Broad; Up=Next;
            }
            From=FMath::Max(From,To.Y);
        }
    }
}
void ASpireController::ClearMires()
{
    // Nobody and nothing starts out standing in it.
    auto Shore=[this](float At,float Room){ const FSpireMire* M=MireAt(At,Room); return M?(At<(M->A+M->B)*.5f?M->A-Room-6:M->B+Room+6):At; };
    for(FSpireEnemy& E:Enemies) if(FMath::Abs(E.Y-Floor0)<4&&E.X<Gate) { E.X=E.OldX=Shore(E.X,26); if(E.Right-E.Left<=300) { E.Left=FMath::Min(E.Left,E.X); E.Right=FMath::Max(E.Right,E.X); } }
    for(FSpireProp& P:Props) if(FMath::Abs(P.Pos.Y-Floor0)<4) P.Pos.X=Shore(P.Pos.X,20);
}
void ASpireController::StepMires()
{
    if(!Swamps.Num()) return;
    if(Mired) --Mired;
    for(FSpireMire& M:Swamps)
    {
        ++M.Phase;
        const bool bLive=M.Kind!=SpireMire::Live||M.Phase%SurgeLength<SurgeOn;
        // Somebody knocked against the edge gets their feet wet.
        for(FSpireEnemy& E:Enemies)
        {
            if(E.Scald) { --E.Scald; continue; }
            if(!bLive||E.HP<=0||E.Kind==3||FMath::Abs(E.Y-Floor0)>4||FMath::Abs(E.Push)<2.2f) continue;
            const bool bEdge=(E.Push>0&&E.X>M.A-30&&E.X<M.A)||(E.Push<0&&E.X<M.B+30&&E.X>M.B);
            if(!bEdge) continue;
            E.Scald=70; const bool bWas=bEcho; bEcho=true; Hit(E,16+2*Depth,true,.6f); bEcho=bWas;
            if(E.HP>0) E.Stun=FMath::Max(E.Stun,24);
            Splash({E.Push>0?M.A+10:M.B-10,Floor0+4},M.Kind,10); Sfx(ESpireSound::Freeze,E.X,.6f,.7f);
        }
        if(X<M.A+7||X>M.B-7||!bGround||FMath::Abs(Y-Floor0)>3||OnChain) continue;
        if(!bLive) { if(Ticks%9==0&&FMath::Abs(Vx)>1) Splash({X,Floor0+3},M.Kind,2); continue; }
        if(Safe||Dash) { if(M.Kind==SpireMire::Tar) Vx*=.7f; continue; }
        // No guard stops it and no clever dodge feeds on it.
        const int32 Held=Guard; Guard=0;
        Splash({X,Floor0+2},M.Kind,20); Sfx(M.Kind==SpireMire::Brine?ESpireSound::Freeze:M.Kind==SpireMire::Live?ESpireSound::Zap:ESpireSound::Block,X,1,.6f);
        if(!Mired) Label(X,Y-94,About(M.Kind).Name,About(M.Kind).Tone,1.9f);
        const int32 Way=FMath::Abs(Vx)>.6f?(Vx>0?1:-1):0;
        Hurt(PerkPool(About(M.Kind).Damage),nullptr);
        Guard=Held; Mired=240;
        // It throws you out the way you were going, so one mistake is one hit.
        Push=Way*3.f; V=M.Kind==SpireMire::Tar?-7.6f:-9.4f; bGround=false; Grace=0; Jumps=1; Roll=0; Y-=2;
        if(M.Kind==SpireMire::Brine) Energy=FMath::Max(0.f,Energy-30);
        if(M.Kind==SpireMire::Tide) Push+=X<(M.A+M.B)*.5f?2.f:-2.f;
        break;
    }
    // Whatever rolls in drifts back to the bank.
    auto Drift=[this](FVector2f& At){ if(FMath::Abs(At.Y-Floor0)>4) return; if(const FSpireMire* M=MireAt(At.X,12)) At.X+=At.X<(M->A+M->B)*.5f?-2.4f:2.4f; };
    for(FSpireFind& F:Finds) if(F.bRest) Drift(F.Pos);
    for(FSpireProp& P:Props) if(!P.State) Drift(P.Pos);
}
void ASpireController::Splash(FVector2f At,int32 Kind,int32 Many)
{
    const FMireInfo& I=About(Kind);
    Fx.Sparks(At,0,Many,Many>8?1.2f:.5f,SpireRgb(I.Tone)); if(Many>8) { Fx.Sparks(At,0,Many/2,.8f,SpireRgb(I.Edge)); Fx.Ring(At,8,90,12,SpireRgb(I.Tone,.8f)); SplashAt=At; SplashTick=Ticks; SplashKind=Kind; }
}

void ASpireHUD::DrawMires(FSpirePainter& P,const ASpireController& A,float Cam,float Time)
{
    constexpr float Top=ASpireController::Floor0;
    for(const FSpireMire& M:A.Swamps)
    {
        if(M.B<Cam-160||M.A>Cam+1120) continue;
        const FMireInfo& I=About(M.Kind);
        const bool bHot=M.Kind==SpireMire::Lava, bThick=M.Kind==SpireMire::Tar;
        const int32 T=M.Phase%SurgeLength;
        const bool bLive=M.Kind==SpireMire::Live&&T<SurgeOn, bSoon=M.Kind==SpireMire::Live&&T>SurgeLength-34;
        // The basin, then the liquid, then the skin that moves.
        P.Rect(M.A-5,Top-2,M.B-M.A+10,96,SpireRgb(0x07060a));
        P.Fade(M.A,Top+4,M.B-M.A,86,SpireRgb(I.Tone,bThick?1.f:.92f),SpireRgb(I.Deep));
        if(!bThick) P.Soft(Art.Glow,FVector2f((M.A+M.B)*.5f,Top-6),FVector2f(M.B-M.A+110,bHot?150.f:90.f),SpireRgb(I.Tone,(bHot?.5f:.3f)+(bLive?.25f:0.f)));
        // Painted tiles, four pieces to a loop, the last one cut to fit.
        const float Px=FSpireArt::Texel;
        const int32 Step=FMath::FloorToInt(Time*8)%8;
        auto Lay=[&](int32 Piece,float AtY,bool bAdd,float Strength)
        {
            int32 K=0;
            for(float Q=M.A;Q<M.B-.5f;Q+=32*Px,K++)
            {
                if(Q>Cam+1000||Q<Cam-90) continue;
                const FSpireFrame* Base=Art.Pool(M.Kind,Piece+K%4*8+Step);
                if(!Base||Base->W<2) return;
                FSpireFrame F=*Base; F.W=FMath::Min(F.W,FMath::CeilToInt((M.B-Q)/Px));
                P.Sprite(F,FVector2f(Q,AtY),FLinearColor(1,1,1,Strength),false,Px,0,bAdd);
            }
        };
        const float Lit=M.Kind==SpireMire::Live?(bLive?1.f:.25f):.8f+.2f*FMath::Sin(Time*2.1f);
        for(int32 Row=0;Row<2;Row++) { Lay(32,Top+10*Px+Row*32*Px,false,1); Lay(96,Top+10*Px+Row*32*Px,true,Lit); }
        Lay(0,Top-6*Px,false,1); Lay(64,Top-6*Px,true,Lit);
        P.Fade(M.A,Top+30,M.B-M.A,70,SpireRgb(0x05060c,0),SpireRgb(0x05060c,.6f));
        const int32 Many=FMath::Clamp(int32((M.B-M.A)/34),1,12);
        for(int32 K=0;K<Many;K++)
        {
            const float Q=FMath::Frac(Time*(bThick?.32f:.55f)+K*.377f), At=M.A+10+(M.B-M.A-20)*FMath::Frac(K*.618f+float(FMath::FloorToInt(Time*(bThick?.32f:.55f)+K*.377f))*.271f);
            if(M.Kind==SpireMire::Brine) { P.Soft(Art.Puff,FVector2f(At,Top-14-22*Q),FVector2f(50,26),SpireRgb(I.Edge,.18f*(1-Q)),Q); continue; }
            if(bHot) P.Rect(At+8*FMath::Sin(Time*2+K),Top-8-90*Q,2.6f,2.6f,SpireRgb(0xffc060,.9f*(1-Q)));
        }
        if(bLive||(bSoon&&T%6<3)) for(int32 K=0;K<(bLive?3:1);K++)
        {
            // Current: it warns with a flicker, then crawls over the water.
            FVector2f Last(M.A+4,Top);
            const int32 Steps=FMath::Clamp(int32((M.B-M.A)/26),2,18);
            for(int32 S=1;S<=Steps;S++) { const FVector2f Next(M.A+(M.B-M.A-4)*S/Steps,Top-3-(S<Steps?(4+K*4)*FMath::Abs(FMath::Sin(S*2.1f+float(FMath::FloorToInt(Time*22))*1.7f+K)):0)); P.Line(Last,Next,2.4f,2.4f,SpireRgb(K?0xffffff:0xf4f070,.9f),SpireRgb(0xf4f070,.8f)); Last=Next; }
        }
        for(int32 Side=0;Side<2;Side++)
            if(const FSpireFrame* F=Art.Pool(M.Kind,128+Side)) P.Sprite(*F,FVector2f(Side?M.B-8*Px:M.A+8*Px-24*Px,Top-12*Px));
    }
    const int32 Since=(A.Ticks-A.SplashTick)*18/60;
    if(Since>=0&&Since<10) if(const FSpireFrame* F=Art.Pool(A.SplashKind,130+Since)) P.Sprite(*F,A.SplashAt);
}

void ASpireHUD::DrawStones(FSpirePainter& P,const ASpireController& A,float Cam,float Time)
{
    // Behind the hero, while the liquid itself washes over everyone's feet.
    constexpr float Top=ASpireController::Floor0;
    for(const FSpirePost& S:A.Stones)
    {
        if(S.B<Cam-60||S.A>Cam+1020) continue;
        const FSpireMire* M=A.MireAt(S.A,0);
        const uint32 Tone=About(M?M->Kind:0).Tone;
        const int32 Kind=M?M->Kind:0, Size=S.B-S.A<90?0:S.B-S.A<130?1:2;
        // A taller one stands on a column; the lowest floats.
        const float Px=FSpireArt::Texel, Foot=S.Top+13*Px;
        if(Foot<Top+2)
        {
            P.Rect(S.A+9,Foot-6,S.B-S.A-18,Top+6-Foot+8,SpireRgb(0x0d1018)); P.Fade(S.A+12,Foot-6,S.B-S.A-24,Top-Foot+12,SpireRgb(0x3c4456),SpireRgb(0x1a1e2a));
            P.Fade(S.A+12,Top-12,S.B-S.A-24,18,SpireRgb(Tone,0),SpireRgb(Tone,.6f));
        }
        if(const FSpireFrame* F=Art.Pool(Kind,140+Size*6+FMath::FloorToInt(Time*6+S.A)%6)) P.Sprite(*F,FVector2f(S.A,S.Top-4*Px));
        else P.Rect(S.A,S.Top,S.B-S.A,14,SpireRgb(0x59627a));
    }
}
