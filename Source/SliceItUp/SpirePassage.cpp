#include "Spire.h"
#include "SpirePaint.h"

// The way from one place to the next: a gate that opens, a stairwell between, the gate on the other side;
// and the scenes shown while there is nothing to play yet.

namespace
{
    constexpr float Ground=ASpireController::Floor0;
    constexpr uint32 Pale=0xf2ead2, Mint=0x7dffe0, Gold=0xffc84a;
    constexpr float EntryX=110;
    float Smooth(float K) { K=FMath::Clamp(K,0.f,1.f); return K*K*(3-2*K); }
}

void ASpireController::ToHub()
{
    Phase=ESpirePhase::Hub; bShop=false; Screen=FrontPage; Line=Holding()?ToResume:ToPlay; Page=0; Ending=0;
    // Another place behind the menu every time, never the same twice running.
    const int32 Last=Title;
    while(Title==Last) Title=FMath::RandHelper(SpireRealm::Stops);
    bHills=Title==SpireRealm::Hills; bOpen=Title!=SpireRealm::Halls; Layers=0;
    Swamps.Reset(); Stones.Reset(); Shafts.Reset(); Blocks.Reset(); Forks.Reset(); Lifts.Reset();
    CamY=OldCamY=0; Leaving=Stair=Emerge=Loading=0;
}
int32 ASpireController::StairWay() const
{
    // Up to places with an upper storey, down to those with a cellar; now and then the gates stand back to back.
    if(Depth%4==1) return 0;
    return Layers==1?1:Layers==2?-1:Depth%2?1:-1;
}
bool ASpireController::Passing()
{
    // Every step of the way from one floor to the next, and the wait before the first.
    if(!Loading&&!Leaving&&!Stair&&!Emerge) return false;
    OldX=X; OldY=Y; OldCam=Cam; OldCamY=CamY; Safe=40; Face=1; Vx=0; Scarf.Reset();
    for(FSpireEnemy& E:Enemies) E.OldX=E.X;
    if(Loading)
    {
        // As long as the pictures take, and no longer than ten seconds if one never comes.
        ++Loading;
        Loaded=FMath::Min(Loaded,1.f);
        if((Loading>50&&Loaded>=1)||Loading>600) Loading=0;
        return true;
    }
    if(Leaving)
    {
        // A few paces to the middle of the gate, then in.
        const int32 Left=Leaving-EnterLength;
        if(Left>0) { X+=(Gate-X)/Left; Walk+=3.4f; } else X=Gate;
        if(Left==0) Sfx(ESpireSound::Dive,X,.8f,.6f);
        if(!--Leaving) { NextFloor(); Stair=StairWay()?StairLength:0; }
        return true;
    }
    if(Stair)
    {
        --Stair; Walk+=2;
        if(Stair%17==0) Sfx(ESpireSound::Land,X,.35f,1.2f);
        return true;
    }
    --Emerge;
    return Emerge>0;
}
void ASpireController::HurryAlong()
{
    // Any fighting key cuts the walk short.
    if(!KeyPressed(EKeys::SpaceBar)&&!KeyPressed(EKeys::J)&&!KeyPressed(EKeys::Enter)&&!KeyPressed(EKeys::LeftMouseButton)&&!KeyPressed(EKeys::LeftShift)) return;
    if(Stair>16&&Stair<StairLength-16) Stair=16;
    else if(!Stair&&!Leaving&&!Loading&&Emerge<EmergeLength-20) Emerge=0;
}

