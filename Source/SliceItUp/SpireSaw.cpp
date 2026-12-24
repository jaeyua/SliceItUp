#include "Spire.h"
#include "SpirePaint.h"

// The sawhand: three forms, each with its own way to fight. The first is a person with a big saw; Redline wears two ring
// saws and a loop of chain; Overdrive is an engine beast on a clock. Everything about him lives here.

namespace
{
    constexpr uint32 Teal=0x3fc8b8, Brass=0xffb84a, Ember=0xff5a3a, Verdigris=0x5fe0a8, Furnace=0xff9a30;
    constexpr int32 DragLength=40, HookLength=26, SpinLength=44;
    /** The colour of what a foe is made of: by place first, then by kind where everyone bleeds. */
    uint32 BloodOf(const FSpireEnemy& E)
    {
        static const uint32 Places[]={0,0xe8f0ff,0x6af0b8,0x58b8ff,0x9ae8ff,0x8ad838,0xb070ff,0xf0f4ff,0xe0a848,0x38d8e0,0xff58a0,0xffc020,0x5068ff,0xc090ff,0xff7ad8,0xd8e8b0,0x50f0d0};
        static const uint32 Kinds[]={0xc02038,0x78d030,0x9048e0,0xe06a18};
        return E.Look>0&&E.Look<int32(UE_ARRAY_COUNT(Places))?Places[E.Look]:Kinds[FMath::Clamp(E.Kind,0,3)];
    }
}

const FSpireSawForm& SpireSawForm(int32 Form)
{
    static const FSpireSawForm Info[]={
        {TEXT("SAWHAND"),TEXT("ROAD CUT"),TEXT("REDLINE"),Teal,Brass,22,16,104,17,16,false,1.05f,170},
        {TEXT("REDLINE"),TEXT("LONG CHAIN"),TEXT("OVERDRIVE"),Ember,Brass,17,18,118,11,10,true,.95f,150},
        {TEXT("OVERDRIVE"),TEXT("FULL THROTTLE"),TEXT("LAST SHIFT"),Verdigris,Furnace,31,26,168,17,14,true,1.4f,190}};
    return Info[FMath::Clamp(Form,0,2)];
}

