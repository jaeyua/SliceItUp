#include "Spire.h"
#include "SpirePaint.h"

// How the road's rooms, their owners and everything lying about in them look.

namespace
{
    constexpr uint32 Ink=0x070d18, Pale=0xf2ead2, Gold=0xf4b73c, Mint=0x7dffe0, Dull=0x9fb4b4, Warm=0xff8a7a;
    constexpr float Ground0=ASpireController::Floor0, Tx2=FSpireArt::Texel;
    // Dressed stone takes a little of the colour of the place it stands in.
    FLinearColor StoneOf(int32 Realm)
    {
        const uint32 Tones[]={0xd8c8c0,0xe8d0c0,0xc8e0d0,0xd8c0e0,0xc8e0ff,0xf0dcb0,0xe0d0ff,0xe8ccd0,0xe8c0a8,0xc0e0d8,0xd8b8c8,0xf0d8a0,0xd8d0c8,0xd0b8e8,0xd0d8f0,0xd8dcc0,0xd8c0d0};
        return SpireRgb(Tones[FMath::Clamp(Realm,0,16)]);
    }
}

void ASpireHUD::DrawItem(FSpirePainter& P,int32 Item,FVector2f At,float Size,float Alpha)
{
    using namespace SpireItem;
    if(Item>=More)
    {
        if(const FSpireFrame* B=Art.Bomb(FSpireArt::BombSign,Item-More,0)) { P.Sprite(*B,At,FLinearColor(1,1,1,Alpha),false,Size/48.f); return; }
    }
    // Loot shares its pictures with the merchant's goods; the odd things and the brews have their own.
    static const int32 Goods[]={-1,6,0,1,5,2,4,3}, Odd[]={0,1,4,5,6,7,9,10,12,13,14,15};
    const FSpireFrame* F=Item==Coins?Art.Room(FSpireArt::RoomFind,18):Item<Curio0?Art.Ui(FSpireArt::UiItem,Goods[Item]):Item<Buff0?Art.Room(FSpireArt::RoomFind,Odd[Item-Curio0]):Item<More?Art.Room(FSpireArt::RoomBrew,Item-Buff0):nullptr;
    if(F) P.Sprite(*F,At,FLinearColor(1,1,1,Alpha),false,Size/48.f);
    else { P.Soft(Art.Disc,At,FVector2f(Size,Size)*.7f,SpireRgb(SpireItemInfo(Item).Tone,Alpha),0,false); P.Soft(Art.Glow,At-FVector2f(Size,Size)*.12f,FVector2f(Size,Size)*.4f,SpireRgb(0xffffff,.7f*Alpha)); }
}
void ASpireHUD::DrawWare(FSpirePainter& P,int32 Kind,FVector2f At,float Size,float Alpha)
{
    using namespace SpireItem;
    static const int32 As[]={Coins,Potion,BigPotion,Whetstone,Tonic,Die,Key};
    DrawItem(P,As[FMath::Clamp(Kind,0,6)],At,Size,Alpha);
}

