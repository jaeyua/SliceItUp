#include "Spire.h"
#include "SpirePaint.h"

// Ten climbers from further down the road. Three of them have another shape to turn into; the rest leave something
// standing in the room that goes on working after they have moved on.

namespace
{
    constexpr uint32 Brass=0xffa030, Fuse=0xff7a3c, Bell=0x8aa4ff, Moss=0xa8c868, Dye=0xe83868, Lamp=0xffd070, Oak=0xffc060, Tram=0x60e8b0, Moth=0xffe0a0, Wax=0x98f070;
    constexpr int32 GreatWait=140;
    /** Whether a frame of the 36 in an ultimate's sheet is one on which something lands. Counts the blows before it. */
    int32 BlowOn(int32 Who,int32 Frame)
    {
        static const int32 Delphine[]={5,7,10,13,15,18,21,24,28}, Oren[]={15,18,22,25}, Cochi[]={20,27}, Iko[]={20,22,25}, Dagny[]={9,11,13,15,17,19,21,25}, Anselm[]={12,17,22,27}, Halloran[]={5,24}, Turning[]={25};
        auto Find=[Frame](const int32* List,int32 Num){ for(int32 I=0;I<Num;I++) if(List[I]==Frame) return I; return -1; };
        switch(Who)
        {
        case SpireHero::Delphine: return Find(Delphine,9);
        case SpireHero::Oren: return Find(Oren,4);
        case SpireHero::Cochi: return Find(Cochi,2);
        case SpireHero::Iko: return Find(Iko,3);
        case SpireHero::Dagny: return Find(Dagny,8);
        case SpireHero::Anselm: return Find(Anselm,4);
        case SpireHero::Halloran: return Find(Halloran,2);
        case SpireHero::Gil: case SpireHero::Saffi: case SpireHero::Wren: return Find(Turning,1);
        default: return -1;
        }
    }
}
bool ASpireController::Turns(int32 Who) { return Who==SpireHero::Gil||Who==SpireHero::Saffi||Who==SpireHero::Wren; }
void ASpireController::Plant(int32 Kind,FVector2f At,int32 Way,int32 Time) { FSpirePlant S; S.Kind=Kind; S.Pos=At; S.Face=Way; S.Time=S.Long=Time; Plants.Add(S); }
int32 ASpireController::Around(FVector2f At,float Wide,float Tall,int32 Damage,float Power,int32 Stun)
{
    // Everything these ten leave behind strikes through here. It never counts as the hero's own hand.
    int32 Struck=0;
    const bool bWas=bEcho; bEcho=true;
    for(int32 I=0;I<Enemies.Num();I++)
    {
        FSpireEnemy& E=Enemies[I];
        if(E.HP<=0||FMath::Abs(E.X-At.X)>Wide||Gap(E,At.Y)>Tall) continue;
        ++Struck;
        Hit(E,Damage,true,Power);
        if(Stun&&E.HP>0) { E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?Stun/5:Stun); }
    }
    bEcho=bWas;
    return Struck;
}
void ASpireController::TemperNine(FSpireHeroInfo& Me,bool bLast)
{
    if(Devil)
    {
        Me.Damage=24; Me.Finisher=16; Me.Reach=150; Me.Time=18; Me.Cool=17; Me.bPierce=true; Me.Power=1.3f;
        return;
    }
    switch(Hero())
    {
    case SpireHero::Gil:
        // A wound spring makes quick hands.
        Me.Time-=Wound/4; Me.Cool-=Wound/4;
        break;
    case SpireHero::Cochi:
        // Mallet, comb, hook: a different tool every time.
        if(Combo==0) { Me.Damage+=6; Me.bPierce=true; }
        else if(Combo==1) Me.Reach+=44;
        break;
    default: break;
    }
}
int32 ASpireController::BearNine(int32 Damage)
{
    if(Devil) return FMath::Max(1,Damage*11/20);
    if(Court) { Court=FMath::Max(0,Court-120); Fx.Ring({X,Y-34},40,190,14,SpireRgb(Moth)); Sfx(ESpireSound::Block,X,1,1.5f); return FMath::Max(1,Damage/4); }
    return Damage;
}
void ASpireController::NineLanded(FSpireEnemy& E,int32 Damage)
{
    const FVector2f At(E.X,E.Y-(E.Kind==3?56.f:32.f));
    const bool bThird=Combo==2&&Swing==SwingMax;
    if(Devil) { if(Hero()==SpireHero::Saffi) { Fx.Sparks(At,0,18,1.3f,SpireRgb(Ticks%2?Fuse:0x6ae0ff)); } return; }
    switch(Hero())
    {
    case SpireHero::Gil:
        if(Wound<WoundFull&&++Wound==WoundFull) { Label(X,Y-90,TEXT("FULLY WOUND"),Brass,1.8f); Sfx(ESpireSound::Clink,X,.9f,.7f); }
        break;
    case SpireHero::Saffi:
        if(bThird) { Fx.Sparks(At,0,22,1.2f,SpireRgb(0x6ae0ff)); Fx.Ring(At,10,130,12,SpireRgb(Fuse)); Around({E.X,E.Y},72,60,9,.6f); }
        break;
    case SpireHero::Delphine:
        if(bThird) Plant(SpirePlant::Chime,At,Face,30);
        break;
    case SpireHero::Dagny:
        // One guest is shown into the next.
        if(bThird) { bEcho=true; for(FSpireEnemy& O:Enemies) if(&O!=&E&&O.HP>0&&(O.X-E.X)*Face>-20&&FMath::Abs(O.X-E.X)<96&&FMath::Abs(O.Y-E.Y)<50) { Hit(O,12,true,1.2f); O.Stun=FMath::Max(O.Stun,O.Kind==3?6:26); } bEcho=false; }
        break;
    case SpireHero::Anselm:
        if(++E.Punched>=5) { E.Punched=0; Label(E.X,E.Y-(E.Kind==3?150.f:104.f),TEXT("TICKET EXPIRED"),Tram,1.9f); Fx.Ring(At,16,150,13,SpireRgb(Tram)); bEcho=true; Hit(E,30,true,1.2f); bEcho=false; }
        break;
    case SpireHero::Cochi:
        if(Combo==2&&E.Kind!=3) E.Pull=X+46*Face;
        break;
    default: break;
    }
}
void ASpireController::NineFell(const FSpireEnemy& E)
{
    if(E.Elite) ++Beaten;
    if(Hero()!=SpireHero::Wren) return;
    if(E.Kind==3)
    {
        bCandle=true; Label(E.X,E.Y-170,TEXT("GRAVE CANDLE"),Wax,2.3f); Fx.Ring({E.X,E.Y-30},20,240,22,SpireRgb(Wax));
        return;
    }
    if(E.bTwin||E.Special==SpireSpecial::Clapper) return;
    FSpireBody B; B.Pos={E.X,E.Y}; B.Kind=E.Kind; B.Look=E.Look; B.Special=E.Special; B.bElite=E.Elite!=0; B.Time=1500;
    while(Bodies.Num()>=12) Bodies.RemoveAt(0);
    Bodies.Add(B);
    if(Devil) RaiseDead(1);
}
int32 ASpireController::RaiseDead(int32 Most)
{
    // The nearest answer first. Five ordinary ones and a single elite can stand at once: what a phone can still draw.
    int32 Up=0;
    while(Up<Most)
    {
        int32 Plain=0, Elites=0, Best=-1; float Near=520;
        for(const FSpireAlly& G:Allies) if(G.bRaised) { if(G.bElite) ++Elites; else ++Plain; }
        for(int32 I=0;I<Bodies.Num();I++)
        {
            const float D=FMath::Abs(Bodies[I].Pos.X-X)+FMath::Abs(Bodies[I].Pos.Y-Y);
            if(D<Near&&(Bodies[I].bElite?Elites<1:Plain<5)) { Near=D; Best=I; }
        }
        if(Best<0) break;
        const FSpireBody B=Bodies[Best];
        Bodies.RemoveAt(Best);
        FSpireAlly G{B.Pos,bCandle?1440:720};
        G.bRaised=true; G.bElite=B.bElite; G.Kind=B.Kind; G.Look=B.Look; G.Special=B.Special; G.Rising=60; G.Full=G.Life;
        Allies.Add(G); ++Up;
        Fx.Dust(B.Pos,0,10,1.3f); Fx.Ring(B.Pos-FVector2f(0,24),14,110,16,SpireRgb(Wax));
    }
    if(Up) bCandle=false;
    return Up;
}
bool ASpireController::NineSkill()
{
    const FVector2f Chest(X,Y-30);
    if(Devil)
    {
        // The great move of whatever they have become.
        Great=GreatLength; Bolt=GreatWait; Swing=0;
        if(Hero()==SpireHero::Gil) { Rush=Face*13.f; Safe=FMath::Max(Safe,26); }
        if(Hero()==SpireHero::Wren) RaiseDead(6);
        Sfx(ESpireSound(int32(ESpireSound::SkillRen)+Hero()),X,1.2f,.6f);
        return false;
    }
    switch(Hero())
    {
    case SpireHero::Gil:
        Spin=30+3*Wound; Wound=0; Swing=0; Push+=Face*4;
        break;
    case SpireHero::Saffi:
        Plant(SpirePlant::Rocket,{X+34*Face,FloorUnder(X+34*Face,Y-2)},Face,46);
        break;
    case SpireHero::Delphine:
    {
        // Through the nearest one ahead and out on the far side.
        int32 Best=-1; float Near=280;
        for(int32 I=0;I<Enemies.Num();I++) { const float D=(Enemies[I].X-X)*Face; if(Enemies[I].HP>0&&D>-10&&D<Near&&FMath::Abs(Enemies[I].Y-Y)<74) { Near=D; Best=I; } }
        const float From=X; float To=Best>=0?Enemies[Best].X+62*Face:X+190*Face;
        To=FMath::Clamp(To,RoomLow(),RoomHigh());
        while((To-From)*Face>12&&(InRock(To,Y)||InRock((To+From)*.5f,Y))) To-=12*Face;
        X=OldX=To; Safe=FMath::Max(Safe,18); V=FMath::Min(V,0.f);
        Fx.Beam({From,Y-32},{To,Y-32},4,16,SpireRgb(Bell)); Fx.Ring({From,Y-32},14,90,12,SpireRgb(Bell));
        for(int32 K=0;K<3;K++) Plant(SpirePlant::Chime,{FMath::Lerp(From,To,.3f+.3f*K),Y-32},Face,20+K*6);
        break;
    }
    case SpireHero::Oren:
        Plant(SpirePlant::Teeth,{X,Y},Face,42); Shake=FMath::Max(Shake,7.f); ShakeAt=FVector2f(0,7);
        break;
    case SpireHero::Cochi:
        if(HP>6) { HP-=6; Label(X,Y-88,TEXT("-6"),Dye,1.8f); }
        for(int32 K=0;K<5;K++) Plant(SpirePlant::Spike,{X+(44+K*40)*Face,FloorUnder(X+(44+K*40)*Face,Y-2)},Face,8+K*4);
        break;
    case SpireHero::Iko:
    {
        const int32 Kind[]={SpirePlant::Heron,SpirePlant::Boar,SpirePlant::Hare};
        Plant(Kind[Puppet],{X+24*Face,Kind[Puppet]==SpirePlant::Heron?Y-52:Y},Face,80);
        PaperOut=Puppet; Puppet=(Puppet+1)%3;
        break;
    }
    case SpireHero::Dagny:
        Plant(SpirePlant::Wardrobe,{X+20*Face,Y-60},Face,190);
        break;
    case SpireHero::Anselm:
    {
        FSpirePlant* Stop=nullptr;
        for(FSpirePlant& S:Plants) if(S.Kind==SpirePlant::Stop) Stop=&S;
        if(!Stop)
        {
            Plant(SpirePlant::Stop,{X,Y},Face,420); Bolt=18; Casting=22;
            Sfx(ESpireSound::Clink,X,.9f,1.2f); Label(X,Y-88,TEXT("STOP SET"),Tram,1.6f);
            return false;
        }
        const FVector2f From(X,Y), To=Stop->Pos;
        Stop->Time=0;
        const float Mid=(From.X+To.X)*.5f, Half=FMath::Abs(From.X-To.X)*.5f+46;
        if(FMath::Abs(From.Y-To.Y)<90) Around({Mid,(From.Y+To.Y)*.5f},Half,86,32,1.2f,30); else Around(To,110,80,32,1.2f,30);
        X=OldX=To.X; Y=OldY=To.Y; V=0; OnChain=0; Safe=FMath::Max(Safe,24);
        Fx.Beam(From-FVector2f(0,30),To-FVector2f(0,30),7,20,SpireRgb(Tram)); Fx.Ring(To-FVector2f(0,30),20,190,16,SpireRgb(Tram));
        break;
    }
    case SpireHero::Halloran:
        Plant(SpirePlant::Dust,{X,Y-26},Face,200);
        break;
    case SpireHero::Wren:
        if(const int32 Up=RaiseDead(6)) Label(X,Y-98,FString::Printf(TEXT("%d ON SHIFT"),Up),Wax,2);
        else { Label(X,Y-92,TEXT("NOBODY TO RAISE"),0xa0b098,1.6f); Bolt=70; Casting=22; Around({X+46*Face,Y},70,60,20,1,20); Fx.Dust({X+40*Face,Y},0,10,1.2f); Sfx(ESpireSound::Slam,X,.7f,1.2f); return false; }
        break;
    default: return false;
    }
    return true;
}
void ASpireController::NineUltimate(int32 Blow)
{
    const FVector2f Here(X,Y);
    const int32 Way=Blow%2?-1:1;
    switch(Hero())
    {
    case SpireHero::Delphine:
        if(Blow<8) { Around(Here,320,130,11,.5f,20); for(int32 K=0;K<2;K++) { const float At=X+FMath::FRandRange(-250.f,250.f); Fx.Beam({At-70*Way,Y-14-K*30.f},{At+70*Way,Y-54+K*16.f},3,14,SpireRgb(K?0xffffff:Bell)); } }
        else { Around(Here,350,150,46,1.6f,40); Fx.Ring({X,Y-30},30,680,24,SpireRgb(Bell)); }
        break;
    case SpireHero::Oren:
        // One arm to begin with, one more for every elite beaten on the way here.
        if(Blow>FMath::Min(3,1+Beaten)) return;
        Around(Here,310,100,42,1.6f,50); Shake=FMath::Max(Shake,13.f); ShakeAt=FVector2f(0,13);
        for(int32 K=-3;K<=3;K++) Fx.Dust({X+K*86.f,Y},0,6,1.6f);
        Fx.Ring({X+90.f*Way,Y-8},20,360,18,SpireRgb(Moss)); Sfx(ESpireSound::Slam,X,1,.7f);
        break;
    case SpireHero::Cochi:
        { const int32 N=Around(Here,430,100,48,1.5f,40); HP=FMath::Min(MaxHealth(),HP+FMath::Min(12,3*N)); }
        for(int32 K=-4;K<=4;K++) { Fx.Sparks({X+K*96.f,Y-6},0,8,1.2f,SpireRgb(Dye)); Fx.Ring({X+K*96.f,Y-6},8,90,12+FMath::Abs(K)*2,SpireRgb(Dye,.7f)); }
        break;
    case SpireHero::Iko:
        { const int32 Kind[]={SpirePlant::Heron,SpirePlant::Boar,SpirePlant::Hare}; for(int32 S=-1;S<=1;S+=2) Plant(Kind[Blow],{X+30.f*S,Blow?Y:Y-52},S,80); }
        Around(Here,230,120,20,1,30);
        break;
    case SpireHero::Dagny:
        if(Blow<7)
        {
            // It finds somebody if it can.
            TArray<int32> Near;
            for(int32 I=0;I<Enemies.Num();I++) if(Enemies[I].HP>0&&FMath::Abs(Enemies[I].X-X)<430&&FMath::Abs(Enemies[I].Y-Y)<130) Near.Add(I);
            const float At=Near.Num()?Enemies[Near[FMath::RandHelper(Near.Num())]].X:X+FMath::FRandRange(-300.f,300.f);
            Fx.Beam({At,Y-260},{At,Y-20},26,9,SpireRgb(Oak,.6f)); Fx.Dust({At,Y},0,14,1.8f); Around({At,Y},84,90,22,1.2f,40); Shake=FMath::Max(Shake,6.f);
            Sfx(ESpireSound::Crunch,At,.8f,.7f);
        }
        else { Around({X+80*Face,Y},300,110,62,1.9f,90); Fx.Dust({X+80*Face,Y},0,30,2.4f); Fx.Ring({X+80*Face,Y-8},30,520,20,SpireRgb(Oak)); Shake=FMath::Max(Shake,17.f); ShakeAt=FVector2f(0,17); }
        break;
    case SpireHero::Anselm:
        Around(Here,720,110,28,1.4f,30); Shake=FMath::Max(Shake,9.f); ShakeAt=FVector2f(9*Face,0);
        Fx.Beam({X-520*Face,Y-30},{X+620*Face,Y-30},22,12,SpireRgb(Tram,.6f));
        break;
    case SpireHero::Halloran:
        if(!Blow) { for(FSpireShot& S:Shots) if(!S.Friendly) S.Life=0; Fx.Ring({X,Y-34},30,330,26,SpireRgb(Moth)); break; }
        Around(Here,270,140,50,1.4f,60); HP=FMath::Min(MaxHealth(),HP+18); Label(X,Y-104,TEXT("+18"),0x8affa0,2.3f); Court=CourtLength;
        Fx.Ring({X,Y-34},30,540,22,SpireRgb(Moth));
        break;
    case SpireHero::Gil: case SpireHero::Saffi: case SpireHero::Wren:
        Devil=DevilLength; Wound=0; Bolt=20; Around(Here,250,130,40,1.7f,60);
        Label(X,Y-150,Hero()==SpireHero::Gil?TEXT("THE BRASS HOUND"):Hero()==SpireHero::Saffi?TEXT("THE GRAND FINALE"):TEXT("THE WALKING OSSUARY"),SpireHeroInfo(Hero()).Tone,2.8f);
        Fx.Ring({X,Y-40},30,620,26,SpireRgb(SpireHeroInfo(Hero()).Tone)); Shake=FMath::Max(Shake,16.f);
        break;
    default: break;
    }
}
void ASpireController::NineFrame()
{
    // The ultimate's own pictures say when each blow lands.
    if(Hero()<SpireHero::Gil) return;
    const int32 Last=(UltLength-Ulting)*36/UltLength, Prior=(UltLength-Ulting-1)*36/UltLength;
    for(int32 F=Prior+1;F<=Last;F++)
    {
        const int32 Blow=BlowOn(Hero(),F);
        if(Blow<0) continue;
        if(!Blow) Unleash();
        NineUltimate(Blow);
    }
}
void ASpireController::StepPlants()
{
    using namespace SpirePlant;
    for(int32 I=0;I<Plants.Num();I++)
    {
        // What a plant does may add another, so work on a copy and put it back.
        FSpirePlant S=Plants[I];
        --S.Time; S.Old=S.Pos;
        const int32 Age=S.Long-S.Time;
        switch(S.Kind)
        {
        case Rocket:
            if(Ticks%3==0) Fx.Sparks({S.Pos.X,S.Pos.Y-4},0,2,.5f,SpireRgb(0xffd080));
            if(!S.Time)
            {
                Around(S.Pos,118,170,50,1.6f,40);
                const FVector2f At=S.Pos-FVector2f(0,90);
                for(int32 K=0;K<3;K++) { Fx.Sparks(At,0,22,1.5f,SpireRgb(K==0?Fuse:K==1?0x6ae0ff:0xffe070)); Fx.Ring(At,10+K*14.f,210+K*40.f,16+K*4,SpireRgb(K==1?0x6ae0ff:Fuse,.8f)); }
                Fx.Flash(At,300,12,SpireRgb(0xffd0a0)); Shake=FMath::Max(Shake,9.f); Sfx(ESpireSound::Crunch,S.Pos.X,1.1f,.6f);
            }
            break;
        case Chime:
            if(!S.Time) { Around({S.Pos.X,S.Pos.Y+30},52,60,16,.7f,10); Fx.Ring(S.Pos,12,120,14,SpireRgb(Bell)); Fx.Beam(S.Pos-FVector2f(34,20),S.Pos+FVector2f(34,20),4,10,SpireRgb(0xffffff)); Sfx(ESpireSound::Reopen,S.Pos.X,.6f,1.4f); }
            break;
        case Teeth:
            if(Age%6==0)
            {
                const float At=S.Pos.X+S.Face*(26+Age*7.f);
                if(InRock(At,S.Pos.Y)) { S.Time=0; break; }
                Around({At,S.Pos.Y},26,60,26,1.3f,24); Fx.Dust({At,S.Pos.Y},0,5,1.2f); Sfx(ESpireSound::Land,At,.8f,.7f);
            }
            break;
        case Spike:
            if(S.Time==0)
            {
                int32 Gone=0; for(const FSpireEnemy& E:Enemies) Gone+=E.HP>0;
                Around(S.Pos,24,64,24,1.1f,20);
                for(const FSpireEnemy& E:Enemies) Gone-=E.HP>0;
                if(Gone>0) { HP=FMath::Min(MaxHealth(),HP+8*Gone); Label(X,Y-88,FString::Printf(TEXT("+%d"),8*Gone),0x8affa0,2); }
                Fx.Sparks(S.Pos,0,6,1.1f,SpireRgb(Dye)); Plant(Spiked,S.Pos,S.Face,18);
            }
            break;
        case Heron: case Boar: case Hare:
        {
            const float Fast=S.Kind==Heron?9.f:S.Kind==Boar?7.5f:6.5f;
            S.Pos.X+=S.Face*Fast;
            if(S.Kind!=Heron) S.Pos.Y=FMath::Lerp(S.Pos.Y,FloorUnder(S.Pos.X,S.Pos.Y-20),.4f);
            if(InRock(S.Pos.X,S.Pos.Y-24)) { S.Time=0; Fx.Smoke(S.Pos-FVector2f(0,24),0,8,SpireRgb(0x120c08,.9f)); break; }
            // The hare lands on each foe three times, the other two pass through once.
            if(S.Kind==Hare?Age%14==0:Age%4==0)
            {
                const bool bWas=bEcho; bEcho=true;
                for(FSpireEnemy& E:Enemies)
                {
                    if(E.HP<=0||FMath::Abs(E.X-S.Pos.X)>46||FMath::Abs(E.Y-S.Pos.Y+(S.Kind==Heron?-52.f:0.f))>62||(S.Kind!=Hare&&E.Shadowed==S.Kind&&E.ShadowTime)) continue;
                    E.Shadowed=S.Kind; E.ShadowTime=50;
                    Hit(E,S.Kind==Heron?26:S.Kind==Boar?34:16,true,S.Kind==Boar?1.6f:.8f);
                    if(S.Kind==Boar&&E.HP>0) { E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?10:50); }
                    if(S.Kind==Hare&&E.HP>0) S.Pos.X=E.X-S.Face*8.f;
                    Bolt=FMath::Max(0,Bolt-12);
                }
                bEcho=bWas;
            }
            break;
        }
        case Wardrobe:
            if(Age<=22)
            {
                // Thrown in an arc, doors open.
                S.Pos.X+=S.Face*7.f; const float Floor=FloorUnder(S.Pos.X,S.Pos.Y+40);
                S.Pos.Y=FMath::Lerp(S.Pos.Y,Floor,Age/22.f);
                if(InRock(S.Pos.X+20*S.Face,S.Pos.Y-20)) S.Pos.X-=S.Face*7.f;
                if(Age==22)
                {
                    S.Pos.Y=Floor; Fx.Dust(S.Pos,0,18,1.8f); Shake=FMath::Max(Shake,8.f); Sfx(ESpireSound::Slam,S.Pos.X,1,.8f);
                    Around(S.Pos,70,70,22,1.1f,0);
                    for(FSpireEnemy& E:Enemies) if(E.HP>0&&E.Kind!=3&&FMath::Abs(E.X-S.Pos.X)<70&&FMath::Abs(E.Y-S.Pos.Y)<60) { E.Pull=FMath::Clamp(S.Pos.X,E.Left,E.Right); E.Wind=E.Spell=0; E.Stun=FMath::Max(E.Stun,S.Time); ++S.Held; }
                    if(S.Held) Label(S.Pos.X,S.Pos.Y-110,TEXT("DELIVERED"),Oak,2); else S.Time=26;
                }
            }
            if(!S.Time) { if(S.Held) Around(S.Pos,96,80,30,1.5f,20); Fx.Shatter(S.Pos-FVector2f(0,40),1,2); Fx.Shatter(S.Pos-FVector2f(0,40),-1,2); Fx.Dust(S.Pos,0,14,1.5f); Sfx(ESpireSound::Smash,S.Pos.X,1,.7f); }
            break;
        case Dust:
            if(S.Time%22==0&&FMath::Abs(X-S.Pos.X)<120&&FMath::Abs(Y-26-S.Pos.Y)<90&&HP<MaxHealth()) { ++HP; Fx.Sparks({X,Y-40},0,3,.4f,SpireRgb(0x8affa0)); }
            for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-S.Pos.X)<125&&FMath::Abs(E.Y-26-S.Pos.Y)<90) { E.Chill=FMath::Max(E.Chill,1); E.ChillTime=FMath::Max(E.ChillTime,20); }
            break;
        default: StepGuestPlant(S); break;
        }
        Plants[I]=S;
    }
    Plants.RemoveAll([](const FSpirePlant& S){ return S.Time<=0; });
}
void ASpireController::StepNine()
{
    StepPlants();
    for(FSpireEnemy& E:Enemies) if(E.ShadowTime) --E.ShadowTime;
    for(FSpireBody& B:Bodies) --B.Time;
    Bodies.RemoveAll([](const FSpireBody& B){ return B.Time<=0; });
    if(Spin)
    {
        --Spin; Safe=FMath::Max(Safe,2);
        if(!OnChain) X=FMath::Clamp(X+Face*5.f,RoomLow(),RoomHigh());
        if(Spin%7==0) { Around({X,Y},74,60,11,.7f,14); Fx.Ring({X,Y-28},20,150,9,SpireRgb(Brass)); Sfx(ESpireSound::SwingGil,X,.6f,1.3f); }
        Sweep({X,Y-30},60,40,Face);
    }
    if(Hero()==SpireHero::Halloran)
    {
        // A moth sits on the lantern and eats what is thrown at it, then needs a while to come back.
        if(MothWait) --MothWait;
        for(FSpireShot& S:Shots)
        {
            const bool bNear=!S.Friendly&&S.Life>0&&FMath::Abs(S.Pos.X-X)<64&&FMath::Abs(S.Pos.Y-Y+30)<64;
            if(bNear&&(Court||!MothWait)) { S.Life=0; if(!Court) MothWait=300; Fx.Ring(FVector2f(S.Pos),10,80,12,SpireRgb(Moth)); Sfx(ESpireSound::Block,X,.7f,1.8f); }
        }
        if(Court) --Court;
    }
    if(Devil)
    {
        --Devil;
        if(Hero()==SpireHero::Saffi&&bGround&&FMath::Abs(Vx)>2&&Devil%18==0)
        {
            Around({X-16*Face,Y},66,50,9,.4f); const uint32 Tones[]={Fuse,0x6ae0ff,0xffe070};
            Fx.Sparks({X-16*Face,Y-8},0,14,1.2f,SpireRgb(Tones[Devil/18%3])); Fx.Ring({X-16*Face,Y-10},10,100,11,SpireRgb(Tones[Devil/18%3]));
        }
        if(!Devil)
        {
            Fx.Smoke({X,Y-40},0,20,SpireRgb(0x2a2018,.8f)); Fx.Ring({X,Y-30},200,20,18,SpireRgb(SpireHeroInfo(Hero()).Tone));
            Label(X,Y-92,TEXT("BACK TO YOURSELF"),0xe8dcc8,1.8f); Great=0; Swing=0; Safe=FMath::Max(Safe,40);
        }
    }
    if(Great)
    {
        const int32 Age=GreatLength-Great; --Great;
        if(Hero()==SpireHero::Gil&&Age%8==4) Around({X,Y},120,90,18,1.3f,30);
        if(Hero()==SpireHero::Saffi&&Age%8==4) { const float At=X+(Age-18)*9.f; Around({At,Y},110,130,20,1.2f,20); Fx.Sparks({At,Y-70},0,26,1.6f,SpireRgb(Age%16==4?0x6ae0ff:Fuse)); Fx.Ring({At,Y-70},12,210,15,SpireRgb(Fuse)); }
        if(Hero()==SpireHero::Wren&&Age==20) { Around({X+90*Face,Y},190,100,52,1.7f,60); Fx.Dust({X+110*Face,Y},0,24,2.2f); Fx.Ring({X+110*Face,Y-8},20,340,18,SpireRgb(Wax)); Shake=FMath::Max(Shake,14.f); ShakeAt=FVector2f(0,14); }
    }
}
void ASpireController::ResetNine(bool bRun)
{
    Plants.Reset(); Bodies.Reset(); Spin=Great=Court=MothWait=0;
    if(bRun) { Devil=Wound=Puppet=PaperOut=Beaten=0; bCandle=false; }
}

