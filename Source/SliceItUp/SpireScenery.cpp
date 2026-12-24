#include "Spire.h"
#include "SpirePaint.h"

// Things that stand and hang about in a place. They never block anything; the small ones break.

namespace
{
    constexpr float SlotWide=430;
    uint32 Mix(int32 I,int32 S) { uint32 H=uint32(I)*374761393u+uint32(S)*668265263u; H=(H^(H>>13))*1274126177u; return H^(H>>16); }
}

bool ASpireController::SceneryAt(int32 Slot,int32 Tier,float& At,int32& Piece) const
{
    // One stretch of road, one thing at most, always in the same spot for as long as the floor lasts.
    const uint32 H=Mix(Slot,Depth*7+Tier+RunSeed);
    if(H%100>=62||Slot<1) return false;
    At=Slot*SlotWide+(H>>8)%260;
    if(At>Gate-190) return false;
    const uint32 Lot=(H>>18)%10;
    Piece=Tier>0?(Lot<6?4:Lot<8?1:3):Lot<4?0:Lot<8?1:3;
    // Nothing hangs from an open sky.
    if(Piece==3&&(Tier<0||(!Tier&&bOpen))) Piece=0;
    if(ShaftAt(At,Tier,96)||(Tier>-1&&Piece==3&&ShaftAt(At,Tier-1,60))) return false;
    for(const FSpireBlock& B:Blocks) if(B.Tier==Tier&&At>B.A-60&&At<B.B+60) return false;
    if(Tier) return true;
    if(Piece!=3&&MireAt(At,60)) return false;
    if((Stall&&FMath::Abs(At-Stall)<240)||(Fountain&&FMath::Abs(At-Fountain)<150)) return false;
    for(const FSpireDoor& D:Doors) if(FMath::Abs(D.Pos.X-At)<120) return false;
    for(const FSpireVent& W:Vents) if(FMath::Abs(W.X-At)<80) return false;
    for(const FSpirePost& K:Posts) if(At>K.A-60&&At<K.B+60) return false;
    return true;
}
void ASpireController::StepScenery()
{
    // A swing, a roll or a dive goes straight through the small things.
    if(!Swing&&!Roll&&!Dash&&!bDive) return;
    const int32 Tier=TierAt(Y), Slot=FMath::FloorToInt(X/SlotWide);
    if(FMath::Abs(Y-FloorOf(Tier))>70||(FSpireArt::SceneOf(Realm())<4&&!bHills)) return;
    for(int32 I=Slot-1;I<=Slot+1;I++)
    {
        float At=0; int32 Piece=0;
        if(!SceneryAt(I,Tier,At,Piece)||Piece!=1) continue;
        const float Ahead=(At-X)*Face;
        if(Swing?(Ahead<-24||Ahead>78):FMath::Abs(At-X)>26) continue;
        const int32 Name=I*4+Tier+1;
        if(Broken.Contains(Name)) continue;
        Broken.Add(Name);
        const float Base=FloorOf(Tier);
        const FLinearColor Tone=SpireRgb(SpireRealmInfo(Realm()).Tone);
        Sfx(ESpireSound::Smash,At,.55f,1.2f); Fx.Sparks({At,Base-24},Face,12,.8f,Tone); Fx.Dust({At,Base},Face,8,1);
    }
}

