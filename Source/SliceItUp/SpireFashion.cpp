#include "Spire.h"
#include "SpirePaint.h"

// Jay, dressed up: two daggers that mark, a pistol that spends the marks, a crow for a dash and one very long shot.

uint32 ASpireController::MarkTone(bool bBack) const
{
    static const uint32 Pairs[6][2]={{0xe0304c,0x3a78f0},{0xe0782a,0x2aa0a0},{0xe4eaf4,0x6c6a80},{0xffb020,0x8a3ae0},{0xe8501c,0xffe9a8},{0xffd040,0x6a38e0}};
    if(!WornSkin(SpireHero::Fashion)) return BladeMark(bBack);
    return Pairs[FMath::Clamp(WornSkin(SpireHero::Fashion),0,5)][bBack];
}
uint32 ASpireController::FlockTone() const
{
    static const uint32 Cloth[6]={0x8a88a0,0xd89868,0x77758c,0xb088e8,0xe8905c,0xb8a0f0};
    if(!WornSkin(SpireHero::Fashion)) return ClothTone();
    return Cloth[FMath::Clamp(WornSkin(SpireHero::Fashion),0,5)];
}
void ASpireController::Styled(int32 Move)
{
    if(Hero()!=SpireHero::Fashion) return;
    StyleTime=240;
    if(Move!=LastMove) { LastMove=Move; Repeats=0; if(Style<StyleFull&&++Style==StyleFull) { Label(X,Y-96,TEXT("FLAWLESS"),FlockTone(),2.4f); Sfx(ESpireSound::Pickup,X,.8f,1.5f); } return; }
    // One full run of cuts is a look. A second one in a row is a habit.
    if(++Repeats>=(Move==0?4:3)) { Repeats=1; if(Style) --Style; }
}
void ASpireController::Spend(FSpireEnemy& E,bool bAlone)
{
    const bool bFront=E.Front>0, bBack=E.Back>0;
    if(!bFront&&!bBack) return;
    const FVector2f At(E.X,E.Y-(E.Kind==3?64:34));
    E.Front=E.Back=0;
    if(bBack) { E.Chill=FMath::Max(E.Chill,1); E.ChillTime=FMath::Max(E.ChillTime,120); Fx.Ring(At,100,20,18,SpireRgb(MarkTone(true))); Fx.Sparks(At,0,14,.8f,SpireRgb(MarkTone(true))); }
    if(bFront)
    {
        Fx.Ring(At,14,130,14,SpireRgb(MarkTone(false))); Fx.Flash(At,150,8,SpireRgb(MarkTone(false)));
        bEcho=true; Hit(E,bBack?30:24,true,.9f); bEcho=false;
    }
    if(bFront&&bBack&&bAlone)
    {
        Rounds=FMath::Min(Rounds+1,int32(RoundsFull));
        Label(At.X,At.Y-70,TEXT("MATCHING SET"),MarkTone(false),1.9f); Sfx(ESpireSound::Clink,E.X,.8f,1.6f);
    }
}
void ASpireController::PocketShot()
{
    if(!Rounds) { Label(X,Y-74,TEXT("EMPTY: USE THE DAGGERS"),0xb0c0c0); Bolt=12; return; }
    --Rounds; Styled(1);
    const FVector2f Hand(X+26*Face,Y-34);
    int32 Best=-1; float Near=540;
    for(int32 I=0;I<Enemies.Num();I++)
    {
        const FSpireEnemy& E=Enemies[I];
        float D=(E.X-X)*Face;
        if(E.HP<=0||E.bGone||E.Down||D<-10||D>540||Gap(E,Y)>70||InRock((E.X+X)*.5f,Y)) continue;
        // A marked foe is worth the reach past a plain one.
        if(!E.Front&&!E.Back) D+=160;
        if(Best<0||D<Near) { Near=D; Best=I; }
    }
    const FVector2f To=Best<0?Hand+FVector2f(520*Face,0):FVector2f(Enemies[Best].X,Enemies[Best].Y-(Enemies[Best].Kind==3?60:32));
    Fx.Beam(Hand,To,5,8,SpireRgb(0xffffff)); Fx.Beam(Hand,To,14,7,SpireRgb(SpireHeroInfo(Hero()).Tone,.5f));
    Fx.Flash(Hand,110,6,SpireRgb(0xffe0a0)); Fx.Sparks(Hand,Face,7,.8f,SpireRgb(0xffe0a0));
    Push-=Face*1.6f; Shake=FMath::Max(Shake,3.f);
    Sfx(ESpireSound::SkillFashion,X,.8f,FMath::FRandRange(.96f,1.05f));
    Bolt=PerkWait(SpireHeroInfo(Hero()).SkillWait,false); Casting=14; Swing=0;
    if(Best<0) return;
    FSpireEnemy& E=Enemies[Best];
    const bool bMarked=E.Front||E.Back;
    bGunshot=true; Hit(E,11,false,.55f); bGunshot=false;
    if(E.HP>0) Spend(E,true);
    // Only a shot that used a mark counts as a skill for blessings, or a full pistol would set off six.
    if(bMarked) BoonSkill();
}
void ASpireController::FinalCut()
{
    const FVector2f Hand(X+40*Face,Y-34);
    Fx.Beam(Hand,Hand+FVector2f(1300*Face,0),26,26,SpireRgb(MarkTone(false),.8f)); Fx.Beam(Hand,Hand+FVector2f(1300*Face,0),9,34,SpireRgb(0xffffff));
    Fx.Beam(Hand+FVector2f(0,7),Hand+FVector2f(1300*Face,7),5,30,SpireRgb(MarkTone(true)));
    Push-=Face*9; Shake=FMath::Max(Shake,15.f); ShakeAt=FVector2f(-12*Face,0); Freeze=6;
    TArray<int32> Struck;
    for(int32 I=0;I<Enemies.Num();I++)
    {
        const FSpireEnemy& E=Enemies[I];
        if(E.HP>0&&(E.X-X)*Face>-20&&(E.X-X)*Face<1200&&Gap(E,Y)<(E.Kind==3?130:74)) Struck.Add(I);
    }
    bGunshot=true;
    for(const int32 I:Struck) Hit(Enemies[I],Enemies[I].Kind==3?80:120,true,1.8f);
    bGunshot=false;
    // Every mark in sight goes off with it, in the line or not.
    for(int32 I=0;I<Enemies.Num();I++) if(Enemies[I].HP>0&&FMath::Abs(Enemies[I].X-X)<620&&FMath::Abs(Enemies[I].Y-Y)<330) Spend(Enemies[I],false);
    Rounds=RoundsFull;
}
void ASpireController::StepFashion()
{
    if(Hero()!=SpireHero::Fashion) return;
    if(StyleTime&&!--StyleTime&&Style) { --Style; StyleTime=90; }
    if(Roll)
    {
        // A crow flies through people, and leaves both marks on them.
        for(FSpireEnemy& E:Enemies)
            if(E.HP>0&&!E.bCut&&!E.bGone&&FMath::Abs(E.X-X)<36&&Gap(E,Y)<64)
            {
                E.bCut=true; E.Front=E.Back=MarkLength; E.bSeen=true;
                Fx.Sparks({E.X,E.Y-34},Face,8,.8f,SpireRgb(FlockTone()));
            }
        if(Ticks%2==0) Fx.Smoke({X-10*Face,Y-30},-Face,1,SpireRgb(0x1c1828,.7f));
        if(Roll==1) Flocks.Add({FVector2f(X-14*Face,Y-32),Face});
    }
    for(int32 K=0;K<Flocks.Num();K++)
    {
        FSpireFlock& F=Flocks[K];
        ++F.Time;
        F.Pos.Y-=.25f;
        if(F.Time==22)
        {
            // The butterflies settle on whoever is marked and close by.
            int32 Best=-1; float Near=230;
            for(int32 I=0;I<Enemies.Num();I++) { const FSpireEnemy& E=Enemies[I]; const float D=FMath::Abs(E.X-F.Pos.X)+FMath::Abs(E.Y-32-F.Pos.Y); if(E.HP>0&&(E.Front||E.Back)&&D<Near) { Near=D; Best=I; } }
            if(Best>=0)
            {
                Fx.Sparks({Enemies[Best].X,Enemies[Best].Y-34},0,10,.7f,SpireRgb(FlockTone()));
                bEcho=true; Hit(Enemies[Best],9,true,.35f); bEcho=false;
            }
        }
        // Then they are only smoke.
        if(F.Time==30||F.Time==38) Fx.Smoke(F.Pos+FVector2f(0,-6),0,4,SpireRgb(FlockTone(),.45f));
    }
    Flocks.RemoveAll([](const FSpireFlock& F){return F.Time>=FlockLength;});
    if(!Focus) return;
    --Focus; Safe=FMath::Max(Safe,2);
    if(!Focus) { Ulting=UltLength; Swing=Roll=Guard=Strike=JumpBuffer=Dash=0; bDive=false; Vx=Push=0; }
}
