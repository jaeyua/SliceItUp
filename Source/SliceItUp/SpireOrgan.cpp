#include "Spire.h"
#include "SpirePaint.h"

// Jay as the night organist: two pistols made of organ pipes, a glass that fills with blood, bats that spend it, and ten
// seconds at a great organ whose loudest chords are the blows.

namespace
{
    constexpr uint32 Red=0xd0203c, Deep=0x5a0818, Brass=0xf0c060, Pale=0xffe8e0;
    /** When the great chords of the piece sound, in ticks from its start, and how hard they strike. */
    struct FChord { int32 At, Damage; };
    /** Every outfit plays in its own light. */
    uint32 Glow(int32 Look) { constexpr uint32 Own[]={0xff2c48,0xff7a40,0x50ffb8,0xff4030,0xd050ff,0xffd860}; return Own[FMath::Clamp(Look,0,5)]; }
    constexpr FChord Chords[]={{8,16},{94,16},{152,16},{209,16},{254,16},{317,20},{427,36},{581,44}};
}
void ASpireController::ResetOrgan() { Bats.Reset(); Vial=BloodTime=Recital=Mended=0; }
void ASpireController::Drawn(int32 Num)
{
    if(Vial<BloodFull) Fx.Sparks({X+20*Face,Y-44},Face,5,.5f,SpireRgb(Red));
    Vial=FMath::Min(Vial+Num,int32(BloodFull)); BloodTime=900;
}
void ASpireController::Volley(const FSpireHeroInfo& Me,bool bLast)
{
    // One pistol, the other, then both. What is ahead and closest takes it; far away it stings less.
    int32 Best=-1; float Near=ReachFar;
    for(int32 I=0;I<Enemies.Num();I++)
    {
        const FSpireEnemy& E=Enemies[I];
        const float D=(E.X-X)*Face;
        if(E.HP<=0||E.bGone||E.Down||D<-20||D>=Near||Gap(E,Y)>(E.Kind==3?110:72)||InRock((E.X+X)*.5f,Y)) continue;
        Near=D; Best=I;
    }
    const uint32 Lit=Glow(WornSkin(Hero()));
    // The muzzles, or closer when someone stands right in front of them.
    const FVector2f Hand(X+(Best<0?68.f:FMath::Clamp(Near-8.f,16.f,68.f))*Face,Y-51);
    const FVector2f To=Best<0?Hand+FVector2f((ReachFar-40.f)*Face,0):FVector2f(Enemies[Best].X,Enemies[Best].Y-(Enemies[Best].Kind==3?64:34));
    Barrel=Hand; Sighted=To;
    for(int32 K=0;K<(bLast?2:1);K++)
    {
        const FVector2f From=Hand+FVector2f(0,bLast?K*9.f-4:Combo*7.f-3);
        Fx.Beam(From,To,9,8,SpireRgb(Lit,.7f)); Fx.Beam(From,To,3,7,SpireRgb(Pale));
        Fx.Flash(From,bLast?120:80,6,SpireRgb(Brass)); Fx.Sparks(From,Face,bLast?7:4,.7f,SpireRgb(Brass));
    }
    // Pistols kick back instead of carrying the hero forward.
    Push=-Face*(bLast?3.4f:1.2f); Shake=FMath::Max(Shake,bLast?4.f:2.f);
    // Crates and pots along the way.
    if(Best<0) for(int32 K=0;K<4;K++) if(Sweep({X+(60+K*90)*Face,Y-34},46,60,Face)) break;
    if(Best<0) return;
    FSpireEnemy& E=Enemies[Best];
    int32 Worth=Me.Damage+(bLast?Me.Finisher:0);
    if(Near>ReachNear) Worth=FMath::Max(1,Worth*7/10);
    bShooting=true; Hit(E,Worth,Me.bPierce,Me.Power+(bLast?.4f:0)); bShooting=false;
    if(bLast) { ArmLanded(E,Worth); if(E.HP>0) Bleeds(E,1); }
}
void ASpireController::OrganLanded(FSpireEnemy& E)
{
    if(Hero()!=SpireHero::Organist||!bShooting||!bLastBlow) return;
    Drawn(1); Fx.Sparks({E.X,E.Y-34},-Face,8,.9f,SpireRgb(Red));
}
bool ASpireController::Chorus()
{
    // Three always come; every measure of blood sends one more.
    const int32 Many=3+Vial;
    for(int32 K=0;K<Many;K++)
    {
        const float Q=(K-(Many-1)*.5f)*.34f;
        FBat B; B.Pos=B.Old=FVector2f(X+18*Face,Y-44); B.Vel=FVector2f(FMath::Cos(Q)*6.5f*Face,FMath::Sin(Q)*6.5f-1.5f); B.Life=260; B.bPlain=K<3;
        Bats.Add(B);
    }
    Fx.Smoke({X+16*Face,Y-44},Face,8,SpireRgb(Deep,.9f)); Fx.Ring({X+16*Face,Y-44},14,130,14,SpireRgb(Red));
    Vial=Mended=0; Swing=0;
    return true;
}
void ASpireController::Perform()
{
    // The piece starts as the cutscene shows the first chord; the blows are counted from where the cutscene ends.
    Recital=RecitalLength; OrganX=X+147*Face;
    Label(X,Y-108,TEXT("TOCCATA"),Brass,2.8f);
    if(Mixer) Mixer->Play(ESpireSound::Toccata,1.1f);
}
void ASpireController::Recite()
{
    const int32 Since=RecitalLength-Recital;
    const uint32 Lit=Glow(WornSkin(Hero()));
    OrganX=FMath::Lerp(OrganX,X-20.f*Face,.05f);
    for(const FChord& C:Chords) if(Since==C.At)
    {
        const bool bGreat=C.Damage>30;
        const FVector2f Chest(X,Y-34);
        Fx.Ring(Chest,30,bGreat?880:640,bGreat?26:18,SpireRgb(bGreat?Brass:Lit)); if(bGreat) Fx.Ring(Chest,20,640,30,SpireRgb(Lit,.8f));
        Shake=FMath::Max(Shake,bGreat?12.f:6.f); Fx.Flash(Chest,bGreat?420:240,12,SpireRgb(bGreat?Brass:Lit,.7f));
        bEcho=true;
        for(FSpireEnemy& E:Enemies)
        {
            if(E.HP<=0||E.Down||E.bGone||FMath::Abs(E.X-X)>(bGreat?440:320)||Gap(E,Y)>200) continue;
            // A pipe of light stands up under everyone it reaches.
            Fx.Beam({E.X,E.Y+2},{E.X,E.Y-(bGreat?230.f:170.f)},bGreat?26:16,bGreat?20:14,SpireRgb(Lit,.8f)); Fx.Beam({E.X,E.Y+2},{E.X,E.Y-(bGreat?230.f:170.f)},bGreat?9:5,bGreat?22:16,SpireRgb(Pale));
            Hit(E,C.Damage,true,bGreat?1.2f:.5f);
            if(bGreat) E.Stun=FMath::Max(E.Stun,E.Kind==3?10:46);
        }
        bEcho=false;
    }
    if(!--Recital) { Label(X,Y-92,TEXT("FINE"),Pale,1.9f); Fx.Smoke({X,Y-40},0,10,SpireRgb(Deep,.8f)); }
}
void ASpireController::StepOrgan()
{
    if(Hero()!=SpireHero::Organist) return;
    // Every attack fires twice; the second shot is for the eye only.
    if(Swing&&SwingMax-Swing==(SwingMax>12?6:3)) { Fx.Beam(Barrel,Sighted,5,6,SpireRgb(Glow(WornSkin(Hero())),.6f)); Fx.Flash(Barrel,70,5,SpireRgb(Brass)); }
    if(BloodTime&&!--BloodTime&&Vial) { --Vial; BloodTime=180; }
    if(Roll)
    {
        // A body made of bats goes through people, and each of them is bitten once.
        bEcho=true;
        for(FSpireEnemy& E:Enemies)
            if(!E.bCut&&E.HP>0&&!E.Down&&!E.bGone&&FMath::Abs(E.X-X)<(E.Kind==3?52:34)&&Gap(E,Y)<64)
            {
                E.bCut=true; Hit(E,8,true,.3f); Drawn(1);
                Fx.Sparks({E.X,E.Y-36},Face,9,.9f,SpireRgb(Red));
            }
        bEcho=false;
        if(Ticks%2==0) Fx.Smoke({X-10*Face,Y-32},-Face,1,SpireRgb(Deep,.7f));
        if(Roll==1) { Fx.Smoke({X,Y-32},0,7,SpireRgb(Deep,.8f)); Fx.Sparks({X,Y-32},0,8,.6f,SpireRgb(Red)); }
    }
    if(Recital) Recite();
    bEcho=true;
    for(FBat& B:Bats)
    {
        ++B.Time; --B.Life; B.Old=B.Pos;
        FVector2f Goal(X,Y-38);
        int32 I=-1;
        if(!B.bFull)
        {
            I=Nearest(B.Pos.X,B.Pos.Y+30,460,-1,true);
            if(I>=0) Goal=FVector2f(Enemies[I].X,Enemies[I].Y-(Enemies[I].Kind==3?64:34));
            else Goal+=FVector2f(-46*Face+FMath::Cos(B.Time*.13f)*34,-40+FMath::Sin(B.Time*.17f)*16);
        }
        const FVector2f D=Goal-B.Pos;
        const float Way=D.Size();
        // Loose at first, then sure of where it is going.
        B.Vel+=(D.GetSafeNormal()*(B.bFull?11.f:8.5f)-B.Vel)*(B.Time<14?.04f:.16f);
        B.Pos+=B.Vel;
        if(B.bFull) { if(Way<26) { B.Life=0; if(Mended<BloodFull) { ++Mended; Heal(1); } Fx.Sparks(Goal,0,4,.5f,SpireRgb(Red)); } }
        else if(I>=0&&Way<24)
        {
            Hit(Enemies[I],10,true,.25f); Fx.Sparks(B.Pos,0,6,.7f,SpireRgb(Red));
            // Only a bat that was paid for carries something home.
            if(B.bPlain) B.Life=0; else { B.bFull=true; B.Life=FMath::Max(B.Life,120); }
        }
    }
    bEcho=false;
    Bats.RemoveAll([](const FBat& B){ return B.Life<=0; });
}

