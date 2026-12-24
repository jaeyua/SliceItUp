#include "Spire.h"
#include "SpirePaint.h"

// The Late Station, the Hush, Downfruit Orchard and the Shadow Laundry. Each has one rule that its
// foes, its guardian and the player all live by.

const FSpireRealmInfo& SpireRealmInfo(int32 Realm)
{
    static const FSpireRealmInfo Info[SpireRealm::Count]={
        {TEXT("THE WARDEN'S HALLS"),TEXT("THREE STOREYS, CHAINS AND LIFTS BETWEEN THEM"),TEXT("THE WARDEN"),TEXT("KEEPER OF THE LAST GATE"),0xff7a3c,0x9c1a2a},
        {TEXT("THE PORCELAIN NURSERY"),TEXT("WHAT BREAKS HERE COMES IN PIECES"),TEXT("MOTHER PORCELAIN"),TEXT("SHE KEPT EVERY ONE OF THEM"),0xff7a3c,0x9c1a2a},
        {TEXT("THE HILL OF BORROWED NAMES"),TEXT("CUT THE THREADS BEFORE SHE SPENDS THEM"),TEXT("MADAM PROXY"),TEXT("SOMEONE ELSE ALWAYS PAYS"),0x5cf0b0,0x0e6a50},
        {TEXT("THE LATE STATION"),TEXT("YOUR ECHO RUNS 3 SECONDS LATE. STAND ON IT. ITS HITS COUNT"),TEXT("THE STATIONMASTER"),TEXT("EVERY BLOW ARRIVES TWICE"),0xffb04a,0x8a3a1c},
        {TEXT("THE HUSH"),TEXT("SLAM TO RISE ON CRYSTAL. HIT CRYSTAL TO FIRE ITS SHARDS"),TEXT("MAESTRO MUTE"),TEXT("NOT ONE NOTE OUT OF PLACE"),0xa8e4ff,0x3a5aa8},
        {TEXT("DOWNFRUIT ORCHARD"),TEXT("CUT A FRUIT AND EVERYTHING NEAR IT FALLS TOWARDS IT"),TEXT("OLD GRAFTER"),TEXT("DOWN IS WHERE IT IS PLANTED"),0xff9a5a,0x5a7a1c},
        {TEXT("THE SHADOW LAUNDRY"),TEXT("ROLL THROUGH A FOE TO TAKE ITS SHADOW. SKILL WEARS IT ONCE"),TEXT("MADAM MANGLE"),TEXT("SHE WASHES THEM RIGHT OFF YOU"),0xc8a8ff,0x4a2a8a},
        {TEXT("THE SALT CATHEDRAL"),TEXT("STAND STILL AND SALT ARMOURS YOU, BUT YOU WALK SLOWER"),TEXT("THE THIRSTING BISHOP"),TEXT("HE HAS PRAYED FOR RAIN FOR A CENTURY"),0xffc8b0,0x8a3a5a},
        {TEXT("THE BELL FOUNDRY"),TEXT("THE FLOOR GLOWS ON EVERY EIGHTH BEAT. BE ELSEWHERE"),TEXT("OLD CLAMOUR"),TEXT("CRACKED, AND LOUDER FOR IT"),0xffa04a,0x7a2410},
        {TEXT("THE DRY AQUARIUM"),TEXT("SWIM UP THROUGH THE STANDING WATER"),TEXT("THE CURATOR OF TIDES"),TEXT("PLEASE DO NOT TAP THE GLASS"),0x7ae8d8,0x1c5a6a},
        {TEXT("THE UNDERSTAGE"),TEXT("TRAPDOORS CHANGE THE SET WHEN THE LIGHT GOES RED"),TEXT("LEADING LADY NOBODY"),TEXT("TONIGHT SHE PLAYS EVERY PART"),0xff8a9a,0x5a1c40},
        {TEXT("THE WAX APIARY"),TEXT("WAX WALLS MELT WHEN YOU HIT THEM. SOME HIDE HONEY"),TEXT("THE HIVE THAT WEARS A KING"),TEXT("NOBODY HAS CHECKED UNDER THE CROWN"),0xffd050,0x8a4a10},
        {TEXT("THE DROWNED ARCHIVE"),TEXT("WHEN THE INK IS HIGH, NOBODY CAN SEE YOU IN IT"),TEXT("THE FINAL EDITION"),TEXT("ALL OF IT HAPPENED"),0xe8d8b0,0x3a3a5a},
        {TEXT("THE BLIND OBSERVATORY"),TEXT("LIGHT IS SOLID HERE. STAND ON THE BEAMS"),TEXT("SAINT PARALLAX"),TEXT("SEEN FROM TWO SIDES AT ONCE"),0xf090e0,0x3a2470},
        {TEXT("THE WINTER CARNIVAL"),TEXT("EVERYTHING KEEPS MOVING. RIDE IT"),TEXT("THE RINGLESS MASTER"),TEXT("NO CROWD, NO RING, NO FACE"),0x9ad8ff,0x3a3a7a},
        {TEXT("THE ANTLER GARDEN"),TEXT("CUT THE BUDS AND ANTLERS GROW TO STAND ON"),TEXT("THE HART BELOW"),TEXT("WHAT YOU PLANTED IS AWAKE"),0xd8f0a0,0x4a5a2a},
        {TEXT("THE ROOM BEFORE MORNING"),TEXT("EVERY RULE COMES BACK, ONE AT A TIME"),TEXT("THE ONE WHO STAYS UP"),TEXT("GO BACK TO BED"),0xffb8a0,0x2a2460}};
    return Info[FMath::Clamp(Realm,0,int32(SpireRealm::Count)-1)];
}