void ASpireHUD::DrawScenery(FSpirePainter& P,const ASpireController& A,float Cam)
{
    if(!Art.Standing(A.Realm(),0,false)) return;
    for(int32 T=-1;T<=1;T++)
    {
        if(T&&!(A.Layers&(T<0?1:2))) continue;
        const float Base=ASpireController::FloorOf(T);
        for(int32 I=FMath::FloorToInt((Cam-300)/SlotWide)-1;I<=FMath::FloorToInt((Cam+1200)/SlotWide);I++)
        {
            float At=0; int32 Piece=0;
            if(!A.SceneryAt(I,T,At,Piece)) continue;
            if(Piece==1&&A.Broken.Contains(I*4+T+1)) Piece=2;
            const FVector2f Foot(At,Piece==3?Base-ASpireController::Floor0+18:Base+2);
            if(Piece!=3) P.Soft(Art.Glow,FVector2f(At,Base+3),FVector2f(Piece==4?170.f:90.f,16),SpireRgb(0x000000,.5f),0,false);
            // A shade darker than the fighters in front of it.
            const bool bBack=(I&1)!=0;
            P.Sprite(*Art.Standing(A.Realm(),Piece,false),Foot,FLinearColor(.74f,.74f,.8f,1),bBack);
            P.Sprite(*Art.Standing(A.Realm(),Piece,true),Foot,FLinearColor(1,1,1,.55f),bBack,FSpireArt::Texel,0,true);
        }
    }
}

void ASpireHUD::DrawLedge(FSpirePainter& P,const FSpireFrame& Top,float X,float Y,float W)
{
    // The painted ledge, cut or stretched in the middle to be exactly as wide as what one can stand on.
    constexpr float Tx=FSpireArt::Texel;
    const float Want=(W+12)/Tx, Whole=float(Top.W), Side=FMath::Min(Want,Whole)*.5f;
    float At=X-6;
    P.Tile(Top,FVector2f(At,Y),0,Side); At+=Side*Tx;
    for(float Left=Want-Side*2;Left>.5f;)
    {
        const float Now=FMath::Min(Left,Whole*.5f);
        P.Tile(Top,FVector2f(At,Y),Whole*.25f,Whole*.25f+Now); At+=Now*Tx; Left-=Now;
    }
    P.Tile(Top,FVector2f(At,Y),Whole-Side,Whole);
}

void ASpireHUD::DrawCage(FSpirePainter& P,const ASpireController& A,const FSpireLift& L,bool bFront,float Time)
{
    // Every place has a lift of its own: the frame over the upper floor, the rope, the back; and the door before the rider.
    using C=ASpireController;
    const int32 Here=A.Realm();
    const float Y=FMath::Lerp(L.OldY,L.Y,A.Between()), Mid=(L.A+L.B)*.5f;
    const FLinearColor Tone=SpireRgb(SpireRealmInfo(Here).Tone);
    int32 Row=0;
    float Alpha=FMath::Frac(Time+Mid*.01f);
    if(L.Ride)
    {
        const float T=L.Ride-1+A.Between();
        if(T<C::LiftShut) { Row=1; Alpha=T/C::LiftShut; }
        else if(T<C::LiftShut+C::LiftMove) { Row=2; Alpha=FMath::Frac(Time*5); }
        else { Row=3; Alpha=(T-C::LiftShut-C::LiftMove)/C::LiftOpen; }
    }
    if(!bFront)
    {
        if(const FSpireFrame* Head=Art.Lift(Here,2,0,L.Ride?FMath::Frac(Time*2.4f):0)) P.Sprite(*Head,FVector2f(Mid,L.Top+2));
        const float Rope=L.Top-150;
        if(Y-170>Rope) { P.Line({Mid,Rope},{Mid,Y-170},5,5,SpireRgb(0x140e18),SpireRgb(0x140e18)); P.Line({Mid,Rope},{Mid,Y-170},2.4f,2.4f,Tone*.6f,Tone*.45f); }
        if(Row==2)
        {
            // The whole way at once, as a streak of the place's own light.
            const float From=L.Goal?L.Top:L.Low, K=(L.Ride-1.f-C::LiftShut)/C::LiftMove;
            FLinearColor Thin=Tone, Thick=Tone; Thin.A=0; Thick.A=.5f*(1-K*.6f);
            P.Line({Mid,From-46},{Mid,Y-46},60,120,Thin,Thick,true);
        }
    }
    if(const FSpireFrame* F=Art.Lift(Here,bFront?1:0,Row,Alpha)) P.Sprite(*F,FVector2f(Mid,Y+2));
}