const TCHAR* ASpireHUD::Tip(int32 Seed) const
{
    const TCHAR* Tips[]={
        TEXT("SOME PAIRS OF BLESSINGS UNLOCK A STRONGER ONE. THE CARD TELLS YOU"),TEXT("CRACKED WALLS HIDE ROOMS. HIT THEM"),
        TEXT("A PARRY AT THE LAST MOMENT COSTS NOTHING AND STUNS"),TEXT("THE MERCHANT TAKES ONLY GOLD FROM THIS RUN"),
        TEXT("THROW A BOMB AT A CROWD, NOT AT ONE FOE"),TEXT("SHIELDED FOES ARE OPEN FROM BEHIND"),
        TEXT("STAND STILL ON A LIFT AND IT MOVES"),TEXT("IF YOU FALL, YOU CAN TRY THE SAME FLOOR AGAIN"),
        TEXT("ROLL AS YOU LAND TO SKIP LIKE A STONE"),TEXT("BEAT THE SUMMONER FIRST. THE REST STOP COMING")};
    return Tips[FMath::Abs(Seed)%10];
}
void ASpireHUD::DrawPortal(FSpirePainter& P,FVector2f At,int32 Realm,float Open,float Time,float Scale)
{
    // Open runs from 0, shut and stirring, to 1.
    const FSpireRealmInfo& There=SpireRealmInfo(Realm);
    P.Soft(Art.Glow,At+FVector2f(0,-70),FVector2f(300,280)*(1+.25f*Open),SpireRgb(There.Tone,.12f+.4f*Open));
    if(const FSpireFrame* F=Art.Portal(Realm,Open>0?-1.f:FMath::Frac(Time*10/12),Open)) P.Sprite(*F,At,FLinearColor(1,1,1,1),false,Scale);
    else
    {
        P.Rect(At.X-49,At.Y-100,98,100,SpireRgb(0x04060e));
        P.Fade(At.X-49,At.Y-130,98,132,SpireRgb(There.Tone,.15f),SpireRgb(There.Tone,.2f+.5f*Open));
        P.Sprite(Art.Gate,At);
    }
    if(Open<=0) return;
    // Light spills out over the floor, and motes drift with it.
    P.Soft(Art.Glow,At+FVector2f(0,2),FVector2f(260,34),SpireRgb(There.Tone,.5f*Open));
    for(int32 I=0;I<(9);I++)
    {
        const float K=FMath::Frac(Time*.4f+I*.37f), Side=FMath::Sin(I*2.4f);
        P.Soft(Art.Glow,At+FVector2f(Side*(24+K*62),-22-(I%4)*17-K*36),FVector2f(9,9),SpireRgb(I%2?There.Edge:There.Tone,(1-K)*Open));
    }
}
void ASpireHUD::DrawStairwell(FSpirePainter& P,const ASpireController& A,float Time)
{
    // A narrow stair between two places. The hero stays near the middle and the steps go by.
    const FSpireRealmInfo& There=SpireRealmInfo(A.Realm());
    const int32 Way=A.StairWay()<0?-1:1;
    const float Done=1-(A.Stair-A.Between())/A.StairLength, S=2.25f;
    P.Screen();
    P.Rect(-130,0,1220,540,SpireRgb(0x05070d));
    P.Fade(-130,0,1220,540,SpireRgb(There.Tone,Way>0?.2f:.03f),SpireRgb(There.Tone,Way>0?.03f:.2f));
    const float Loops=4.6f*Done, Gone=Loops*24*S, Up=Loops*16*S*Way;
    // The hero gains a little on the camera, so the climb is felt.
    const FVector2f Feet(400+110*Done,352-Way*74*Done);
    // Arches in the back wall, slower than the steps.
    for(int32 I=0;I<8;I++)
    {
        const float X=I*190.f-Gone*.55f-90, Y=Feet.Y-Way*(X-Feet.X)*.6667f-150;
        P.Fade(X-34,Y-96,68,190,SpireRgb(There.Tone,.22f),SpireRgb(There.Tone,.02f)); P.Soft(Art.Disc,FVector2f(X,Y-96),FVector2f(78,78),SpireRgb(There.Tone,.13f));
        P.Soft(Art.Glow,FVector2f(X+95,Y-20),FVector2f(120,120),SpireRgb(0xffb45a,.6f+.08f*FMath::Sin(Time*7+I))); P.Rect(X+90,Y-12,10,4,SpireRgb(0x3a2c24)); P.Rect(X+92,Y-26,6,14,SpireRgb(0xffe2a0));
    }
    // Steps, each drawn down to the bottom of the picture. The last ones reach a landing with the gate on it.
    const float Tread=12*S, Rise=8*S;
    const int32 Last=FMath::CeilToInt(4.6f*2)+5;
    const float Foot0=Feet.X-Gone;
    float Land=0;
    for(int32 I=-24;I<=Last+22;I++)
    {
        const float X=Foot0+I*Tread, Y=Feet.Y+Up-Way*FMath::Min(I,Last)*Rise-(Way>0?0:0);
        if(I==Last) Land=Y;
        if(X<-170||X>1130) continue;
        P.Fade(X,Y,Tread+.5f,FMath::Max(4.f,560-Y),SpireRgb(0x2a3040),SpireRgb(0x0a0d15));
        P.Fade(X,Y,Tread+.5f,60,SpireRgb(There.Tone,.2f),SpireRgb(There.Tone,0));
        P.Rect(X,Y,Tread+.5f,3,SpireRgb(There.Edge,.95f)); P.Fade(X,Y+3,Tread+.5f,16,SpireRgb(There.Edge,.35f),SpireRgb(There.Edge,0)); if(I<=Last) P.Rect(Way>0?X:X+Tread-2,Y,2,Rise,SpireRgb(0x05070d,.7f));
    }
    DrawPortal(P,FVector2f(Foot0+(Last+4.5f)*Tread,Land+3),A.Realm(),FMath::Clamp((Done-.25f)*2.4f,0.f,1.f),Time,1.9f);
    const FSpireFrame& F=Art.Hero(A.Hero(),A.WornSkin(A.Hero()),Way>0?ESpireClip::StairsUp:ESpireClip::StairsDown,FMath::Frac(Loops));
    P.Soft(Art.Glow,Feet+FVector2f(0,-40),FVector2f(260,260),SpireRgb(There.Edge,.2f));
    P.Sprite(F,Feet+FVector2f(0,2),FLinearColor(1,1,1,1),false,S);
    const float Seen=FMath::Min(1.f,FMath::Min(Done,1-Done)*7);
    P.Text(Tip(A.Depth*7+A.Won),480,Way>0?496:34,SpireRgb(Pale,.85f*Seen),1.7f,.5f);
}
void ASpireHUD::DrawLoading(FSpirePainter& P,const ASpireController& A,float Time)
{
    // The first place goes by at a run while its pictures arrive.
    const FSpireRealmInfo& There=SpireRealmInfo(A.Realm());
    const FSpireHeroInfo& Me=SpireHeroInfo(A.Hero());
    const float In=FMath::Min(1.f,A.Loading/12.f), Bar=FMath::Min(A.Loaded,A.Loading/50.f);
    P.Screen();
    P.Fade(-130,0,1220,170,SpireRgb(0x05080f,.85f),SpireRgb(0x05080f,0)); P.Fade(-130,430,1220,110,SpireRgb(0x05080f,.2f),SpireRgb(0x05080f,.95f));
    P.Soft(Art.Glow,FVector2f(400,Ground-50),FVector2f(330,330),SpireRgb(Me.Tone,.25f));
    P.Soft(Art.Glow,FVector2f(400,Ground+3),FVector2f(120,20),SpireRgb(0,.6f),0,false);
    for(int32 I=0;I<6;I++) { const float K=FMath::Frac(Time*1.9f+I*.17f); P.Soft(Art.Puff,FVector2f(385-K*110,Ground-4-K*16-I%3*4),FVector2f(20,20)*(1+K*1.6f),SpireRgb(0xc8d0d8,.28f*(1-K)),0,false); }
    P.Sprite(Art.Hero(A.Hero(),A.WornSkin(A.Hero()),ESpireClip::Run,FMath::Frac(Time*1.9f)),FVector2f(400,Ground+2),FLinearColor(1,1,1,1),false,2.1f);
    P.Text(There.Name,480,58,SpireRgb(Gold,In),4.4f,.5f);
    P.Text(There.Rule,480,106,SpireRgb(Mint,In),1.8f,.5f);
    P.Rect(238,499,484,12,SpireRgb(0x2a3a48)); P.Rect(240,501,480,8,SpireRgb(0x0a121c)); P.Fade(240,501,480*Bar,8,SpireRgb(Mint),SpireRgb(0x2f9f98));
    P.Soft(Art.Glow,FVector2f(240+480*Bar,505),FVector2f(50,30),SpireRgb(Mint,.7f));
    P.Text(Tip(A.Profile->Runs),480,474,SpireRgb(Pale,In),1.7f,.5f);
}
void ASpireHUD::DrawPassage(FSpirePainter& P,const ASpireController& A,float Time)
{
    // Whatever covers the picture on the way through, always by fading, never by cutting.
    if(A.Phase!=ESpirePhase::Run) return;
    if(A.Stair) DrawStairwell(P,A,Time);
    const float T=A.Between();
    float Dark=0;
    if(A.Loading) Dark=FMath::Clamp(1-A.Loading/14.f,0.f,1.f);
    else if(A.Leaving) Dark=Smooth((17-(A.Leaving-T))/15.f);
    else if(A.Stair) Dark=FMath::Max(Smooth((A.Stair-T-(A.StairLength-16))/16.f),Smooth((15-(A.Stair-T))/14.f));
    else if(A.Emerge) Dark=Smooth((A.Emerge-T-(A.EmergeLength-20))/18.f);
    if(Dark>0) { P.Screen(); P.Rect(-130,0,1220,540,SpireRgb(0x05070d,Dark)); }
}
void ASpireHUD::DrawGates(FSpirePainter& P,const ASpireController& A,float Time)
{
    const float Scale=FSpireArt::Texel;
    // The gate the hero came through closes behind them; the one ahead looks like where it leads.
    const float Shut=A.Emerge?1.f:1-FMath::Clamp((A.Entered-24)/60.f,0.f,1.f);
    DrawPortal(P,FVector2f(EntryX,Ground+3),A.Realm(),Shut,Time,Scale);
    const FVector2f G(A.Gate,Ground+3);
    DrawPortal(P,G,A.RealmAt(A.Depth+A.Start),FMath::Clamp(A.Opened/64.f,0.f,1.f),Time,Scale);
    if(A.Locked()) P.Soft(Art.Glow,G+FVector2f(0,-60),FVector2f(260,260),SpireRgb(0xff3a4a,.22f+.06f*FMath::Sin(Time*3)));
}