const FSpireFrame& ASpireHUD::Risen(const FSpireAlly& G,ESpireClip Do,float Alpha) const
{
    const int32 Row=Do==ESpireClip::Run?1:Do==ESpireClip::Strike?4:0;
    if(G.Special) if(const FSpireFrame* F=Art.Special(G.Special==SpireSpecial::Lamplighter?6:G.Special==SpireSpecial::Collector?5:G.Special==SpireSpecial::Crease?10:G.Special-1,Row,Alpha)) return *F;
    if(G.Look>=SpireRealm::Station) if(const FSpireFrame* F=Art.Native(G.Look-SpireRealm::Station,G.Kind,Row,Alpha)) return *F;
    if(G.Look) return Art.Doll(G.Kind,Do,Alpha);
    return Art.Actor(ESpireSkin(SpireHeroCount+G.Kind),Do,Alpha);
}
void ASpireHUD::DrawRisen(FSpirePainter& P,const ASpireController& A,const FSpireAlly& G,FVector2f At,float Time)
{
    // Soil and wax: nearly black, with the candle showing through.
    static const uint32 Glow[]={0x98f070,0xe8b050,0x70c8ff,0xffc848,0xff3850,0xffe080};
    const uint32 Tone=Glow[FMath::Clamp(A.WornSkin(A.Hero()),0,5)];
    const FLinearColor Q=SpireRgb(Tone);
    const float Lift=G.Rising?1-G.Rising/60.f:1;
    if(Lift>.42f&&G.Life>45)
    {
        const FSpireFrame& F=Risen(G,G.Swing?ESpireClip::Strike:FMath::Abs(G.Pos.X-G.Old.X)>.3f?ESpireClip::Run:ESpireClip::Idle,G.Swing?1-G.Swing/18.f:FMath::Frac(Time*1.2f+G.Kind*.3f));
        const float K=FMath::Min(1.f,(Lift-.42f)*3), Size=FSpireArt::Texel*(G.bElite?1.14f:1.f);
        P.Soft(Art.Glow,At-FVector2f(0,28),FVector2f(120,110),SpireRgb(Tone,.3f*K));
        P.Sprite(F,At,FLinearColor(.34f+Q.R*.12f,.36f+Q.G*.12f,.36f+Q.B*.12f,K),G.Face<0,Size);
        P.Sprite(F,At,FLinearColor(Q.R,Q.G,Q.B,.3f*K),G.Face<0,Size,0,true);
        P.Rect(At.X-18,At.Y-86,36*float(G.Life)/FMath::Max(1,G.Full),3,SpireRgb(Tone,.85f));
    }
    const FLinearColor Tint(FMath::Min(1.f,Q.R*1.4f),FMath::Min(1.f,Q.G*1.4f),FMath::Min(1.f,Q.B*1.4f),1);
    if(G.Rising) { if(const FSpireFrame* F=Art.Grave(false,Lift)) P.Sprite(*F,At,Tint); }
    else if(G.Life<=45) if(const FSpireFrame* F=Art.Grave(true,1-G.Life/45.f)) P.Sprite(*F,At,Tint);
}
void ASpireHUD::DrawPlants(FSpirePainter& P,const ASpireController& A,float Time)
{
    using namespace SpirePlant;
    const float T=A.Between();
    const FSpireHeroInfo& Me=SpireHeroInfo(A.Hero());
    for(const FSpireBody& B:A.Bodies)
    {
        // Only a sexton sees these: a small flame over everyone who could still come back.
        const float K=FMath::Min(1.f,B.Time/90.f), Up=3*FMath::Sin(Time*5+B.Pos.X);
        P.Soft(Art.Glow,B.Pos-FVector2f(0,16-Up),FVector2f(1,1)*(B.bElite?70.f:46.f),SpireRgb(Wax,.6f*K)); P.Soft(Art.Puff,B.Pos-FVector2f(0,4),FVector2f(40,14),SpireRgb(0x0c100a,.8f*K),0,false);
        P.Line(B.Pos-FVector2f(0,8),B.Pos-FVector2f(0,24-Up),7,1,SpireRgb(Wax,.9f*K),SpireRgb(0xffffff,.8f*K));
    }
    for(const FSpirePlant& S:A.Plants)
    {
        const FVector2f At=S.Old+(S.Pos-S.Old)*T;
        const float K=1-float(S.Time)/FMath::Max(1,S.Long);
        auto Bar=[&](float X0,float Y0,float X1,float Y1,float W0,float W1,uint32 C,float O=1){ P.Line(At+FVector2f(X0*S.Face,Y0),At+FVector2f(X1*S.Face,Y1),W0,W1,SpireRgb(C,O),SpireRgb(C,O)); };
        switch(S.Kind)
        {
        case Rocket:
        {
            const float Up=K>.82f?(K-.82f)*420:0;
            Bar(0,-Up,0,-30-Up,4,4,0x6a4028); Bar(0,-24-Up,0,-52-Up,15,15,Me.Tone); Bar(0,-52-Up,0,-68-Up,17,1,0xf4e6cc); Bar(0,-36-Up,0,-40-Up,16,16,0x2a8a90);
            P.Soft(Art.Star,At+FVector2f(0,-20-Up),FVector2f(1,1)*(30+20*FMath::Sin(Time*40)),SpireRgb(0xffe0a0),Time*8);
            P.Soft(Art.Hoop,At-FVector2f(0,8),FVector2f(236,60),SpireRgb(Me.Tone,.2f+.4f*K));
            break;
        }
        case Chime:
            P.Arc(At,30-16*K,3,Time*200,Time*200+300,1,SpireRgb(Bell,.9f),SpireRgb(0xffffff,.9f)); P.Soft(Art.Glow,At,FVector2f(80,80),SpireRgb(Bell,.4f));
            break;
        case Teeth:
            for(int32 I=0;I<7;I++)
            {
                const float Age=S.Long-S.Time-I*6.f-3;
                if(Age<0||Age>20) continue;
                const float H=(30+I%3*12)*FMath::Sin(FMath::Min(1.f,Age/6)*1.57f)*FMath::Min(1.f,(20-Age)/6), QX=26+(I*6+6)*7.f;
                Bar(QX-9,2,QX-3,-H,16,2,0x565c50); Bar(QX+9,2,QX+7,-H*.7f,13,2,0x7c8470); Bar(QX-7,0,QX-3,-H*.9f,4,1,Me.Tone,.8f);
            }
            break;
        case Spike: P.Soft(Art.Glow,At,FVector2f(56,16),SpireRgb(Me.Tone,.3f+.5f*K)); break;
        case Spiked:
            for(int32 I=-1;I<=1;I++) { const float H=(I?38.f:62.f)*FMath::Sin(FMath::Min(1.f,K*3)*1.57f)*FMath::Min(1.f,(1-K)*3); Bar(I*13.f,3,I*15.f,-H,14,1,0x8a1238); Bar(I*13.f-2,0,I*15.f-1,-H*.86f,5,1,Me.Tone); }
            break;
        case Heron: case Boar: case Hare:
        {
            // Paper shadows: the picture of the cast itself, without the puppeteer, is not needed to read these.
            const float Fly=FMath::Sin(Time*18), Hop=S.Kind==Hare?FMath::Abs(FMath::Sin(Time*11))*26:S.Kind==Boar?FMath::Abs(FMath::Sin(Time*16))*4:0;
            const float O=FMath::Min(1.f,S.Time/14.f);
            const uint32 Ink=0x140c0a;
            P.Soft(Art.Glow,At-FVector2f(0,S.Kind==Heron?0.f:24.f),FVector2f(170,130),SpireRgb(Me.Tone,.5f*O));
            if(S.Kind==Heron) { Bar(-26,4,16,0,7,13,Ink,O); Bar(12,0,30,-16,6,4,Ink,O); Bar(30,-16,54,-12,5,1,Ink,O); Bar(-2,0,-18,-34*Fly-6,16,2,Ink,O); Bar(4,0,14,-40*Fly-6,15,2,Ink,O); Bar(-26,4,-50,8,3,1,Ink,O); }
            else if(S.Kind==Boar) { Bar(-26,-24-Hop,20,-25-Hop,30,36,Ink,O); Bar(20,-24-Hop,42,-16-Hop,28,11,Ink,O); Bar(36,-15-Hop,46,-27-Hop,4,1,0xfff0d0,O); for(int32 I=0;I<4;I++) Bar(-22.f+I*13,-14-Hop,-22.f+I*13+8*FMath::Sin(Time*20+I*2),0,7,4,Ink,O); for(int32 I=0;I<5;I++) Bar(-22.f+I*8,-38-Hop,-27.f+I*8,-49-Hop,5,1,Ink,O); }
            else { Bar(-14,-14-Hop,10,-17-Hop,18,16,Ink,O); Bar(12,-22-Hop,20,-24-Hop,14,10,Ink,O); Bar(11,-28-Hop,2,-52-Hop,6,2,Ink,O); Bar(15,-29-Hop,10,-54-Hop,6,2,Ink,O); Bar(-14,-9-Hop,-24,-1-Hop*.6f,7,4,Ink,O); Bar(8,-9-Hop,18,0-Hop*.7f,6,3,Ink,O); }
            break;
        }
        case Wardrobe:
        {
            const float Age=float(S.Long-S.Time), Tilt=Age<22?(1-Age/22)*26:0, Shiver=S.Held&&Age>22?2.5f*FMath::Sin(Time*34)*(FMath::Sin(Time*3)>0?1.f:0.f):0;
            P.Rect(At.X-31+Shiver,At.Y-92-Tilt,62,92,SpireRgb(0x2c1a10)); P.Fade(At.X-28+Shiver,At.Y-88-Tilt,56,82,SpireRgb(0x9a6a36),SpireRgb(0x6a4424));
            P.Rect(At.X-35+Shiver,At.Y-97-Tilt,70,8,SpireRgb(Me.Tone)); P.Rect(At.X-1+Shiver,At.Y-88-Tilt,2,82,SpireRgb(0x2c1a10));
            for(const float Q:{-1.f,1.f}) { P.Rect(At.X-9+Q*15+Shiver,At.Y-80-Tilt,18,28,SpireRgb(0x7c5028)); P.Rect(At.X-9+Q*15+Shiver,At.Y-42-Tilt,18,28,SpireRgb(0x7c5028)); P.Rect(At.X-2+Q*5+Shiver,At.Y-48-Tilt,4,8,SpireRgb(0xffe8a0)); }
            break;
        }
        case Stop:
            P.Soft(Art.Hoop,At-FVector2f(0,2),FVector2f(96,26),SpireRgb(Me.Tone,.8f)); Bar(0,0,0,-58,3,3,0x20443a); P.Soft(Art.Disc,At-FVector2f(0,62),FVector2f(26,26),SpireRgb(0x10241e),0,false); P.Arc(At-FVector2f(0,62),11,3,-90,-90+360*float(S.Time)/S.Long,1,SpireRgb(Me.Tone),SpireRgb(0xffffff),1);
            break;
        case Dust:
        {
            const float O=FMath::Min(1.f,FMath::Min(S.Time/30.f,(S.Long-S.Time)/12.f));
            P.Soft(Art.Puff,At,FVector2f(270,150),SpireRgb(Me.Tone,.22f*O),Time*.3f); P.Soft(Art.Hoop,At+FVector2f(0,24),FVector2f(250,56),SpireRgb(Me.Tone,.4f*O));
            for(int32 I=0;I<16;I++) { const float Q=I*2.4f, R=30+I%5*20.f; P.Soft(Art.Star,At+FVector2f(FMath::Cos(Q+Time*.7f)*R,FMath::Sin(Q*1.7f+Time)*46),FVector2f(1,1)*(8+I%3*4),SpireRgb(I%4?Me.Tone:0x8affa0,.9f*O)); }
            break;
        }
        default: DrawGuestPlant(P,A,S,At,Time); break;
        }
    }
}
bool ASpireHUD::DrawDevil(FSpirePainter& P,const ASpireController& A,FVector2f At,ESpireClip Clip,float Alpha,FLinearColor Tint,float Time)
{
    if(!A.Devil||A.Ulting||A.Phase==ESpirePhase::Won) return false;
    int32 Row=0; float K=FMath::Frac(Time*.9f);
    if(A.Phase==ESpirePhase::Fallen) { Row=6; K=Alpha; }
    else if(A.Great) { Row=5; K=1-float(A.Great)/A.GreatLength; }
    else if(A.Swing) { Row=4; K=1-float(A.Swing)/A.SwingMax; }
    else if(Clip==ESpireClip::Hurt) { Row=2; K=.5f; }
    else if(Clip==ESpireClip::Run||Clip==ESpireClip::Climb||Clip==ESpireClip::ClimbDown||A.Roll||A.Dash) { Row=1; K=FMath::Frac(A.Walk/190.f+(A.Roll||A.Dash?A.Ticks/14.f:0)); }
    else if(Clip==ESpireClip::Jump||Clip==ESpireClip::Fall||A.bDive) { Row=3; K=.8f; }
    const FSpireFrame* F=Art.DevilForm(A.Hero(),A.WornSkin(A.Hero()),Row,K);
    if(!F) return false;
    const uint32 Tone=SpireHeroInfo(A.Hero()).Tone;
    // It flickers before it leaves.
    const bool bThin=A.Devil<120&&A.Devil/8%2;
    P.Soft(Art.Glow,At-FVector2f(0,50),FVector2f(300,240),SpireRgb(Tone,.24f+.06f*FMath::Sin(Time*6)));
    if(A.Roll||A.Dash) P.Sprite(*F,At-FVector2f(26.f*A.Face,0),SpireRgb(Tone,.4f),A.Face<0,FSpireArt::Texel,0,true);
    P.Sprite(*F,At,FLinearColor(Tint.R,Tint.G,Tint.B,bThin?.55f:Tint.A),A.Face<0);
    return true;
}
void ASpireHUD::DrawNine(FSpirePainter& P,const ASpireController& A,FVector2f At,float Time)
{
    if(A.Spin) for(int32 I=0;I<2;I++) P.Arc(At-FVector2f(0,28),54+I*12.f,11,Time*1500+I*180,Time*1500+I*180+200,A.Face,SpireRgb(Brass,.85f),SpireRgb(0xfff0c8),.55f);
    if(A.Hero()==SpireHero::Halloran)
    {
        const bool bRing=A.Court>0;
        if(bRing) P.Soft(Art.Hoop,At-FVector2f(0,32),FVector2f(1,1)*(130+6*FMath::Sin(Time*5)),SpireRgb(Moth,.5f));
        for(int32 I=0;I<(bRing?9:A.MothWait?0:1);I++)
        {
            const float Q=Time*(bRing?2.2f:1.5f)+I*.698f, Flap=FMath::Abs(FMath::Sin(Time*20+I));
            const FVector2f M=At+FVector2f(FMath::Cos(Q)*(bRing?62:32),-36+FMath::Sin(Q)*(bRing?46:12));
            P.Soft(Art.Glow,M,FVector2f(34,34),SpireRgb(Moth,.5f));
            for(const float S:{-1.f,1.f}) P.Line(M,M+FVector2f(S*(3+8*Flap),-7),2,8,SpireRgb(0xffffff),SpireRgb(Moth));
        }
    }
}
void ASpireHUD::DrawNineStatus(FSpirePainter& P,const ASpireController& A,float Time)
{
    auto Pips=[&](const TCHAR* Name,int32 Have,int32 Full,uint32 Tone,float X0,int32 Wide)
    {
        P.Text(Name,26,62,SpireRgb(Have?0xffffff:0x7a8890),1.4f);
        for(int32 I=0;I<Full;I++) P.Rect(X0+I*(Wide+3),64,float(Wide),9,I<Have?SpireRgb(Tone):SpireRgb(0x2a3640,.9f));
    };
    auto Clock=[&](const TCHAR* Name,float K,uint32 Tone)
    {
        P.Text(Name,480,124,SpireRgb(Tone,.75f+.25f*FMath::Sin(Time*8)),2.2f,.5f);
        P.Rect(390,144,180,5,SpireRgb(0x0a121e,.8f)); P.Rect(390,144,180*K,5,SpireRgb(Tone));
    };
    const uint32 Own=SpireHeroInfo(A.Hero()).Tone;
    if(A.Devil) { Clock(A.Hero()==SpireHero::Gil?TEXT("BRASS HOUND"):A.Hero()==SpireHero::Saffi?TEXT("GRAND FINALE"):TEXT("WALKING OSSUARY"),float(A.Devil)/A.DevilLength,Own); return; }
    static const TCHAR* Beasts[]={TEXT("NEXT  HERON"),TEXT("NEXT  BOAR"),TEXT("NEXT  HARE")};
    int32 Near=0;
    switch(A.Hero())
    {
    case SpireHero::Gil: Pips(TEXT("SPRING"),A.Wound,A.WoundFull,Own,84,7); break;
    case SpireHero::Oren: Pips(TEXT("ARMS"),FMath::Min(4,2+A.Beaten),4,Own,68,10); break;
    case SpireHero::Iko: P.Text(Beasts[A.Puppet],26,62,SpireRgb(Own),1.4f); break;
    case SpireHero::Halloran: if(A.Court) Clock(TEXT("LAMP COURT"),float(A.Court)/A.CourtLength,Own); break;
    case SpireHero::Wren:
        for(const FSpireBody& B:A.Bodies) Near+=FMath::Abs(B.Pos.X-A.X)+FMath::Abs(B.Pos.Y-A.Y)<520;
        P.Text(FString::Printf(TEXT("GRAVES %d%s"),Near,A.bCandle?TEXT("   CANDLE LIT"):TEXT("")),26,62,SpireRgb(Near?Own:0x7a8890),1.4f); break;
    default: break;
    }
}
bool ASpireHUD::DrawNinePower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float S,uint32 Tint,float Alpha)
{
    const uint32 Tone=Tint==0xffffff?SpireHeroInfo(Who).Tone:Tint;
    const FLinearColor Ink=SpireRgb(Tint,Alpha), Own=SpireRgb(Tone,Alpha);
    auto Cut=[&](float X0,float Y0,float X1,float Y1,float W0,float W1,const FLinearColor& C){ P.Line(At+FVector2f(X0,Y0)*S,At+FVector2f(X1,Y1)*S,W0*S,W1*S,C,C); };
    auto Dot=[&](float X0,float Y0,float R,const FLinearColor& C){ P.Soft(Art.Disc,At+FVector2f(X0,Y0)*S,FVector2f(R,R)*S,C,0,false); };
    auto Loop=[&](float X0,float Y0,float R,float W,float From,float To,const FLinearColor& C){ P.Arc(At+FVector2f(X0,Y0)*S,R*S,W*S,From,To,1,C,C,1); };
    switch(Who)
    {
    case SpireHero::Gil:
        // A wound spring; a clockwork hound's head.
        if(bUltimate) { Cut(-.3f,.2f,.06f,-.04f,.34f,.24f,Ink); Cut(.06f,-.02f,.42f,.1f,.2f,.09f,Ink); Cut(-.1f,-.08f,-.16f,-.38f,.13f,.02f,Own); Cut(.05f,-.1f,.04f,-.36f,.12f,.02f,Own); Cut(.12f,.2f,.36f,.24f,.07f,.05f,Own); return true; }
        Loop(0,0,.36f,.07f,20,300,Ink); Loop(0,0,.22f,.07f,-60,220,Own); Cut(.2f,-.32f,.4f,-.3f,.02f,.16f,Ink); return true;
    case SpireHero::Saffi:
        if(bUltimate) { for(int32 I=0;I<8;I++) { const float Q=I*.7854f; Cut(FMath::Cos(Q)*.12f,FMath::Sin(Q)*.12f,FMath::Cos(Q)*.4f,FMath::Sin(Q)*.4f,.03f,.1f,I%2?Ink:Own); } return true; }
        Cut(-.24f,.36f,-.02f,.08f,.04f,.04f,Ink); Cut(-.06f,.12f,.16f,-.16f,.19f,.19f,Own); Cut(.16f,-.16f,.32f,-.38f,.21f,.01f,Ink); return true;
    case SpireHero::Delphine:
        if(bUltimate) { for(const float Q:{-1.f,1.f}) { Cut(Q*.34f,.34f,-Q*.3f,-.34f,.07f,.02f,Ink); Cut(Q*.32f,.14f,Q*.14f,.3f,.06f,.06f,Own); } return true; }
        Cut(-.4f,.16f,.32f,-.2f,.08f,.02f,Ink); Loop(.02f,-.02f,.28f,.05f,200,340,Own); Loop(.02f,-.02f,.28f,.05f,20,160,Own); return true;
    case SpireHero::Oren:
        if(bUltimate) { Cut(-.32f,.32f,.32f,.32f,.1f,.1f,Own); Cut(-.24f,.24f,-.24f,-.1f,.12f,.12f,Ink); Cut(.24f,.24f,.24f,-.1f,.12f,.12f,Ink); Cut(0,.24f,0,-.38f,.26f,.1f,Ink); return true; }
        for(int32 I=0;I<3;I++) Cut(-.3f+I*.3f,.32f,-.26f+I*.3f,.02f-I*.17f,.22f,.02f,I%2?Own:Ink); return true;
    case SpireHero::Cochi:
        if(bUltimate) { Loop(0,.02f,.34f,.1f,0,180,Ink); Cut(-.36f,.02f,.36f,.02f,.12f,.12f,Own); Dot(-.12f,-.2f,.16f,Own); Dot(.14f,-.3f,.11f,Own); return true; }
        Cut(0,-.38f,0,.06f,.02f,.3f,Own); Dot(0,.14f,.44f,Own); Cut(-.08f,.2f,-.1f,.08f,.05f,.05f,Ink); return true;
    case SpireHero::Iko:
        if(bUltimate) { Loop(0,0,.38f,.06f,0,360,Ink); for(int32 I=0;I<3;I++) Dot(FMath::Cos(I*2.094f-1.57f)*.18f,FMath::Sin(I*2.094f-1.57f)*.18f,.19f,Own); return true; }
        Dot(-.04f,.06f,.42f,Ink); Cut(-.12f,-.08f,-.22f,-.4f,.13f,.05f,Ink); Cut(.04f,-.08f,.06f,-.42f,.13f,.05f,Ink); Dot(.05f,.03f,.09f,Own); return true;
    case SpireHero::Dagny:
        if(bUltimate) { Cut(-.32f,.3f,.32f,.3f,.06f,.06f,Own); Cut(-.18f,-.36f,-.18f,.02f,.2f,.2f,Ink); Cut(.2f,-.2f,.2f,.16f,.22f,.22f,Ink); Cut(.2f,-.38f,.2f,-.26f,.04f,.04f,Own); return true; }
        Cut(0,-.36f,0,.36f,.5f,.5f,Ink); Cut(0,-.3f,0,.3f,.04f,.04f,Own); Cut(-.08f,-.04f,-.08f,.08f,.06f,.06f,Own); Cut(.08f,-.04f,.08f,.08f,.06f,.06f,Own); return true;
    case SpireHero::Anselm:
        if(bUltimate) { Cut(-.38f,-.02f,.38f,-.02f,.42f,.42f,Ink); for(int32 I=0;I<3;I++) Cut(-.24f+I*.24f,-.16f,-.24f+I*.24f,.02f,.15f,.15f,Own); Dot(-.2f,.26f,.15f,Own); Dot(.2f,.26f,.15f,Own); return true; }
        Cut(-.34f,.14f,.34f,-.14f,.34f,.34f,Ink); Dot(.12f,-.05f,.16f,Own); Dot(-.16f,.07f,.1f,Own); return true;
    case SpireHero::Halloran:
        if(bUltimate) Loop(0,0,.38f,.05f,0,360,Own);
        for(const float Q:{-1.f,1.f}) { Cut(Q*.03f,.02f,Q*.27f,-.2f,.08f,.26f,Ink); Cut(Q*.03f,.05f,Q*.19f,.22f,.06f,.18f,Own); }
        Cut(0,-.16f,0,.24f,.08f,.03f,Own); return true;
    case SpireHero::Wren:
        if(bUltimate) { Dot(0,-.06f,.56f,Ink); Cut(-.12f,.24f,.12f,.24f,.2f,.2f,Ink); Dot(-.12f,-.06f,.16f,Own); Dot(.12f,-.06f,.16f,Own); for(int32 I=-1;I<=1;I++) Cut(I*.09f,.22f,I*.09f,.36f,.03f,.03f,Own); return true; }
        Loop(0,-.02f,.26f,.13f,180,360,Ink); Cut(-.26f,-.02f,-.32f,.2f,.13f,.15f,Ink); Cut(.26f,-.02f,.32f,.2f,.13f,.15f,Ink); Cut(-.38f,.22f,.38f,.22f,.09f,.09f,Own); Dot(0,.32f,.15f,Own); return true;
    default: return false;
    }
}