// ---- What it looks like

namespace
{
    /** One bat from a few strokes, so that it takes any color. */
    void PaintBat(FSpirePainter& P,FVector2f At,float Flap,float Size,uint32 Body,uint32 Rim)
    {
        const float Lift=FMath::Sin(Flap)*.62f;
        for(const float Q:{-1.f,1.f})
        {
            const FVector2f Elbow=At+FVector2f(Q*.62f,-.3f-Lift*.6f)*Size, Tip=At+FVector2f(Q*1.22f,.12f-Lift)*Size;
            P.Line(At,Elbow,Size*.5f,Size*.66f,SpireRgb(Rim),SpireRgb(Rim)); P.Line(Elbow,Tip,Size*.62f,1,SpireRgb(Rim),SpireRgb(Rim));
            P.Line(At,Elbow,Size*.34f,Size*.48f,SpireRgb(Body),SpireRgb(Body)); P.Line(Elbow,Tip,Size*.44f,1,SpireRgb(Body),SpireRgb(Body));
            P.Line(At+FVector2f(Q*.12f,-.2f)*Size,At+FVector2f(Q*.22f,-.56f)*Size,Size*.18f,1,SpireRgb(Body),SpireRgb(Body));
        }
        P.Line(At-FVector2f(0,.3f*Size),At+FVector2f(0,.42f*Size),Size*.42f,Size*.16f,SpireRgb(Body),SpireRgb(Body));
    }
}
void ASpireHUD::DrawOrganBehind(FSpirePainter& P,const ASpireController& A,FVector2f At,float Time)
{
    if(A.Hero()!=SpireHero::Organist) return;
    if(A.Recital&&!A.Ulting&&A.Phase==ESpirePhase::Run)
    {
        const int32 Look=A.WornSkin(A.Hero());
        if(const FSpireFrame* Stand=Art.Organ(Look,FSpireArt::OrganAlone,A.Recital<18?.75f:.25f))
        {
            const FVector2f Foot(At.X+A.OrganX-A.X,At.Y);
            const float Seen=FMath::Min(1.f,A.Recital/10.f);
            // A chord lights the whole of it, then it dies down.
            float Loud=0;
            for(const FChord& C:Chords) { const int32 Age=A.RecitalLength-A.Recital-C.At; if(Age>=0&&Age<40) Loud=FMath::Max(Loud,(1-Age/40.f)*(C.Damage>30?1.f:.7f)); }
            P.Soft(Art.Glow,Foot-FVector2f(0,100),FVector2f(400,340),SpireRgb(Glow(Look),(.22f+.4f*Loud)*Seen));
            const float Dim=.72f+.4f*Loud;
            P.Sprite(*Stand,Foot,FLinearColor(Dim,Dim,Dim,.92f*Seen));
            for(int32 K=0;K<7;K++)
            {
                const float Beat=FMath::Max(0.f,FMath::Sin(Time*9+K*1.9f));
                if(Beat>.5f) P.Soft(Art.Glow,Foot+FVector2f((K-3)*19.f,-150.f+FMath::Abs(K-3)*11.f),FVector2f(40,54),SpireRgb(Glow(Look),(Beat-.4f)*Seen));
            }
            return;
        }
        // The organ stands behind the hero, its pipes lit in turn by the music.
        const float In=FMath::Min(1.f,(A.RecitalLength-A.Recital)/20.f)*FMath::Min(1.f,A.Recital/24.f);
        P.Soft(Art.Glow,At-FVector2f(0,80),FVector2f(420,340),SpireRgb(Red,.34f*In));
        for(int32 K=0;K<11;K++)
        {
            const float Off=(K-5)*17.f, Tall=(150-FMath::Abs(K-5)*15.f)*In, Lit=FMath::Max(0.f,FMath::Sin(Time*9+K*1.9f));
            const FVector2f Foot=At+FVector2f(Off,-26);
            P.Line(Foot,Foot-FVector2f(0,Tall),13,11,SpireRgb(0x1a0a10,.85f*In),SpireRgb(0x3a2418,.85f*In));
            P.Line(Foot-FVector2f(2,0),Foot-FVector2f(2,Tall),4,3,SpireRgb(0x6a4a24,.8f*In),SpireRgb(Brass,(.45f+.5f*Lit)*In));
            if(Lit>.6f) P.Soft(Art.Glow,Foot-FVector2f(0,Tall),FVector2f(44,44),SpireRgb(Brass,.8f*(Lit-.4f)*In));
        }
    }
}
void ASpireHUD::DrawOrgan(FSpirePainter& P,const ASpireController& A,FVector2f At,float T,float Time)
{
    if(A.Hero()!=SpireHero::Organist) return;
    if(A.Roll&&A.Phase==ESpirePhase::Run)
    {
        const float K=1-(A.Roll-T)/14.f, Open=FMath::Sin(FMath::Clamp(K,0.f,1.f)*PI);
        P.Soft(Art.Puff,At-FVector2f(12*A.Face,34),FVector2f(110,80),SpireRgb(0x12040a,.75f),Time*4,false);
        // The painted dash has its own bats; these few trail along.
        const FSpireFrame* Wing=Art.Organ(A.WornSkin(A.Hero()),FSpireArt::OrganBat,FMath::Frac(Time*4));
        for(int32 I=0;I<(Wing?4:9);I++)
        {
            const float Q=I*2.399f+K*2.4f, Far=8+Open*(14+I*3.4f);
            const FVector2f Spot=At+FVector2f(FMath::Cos(Q)*Far*1.25f-A.Face*(Wing?30.f+I*14.f:I*2.f)*Open,-36+FMath::Sin(Q)*Far*.8f);
            if(Wing) P.Sprite(*Wing,Spot,SpireRgb(I%2?Glow(A.WornSkin(A.Hero())):0x6a4050,.9f*Open),A.Face<0,1.1f);
            else PaintBat(P,Spot,Time*34+I*1.7f,8+I%3*2.f,0x1c060e,I%3?Red:Deep);
        }
    }
    for(int32 I=0;I<A.Bats.Num();I++)
    {
        const ASpireController::FBat& B=A.Bats[I];
        const FVector2f Q=B.Old+(B.Pos-B.Old)*T;
        const uint32 Lit=Glow(A.WornSkin(A.Hero()));
        P.Soft(Art.Glow,Q,FVector2f(44,44),SpireRgb(B.bFull?Red:Lit,B.bFull?.75f:.4f));
        const FLinearColor Own=SpireRgb(Lit);
        if(const FSpireFrame* Wing=Art.Organ(A.WornSkin(A.Hero()),FSpireArt::OrganBat,FMath::Frac(Time*4.5f+I*.31f))) P.Sprite(*Wing,Q,B.bFull?SpireRgb(0xff3048):FLinearColor(.4f+.35f*Own.R,.36f+.35f*Own.G,.44f+.35f*Own.B,1),B.Vel.X<0,1.25f);
        else PaintBat(P,Q,Time*30+I*2.1f,B.bFull?11.f:9.f,B.bFull?0x8a1024:0x1c060e,Red);
    }
}
void ASpireHUD::DrawOrganStatus(FSpirePainter& P,const ASpireController& A,float Time)
{
    if(A.Hero()!=SpireHero::Organist) return;
    P.Text(TEXT("BLOOD"),26,62,SpireRgb(A.Vial?0xffffff:0x7a8890),1.4f);
    for(int32 I=0;I<A.BloodFull;I++) P.Rect(78.f+I*13,64,10,9,I<A.Vial?SpireRgb(Red):SpireRgb(0x2a3640,.9f));
    if(A.Recital)
    {
        P.Text(TEXT("TOCCATA"),480,124,SpireRgb(Brass,.75f+.25f*FMath::Sin(Time*8)),2.2f,.5f);
        P.Rect(390,144,180,5,SpireRgb(0x0a121e,.8f)); P.Rect(390,144,180*FMath::Min(1.f,float(A.Recital)/A.RecitalLength),5,SpireRgb(Red));
    }
}
bool ASpireHUD::DrawOrganPower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float S,uint32 Tint,float Alpha)
{
    if(Who!=SpireHero::Organist) return false;
    const ASpireController* A=Cast<ASpireController>(PlayerOwner);
    if(const FSpireFrame* Icon=Art.Organ(A?A->WornSkin(Who):0,FSpireArt::OrganIcons,bUltimate?.8f:.3f))
    {
        P.Sprite(*Icon,At,Tint==0xffffff?FLinearColor(1.1f,1.1f,1.1f,Alpha):FLinearColor(.42f,.46f,.5f,Alpha),false,S*1.12f/64); return true;
    }
    const FLinearColor Ink=SpireRgb(Tint,Alpha), Own=SpireRgb(Tint==0xffffff?Red:Tint,Alpha);
    if(bUltimate)
    {
        for(int32 K=0;K<5;K++) { const float Q=(K-2)*.17f, Tall=.4f-FMath::Abs(K-2)*.12f; P.Line(At+FVector2f(Q,.3f)*S,At+FVector2f(Q,-Tall)*S,.11f*S,.11f*S,K%2?Own:Ink,K%2?Own:Ink); }
        P.Rect(At.X-.42f*S,At.Y+.29f*S,.84f*S,.08f*S,Ink);
        return true;
    }
    for(const float Q:{-1.f,1.f})
    {
        P.Line(At,At+FVector2f(Q*.24f,-.16f)*S,.16f*S,.22f*S,Ink,Ink); P.Line(At+FVector2f(Q*.24f,-.16f)*S,At+FVector2f(Q*.46f,.1f)*S,.2f*S,1,Ink,Ink);
        P.Line(At+FVector2f(Q*.05f,-.1f)*S,At+FVector2f(Q*.09f,-.26f)*S,.08f*S,1,Ink,Ink);
    }
    P.Line(At-FVector2f(0,.12f)*S,At+FVector2f(0,.2f)*S,.16f*S,.06f*S,Ink,Ink); P.Soft(Art.Disc,At+FVector2f(0,.33f)*S,FVector2f(.13f,.17f)*S,Own,0,false);
    return true;
}