void ASpireController::TemperSaw(FSpireHeroInfo& Me,bool bLast)
{
    if(Hero()!=SpireHero::Saw) return;
    const FSpireSawForm& F=SpireSawForm(SawForm);
    Me.Damage=F.Damage; Me.Finisher=F.Finisher; Me.Reach=F.Reach; Me.Time=F.Time; Me.Cool=F.Cool; Me.bPierce=F.bPierce; Me.Power=F.Power;
    // The third cut of the first form stays in the wood: it bites once now and keeps grinding.
    if(!SawForm&&bLast) { Me.Finisher=2; Grind=18; }
    if(SawForm==2) SawWave(bLast);
}
void ASpireController::SawWave(bool bLast)
{
    // Nothing the beast does is aimed at one foe: a rake to both sides, a swing of the antlers overhead, a slam that runs along the
    // floor. Whoever the claws themselves reach is left to the swing, so that nobody is struck twice.
    const float Wide=bLast?330.f:Combo==1?230.f:240.f, Tall=Combo==1?170.f:95.f;
    const float Claw=SpireSawForm(2).Reach;
    const bool bWas=bEcho; bEcho=true;
    for(int32 I=0;I<Enemies.Num();I++)
    {
        FSpireEnemy& E=Enemies[I];
        const float D=(E.X-X)*Face, Up=Gap(E,Y);
        if(E.HP<=0||FMath::Abs(D)>Wide||Up>Tall||(D>=-20&&D<Claw&&Up<69)) continue;
        Hit(E,bLast?38:24,true,bLast?1.6f:1.1f);
        if(bLast&&E.HP>0) { E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?10:36); }
    }
    bEcho=bWas;
    Fx.Ring({X,Y-(Combo==1?70.f:24.f)},40,Wide*2,bLast?20:13,SpireRgb(bLast?Furnace:Verdigris,.9f));
    if(bLast)
    {
        Shake=FMath::Max(Shake,11.f); ShakeAt=FVector2f(0,11); Fx.Flash({X,Y-10},300,10,SpireRgb(Furnace,.8f));
        for(int32 I=1;I<=5;I++) for(const float S:{-1.f,1.f}) { Fx.Dust({X+S*I*60.f,Y},S,3,1.6f); Fx.Sparks({X+S*I*60.f,Y-4},S,5,1.1f,SpireRgb(I%2?Furnace:Verdigris)); }
        Sfx(ESpireSound::Slam,X,1,.8f);
    }
}
int32 ASpireController::BearSaw(int32 Damage) const
{
    return Hero()!=SpireHero::Saw||!SawForm?Damage:FMath::Max(1,Damage*(SawForm==1?17:12)/20);
}
void ASpireController::SawLanded(FSpireEnemy& E,int32 Damage)
{
    if(Hero()!=SpireHero::Saw) return;
    // Every hit warms the engine up.
    if(!SawForm) Nova=FMath::Max(0,Nova-10);
    else if(Damage>0&&++SawFed%(SawForm==1?4:3)==0) HP=FMath::Min(MaxHealth(),HP+1);
    // The cut stays open for a moment, along the way the saw went.
    const float Long=(E.Kind==3?74.f:44.f)*(1+.16f*GoreLevel()), Tilt=(Swing&&Combo==1?-.7f:Combo==2?.1f:.7f)*Face+FMath::FRandRange(-.25f,.25f);
    if(Fx.bBlood) { const FVector2f Mid(E.X,E.Y-(E.Kind==3?60.f:34.f)), Way(FMath::Cos(Tilt)*Long,FMath::Sin(Tilt)*Long); Tear(Mid-Way,Mid+Way,(bEcho?6.f:10.f)+2.5f*GoreLevel(),BloodOf(E)); }
    SawBleed({E.X,E.Y-(E.Kind==3?56.f:32.f)},E.X>=X?1.f:-1.f,.5f+.12f*GoreLevel(),BloodOf(E));
}
void ASpireController::SawFell(const FSpireEnemy& E)
{
    if(Hero()!=SpireHero::Saw) return;
    if(!SawForm) { Nova=FMath::Max(0,Nova-50); return; }
    Gore=FMath::Min(Gore+(E.Kind==3?8:1),GoreFull);
    Nova=FMath::Max(0,Nova-40);
    if(SawForm==2) Raw=FMath::Min(RawMost,Raw+(E.Kind==3?300:45));
    const float K=1.f+.35f*GoreLevel();
    for(const float S:{-1.f,1.f}) SawBleed({E.X,E.Y-34},S,K*(E.Kind==3?2.f:1.f),BloodOf(E));
    HP=FMath::Min(MaxHealth(),HP+(SawForm==1?2:3));
}
void ASpireController::SawBleed(FVector2f At,float Dir,float Power,uint32 Tone)
{
    Fx.Spray(At,Dir,Power,SpireRgb(Tone));
    // Late in a rampage it reaches the glass.
    if(Fx.bBlood&&SawForm&&GoreLevel()>=2&&Power>=1&&FMath::Abs(At.X-X)<260&&SawStains.Num()<14)
    {
        FSpireStain S; S.At=FVector2f(FMath::FRandRange(40.f,920.f),FMath::FRandRange(70.f,470.f)); S.Size=FMath::FRandRange(26.f,62.f); S.Tone=Tone; S.Life=S.Long=FMath::RandRange(130,220);
        SawStains.Add(S);
    }
}
bool ASpireController::SawSkill()
{
    const FVector2f Chest(X,Y-30);
    if(!SawForm)
    {
        SawDo=DragLength; Swing=0;
        Fx.Sparks({X+30*Face,Y-4},-Face,16,1.1f,SpireRgb(Brass)); Fx.Smoke(Chest,-Face,6,SpireRgb(0x98a0a8,.5f));
    }
    else if(SawForm==1)
    {
        // The chain runs out as far as the first foe it can bite.
        int32 Best=-1; float Near=430;
        for(int32 I=0;I<Enemies.Num();I++) { const float D=(Enemies[I].X-X)*Face; if(Enemies[I].HP>0&&D>0&&D<Near&&Gap(Enemies[I],Y)<80&&!InRock((Enemies[I].X+X)*.5f,Y-20)) { Near=D; Best=I; } }
        SawDo=HookLength; HookTo=FVector2f(X+(Best>=0?Near:300.f)*Face,Y-32);
        if(Best>=0)
        {
            FSpireEnemy& E=Enemies[Best];
            Hit(E,30,true,.5f);
            if(E.HP>0) { E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?16:60); if(E.Kind!=3&&E.Kind!=1) E.Pull=FMath::Clamp(X+58*Face,E.Left,E.Right); }
        }
    }
    else { SawDo=SpinLength; Safe=FMath::Max(Safe,20); Fx.Ring(Chest,30,260,16,SpireRgb(Verdigris)); Shake=FMath::Max(Shake,8.f); }
    return true;
}
void ASpireController::SawUltimate()
{
    if(SawForm==2)
    {
        // The last shift: everything it has left, and then it is a person again.
        Ulting=UltLength; Swing=Roll=Guard=Strike=JumpBuffer=SawDo=Grind=0; Vx=Push=0;
        Sfx(ESpireSound::Cast,X,.8f,.6f);
        return;
    }
    SawTo=SawForm+1; SawCut=SawTo==1?CutLength2:CutLength3;
    Swing=Roll=Guard=Strike=JumpBuffer=SawDo=Grind=Casting=0; Vx=Push=0;
    Sfx(ESpireSound::Cast,X,.9f,.55f);
}
void ASpireController::SawFrame()
{
    // The drawing sets the time: chains fill the room, seven cuts land from its frame 11 to 25, and the jaws close on 26.
    for(int32 I=0;I<7;I++) if(Ulting==54-I*5)
    {
        Around({X,Y},330,170,23,1.1f,30); Shake=FMath::Max(Shake,9.f);
        Fx.Ring({X,Y-40},30,360,12,SpireRgb(I%2?Furnace:Verdigris)); Sfx(ESpireSound::UltSaw,X,.6f,1.f+I*.06f);
    }
    if(Ulting==21)
    {
        Around({X,Y},420,220,110,1.9f,90); Shake=18; Punch=.08f;
        Fx.Flash({X,Y-40},620,16,SpireRgb(Furnace)); Fx.Dust({X,Y},0,30,2.4f); Sfx(ESpireSound::BossSlam,X,1.2f,.8f);
    }
    if(!Ulting) SawBack();
}
void ASpireController::SawInto(int32 Form)
{
    SawForm=Form; SawCut=0; Rip=RipLength; SawDo=Grind=0; Safe=FMath::Max(Safe,60);
    Bolt=0; Nova=PerkWait(Form==1?1080:420,true); Raw=Form==2?RawLength:0;
    HP=FMath::Min(MaxHealth(),HP+MaxHealth()*(Form==1?20:35)/100); Drain=float(HP)/MaxHealth();
    const FSpireSawForm& F=SpireSawForm(Form);
    Fx.Flash({X,Y-34},Form==1?420:640,16,SpireRgb(F.Tone)); Fx.Ring({X,Y-34},30,Form==1?360.f:520.f,22,SpireRgb(F.Edge)); Fx.Sparks({X,Y-34},0,Form==1?40:70,1.6f,SpireRgb(Brass));
    Shake=Form==1?12.f:18.f; Punch=.07f; Sfx(ESpireSound::UltSaw,X,1.2f,Form==1?1.f:.75f);
    Around({X,Y},Form==1?170.f:260.f,130,Form==1?36:70,1.7f,60);
    Label(X,Y-104,F.Name,F.Tone,3);
}
void ASpireController::SawBack()
{
    // The metal goes soft and runs off him.
    if(!SawForm||Melt) return;
    MeltFrom=SawForm; Melt=SawForm==1?MeltLength2:MeltLength3; SawForm=0; Raw=0; SawDo=Grind=Swing=Casting=0; Bolt=0;
    Nova=PerkWait(SpireHeroInfo(SpireHero::Saw).UltimateWait,true); Safe=FMath::Max(Safe,Melt+20);
    Sfx(ESpireSound::Freeze,X,.9f,.5f);
}
bool ASpireController::StepSawCut()
{
    if(!SawCut) return false;
    --SawCut; Safe=FMath::Max(Safe,14);
    const int32 Full=(SawTo==1?CutLength2:CutLength3)-CutLead, Age=Full-SawCut;
    // First it tears out of him where he stands; the reel takes over from there.
    if(Age<0) { if(SawCut%6==0) { Shake=FMath::Max(Shake,6.f); SawBleed({X,Y-40},SawCut%12?1.f:-1.f,.8f,0xc02038); Fx.Sparks({X,Y-40},0,8,1,SpireRgb(Brass)); } return true; }
    if(Age==Full/4||Age==Full/2) { Shake=FMath::Max(Shake,10.f); Sfx(ESpireSound::Clink,X,1.2f,.6f); }
    if(Age==Full*3/4) { Shake=14; Sfx(ESpireSound::SkillSaw,X,1.2f,SawTo==1?1.f:.7f); }
    if(!SawCut) { Profile->Arms[SpireHero::Saw]|=SawTo; SawInto(SawTo); Save(); }
    return true;
}
void ASpireController::StepSaw()
{
    for(FSpireStain& S:SawStains) { --S.Life; S.At.Y+=.12f; }
    SawStains.RemoveAll([](const FSpireStain& S){ return S.Life<=0; });
    if(Hero()!=SpireHero::Saw) return;
    if(Rip) --Rip;
    if(!Roll&&!Dash) bRush=false;
    if(Melt)
    {
        // Nothing to do but wait for it to set.
        --Melt; Swing=0; if(bGround) X=OldX;
        if(Melt%4==0) Fx.Smoke({X,Y-20},0,1,SpireRgb(0xc89050,.4f));
        if(!Melt) { PetOut=PetLength; PetAt=PetWas=FVector2f(X-12*Face,Y); }
    }
    if(Raw&&!--Raw) SawBack();
    if(!SawForm&&Gore&&Ticks%40==0) --Gore;
    if(Grind)
    {
        --Grind;
        if(Grind%5==0) { Around({X+62.f*Face,Y},56,62,7,.25f,8); Fx.Sparks({X+70*Face,Y-34},-Face,8,1,SpireRgb(Brass)); }
    }
    if(SawDo)
    {
        --SawDo;
        if(!SawForm)
        {
            if(!OnChain&&!InRock(X+22*Face,Y-20)) X=FMath::Clamp(X+Face*5.2f,RoomLow(),RoomHigh());
            Fx.Sparks({X+44*Face,Y-3},-Face,3,1.1f,SpireRgb(Brass));
            if(SawDo%7==0) Around({X+44.f*Face,Y},58,56,13,.9f,20);
        }
        else if(SawForm==2&&SawDo%7==0) { Around({X,Y},190,130,20,1.2f,24); Fx.Ring({X,Y-40},40,330,12,SpireRgb(SawDo%2?Furnace:Verdigris)); Sfx(ESpireSound::SwingSaw,X,.8f,.7f); }
    }
    if(Roll||Dash)
    {
        // Three ways to get there: dragged along by the saw, rolling inside the rings, or antlers first.
        FlairDash();
        if(!SawForm) Fx.Sparks({X+26*Face,Y-3},-Face,4,1.2f,SpireRgb(Brass));
        else if(SawForm==1) { if(Roll%4==2) Around({X,Y},54,54,9,.5f,10); Fx.Sparks({X,Y-3},-Face,3,1,SpireRgb(Ember)); }
        else { if(Roll%5==3) { Around({X+40.f*Face,Y},84,84,22,1.8f,34); Shake=FMath::Max(Shake,5.f); } Fx.Dust({X,Y},-Face,2,1.4f); Fx.Smoke({X-20*Face,Y-70},-Face,1,SpireRgb(0x303834,.7f)); }
    }
    // Sprocket trots a step behind, and bites whoever comes close.
    if(PetOut) --PetOut;
    PetWas=PetAt;
    if(SawForm||Melt) { PetAt=PetWas=FVector2f(X,Y); return; }
    const FVector2f Goal(X-46.f*Face,Y);
    if((PetAt-Goal).Size()>520) PetAt=PetWas=Goal;
    const float Step01=FMath::Clamp((Goal.X-PetAt.X)*.12f,-6.f,6.f);
    PetAt.X+=FMath::Abs(Goal.X-PetAt.X)>8?Step01:0; PetAt.Y+=(Goal.Y-PetAt.Y)*.25f;
    if(FMath::Abs(Step01)>.4f) PetFace=Step01>0?1:-1;
    if(PetWait) --PetWait; else
        for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-PetAt.X)<74&&Gap(E,PetAt.Y)<44)
        {
            PetWait=70; PetFace=E.X>PetAt.X?1:-1;
            const bool bWas=bEcho; bEcho=true; Hit(E,8,true,.3f); bEcho=bWas;
            break;
        }
}
void ASpireController::ResetSaw(bool bRun)
{
    SawCut=Melt=SawDo=Grind=PetOut=Rip=0; bRush=false; Shows.Reset(); Tears.Reset(); Strokes.Reset(); SawStains.Reset(); PetAt=PetWas=FVector2f(X-40,Y);
    if(bRun) { SawForm=Raw=Gore=SawFed=0; }
}