void ASpireHUD::DrawRooms(FSpirePainter& P,const ASpireController& A,float Cam,float Time)
{
    const FLinearColor Stone=StoneOf(A.Realm());
    auto Seen=[Cam](float X,float Wide){ return X>Cam-Wide&&X<Cam+960+Wide; };
    auto Piece=[&](int32 Index,FVector2f At,FLinearColor Tint)
    {
        if(const FSpireFrame* F=Art.Room(FSpireArt::RoomPiece,Index)) { P.Sprite(*F,At,Tint); const FSpireFrame* L=Art.Room(FSpireArt::RoomLight,Index); if(L&&L->W>4) P.Sprite(*L,At,FLinearColor(1,1,1,.85f+.15f*FMath::Sin(Time*4)),false,Tx2,0,true); }
        else P.Rect(At.X-30,At.Y-90,60,90,SpireRgb(0x3a4450));
    };
    const int32 Near=A.Phase==ESpirePhase::Run?A.Usable():0;
    const TCHAR* Key=A.bTouch&&!A.bPad?TEXT("USE"):A.bPad?TEXT("L1"):TEXT("F");
    auto Prompt=[&](FVector2f At,const FString& Text,uint32 Tone,bool bOn)
    {
        const FString Whole=bOn?FString::Printf(TEXT("%s   %s"),Key,*Text):Text;
        const float W=P.TextWidth(Whole,1.6f)+22;
        P.Rect(At.X-W*.5f-1.5f,At.Y-13.5f,W+3,27,SpireRgb(Tone,bOn?.9f:.35f)); P.Rect(At.X-W*.5f,At.Y-12,W,24,SpireRgb(Ink,.92f));
        P.Text(Whole,At.X,At.Y-7,SpireRgb(bOn?0xffffff:Dull),1.6f,.5f);
    };
    if(!Near&&A.Phase==ESpirePhase::Run) if(const int32 Cage=A.LiftHere();Cage>=0)
    {
        const FSpireLift& L=A.Lifts[Cage];
        const bool bAbove=FMath::Abs(A.Y-L.Top)<2;
        Prompt({(L.A+L.B)*.5f,A.Y-196+FMath::Sin(Time*3)*2},bAbove?TEXT("GO DOWN"):TEXT("GO UP"),SpireRealmInfo(A.Realm()).Tone,true);
    }
    if(A.Stall&&Seen(A.Stall,200))
    {
        P.Soft(Art.Glow,{A.Stall-20,Ground0-80},{420,300},SpireRgb(0xffb050,.26f)); P.Soft(Art.Glow,{A.Stall,Ground0+3},{300,24},SpireRgb(0x000000,.6f),0,false);
        const int32 Row=A.Sold?2:A.Greet?1:0;
        const FSpireFrame* F=Art.Trader(Row,A.Sold?1-A.Sold/50.f:A.Greet?1-A.Greet/80.f:FMath::Frac(Time*.62f));
        if(F) P.Sprite(*F,{A.Stall,Ground0+3});
        Prompt({A.Stall-30,Ground0-236+FMath::Sin(Time*2)*2},TEXT("MERCHANT"),Gold,Near==1);
    }
    if(A.Fountain&&Seen(A.Fountain,100))
    {
        Piece(A.bDrunk?FSpireArt::FountainUsed:FSpireArt::FountainFull,{A.Fountain,Ground0+3},Stone);
        if(!A.bDrunk) { P.Soft(Art.Glow,{A.Fountain,Ground0-60},{240,220},SpireRgb(0xff9ac0,.3f)); Prompt({A.Fountain,Ground0-142},TEXT("DRINK, HEAL 40%"),0xff9ac0,Near==2); }
    }
    for(int32 I=0;I<A.Doors.Num();I++)
    {
        const FSpireDoor& D=A.Doors[I];
        if(!Seen(D.Pos.X,100)) continue;
        const bool bOpen=D.Kind==3||(D.Kind==1?D.bUsed:!D.bUsed);
        const int32 Index=D.Kind==1?(bOpen?FSpireArt::TreasureOpen:FSpireArt::TreasureShut):D.Kind==2?(D.Cracks?FSpireArt::WallWhole:FSpireArt::WallBroken):D.Kind==3?FSpireArt::WallBroken:bOpen?FSpireArt::ChallengeOpen:FSpireArt::ChallengeShut;
        const FVector2f At=D.Pos+FVector2f(D.Cracks&&D.Cracks<3&&A.Shake>1?FMath::Sin(Time*60)*2:0.f,3);
        // A cracked wall keeps quiet about itself, apart from a thread of dust.
        if(D.Kind==2&&D.Cracks) { Piece(Index,At,FLinearColor(Stone.R*.82f,Stone.G*.82f,Stone.B*.86f,1)); P.Soft(Art.Glow,At+FVector2f(6,-60+30*FMath::Frac(Time*.4f)),{10,10},SpireRgb(0xffffff,.35f*(1-FMath::Frac(Time*.4f)))); continue; }
        Piece(Index,At,Stone);
        if(D.Kind==0&&D.bUsed) continue;
        const FString Name=D.Kind==0?FString(TEXT("CHALLENGE, RARE PRIZE")):D.Kind==1?(D.bUsed?FString(TEXT("TREASURE")):A.PerkKeyLeft()?FString(TEXT("OPEN WITH THE SPARE KEY")):A.Keys?FString(TEXT("UNLOCK WITH A KEY")):FString(TEXT("NEEDS A KEY"))):D.Kind==2?FString(TEXT("GO IN")):FString(TEXT("LEAVE"));
        Prompt(D.Pos+FVector2f(0,-138),Name,D.Kind==0?0xff7a4a:Gold,Near==3+I);
    }
    for(const FSpireVent& W:A.Vents)
    {
        if(!Seen(W.X,60)) continue;
        const int32 T=A.VentAt(W);
        const uint32 Tone=SpireRealmInfo(A.Realm()).Tone;
        const float Warn=T>A.VentWarn&&T<A.VentBlow?float(T-A.VentWarn)/(A.VentBlow-A.VentWarn):0.f;
        P.Rect(W.X-27,Ground0-5,54,9,SpireRgb(0x140e18)); P.Fade(W.X-25,Ground0-4,50,6,SpireRgb(0x8a8494),SpireRgb(0x3a3444));
        for(int32 K=0;K<4;K++) P.Rect(W.X-19+K*11,Ground0-3,5,5,Warn>0?SpireRgb(Tone,.4f+.6f*Warn):SpireRgb(0x0a0810));
        if(Warn>0) { P.Soft(Art.Glow,{W.X,Ground0-6},{90+60*Warn,50},SpireRgb(Tone,.7f*Warn)); P.Fade(W.X-22,Ground0-150,44,150,SpireRgb(Tone,0),SpireRgb(Tone,.28f*Warn)); }
        if(T<A.VentBlow) continue;
        const float K=FMath::Min(1.f,FMath::Min(T-A.VentBlow,A.VentLoop-T)/7.f);
        for(int32 L=0;L<3;L++) P.Line({W.X,Ground0-4},{W.X+FMath::Sin(Time*18+L*2)*7,Ground0-4-(150-L*22)*K},(30.f-L*9)*K,(46.f-L*14)*K,SpireRgb(L==2?0xffffff:Tone,.55f+.15f*L),SpireRgb(Tone,0),true);
        P.Soft(Art.Glow,{W.X,Ground0-60},{170,240},SpireRgb(Tone,.45f*K));
    }
    for(const FSpirePool& L:A.Pools)
    {
        const uint32 Tones[]={0xff7a2a,0xbfeaff,0x9adf4a,0x7ac8ff};
        const uint32 Tone=Tones[L.Element];
        const float K=FMath::Min(1.f,FMath::Min(L.Time/10.f,(270-L.Time)/30.f));
        P.Soft(Art.Glow,L.Pos+FVector2f(0,-4),{150*K,44},SpireRgb(Tone,.6f)); P.Soft(Art.Disc,L.Pos,{94*K,10},SpireRgb(Tone,.75f*K),0,false);
        for(int32 I=0;I<6;I++)
        {
            const float Q=FMath::Frac(Time*(.9f+.1f*I)+I*.31f), X=L.Pos.X+(I-2.5f)*15*K;
            if(L.Element==0) P.Line({X,L.Pos.Y},{X+FMath::Sin(Time*8+I)*4,L.Pos.Y-(14+16*Q)*K},9,0,SpireRgb(0xff6a1a,.9f*K),SpireRgb(0xffe080,.8f*K),true);
            else if(L.Element==1) P.Line({X,L.Pos.Y},{X+(I%2?4.f:-4.f),L.Pos.Y-(8+I%3*6)*K},8,0,SpireRgb(0xd8f4ff,K),SpireRgb(0xffffff,K));
            else if(L.Element==2) P.Soft(Art.Hoop,{X,L.Pos.Y-18*Q},FVector2f(11,11)*(1-Q*.5f),SpireRgb(Tone,(1-Q)*K),0,false);
            else if(Q<.3f) P.Line({X,L.Pos.Y-2},{X+FMath::Sin(I*7+Time*30)*10,L.Pos.Y-26},2.4f,1,SpireRgb(0xffffff,K),SpireRgb(Tone,K),true);
        }
    }
    if(A.Realm()<SpireRealm::Station) DrawLates(P,A);
    DrawFinds(P,A,Time);
}
void ASpireHUD::DrawRoomFronts(FSpirePainter& P,const ASpireController& A,float Cam,float Time)
{
    // The gates of a sealed fight stand in front of everybody.
    const FLinearColor Stone=StoneOf(A.Realm());
    for(const FSpireFight& F:A.Fights)
    {
        if(F.Kind==2) continue;
        for(const float G:{F.A,F.B})
        {
            if(G<Cam-90||G>Cam+1050) continue;
            const bool bShut=F.State==1;
            if(const FSpireFrame* S=Art.Room(FSpireArt::RoomPiece,bShut?FSpireArt::GateShut:FSpireArt::GateOpen)) P.Sprite(*S,{G,Ground0+3},Stone,false,Tx2*1.25f);
            if(!bShut) continue;
            P.Soft(Art.Glow,{G,Ground0-80},{150,330},SpireRgb(0xff4a5a,.35f+.1f*FMath::Sin(Time*5)));
            P.Fade(G-3,Ground0-330,6,200,SpireRgb(0xff4a5a,0),SpireRgb(0xff8a8a,.7f));
        }
    }
}
void ASpireHUD::DrawFinds(FSpirePainter& P,const ASpireController& A,float Time)
{
    using namespace SpireItem;
    for(const FSpireFind& F:A.Finds)
    {
        const bool bGood=F.Item>=Curio0&&F.Item<Buff0;
        const FVector2f At=F.Pos+FVector2f(0,F.bRest?-20+FMath::Sin(Time*3+F.Pos.X)*3:-16.f);
        const uint32 Tone=SpireItemInfo(F.Item).Tone;
        P.Soft(Art.Glow,At,FVector2f(1,1)*(bGood?110.f:F.Item<=Purse?44.f:70.f),SpireRgb(Tone,.45f+.1f*FMath::Sin(Time*4)));
        if(bGood) { P.Fade(At.X-9,At.Y-130,18,130,SpireRgb(Tone,0),SpireRgb(Tone,.4f)); P.Soft(Art.Star,At,{80,80},SpireRgb(Tone,.6f),Time); }
        DrawItem(P,F.Item,At,F.Item==Coins?22:bGood?40:32);
        if(A.Phase==ESpirePhase::Run&&F.bRest&&F.Item>Purse&&FMath::Abs(A.X-F.Pos.X)<60&&FMath::Abs(A.Y-F.Pos.Y)<60)
            P.Text(F.Item>=Bomb0&&A.Belt.Num()>=A.BeltMost()?TEXT("BELT FULL"):(F.Item==Potion||F.Item==BigPotion)&&A.HP>=A.MaxHealth()?TEXT("HEALTH FULL"):SpireItemInfo(F.Item).Name,At.X,At.Y-36,SpireRgb(Pale),1.4f,.5f);
    }
    for(const FSpireFuse& F:A.Fuses)
    {
        if(F.Kind==Hole)
        {
            const float K=F.Time/60.f;
            if(const FSpireFrame* S=Art.Burst(4,K*.7f)) P.Sprite(*S,F.Pos,FLinearColor(1,1,1,1),false,2.6f,Time*3);
            P.Soft(Art.Ring,F.Pos,FVector2f(1,1)*(520-300*K),SpireRgb(0xa070ff,.4f));
        }
        else if(F.Kind==Chicken)
        {
            const float Swell=1+(F.Time>240?FMath::Abs(FMath::Sin(F.Time*.3f))*.4f:0.f);
            P.Soft(Art.Glow,F.Pos+FVector2f(0,-20),{100,100},SpireRgb(F.Time>240&&F.Time%10<5?0xff4a3a:0xffe08a,.5f));
            if(const FSpireFrame* S=Art.Room(FSpireArt::RoomChicken,int32(Time*12)%8)) P.Sprite(*S,F.Pos+FVector2f(0,2),FLinearColor(1,1,1,1),F.Face<0,1.7f*Swell);
        }
    }
    for(const FSpireFuse& F:A.Fuses)
    {
        if(F.Kind<More) continue;
        const int32 Row=F.Kind-More;
        const uint32 Tone=SpireItemInfo(F.Kind).Tone;
        const bool bAir=F.Kind==Pear||F.Kind==Boomer||F.Kind==Duck||F.Kind==Anvil||F.Kind==Corn;
        if(F.Kind==Tin||F.Kind==Bottle||F.Kind==Bundle)
        {
            if(F.Kind==Bottle) P.Soft(Art.Glow,F.Pos+FVector2f(0,-8),FVector2f(FMath::Min(340.f,120+F.Time*4.f),90),SpireRgb(0xff7a2a,.4f+.1f*FMath::Sin(Time*17)));
            if(F.Kind==Tin) P.Soft(Art.Glow,F.Pos+FVector2f(0,-36),FVector2f(330,190),SpireRgb(0x8a98a8,.5f*FMath::Min(1.f,(330-F.Time)/60.f)),0,false);
            continue;
        }
        const FVector2f At=F.Pos+FVector2f(0,bAir?-12.f:-15.f);
        // Quicker and redder as the end comes.
        const float Left=F.Kind==Jam?80.f-F.Time:F.Kind==Cake?134.f-F.Time:F.Kind==Boomer?56.f-F.Time:200.f;
        const bool bHot=Left<70&&F.Time%(Left<30?6:12)<3;
        P.Soft(Art.Glow,At,FVector2f(80,80),SpireRgb(bHot?0xff4a3a:Tone,.5f));
        if(A.Profile->Trail&&bAir&&F.Kind!=Anvil&&!F.bPiece) if(const FSpireFrame* S=Art.Bomb(FSpireArt::ShopTrail,A.Profile->Trail-1,FMath::Frac(Time*1.75f))) P.Sprite(*S,At,FLinearColor(1,1,1,1),false,1.8f,FMath::Atan2(F.Vel.Y,F.Kind==Boomer?float(F.Face*(F.Time<35?9:-9)):F.Vel.X));
        const float Turn=F.Kind==Plate||F.Kind==Jam||F.Kind==Cake?FMath::Frac(Time*(bHot?3.f:.8f)):FMath::Frac(F.Time/34.f);
        if(const FSpireFrame* S=Art.Bomb(FSpireArt::BombFlight,Row,Turn)) P.Sprite(*S,At,FLinearColor(1,1,1,1),F.Face<0,(F.bPiece?.9f:F.Kind==Cake?2.3f:1.8f)*(bHot?1.12f:1));
        if(F.Kind==Duck&&F.Time>12&&F.Time<200) P.Text(A.bTouch&&!A.bPad?TEXT("TAP TO SET IT OFF"):A.bPad?TEXT("L1: SET IT OFF"):TEXT("R: SET IT OFF"),At.X,At.Y-36,SpireRgb(Pale),1.3f,.5f);
        if(F.Kind==Cake) for(int32 I=F.Time/26;I<5;I++) P.Soft(Art.Glow,At+FVector2f(-18.f+I*9,-30),FVector2f(18,18),SpireRgb(0xffd060,.8f+.2f*FMath::Sin(Time*20+I)));
    }
    for(const FSpireFlare& F:A.Flares)
    {
        const float K=FMath::Max(0.f,F.Time/(F.Kind>=200?42.f:30.f));
        if(F.Kind==199+SpireTrailCount) { P.Screen(); P.Rect(-130,0,1220,540,SpireRgb(0x05020c,.55f*FMath::Sin(K*3.1416f))); P.Camera(FVector2f(FMath::Lerp(A.OldCam,A.Cam,A.Between()),FMath::Lerp(A.OldCamY,A.CamY,A.Between()))+Jolt,Closeness); }
        const FSpireFrame* S=F.Kind>=200?Art.Bomb(FSpireArt::ShopBlast,F.Kind-200,K):F.Kind>=100?Art.Bomb(FSpireArt::BombBlast,F.Kind-100,K):Art.Burst(F.Kind,K);
        // Two blasts stand on the ground instead of around their middle.
        const float Lift=F.Kind==206?50.f:F.Kind==208?32.f:0.f;
        if(S) P.Sprite(*S,F.Pos+FVector2f(0,F.Kind>=206&&F.Kind!=207?26-Lift*F.Size:0),FLinearColor(1,1,1,1),false,F.Size);
    }
    // Buffs show on the one who drank them: the two with the most left.
    int32 Shown=0;
    static const int32 AuraRow[]={2,0,3,0,1,1};
    static const uint32 AuraTone[]={0x6affd0,0xff6a4a,0xc8d4e8,0xff5a6a,0xb478ff,0xffe07a};
    if(A.Phase==ESpirePhase::Run) for(int32 I=0;I<Buffs&&Shown<2;I++) if(A.Buff[I]>0&&(A.Buff[I]>180||A.Ticks%16<8)) if(const FSpireFrame* S=Art.Bomb(FSpireArt::BuffAura,AuraRow[I],FMath::Frac(Time*1.5f)))
    { ++Shown; P.Sprite(*S,FVector2f(FMath::Lerp(A.OldX,A.X,A.Between()),FMath::Lerp(A.OldY,A.Y,A.Between())+4),SpireRgb(AuraTone[I],.75f),A.Face<0,1.5f,0,true); }
    if(A.Has(Egg)&&A.Phase!=ESpirePhase::Hub)
    {
        const FVector2f At(FMath::Lerp(A.OldX,A.X,A.Between())-28.f*A.Face,FMath::Lerp(A.OldY,A.Y,A.Between())-78+FMath::Sin(Time*2.4f)*5);
        P.Soft(Art.Glow,At,{70,70},SpireRgb(0x9a7aff,.5f)); DrawItem(P,Egg,At,26);
    }
}
void ASpireHUD::DrawSpecial(FSpirePainter& P,const ASpireController& A,const FSpireEnemy& E,FVector2f At,float Time)
{
    using namespace SpireSpecial;
    // Row and moment for each kind; the lamplighter's coat follows the lamp it holds.
    const int32 Who=E.Special==Lamplighter?6+E.Move%4:E.Special==Collector?5:E.Special==Crease?10:E.Special-1;
    int32 Row=0; float Alpha=FMath::Frac(Time*.83f+E.Max*.13f);
    const float Rest=E.Special==Doorman?56.f:E.Special==Kettle?40.f:30.f;
    if(E.Special==Crease)
    {
        // Folds away, then a slit opens where it will step out; the opening is the warning.
        using C=ASpireController;
        const bool bCut=E.Spell>0&&E.Spell<=C::SlitSlash;
        if(E.Spell>C::SlitOpen) { Row=3; Alpha=1-float(E.Spell-C::SlitOpen)/30; }
        else if(E.Spell>C::SlitSlash) { Row=6; Alpha=E.Spell>C::SlitOut?(1-float(E.Spell-C::SlitOut)/C::SlitWarn)*.665f:.667f+.33f*(1-float(E.Spell-C::SlitSlash)/(C::SlitOut-C::SlitSlash)); }
        else if(E.Stun||E.Flash>3) Row=2;
        else if(bCut) { Row=4; Alpha=1-float(E.Spell)/C::SlitSlash; }
        else if(E.Wind) { Row=4; Alpha=.5f*(1-float(E.Wind)/FMath::Max(1,E.Long)); }
        else if(E.Recover>8) { Row=4; Alpha=FMath::Clamp(1.4f-E.Recover*.02f,.5f,.99f); }
        else if(FMath::Abs(E.X-E.OldX)>.2f&&FMath::Abs(E.Push)<.5f) { Row=1; Alpha=FMath::Frac(E.Walk/84.f); }
        const FVector2f Spot=E.bGone?FVector2f(E.ToX,E.ToY+2):At;
        if(E.bGone)
        {
            const float Open=FMath::Clamp(1-float(E.Spell-C::SlitOut)/C::SlitWarn,0.f,1.f);
            P.Soft(Art.Glow,Spot-FVector2f(0,46),{90+70*Open,190},SpireRgb(0x9a5aff,.3f+.35f*Open));
            P.Fade(Spot.X-64,Spot.Y-24,128,24,SpireRgb(0xff2a3a,0),SpireRgb(0xff2a3a,.15f+.4f*Open));
        }
        else
        {
            P.Soft(Art.Glow,{At.X,E.Y+3},{70,16},SpireRgb(0x000000,.6f),0,false);
            const float K=E.Wind?1-float(E.Wind)/FMath::Max(1,E.Long):bCut&&E.Spell>C::SlitSlash/2?2-2*float(E.Spell)/C::SlitSlash:0.f;
            if(K>0) P.Fade(E.Face>0?At.X:At.X-108*K,E.Y-26,108*K,28,SpireRgb(0xff2a3a,0),SpireRgb(0xff2a3a,.5f));
        }
        if(const FSpireFrame* G=Art.Special(Who,Row,FMath::Clamp(Alpha,0.f,.999f))) P.Sprite(*G,Spot,E.Flash>4?FLinearColor(9,9,9,1):FLinearColor(1.06f,1.06f,1.06f,1),E.Face<0);
        return;
    }
    if(E.bGone) { const float X=FMath::Clamp(A.X-78.f*A.Face,E.Left,E.Right); if(E.Spell<48) P.Line({X-26,E.Y-2},{X+26,E.Y-2},2.4f,2.4f,SpireRgb(0xff3a4a,.9f),SpireRgb(0xff3a4a,.9f)); P.Soft(Art.Streak,{X,E.Y-3},{120,16},SpireRgb(0xff3a4a,.6f)); return; }
    if(E.Spell&&!E.Stun) { Row=6; const float Whole=E.Special==Understudy?66.f:60.f; Alpha=1-E.Spell/Whole; }
    else if(E.Stun||E.Flash>3) Row=2;
    else if(E.Wind) { Row=3; Alpha=1-float(E.Wind)/FMath::Max(1,E.Long); }
    else if(E.Recover) { Row=4; Alpha=FMath::Clamp(1-E.Recover/Rest,0.f,.999f); }
    else if(FMath::Abs(E.X-E.OldX)>.2f&&FMath::Abs(E.Push)<.5f) { Row=1; Alpha=FMath::Frac(E.Walk/84.f); }
    const FSpireFrame* F=Art.Special(Who,Row,Alpha);
    // The collector and the understudy run with their backs to the player when they are getting away.
    const bool bFlip=E.Special==Collector&&Row==1?E.X<E.OldX:E.Face<0;
    const float K=E.Wind?1-float(E.Wind)/FMath::Max(1,E.Long):0.f;
    P.Soft(Art.Glow,{At.X,E.Y+3},{80,16},SpireRgb(0x000000,.6f),0,false);
    if(E.Wind&&E.Special!=Lamplighter) { const float W=E.Special==Doorman?136.f:E.Special==Kettle?112.f:76.f; P.Fade(E.Face>0?At.X:At.X-W*K,E.Y-26,W*K,28,SpireRgb(0xff2a3a,0),SpireRgb(0xff2a3a,.5f)); }
    if(E.Special==Kettle&&E.Spell>18) { const float Q=1-(E.Spell-18)/42.f; P.Soft(Art.Ring,{At.X,E.Y-20},FVector2f(1,.7f)*320.f*Q,SpireRgb(0xff6a3a,.4f+.5f*Q)); }
    if(E.Special==Understudy&&E.Spell&&E.Spell<32) P.Fade(E.Face>0?At.X:At.X-100,E.Y-26,100,28,SpireRgb(0xff2a3a,0),SpireRgb(0xff2a3a,.5f));
    if(F) P.Sprite(*F,At,E.Flash>4?FLinearColor(9,9,9,1):FLinearColor(1.06f,1.06f,1.06f,1),bFlip);
    if(E.Special==Collector&&E.Turn>600) P.Text(FString::FromInt((960-E.Turn)/60),At.X,E.Y-112,SpireRgb(Gold),2.4f,.5f);
}
void ASpireHUD::DrawElite(FSpirePainter& P,const FSpireEnemy& E,const FSpireFrame& F,FVector2f At,float Head,float Size,float Time)
{
    if(!E.Elite) return;
    using namespace SpireElite;
    const TCHAR* Names[]={TEXT("SWIFT"),TEXT("WARDED"),TEXT("SPLITTING"),TEXT("VAMPIRIC"),TEXT("VOLATILE"),TEXT("STORMY")};
    const uint32 Tones[]={0x7dffe0,0x9ad8ff,0xffd860,0xff5a7a,0xff8a3a,0xc0a0ff};
    int32 First=0; while(First<5&&!(E.Elite&(1<<First))) ++First;
    P.Sprite(F,At,SpireRgb(Tones[First],.34f+.1f*FMath::Sin(Time*6)),E.Face<0,Size*1.04f,0,true);
    for(int32 I=0;I<3;I++) { const float Q=FMath::Frac(Time*.7f+I/3.f); P.Soft(Art.Star,At+FVector2f(FMath::Sin(I*2.4f+Time)*24,-70*Q),FVector2f(20,20)*(1-Q),SpireRgb(Tones[First],1-Q)); }
    if(const FSpireFrame* M=Art.Room(FSpireArt::RoomMark,0)) P.Sprite(*M,{At.X,Head-10+FMath::Sin(Time*3)*2},FLinearColor(1,1,1,1),false,1);
    FString Name;
    for(int32 I=0;I<6;I++) if(E.Elite&(1<<I)) { if(Name.Len()) Name+=TEXT(" "); Name+=Names[I]; }
    P.Text(Name,At.X,Head-34,SpireRgb(Tones[First]),1.4f,.5f);
    if(E.Ward) { P.Soft(Art.Ring,At+FVector2f(0,-34),{110,120},SpireRgb(0x9ad8ff,.6f)); for(int32 I=0;I<E.Ward;I++) P.Rect(At.X-(E.Ward*9)*.5f+I*9,Head+12,7,4,SpireRgb(0x9ad8ff)); }
}
void ASpireHUD::DrawCarried(FSpirePainter& P,const ASpireController& A,float Time)
{
    using namespace SpireItem;
    // Belt, buffs running out, and the odd things picked up on the way.
    const bool bGlass=A.bTouch&&!A.bPad;
    const FVector2f Hook=bGlass?FVector2f(480,508):FVector2f(268,506);
    for(int32 I=0;I<A.BeltMost();I++)
    {
        const FVector2f At=Hook+FVector2f((bGlass?I-1.f:float(I))*40,0);
        P.Soft(Art.Disc,At,{36,36},SpireRgb(0x0a1420,.75f),0,false); P.Soft(Art.Hoop,At,{36,36},SpireRgb(I==0&&A.Belt.Num()?Gold:0x3a4a58,.9f),0,false);
        if(A.Belt.IsValidIndex(I)) DrawItem(P,A.Belt[I],At,30);
    }
    if(!bGlass&&A.Belt.Num()) P.Text(A.bPad?TEXT("L1"):TEXT("R"),Hook.X-20,Hook.Y+8,SpireRgb(Pale),1.3f,.5f);
    int32 N=0;
    for(int32 I=0;I<Buffs;I++)
    {
        if(!A.Buff[I]) continue;
        const FVector2f At(480+(N++-1)*46.f,A.Phase==ESpirePhase::Run?118.f:118.f);
        const float K=float(A.Buff[I])/A.BuffLength;
        P.Soft(Art.Disc,At,{40,40},SpireRgb(0x0a1420,.8f),0,false); DrawItem(P,Buff0+I,At,30,A.Buff[I]<180&&A.Ticks%20<8?.4f:1.f);
        for(int32 J=0;J<20;J++) if(J<K*20) { const float Q=J*.31416f-1.5708f; P.Line(At+FVector2f(FMath::Cos(Q),FMath::Sin(Q))*20,At+FVector2f(FMath::Cos(Q+.31416f),FMath::Sin(Q+.31416f))*20,3,3,SpireRgb(SpireItemInfo(Buff0+I).Tone),SpireRgb(SpireItemInfo(Buff0+I).Tone)); }
    }
    N=0;
    for(int32 I=0;I<SpireItem::Curios;I++)
    {
        if(!A.Has(Curio0+I)) continue;
        const FVector2f At(944.f-N++*27,A.Options.bMap?124.f:66.f);
        const bool bRest=Curio0+I==Umbrella&&!A.bUmbrella;
        P.Soft(Art.Disc,At,{27,27},SpireRgb(0x0a1420,.8f),0,false); DrawItem(P,Curio0+I,At,22,bRest?.35f:1.f);
        if(Curio0+I==Bell) P.Rect(At.X-10,At.Y+13,A.Cheer,2.5f,SpireRgb(0xffc060));
    }
    if(const FSpireFight* F=A.Fighting()) for(int32 I=0;I<F->Waves;I++) P.Soft(Art.Star,{480+(I-(F->Waves-1)*.5f)*24,24},I<F->Wave?FVector2f(36,36):FVector2f(16,16),SpireRgb(I<F->Wave?0xff6a4a:0x7a8a94));
}
void ASpireHUD::DrawButton(FSpirePainter& P,FVector2f At,FVector2f Half,const FString& Name,uint32 Tone,bool bLit,bool bCan,float Scale)
{
    if(bLit&&bCan) P.Soft(Art.Glow,At,FVector2f(Half.X*2.5f,Half.Y*4),SpireRgb(Tone,.2f));
    DrawKit(P,bLit&&bCan?FSpireArt::ButtonHover:FSpireArt::Button,At.X-Half.X,At.Y-Half.Y,Half.X*2,Half.Y*2,bCan?0xffffff:0x8a949c);
    P.Text(Name,At.X,At.Y-4.6f*Scale,SpireRgb(bCan?(bLit?0xffffff:Tone):0x5a6874),Scale,.5f);
}
void ASpireHUD::DrawTrade(FSpirePainter& P,const ASpireController& A,float Time)
{
    const float In=FMath::Min(1.f,A.Shown/.25f);
    P.Rect(-130,0,1220,540,SpireRgb(0x0a0608,.84f*In));
    P.Soft(Art.Glow,{800,330},{700,620},SpireRgb(0xff9a3a,.22f*In));
    P.Text(TEXT("THE SLOW MERCHANT"),142,22,SpireRgb(Gold,In),3.4f);
    P.Text(TEXT("GOLD FROM THIS RUN. WHAT YOU SPEND HERE IS NOT SENT HOME"),142,54,SpireRgb(Dull,In),1.3f);
    const FSpireFrame* F=Art.Trader(A.Sold?2:A.Greet?1:0,A.Sold?1-A.Sold/50.f:A.Greet?1-A.Greet/80.f:FMath::Frac(Time*.62f));
    if(F) P.Sprite(*F,{806,330},FLinearColor(1,1,1,In),false,1.7f);
    const bool bShort=A.Refused>0;
    P.Sprite(Art.Icons[5],{700.f+(bShort?FMath::Sin(Time*60)*4:0.f),40},FLinearColor(1,1,1,In),false,1.5f);
    P.Text(FString::FromInt(A.Loot),720.f+(bShort?FMath::Sin(Time*60)*4:0.f),30,SpireRgb(bShort?Warm:Gold,In),2.8f);
    for(int32 I=0;I<A.Wares.Num();I++)
    {
        const FSpireWare& W=A.Wares[I];
        const bool bBoon=W.Kind==SpireWare::Boon, bLit=A.Line==I;
        const float K=FMath::Clamp((A.Shown-I*.05f)/.25f,0.f,1.f), Ease=1-(1-K)*(1-K);
        const FVector2f At=A.WareAt(I)+FVector2f(0,(1-Ease)*60-(bLit?4.f:0.f));
        const float Wide=bBoon?A.WareW:A.GoodW, High=bBoon?A.WareH:A.GoodH, X=At.X-Wide*.5f, Y=At.Y-High*.5f, Alpha=Ease*(W.bSold?.35f:1.f);
        const uint32 Tone=bBoon?SpireRarityInfo(SpireBoonInfo(W.Id).Rarity).Tone:0xc89a5a;
        const bool bCan=A.Loot>=W.Price&&!W.bSold;
        if(bLit) P.Soft(Art.Glow,At,{Wide*1.7f,High*1.5f},SpireRgb(Tone,.45f*Alpha));
        P.Rect(X-2.5f,Y-2.5f,Wide+5,High+5,SpireRgb(bLit?0xffffff:Tone,Alpha*(bLit?1.f:.8f))); P.Fade(X,Y,Wide,High,SpireRgb(0x241c24,Alpha),SpireRgb(0x0c0a12,Alpha));
        P.Fade(X,Y,Wide,High*.5f,SpireRgb(Tone,.22f*Alpha),SpireRgb(Tone,0));
        if(bBoon)
        {
            const FSpireBoonInfo& B=SpireBoonInfo(W.Id);
            const int32 Level=FMath::Min(B.Levels,A.Boons[W.Id]+(W.bSold?0:1));
            DrawBoonIcon(P,W.Id,{At.X,Y+42},58,Alpha,Time);
            P.Text(B.Name,At.X,Y+80,SpireRgb(0xffffff,Alpha),FMath::Min(1.8f,(Wide-14)/(6*FString(B.Name).Len())),.5f);
            P.Text(FString::Printf(TEXT("%s %s"),SpireRarityInfo(B.Rarity).Name,SpireFamilyInfo(B.Family).Name),At.X,Y+97,SpireRgb(Tone,Alpha),1.15f,.5f);
            DrawWrapped(P,A.BoonText(W.Id,FMath::Max(1,Level)),At.X,Y+113,Wide-14,1.22f,Pale,Gold,Alpha,.5f);
            if(B.Levels>1&&A.Boons[W.Id]) P.Text(FString::Printf(TEXT("LEVEL %d"),Level),At.X,Y+High-46,SpireRgb(Mint,Alpha),1.2f,.5f);
        }
        else
        {
            DrawWare(P,W.Kind,{X+28,Y+32},44,Alpha);
            P.Text(SpireWareInfo(W.Kind).Name,X+54,Y+13,SpireRgb(0xffffff,Alpha),FMath::Min(1.5f,(Wide-60)/(6*FString(SpireWareInfo(W.Kind).Name).Len())));
            DrawWrapped(P,SpireWareInfo(W.Kind).Text,X+54,Y+29,Wide-58,1.05f,Dull,Gold,Alpha,0);
        }
        P.Rect(X,Y+High-26,Wide,26,SpireRgb(0x05060a,.7f*Alpha));
        if(W.bSold) { P.Text(TEXT("SOLD"),At.X,Y+High-20,SpireRgb(Dull),1.8f,.5f); continue; }
        P.Sprite(Art.Icons[5],{At.X-20,Y+High-13},FLinearColor(1,1,1,Alpha),false,.9f); P.Text(FString::FromInt(W.Price),At.X-6,Y+High-20,SpireRgb(bCan?Gold:0xa06a5a,Alpha),1.9f);
    }
    const bool bGlass=A.bTouch&&!A.bPad;
    DrawButton(P,{830,492},{100,25},bGlass?TEXT("BACK TO THE ROAD"):A.bPad?TEXT("CIRCLE   LEAVE"):TEXT("F   LEAVE"),Mint,A.Hover==EKeys::F,true,1.6f);
    if(bGlass&&A.Wares.IsValidIndex(A.Line)&&!A.Wares[A.Line].bSold) DrawButton(P,{660,492},{54,25},TEXT("BUY"),Gold,true,A.Loot>=A.Wares[A.Line].Price,2);
    if(!bGlass) P.Text(A.bPad?TEXT("CROSS   BUY"):TEXT("ENTER OR CLICK   BUY"),142,504,SpireRgb(Dull,In),1.3f);
}
void ASpireHUD::DrawFallen(FSpirePainter& P,const ASpireController& A,float Time)
{
    // The hero gets a moment alone before the question.
    const float In=FMath::Clamp((A.Ending-50)/40.f,0.f,1.f);
    P.Rect(-130,0,1220,540,SpireRgb(0x0a0408,.8f*In));
    if(In<=0) return;
    P.Soft(Art.Streak,{480,86},{1000,150},SpireRgb(0xff3a3a,.35f*In)); P.Text(TEXT("FALLEN"),480,56,SpireRgb(Warm,In),6.6f,.5f);
    P.Text(FString::Printf(TEXT("FLOOR %d    %s"),A.Depth,SpireRealmInfo(A.Realm()).Name),480,126,SpireRgb(Pale,In),2,.5f);
    P.Text(FString::Printf(TEXT("%d GOLD EARNED AND SAFE     %d FIGHTS WON     %d BLESSINGS"),A.Loot,A.Won,A.Order.Num()),480,152,SpireRgb(Gold,In),1.6f,.5f);
    for(int32 I=0;I<FMath::Min(16,A.Order.Num());I++) DrawBoonIcon(P,A.Order[I],{480+(I-(FMath::Min(16,A.Order.Num())-1)*.5f)*34,196},30,In,Time);
    const TCHAR* Names[]={TEXT("CONTINUE THIS FLOOR"),TEXT("START OVER"),TEXT("MAIN MENU")};
    const FString Hints[]={FString::Printf(TEXT("FLOOR %d AGAIN, WITH WHAT YOU ENTERED WITH"),A.Stage.Depth),TEXT("A NEW RUN FROM FLOOR 1"),TEXT("HEROES, SKINS AND UPGRADES")};
    const uint32 Tones[]={Mint,Gold,Dull};
    if(A.Ending>70) for(int32 I=0;I<3;I++) DrawChoice(P,A.FallenRow(I),{210,28},Names[I],Hints[I],A.Line==I,Tones[I],Time);
}