void ASpireController::AddLate(FVector2f At,float Reach,int32 Damage,int32 Wait,bool bFriendly)
{
    Lates.Add({At,Reach,Damage,Wait,Wait,bFriendly});
}
void ASpireController::RaiseCrystal(float At,float Base,float Tall,bool bFoe)
{
    int32 Standing=0;
    for(const FSpireCrystal& C:Crystals) Standing+=!C.bGone;
    if(Standing>=7) for(FSpireCrystal& C:Crystals) if(!C.bGone) { C.Time=FMath::Max(C.Time,CrystalLife-12); break; }
    FSpireCrystal C{At,Base,Tall};
    C.Art=FMath::RandHelper(3); C.bFoe=bFoe;
    Crystals.Add(C);
    Sfx(ESpireSound::Freeze,At,.9f);
    Fx.Ring({At,Base-Tall*.5f},16,150,14,SpireRgb(0xc8f0ff)); Fx.Sparks({At,Base-Tall*.4f},0,14,.8f,SpireRgb(0xe8fbff));
}
void ASpireController::Loud(int32 Kind)
{
    if(Realm()!=SpireRealm::Hush) return;
    // A slam lifts the player on it; a finishing blow stands in front as a wall.
    const float At=FMath::Clamp(X+(Kind?74.f*Face:0.f),RoomLow()+22,RoomHigh()-60);
    if(Kind&&!bGround) return;
    RaiseCrystal(At,FloorUnder(At,Y-6),Kind?66.f:96.f,false);
}
void ASpireController::Smash(FSpireCrystal& C,int32 Way,bool bFoe)
{
    if(C.bGone) return;
    C.bGone=true;
    const float Mid=C.Base-C.Tall*.5f;
    Fx.Sparks({C.X,Mid},Way,30,1.4f,SpireRgb(0xd8f6ff)); Fx.Flash({C.X,Mid},190,9,SpireRgb(0x9adcff)); Fx.Ring({C.X,Mid},14,170,13,SpireRgb(0xe8fbff));
    Sfx(ESpireSound::Smash,C.X); Freeze=FMath::Max(Freeze,3); Shake=FMath::Max(Shake,6.f);
    if(bFoe)
    {
        if(FMath::Abs(X-C.X)<104&&FMath::Abs(Y-C.Base)<130) Hurt(11,nullptr);
        return;
    }
    for(int32 I=0;I<4;I++)
    {
        FSpireShot S{{C.X+Way*(14.+I*6),C.Base-12.-C.Tall*(.2+I*.2)},{(12.5+I%2*1.6)*Way,-1.2+I*.7},true,15,34};
        S.Kind=ESpireShot::Shard; S.Turn=I*3;
        Splinters.Add(S);
    }
}
void ASpireController::CutFruit(FSpireFruit& F)
{
    if(F.State) return;
    F.State=1; F.Time=0;
    Sfx(ESpireSound::Downfall,F.Pos.X); Shake=FMath::Max(Shake,5.f);
    Fx.Ring(F.Pos,FruitPull*2,20,30,SpireRgb(0xffc06a)); Fx.Flash(F.Pos,240,14,SpireRgb(0xff9a4a)); Fx.Sparks(F.Pos,0,20,1,SpireRgb(0xffe08a));
}
bool ASpireController::Sweep(FVector2f At,float HalfX,float HalfY,int32 Way)
{
    bool bBroke=false;
    for(FSpireCrystal& C:Crystals)
    {
        if(C.bGone||C.Time<14||FMath::Abs(C.X-At.X)>HalfX+CrystalHalf*.6f) continue;
        if(At.Y+HalfY<CrystalTop(C)||At.Y-HalfY>C.Base) continue;
        Smash(C,Way,false); bBroke=true;
    }
    for(FSpireFruit& F:Fruits)
        if(!F.State&&FMath::Abs(F.Pos.X-At.X)<HalfX+22&&FMath::Abs(F.Pos.Y-At.Y)<HalfY+24) CutFruit(F);
    return bBroke;
}
void ASpireController::CutShadow(FSpireEnemy& E)
{
    E.bBare=true;
    Shade=E.bTwin?4:E.Kind+1;
    E.Stun=FMath::Max(E.Stun,E.Kind==3?14:36); E.Wind=0;
    Freeze=FMath::Max(Freeze,5); Shake=FMath::Max(Shake,5.f);
    Fx.Smoke({E.X,E.Y-10},-Face,14,SpireRgb(0x1a1030,.95f)); Fx.Ring({E.X,E.Y-20},18,150,14,SpireRgb(0xc8a8ff));
    Fx.Beam({E.X-46,E.Y-3},{E.X+46,E.Y-3},4,14,SpireRgb(0xe8d8ff));
    Label(E.X,E.Y-100,TEXT("SHADOW TAKEN"),0xd8c0ff,2.2f);
    Sfx(ESpireSound::Snip,E.X);
}
bool ASpireController::WearShadow()
{
    if(!Shade||Roll||Dash) return false;
    const int32 Which=Shade;
    Shade=0; Casting=22;
    Fx.Smoke({X,Y-24},0,12,SpireRgb(0x1a1030,.95f)); Fx.Flash({X,Y-28},220,10,SpireRgb(0x9a6aff));
    Sfx(ESpireSound::Shade,X);
    if(Which==1)
    {
        // The peg's pounce.
        Dash=9; DashFrom=X; V=0; Swing=0; bDive=false; Safe=FMath::Max(Safe,18);
        for(FSpireEnemy& E:Enemies) { E.bCut=false; if(E.HP>0&&(E.X-X)*Face>-20&&(E.X-X)*Face<250&&Gap(E,Y)<64) Hit(E,26,true,1.2f); }
        return true;
    }
    // The shirt's spin takes everyone close by; a guardian's shadow brings its whole weight down.
    const float Reach=Which==2?170.f:Which==3?260.f:210.f;
    const int32 Damage=Which==2?44:Which==3?90:60;
    Shake=FMath::Max(Shake,Which==3?14.f:8.f); Punch=FMath::Max(Punch,.03f);
    Fx.Ring({X,Y-28},24,Reach*2,18,SpireRgb(0xc8a8ff)); Fx.Dust({X,Y},0,18,1.6f);
    for(FSpireEnemy& E:Enemies)
        if(FMath::Abs(E.X-X)<Reach&&Gap(E,Y)<120) { Hit(E,Damage,true,1.4f); E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?16:60); }
    return true;
}
void ASpireController::PatchMove()
{
    // What Bastian learns from the newer guardians.
    const float Ahead=X+110*Face;
    if(Patch==4)
    {
        // The Stationmaster's blow, now and again late.
        const FVector2f At(Ahead,Y);
        for(FSpireEnemy& E:Enemies) if(FMath::Abs(E.X-At.X)<130&&Gap(E,Y)<90) Hit(E,30,true,1.3f);
        Fx.Ring(At,20,240,16,SpireRgb(0xffb04a)); Fx.Dust(At,0,16,1.6f); Shake=FMath::Max(Shake,8.f);
        AddLate(At,130,34,75,true); AddLate(At,130,34,LateLength,true);
    }
    else if(Patch==5)
    {
        RaiseCrystal(Ahead,FloorUnder(Ahead,Y-6),70,false);
        for(int32 I=0;I<6;I++) { FSpireShot S{{X+20*Face,Y-16.-I*8},{(12.+I%2)*Face,-1.6+I*.6},true,16,36}; S.Kind=ESpireShot::Shard; S.Turn=I*2; Shots.Add(S); }
    }
    else if(Patch==6)
    {
        FSpireFruit F{FVector2f(X+150*Face,Y-120)};
        F.bThrown=true; CutFruit(F); Fruits.Add(F);
    }
    else
    {
        const int32 Mine=Shade;
        Shade=3; WearShadow(); Shade=Mine;
    }
}