// ---- What it looks like

void ASpireHUD::DrawChainLoop(FSpirePainter& P,FVector2f At,float Wide,float Tall,float Turn,int32 Teeth,uint32 Tone,float Alpha)
{
    for(int32 I=0;I<Teeth;I++)
    {
        const float Q=(I+Turn)*2*PI/Teeth, Next=Q+2*PI/Teeth;
        const FVector2f A0(FMath::Cos(Q)*Wide,FMath::Sin(Q)*Tall), A1(FMath::Cos(Next)*Wide,FMath::Sin(Next)*Tall);
        P.Line(At+A0,At+A1,4.5f,4.5f,SpireRgb(0x181c20,Alpha),SpireRgb(0x181c20,Alpha)); P.Line(At+A0,At+A1,2.4f,2.4f,SpireRgb(Tone,Alpha),SpireRgb(Tone,Alpha));
        P.Line(At+A0,At+A0*1.22f+(A1-A0)*.4f,3.4f,.6f,SpireRgb(0xf4ead0,Alpha),SpireRgb(Tone,Alpha));
    }
}
void ASpireHUD::DrawSaw(FSpirePainter& P,const ASpireController& A,FVector2f At,const FSpireFrame& F,float Time)
{
    if(A.Hero()!=SpireHero::Saw) return;
    const float Face=float(A.Face);
    if(A.Melt&&Art.SawAdd(A.WornSkin(A.Hero()),FSpireArt::AddMelt2,0)) return;
    if(A.Melt)
    {
        // Brass wax, running down and pooling.
        const int32 Full=A.MeltFrom==1?A.MeltLength2:A.MeltLength3; const float K=1-float(A.Melt)/Full;
        for(int32 I=0;I<11;I++)
        {
            const float QX=At.X+(I-5)*6.f*(A.MeltFrom==2?1.5f:1.f), Late=.09f*(I*7%5), Down=FMath::Clamp((K-Late)*1.7f,0.f,1.f), Top=At.Y-(A.MeltFrom==2?92:72)*(1-Down);
            P.Rect(QX-3,Top,7,FMath::Max(0.f,At.Y-Top),SpireRgb(I%2?0xc88a3a:0x8a5a28,.95f*(1-K*.6f))); P.Soft(Art.Disc,FVector2f(QX,Top),FVector2f(9,12),SpireRgb(0xffcf80,1-K),0,false);
        }
        P.Soft(Art.Disc,At,FVector2f(40+90*K,12),SpireRgb(0xc88a3a,1-K*K),0,false);
        return;
    }
    if(A.SawForm==1)
    {
        P.Soft(Art.Glow,At-FVector2f(0,40),FVector2f(170,170),SpireRgb(Ember,.14f+.05f*FMath::Sin(Time*11)));
        if(A.SawDo)
        {
            const float K=FMath::Sin(FMath::Clamp(float(A.SawDo)/HookLength,0.f,1.f)*PI); const FVector2f From=At+FVector2f(22*Face,-34), To=From+(A.HookTo-From)*K;
            const int32 Links=FMath::Max(2,int32((To-From).Size()/9));
            for(int32 I=0;I<Links;I++) { const FVector2f L0=From+(To-From)*(float(I)/Links), L1=From+(To-From)*(float(I+1)/Links); P.Line(L0,L1,I%2?6.f:3.f,I%2?6.f:3.f,SpireRgb(I%2?Brass:0x30383c),SpireRgb(I%2?Ember:0x8a9498)); }
        }
    }
    if(A.SawForm==1&&A.Roll) for(const float S:{0.f,1.5708f}) DrawChainLoop(P,At-FVector2f(0,30),40*FMath::Abs(FMath::Cos(S+Time*6))+8,40,Time*14,16,S>0?Brass:Ember,.95f);
    if(A.SawForm==2)
    {
        // The furnace breathes.
        P.Soft(Art.Glow,At-FVector2f(0,48),FVector2f(1,1)*(130+26*FMath::Sin(Time*9)),SpireRgb(Furnace,.14f)); P.Soft(Art.Glow,At-FVector2f(0,50),FVector2f(330,280),SpireRgb(Verdigris,.1f));
        if(A.SawDo) for(int32 I=0;I<3;I++) P.Arc(At-FVector2f(0,44),90+I*30.f,14,Time*1300+I*120,Time*1300+I*120+120,A.Face,SpireRgb(I%2?Furnace:Verdigris,.8f),SpireRgb(0xffffff,.8f),.5f);
    }
    if(!A.SawForm)
    {
        const FVector2f Q=A.PetOut?At+(A.PetAt-At)*(1-float(A.PetOut)/A.PetLength):A.PetWas+(A.PetAt-A.PetWas)*A.Between();
        const bool bMoves=FMath::Abs(A.PetAt.X-A.PetWas.X)>.4f; const int32 Row=A.PetOut?6:A.PetWait>50?3:A.Phase==ESpirePhase::Won?4:bMoves?1:0;
        const float K=Row==6?1-float(A.PetOut)/A.PetLength:Row==3?1-(A.PetWait-50)/20.f:FMath::Frac(Time*(Row==1?2.2f:1.6f));
        if(const FSpireFrame* Beast=Art.Pet(A.WornSkin(A.Hero()),Row,K)) P.Sprite(*Beast,Q+FVector2f(0,2),FLinearColor(1.1f,1.1f,1.1f,1),A.PetFace<0);
    }
}
/** Black above and below, and how to skip once it has been seen. */
void ASpireHUD::SawBars(FSpirePainter& P,const ASpireController& A,float In)
{
    P.Rect(-130,0,1220,58,SpireRgb(0x000000,In)); P.Rect(-130,482,1220,58,SpireRgb(0x000000,In));
    if(A.Profile->Arms[SpireHero::Saw]&A.SawTo) P.Text(A.bTouch?TEXT("TAP ATTACK TO SKIP"):TEXT("ATTACK  SKIP"),936,506,SpireRgb(0xc8c8c8,.8f*In),1.4f,1);
}
void ASpireHUD::DrawSawFront(FSpirePainter& P,const ASpireController& A,float Time)
{
    // On the glass: stains, then a transformation over everything.
    for(const FSpireStain& S:A.SawStains)
    {
        const float K=FMath::Min(1.f,S.Life/50.f)*.62f; const FLinearColor C=SpireRgb(S.Tone,K);
        P.Soft(Art.Puff,S.At,FVector2f(S.Size,S.Size*.9f),C,S.Size,false); P.Rect(S.At.X-2,S.At.Y,4,S.Size*(1.3f-float(S.Life)/S.Long),C);
    }
    if(!A.SawCut) return;
    const int32 Full=(A.SawTo==1?A.CutLength2:A.CutLength3)-A.CutLead;
    if(A.SawCut>=Full) return;
     const float K=1-float(A.SawCut)/Full, In=FMath::Min(1.f,FMath::Min(Full-A.SawCut,A.SawCut)/8.f);
    const FSpireSawForm& F=SpireSawForm(A.SawTo); const bool bBig=A.SawTo==2;
    P.Rect(-130,0,1220,540,SpireRgb(0x060608,In));
    const FVector2f Mid(480+(1-K)*(bBig?70:40),280);
    P.Soft(Art.Glow,Mid,FVector2f(1,1)*(500+700*K*K),SpireRgb(F.Tone,.55f*In));
    for(int32 I=0;I<(bBig?44:28);I++) { const float Q=I*2.399f, R=FMath::Frac(I*.37f+Time*1.6f); const FVector2f Way(FMath::Cos(Q),FMath::Sin(Q)); P.Line(Mid+Way*(180+420*R),Mid+Way*(240+560*R),1,5,SpireRgb(F.Edge,0),SpireRgb(F.Edge,.5f*In*K)); }
    // The drawn reel, one for Redline and two for Overdrive. Without it the shots below are put together from the bodies.
    const float Run=K*(bBig?2.f:1.f); const int32 Part=FMath::Min(bBig?1:0,FMath::FloorToInt(Run)), Reel=FSpireArt::AddReel+(bBig?1+Part:0);
    if(const FSpireFrame* One=Art.SawAdd(A.WornSkin(A.Hero()),Reel,Run-Part))
    {
        // A phone is wider than the reel, so it grows until both sides are covered; what it loses above and below is under the bars.
        const float Out=FSpirePainter::Bleed(Canvas->SizeX,Canvas->SizeY);
        P.Sprite(*One,FVector2f(480,270),FLinearColor(1,1,1,In),false,FMath::Max(2.f,(960+2*Out)/480));
        const float Name=FMath::Clamp((K-.82f)*9,0.f,1.f)*In;
        if(Name>0) { P.Soft(Art.Streak,FVector2f(480,442),FVector2f(1100,110),SpireRgb(F.Tone,.6f*Name)); P.Text(F.Name,480,412,SpireRgb(0xffffff,Name),bBig?9.f:7.f,.5f); }
        const float Cutting=bBig?FMath::Max(0.f,1-FMath::Abs(K-.5f)*30):0;
        P.Rect(-130,0,1220,540,SpireRgb(0xffffff,Cutting*.5f*A.Fx.Glare));
        SawBars(P,A,In); return;
    }
    // Close on the belt, where Sprocket locks in; then on the face; then the whole of him.
    const int32 Shot=K<.3f?0:K<.62f?1:2; const float Q=Shot==0?K/.3f:Shot==1?(K-.3f)/.32f:(K-.62f)/.38f;
    if(Shot==0) { P.Soft(Art.Disc,Mid,FVector2f(260,260),SpireRgb(0x2a3034,In),0,false); DrawChainLoop(P,Mid+FVector2f((1-FMath::Min(1.f,Q*1.6f))*-420,0),92,92,Time*(3+22*Q),18,Brass,In); P.Soft(Art.Star,Mid,FVector2f(1,1)*340*Q,SpireRgb(0xffffff,Q*In),Time*3); }
    else
    {
        const FSpireFrame* Next=Art.Saw(Shot==1&&Q<.5f?A.SawForm:A.SawTo,A.WornSkin(A.Hero()),Shot==1?ESpireClip::Idle:ESpireClip::Select,Shot==1?Q:FMath::Min(.99f,Q));
        const FSpireFrame& Body=Next?*Next:Art.Hero(A.Hero(),0,ESpireClip::Idle,0);
        const float S=Shot==1?(bBig?8.f:13.f)+2*Q:bBig?3.9f-.5f*Q:7.5f-1.5f*Q; const FVector2f Feet(Mid.X,Shot==1?(bBig?800.f:920.f)+40*Q:(bBig?440.f:470.f)+(bBig?10:30)*Q);
        P.Sprite(Body,Feet,FLinearColor(.25f+Q,.25f+Q,.25f+Q,In),false,S);
        DrawChainLoop(P,FVector2f(Mid.X,Shot==1?120.f:110.f),Shot==1?230.f:120.f,Shot==1?46.f:26.f,Time*8,20,F.Edge,In*Q);
        if(Shot==2) for(const float W:{-1.f,1.f}) DrawChainLoop(P,Mid+FVector2f(W*(bBig?330:260),20),bBig?92.f:62.f,bBig?92.f:62.f,Time*10*W,18,F.Tone,In);
        if(Shot==2) { P.Soft(Art.Streak,FVector2f(480,442),FVector2f(1100,110),SpireRgb(F.Tone,.6f*In)); P.Text(F.Name,480,412,SpireRgb(0xffffff,In),bBig?9.f:7.f,.5f); }
    }
    const float Flash=FMath::Max(0.f,1-FMath::Min(FMath::Abs(K-.3f),FMath::Abs(K-.62f))*40);
    P.Rect(-130,0,1220,540,SpireRgb(0xffffff,Flash*.55f*A.Fx.Glare));
    SawBars(P,A,In);
}
void ASpireHUD::DrawSawStatus(FSpirePainter& P,const ASpireController& A,float Time)
{
    if(A.Hero()!=SpireHero::Saw) return;
    const FSpireSawForm& F=SpireSawForm(A.SawForm);
    P.Text(F.Name,26,62,SpireRgb(F.Tone),1.4f);
    if(A.SawForm) for(int32 I=0;I<4;I++) P.Rect(116+I*13.f,64,10,9,I<=A.GoreLevel()?SpireRgb(0xd02838):SpireRgb(0x2a3640,.9f));
    if(A.SawForm==1) P.Text(A.bTouch?TEXT("COOL DOWN TO GO BACK"):A.bPad?TEXT("L2  COOL DOWN"):TEXT("C  COOL DOWN"),180,62,SpireRgb(0xb8c4c8),1.2f);
    if(A.SawForm==2)
    {
        const float K=FMath::Min(1.f,float(A.Raw)/A.RawLength);
        P.Text(TEXT("OVERDRIVE"),480,124,SpireRgb(Verdigris,.75f+.25f*FMath::Sin(Time*8)),2.2f,.5f); P.Rect(390,144,180,5,SpireRgb(0x0a121e,.8f)); P.Rect(390,144,180*K,5,SpireRgb(Furnace));
    }
}
bool ASpireHUD::DrawSawIcon(FSpirePainter& P,const ASpireController& A,int32 Index,FVector2f At,float S,bool bDim,float Alpha)
{
    const FSpireFrame* Icon=A.Hero()==SpireHero::Saw?Art.SawIcon(Index):A.Hero()==SpireHero::Organist&&Index%3==0&&Index<9?Art.Organ(A.WornSkin(A.Hero()),FSpireArt::OrganIcons,0):nullptr;
    if(Icon) P.Sprite(*Icon,At,bDim?FLinearColor(.42f,.46f,.5f,Alpha):FLinearColor(1.1f,1.1f,1.1f,Alpha),false,S*1.12f/64);
    return Icon!=nullptr;
}
bool ASpireHUD::DrawSawPower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float S,uint32 Tint,float Alpha)
{
    if(Who!=SpireHero::Saw) return false;
    const ASpireController* A=Cast<ASpireController>(PlayerOwner);
    const int32 Form=A&&A->Hero()==Who&&A->Phase!=ESpirePhase::Hub?A->SawForm:0;
    if(const FSpireFrame* Icon=Art.SawIcon(Form*3+(bUltimate?2:1)))
    {
        const FLinearColor C=Tint==0xffffff?FLinearColor(1.1f,1.1f,1.1f,Alpha):FLinearColor(.42f,.46f,.5f,Alpha);
        P.Sprite(*Icon,At,C,false,S*1.12f/64); return true;
    }
    const FSpireSawForm& F=SpireSawForm(bUltimate?FMath::Min(2,Form+1):Form); const uint32 Tone=Tint==0xffffff?F.Tone:Tint;
    auto Cut=[&](float X0,float Y0,float X1,float Y1,float W0,float W1,uint32 C){ P.Line(At+FVector2f(X0,Y0)*S,At+FVector2f(X1,Y1)*S,W0*S,W1*S,SpireRgb(C,Alpha),SpireRgb(C,Alpha)); };
    if(bUltimate&&Form==0) { DrawChainLoop(P,At,.3f*S,.3f*S,0,9,Tone,Alpha); Cut(-.13f,0,.13f,0,.12f,.12f,Tint); return true; }
    if(bUltimate) { for(const float W:{-1.f,1.f}) { Cut(W*.06f,.1f,W*.22f,-.14f,.1f,.08f,Tone); Cut(W*.22f,-.14f,W*.4f,-.2f,.08f,.03f,Tone); Cut(W*.22f,-.14f,W*.2f,-.4f,.08f,.03f,Tone); } Cut(0,-.02f,0,.36f,.26f,.12f,Tint); if(Form==2) DrawChainLoop(P,At,.42f*S,.42f*S,0,14,Tint,Alpha); return true; }
    if(Form==0) { Cut(-.38f,-.2f,-.14f,-.04f,.26f,.22f,Tone); Cut(-.12f,-.03f,.34f,.26f,.13f,.09f,Tint); Cut(-.4f,.36f,.42f,.36f,.05f,.05f,Tone); return true; }
    if(Form==1) { for(int32 I=0;I<4;I++) Cut(-.38f+I*.17f,.26f-I*.13f,-.26f+I*.17f,.17f-I*.13f,I%2?.12f:.06f,I%2?.12f:.06f,I%2?Tone:Tint); Cut(.26f,-.22f,.42f,-.08f,.1f,.02f,Tint); Cut(.26f,-.22f,.18f,-.42f,.1f,.02f,Tint); return true; }
    for(int32 I=0;I<3;I++) P.Arc(At,.36f*S,.09f*S,I*120.f,I*120.f+80,1,SpireRgb(I%2?Tint:Tone,Alpha),SpireRgb(Tint,Alpha),1);
    Cut(-.08f,0,.08f,0,.16f,.16f,Tint);
    return true;
}