void ASpireController::CarryPlayer()
{
    if(Leap) --Leap;
    bFloating=false;
    if(OnChain) { bOnEcho=false; return; }
    if(const FSpirePast* E=Echo())
    {
        if(bOnEcho&&bGround&&!JumpBuffer) { X=FMath::Clamp(X+E->Pos.X-EchoWas.X,RoomLow(),RoomHigh()); Y=E->Pos.Y-54; }
        EchoWas=E->Pos;
    }
    if(bGround) for(const FSpireCrystal& C:Crystals)
        if(!C.bGone&&C.Time<=CrystalRise&&FMath::Abs(X-C.X)<CrystalHalf+6&&Y>CrystalTop(C)-1&&Y<=C.Base+2) { Y=CrystalTop(C); V=0; }
    if(Leap||bDive||Dash) return;
    for(const FSpireFruit& F:Fruits)
    {
        if(F.State!=1) continue;
        const FVector2f D=F.Pos-FVector2f(X,Y-30);
        const float Far=D.Size();
        if(Far>FruitPull) continue;
        // Down is wherever the fruit is, with enough drag to settle beside it.
        bFloating=true;
        V=(V+D.Y/FMath::Max(Far,40.f)*.8f)*.94f;
        if(FMath::Abs(D.X)>36) Push+=FMath::Sign(D.X)*.42f;
        Jumps=2; Grace=0; Rush=0;
        break;
    }
}
void ASpireController::LandOnRealm(float Old,float& Fall)
{
    bOnEcho=false;
    if(OnChain||V<0) return;
    const bool bLetDown=KeyDown(EKeys::S)||KeyDown(EKeys::Down);
    auto Stand=[&](float Top){ Y=Top; V=0; Grace=7; Jumps=2; bGround=true; };
    for(const FSpireCrystal& C:Crystals)
    {
        if(C.bGone||C.Time>=CrystalLife||FMath::Abs(X-C.X)>CrystalHalf+6) continue;
        const float Top=CrystalTop(C);
        if(Old<=Top+1&&Y>=Top) Stand(Top);
    }
    if(const FSpirePast* E=Echo())
    {
        const float Top=E->Pos.Y-54;
        if(!bLetDown&&FMath::Abs(X-E->Pos.X)<30&&Old<=Top+FMath::Max(1.f,V+2)&&Y>=Top&&!(bGround&&Y<Top+1)) { Stand(Top); bOnEcho=true; }
    }
    if(V>1&&!bGround) for(const FVector& L:Lines)
        if(X>=L.X&&X<=L.X+L.Z&&Old<=L.Y&&Y>=L.Y&&(!bLetDown||bDive))
        {
            // Washing lines throw whoever lands on them back up.
            Y=L.Y; V=bDive?-17.5f:-14.5f; Fall=0; Jumps=2; bDive=false; Grace=0;
            Sfx(ESpireSound::Twang,X); Fx.Ring({X,Y},14,120,12,SpireRgb(0xf0e8ff)); Fx.Dust({X,Y},0,6,1);
            break;
        }
}

void ASpireController::Blow(FSpireEnemy& E,float AtX,float Reach,int32 Damage,bool bBig)
{
    const FVector2f At(AtX,E.Y-4);
    const FLinearColor Tone=SpireRgb(SpireRealmInfo(E.Look).Tone);
    E.Recover=22;
    Sfx(bBig?ESpireSound::BossSlam:ESpireSound::Swing,AtX,1,bBig?1.f:.85f);
    if(bBig)
    {
        Shake=FMath::Max(Shake,9.f); ShakeAt=FVector2f(0,9);
        Fx.Dust(At,0,18,1.8f); Fx.Sparks(At,0,22,1,Tone); Fx.Ring(At,20,Reach*2,14,Tone); Fx.Flash(At,180,9,Tone);
    }
    if(E.Look==SpireRealm::Station&&E.Kind==3)
    {
        AddLate(At,Reach,Damage-4,LateLength,false);
        if(E.HP<E.Max/2) AddLate(At+FVector2f(150.f*E.Face,0),Reach*.8f,Damage-6,LateLength/2,false);
    }
    if(E.Charm)
    {
        for(FSpireEnemy& O:Enemies) if(&O!=&E&&O.HP>0&&FMath::Abs(O.X-AtX)<Reach&&FMath::Abs(O.Y-E.Y)<60) { bEcho=true; Hit(O,24,true,1); bEcho=false; break; }
        return;
    }
    if(FMath::Abs(X-AtX)<Reach&&FMath::Abs(Y-E.Y)<(bBig?96:56)) Hurt(Damage,&E);
}
bool ASpireController::StepNative(FSpireEnemy& E,float DX,float DY)
{
    if(StepLateKeeper(E,DX,DY)||StepWild(E,DX,DY)) return true;
    if(E.Look<SpireRealm::Station||E.Special) return false;
    auto Stride=[&E](float Pace){ E.X=FMath::Clamp(E.X+E.Face*Pace,E.Left,E.Right); E.Walk+=FMath::Abs(Pace); };
    auto Lob=[&](ESpireShot Kind,FVector2D From,FVector2D Speed,int32 Damage,int32 Life)
    {
        FSpireShot S{From,Speed,E.Charm>0,E.Charm?Damage*2:Damage,Life};
        S.Kind=Kind; Shots.Add(S);
    };
    const float Far=FMath::Abs(DX);
    const bool bNear=Far<Sight(560)&&FMath::Abs(DY)<300, bHurt=E.HP<E.Max/2;

    if(E.Rush)
    {
        --E.Rush;
        if(E.Look==SpireRealm::Station) { const float Before=E.X; E.X=FMath::Lerp(E.X,E.Aim,.2f); E.Walk+=FMath::Abs(E.X-Before); }
        else
        {
            // A pip at full tilt turns round at the ends of its run.
            if(E.X<=E.Left+1||E.X>=E.Right-1) E.Face=E.X<=E.Left+1?1:-1;
            Stride(6.4f);
            if(!E.Charm&&FMath::Abs(X-E.X)<27&&FMath::Abs(Y-E.Y)<34) { Hurt(11,&E); E.Rush=FMath::Min(E.Rush,8); }
            if(Ticks%5==0) Fx.Dust({E.X,E.Y},-E.Face,1,.8f);
        }
        if(!E.Rush) E.Cool=60;
        return true;
    }
    if(E.Kind==3)
    {
        if(E.Spell)
        {
            --E.Spell;
            const int32 T=E.Spell;
            if(E.Look==SpireRealm::Station&&T==40)
            {
                Train=TrainWarn+90; TrainWay=X>E.X?1:-1; TrainX=TrainWay>0?Cam-260:Cam+1220;
                Label(X,Y-104,TEXT("STAND CLEAR"),0xffc870,2.4f); Sfx(ESpireSound::Whistle,E.X,1.1f);
            }
            if(E.Look==SpireRealm::Hush&&(T==40||(E.Move==2&&(T==22||T==4))))
            {
                for(int32 S=-1;S<=1;S+=2) Lob(ESpireShot::Wave,{E.X+S*50.,E.Y-12.},{S*(5.4+(bHurt?1.:0.)),0},13,120);
                Sfx(ESpireSound::Toll,E.X); Fx.Ring({E.X,E.Y-60},20,260,18,SpireRgb(0xc8f0ff));
            }
            if(E.Look==SpireRealm::Orchard&&(T==40||(bHurt&&T==22)))
            {
                const double Air=52;
                Lob(ESpireShot::Fruit,{E.X+30.*E.Face,E.Y-110.},{(X+Vx*20-E.X)/Air,-6.5},8,150);
                Sfx(ESpireSound::Throw,E.X,1,.7f);
            }
            if(E.Look==SpireRealm::Orchard&&T==10&&bHurt&&Enemies.Num()+Arrivals.Num()<4)
            {
                FSpireEnemy Pip{E.X-60.f*E.Face,E.Y,1,30,30};
                Pip.Look=E.Look; Pip.Left=E.Left; Pip.Right=E.Right; Pip.bSeen=true; Pip.Cool=40;
                Arrivals.Add(Pip);
            }
            if(E.Look==SpireRealm::Laundry&&T==36)
            {
                bool bOut=false;
                for(const FSpireEnemy& O:Enemies) bOut|=O.bTwin&&O.HP>0;
                if(!bOut&&E.Move==2)
                {
                    // The player's own shadow gets up.
                    FSpireEnemy Twin{X-70.f*Face,E.Y,0,70+10*Depth,70+10*Depth};
                    Twin.Look=E.Look; Twin.bTwin=Twin.bSeen=true; Twin.Left=E.Left; Twin.Right=E.Right; Twin.Cool=60; Twin.Face=Face;
                    Twin.X=Twin.OldX=FMath::Clamp(Twin.X,E.Left,E.Right);
                    Arrivals.Add(Twin);
                    Label(X,Y-104,TEXT("YOUR SHADOW IS HERS"),0xd8c0ff,2.4f);
                    Fx.Smoke({X,Y-6},0,18,SpireRgb(0x1a1030,.95f)); Fx.Beam({E.X,E.Y-60},{X,Y-4},5,22,SpireRgb(0xc8a8ff));
                    Sfx(ESpireSound::Snip,X,1.2f,.7f);
                }
                else
                {
                    for(int32 I=0;I<(bHurt?3:2);I++) Lob(ESpireShot::Wave,{E.X+(60.-I*70)*E.Face,E.Y-12.},{5.8*E.Face,0},13,130);
                    Sfx(ESpireSound::Snip,E.X,1,.6f);
                }
            }
            if(!T) E.Cool=bHurt?34:50;
            return true;
        }
        if(E.Wind)
        {
            if(!--E.Wind)
            {
                Blow(E,E.X+84*E.Face,118,24,true);
                E.Cool=bHurt?34:46; ++E.Turn;
                if(E.Look==SpireRealm::Hush) for(int32 I=0;I<(bHurt?3:2);I++) RaiseCrystal(FMath::Clamp(E.X+(150.f+I*120)*E.Face,E.Left,Gate-60),E.Y,60,true);
            }
            return true;
        }
        if(!bNear) return true;
        E.Face=DX>=0?1:-1;
        if(!E.Cool)
        {
            if(Far<150&&FMath::Abs(DY)<120&&E.Turn%3!=2) E.Wind=E.Long=bHurt?23:30;
            else { E.Spell=62; E.Move=E.Turn%2?2:1; ++E.Turn; if(E.Look==SpireRealm::Laundry&&E.Turn<4) E.Move=2; }
        }
        else if(Far>96&&!E.Recover) Stride(E.Look==SpireRealm::Laundry?1.3f:1.7f);
        return true;
    }
    if(E.Wind)
    {
        if(--E.Wind) return true;
        E.Cool=55;
        const int32 Way=E.Face;
        if(E.bTwin) { Blow(E,E.X+46*Way,54,12,false); E.Cool=34; return true; }
        switch(E.Look*2+E.Kind)
        {
        case SpireRealm::Station*2:
            if(!E.Move) { Blow(E,E.X+44*Way,58,13,false); break; }
            E.Recover=22; E.Cool=80;
            Lob(ESpireShot::Case,{E.X+20.*Way,E.Y-74.},{FMath::Clamp(double(DX)/46,-8.,8.),-4.6},13,140);
            Sfx(ESpireSound::Throw,E.X,1,.8f);
            break;
        case SpireRealm::Station*2+1:
            // The blow is there already; the rest of them catches up.
            Fx.Beam({E.X,E.Y-34},{E.Aim,E.Y-30},7,14,SpireRgb(0xffc870)); Fx.Ring({E.Aim,E.Y-26},16,120,12,SpireRgb(0xffc870));
            Blow(E,E.Aim,48,14,false);
            E.Rush=24;
            break;
        case SpireRealm::Hush*2:
            Blow(E,E.X+(E.Move?0:44)*Way,E.Move?20:60,12,false);
            if(E.Move) for(FSpireCrystal& C:Crystals) if(!C.bFoe&&C.Time>14&&FMath::Abs(C.X-E.X)<150&&FMath::Abs(C.Base-E.Y)<40) Smash(C,Way,true);
            break;
        case SpireRealm::Hush*2+1:
            for(int32 S=-1;S<=1;S+=2) Lob(ESpireShot::Wave,{E.X+S*30.,E.Y-12.},{S*4.6,0},12,96);
            Sfx(ESpireSound::Toll,E.X,.8f,1.3f); Fx.Ring({E.X,E.Y-34},20,190,18,SpireRgb(0xc8f0ff));
            E.Recover=22; E.Cool=105;
            break;
        case SpireRealm::Orchard*2:
            if(!E.Move) { Blow(E,E.X+66*Way,66,13,false); break; }
            E.Recover=22;
            for(FSpireFruit& F:Fruits) if(!F.State&&FMath::Abs(F.Pos.X-E.X)<150) { CutFruit(F); break; }
            break;
        case SpireRealm::Orchard*2+1:
            E.Rush=58; Sfx(ESpireSound::Roll,E.X);
            break;
        case SpireRealm::Laundry*2:
            E.Push=11.f*Way; Blow(E,E.X+58*Way,56,13,false);
            Fx.Dust({E.X,E.Y},-Way,5,1);
            break;
        default:
            Blow(E,E.X,116,13,false); Fx.Ring({E.X,E.Y-30},30,230,12,SpireRgb(0xf0e8ff));
            break;
        }
        return true;
    }
    if(!bNear) return true;
    if(!E.bSeen) { E.bSeen=true; E.Alert=40; Sfx(ESpireSound::Alert,E.X); }
    E.Face=DX>=0?1:-1;
    if(E.Recover) return true;
    const bool bLevel=FMath::Abs(DY)<70;
    auto Ready=[&E](int32 For,int32 Move){ E.Wind=E.Long=For; E.Move=Move; };
    if(E.bTwin) { if(Far<78&&bLevel&&!E.Cool) Ready(17,0); else if(Far>52) Stride(3.3f); return true; }
    switch(E.Look*2+E.Kind)
    {
    case SpireRealm::Station*2:
        if(!E.Cool&&Far<86&&bLevel) Ready(24,0);
        else if(!E.Cool&&Far>130&&Far<430) Ready(36,1);
        else if(Far>210||(Far>50&&Far<120)) Stride(1.35f);
        break;
    case SpireRealm::Station*2+1:
        if(!E.Cool&&Far<270&&bLevel) { Ready(30,0); E.Aim=FMath::Clamp(E.X+DX,E.Left,E.Right); }
        else if(Far>120) Stride(1.9f);
        break;
    case SpireRealm::Hush*2:
    {
        bool bCrystal=false;
        for(const FSpireCrystal& C:Crystals) bCrystal|=!C.bGone&&!C.bFoe&&C.Time>14&&FMath::Abs(C.X-E.X)<110&&FMath::Abs(C.Base-E.Y)<40;
        if(!E.Cool&&bCrystal) Ready(28,1);
        else if(!E.Cool&&Far<88&&bLevel) Ready(23,0);
        else if(Far>48) Stride(2.2f);
        break;
    }
    case SpireRealm::Hush*2+1:
        if(!E.Cool&&Far<440) Ready(42,0); else if(Far>240) Stride(1);
        break;
    case SpireRealm::Orchard*2:
    {
        bool bRipe=false;
        for(const FSpireFruit& F:Fruits) bRipe|=!F.State&&FMath::Abs(F.Pos.X-E.X)<130&&FMath::Abs(F.Pos.X-X)<FruitPull*.8f&&FMath::Abs(F.Pos.Y-Y)<FruitPull;
        if(!E.Cool&&Far<118&&bLevel) Ready(26,0);
        else if(!E.Cool&&bRipe) Ready(34,1);
        else if(Far>90) Stride(1.9f);
        break;
    }
    case SpireRealm::Orchard*2+1:
        if(!E.Cool&&Far<360&&bLevel) Ready(28,0); else if(Far>150) Stride(1.6f);
        break;
    case SpireRealm::Laundry*2:
        if(!E.Cool&&Far<116&&bLevel) Ready(22,0); else if(Far>50) Stride(2.5f);
        break;
    default:
        if(!E.Cool&&Far<104&&bLevel) Ready(30,0); else if(Far>60) Stride(2);
        break;
    }
    return true;
}

void ASpireController::StepRealm()
{
    // Station: write this moment down, then let the one from three seconds ago act.
    if(Realm()==SpireRealm::Station)
    {
        FSpirePast Moment{FVector2f(X,Y),ESpireClip::Idle,0,Face,EchoDamage,EchoReach};
        Pose(Moment.Clip,Moment.Alpha);
        if(Past.Num()<PastLength) Past.Add(Moment);
        else { Past[PastAt]=Moment; PastAt=(PastAt+1)%PastLength; }
        const FSpirePast* E=Echo();
        if(E&&E->Damage)
        {
            bEcho=true;
            const FSpirePast Then=*E;
            for(FSpireEnemy& O:Enemies)
                if(O.HP>0&&(O.X-Then.Pos.X)*Then.Face>-24&&FMath::Abs(O.X-Then.Pos.X)<Then.Reach+(O.Kind==3?14:0)&&FMath::Abs(O.Y-Then.Pos.Y)<72) Hit(O,FMath::Max(1,Then.Damage*3/5),true,.7f);
            bEcho=false;
            Sfx(ESpireSound::Late,Then.Pos.X,.8f);
            Fx.Ring(Then.Pos+FVector2f(Then.Face*Then.Reach*.5f,-30),14,Then.Reach*1.2f,11,SpireRgb(0x8ad8ff,.8f));
        }
    }
    EchoDamage=0;
    for(FSpireLate& L:Lates)
    {
        if(--L.Time) continue;
        Fx.Dust(L.Pos,0,14,1.6f); Fx.Ring(L.Pos,20,L.Reach*2,14,SpireRgb(0x8ad8ff)); Fx.Flash(L.Pos,200,9,SpireRgb(0xffb04a));
        Shake=FMath::Max(Shake,8.f); ShakeAt=FVector2f(0,8);
        Sfx(ESpireSound::BossSlam,L.Pos.X,.8f,1.25f);
        if(!L.bFriendly) { if(FMath::Abs(X-L.Pos.X)<L.Reach&&FMath::Abs(Y-L.Pos.Y)<80) Hurt(L.Damage,nullptr); continue; }
        bEcho=true;
        for(FSpireEnemy& O:Enemies) if(FMath::Abs(O.X-L.Pos.X)<L.Reach&&FMath::Abs(O.Y-L.Pos.Y)<90) Hit(O,L.Damage,true,1.2f);
        bEcho=false;
    }
    Lates.RemoveAll([](const FSpireLate& L){ return L.Time<=0; });
    if(Train)
    {
        --Train;
        if(Train>=90) { if(Train%16==0) Sfx(ESpireSound::Clink,X,.9f,Train%32?1.f:.8f); }
        else
        {
            if(Train==89) Sfx(ESpireSound::Express,Cam+480,1.2f);
            const float From=TrainX;
            TrainX+=TrainWay*31.f;
            Shake=FMath::Max(Shake,5.f);
            // Its nose does the damage, and so does everything behind it for as long as it takes to pass.
            const float Tail=TrainX-TrainWay*560.f, Low=FMath::Min(TrainX,Tail), High=FMath::Max(TrainX,Tail);
            if(X>Low&&X<High&&Y>Floor0-64&&TierAt(Y)==0&&FMath::Abs(TrainX-X)<620) Hurt(22,nullptr);
            for(FSpireEnemy& O:Enemies) if(O.Kind!=3&&O.HP>0&&TierAt(O.Y)==0&&O.Y>Floor0-10&&(O.X-From)*(O.X-TrainX)<=0) Hit(O,60,true,1.6f);
        }
    }

    // Hush.
    Shots.Append(Splinters); Splinters.Reset();
    for(FSpireCrystal& C:Crystals)
    {
        if(C.bGone) continue;
        ++C.Time;
        if(C.Time==CrystalLife) { C.bGone=true; Fx.Sparks({C.X,C.Base-C.Tall*.5f},0,12,.7f,SpireRgb(0xe8fbff)); continue; }
        if(C.Time<CrystalRise) continue;
        for(FSpireEnemy& E:Enemies)
        {
            if(E.HP<=0||FMath::Abs(E.Y-C.Base)>20) continue;
            // Guardians walk straight through; the rest are held back.
            const float Side=E.OldX<C.X?-1.f:1.f, Edge=C.X+Side*(CrystalHalf+12);
            if((E.X-Edge)*Side>=0) continue;
            if(E.Kind==3) { if(!C.bFoe||FMath::Abs(E.X-C.X)<30) { C.bGone=true; Fx.Sparks({C.X,C.Base-30},0,20,1,SpireRgb(0xd8f6ff)); Sfx(ESpireSound::Smash,C.X,.6f); break; } }
            else E.X=FMath::Clamp(Edge,E.Left,E.Right);
        }
    }
    Crystals.RemoveAll([](const FSpireCrystal& C){ return C.bGone; });

    // Orchard.
    for(FSpireFruit& F:Fruits)
    {
        if(!F.State) continue;
        ++F.Time;
        const int32 Life=F.bThrown?150:FruitLife;
        if(F.State==2) { if(F.Time>=FruitGrow) { F.State=F.Time=0; } continue; }
        if(F.Time%20==0) Fx.Ring(F.Pos,FruitPull*1.7f,24,24,SpireRgb(0xffb45a,.55f));
        if(F.Time<Life) continue;
        F.State=2; F.Time=0;
        Fx.Sparks(F.Pos,0,26,1.2f,SpireRgb(0xffd88a)); Fx.Flash(F.Pos,220,10,SpireRgb(0xffa050)); Sfx(ESpireSound::Smash,F.Pos.X,.7f,.6f);
        if(F.bThrown&&FMath::Abs(X-F.Pos.X)<96&&FMath::Abs(Y-30-F.Pos.Y)<96) Hurt(15,nullptr);
    }
    Fruits.RemoveAll([](const FSpireFruit& F){ return F.bThrown&&F.State==2; });
    for(FSpireEnemy& E:Enemies)
    {
        if(E.HP<=0||E.Kind==3) continue;
        const FSpireFruit* Near=nullptr;
        // Pickers know how to hold on.
        if(!(E.Look==SpireRealm::Orchard&&E.Kind==0))
            for(const FSpireFruit& F:Fruits) if(F.State==1&&(F.Pos-FVector2f(E.X,E.Y-30)).Size()<FruitPull) { Near=&F; break; }
        if(Near)
        {
            if(!E.bAloft) { E.bAloft=true; E.Home=E.Y; }
            E.Rise=0; E.Wind=E.Rush=0; E.Stun=FMath::Max(E.Stun,6);
            E.X=FMath::Clamp(FMath::Lerp(E.X,Near->Pos.X+((E.Max+int32(E.Home))%5-2)*17.f,.05f),E.Left,E.Right);
            E.Y=FMath::Lerp(E.Y,FMath::Min(E.Home,Near->Pos.Y+38+(E.Max%3)*12.f),.06f);
        }
        else if(E.bAloft)
        {
            E.Rise+=.62f; E.Y+=E.Rise;
            if(E.Y<E.Home) { E.Stun=FMath::Max(E.Stun,4); continue; }
            E.Y=E.Home; E.bAloft=false;
            Fx.Dust({E.X,E.Y},0,12,1.4f); Sfx(ESpireSound::Slam,E.X,.7f);
            bEcho=true; Hit(E,FMath::RoundToInt(E.Rise*2.6f),true,1); bEcho=false;
            E.Stun=FMath::Max(E.Stun,46); E.Rise=0;
        }
    }

    // Laundry: rolling through a foe takes its shadow.
    if(Realm()==SpireRealm::Laundry&&(Roll||Dash))
        for(FSpireEnemy& E:Enemies) if(E.HP>0&&!E.bBare&&FMath::Abs(E.X-X)<36&&Gap(E,Y)<60) { CutShadow(E); break; }
}
