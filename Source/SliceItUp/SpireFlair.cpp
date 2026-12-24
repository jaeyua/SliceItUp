#include "Spire.h"
#include "SpirePaint.h"

// What a skin does besides changing clothes: the trail behind a cut, what flies when it lands, how a foe goes, and what a
// dash leaves. A skin picks a theme and two colours; every hero and every bought weapon can use the same themes.

const FSpireFlair& SpireFlair(int32 Hero,int32 Look)
{
    using namespace SpireTheme;
    static const FSpireFlair None={Plain,0xffffff,0xffffff,0};
    static const FSpireFlair Saw[]={{Sawdust,0xffb84a,0x3fc8b8,1},{Paper,0xf4f0e0,0x88a0b8,1},{Voltage,0x58b8ff,0xe0f4ff,1.1f},{Gearwork,0xffb030,0xfff0b0,1.25f},{Spores,0x5fe0a8,0xc8ff9a,1.35f},{Meltdown,0xff8a30,0xfff0c0,1.6f},{Rage,0xff2a4a,0xffc040,2}};
    return Hero==SpireHero::Saw?Saw[FMath::Clamp(Look,0,6)]:None;
}

void FSpireFx::Mote(ESpireBit Kind,FVector2f At,FVector2f Vel,float Size,int32 Life,FLinearColor Color,float Gravity,float Spin,float Grow)
{
	FSpireBit& B=Add(Kind,At,Vel,Size,Life,Color);
	B.Gravity=Gravity; B.Spin=Spin; B.Grow=Grow; B.Drag=.95f;
}

static float Any(float A,float B) { return FMath::FRandRange(A,B); }

/** Loose pieces of a theme, thrown from one place. Force is how fast, Num how many before the skin has its say. */
static void Strew(FSpireFx& Fx,const FSpireFlair& S,FVector2f At,float Dir,int32 Num,float Force)
{
    using namespace SpireTheme;
    const FLinearColor A=SpireRgb(S.A), B=SpireRgb(S.B);
    for(int32 I=0;I<int32(Num*S.Much);I++)
    {
        const FVector2f Way(Dir*Any(-1.f,5.f)*Force+Any(-2.f,2.f),Any(-5.f,1.f)*Force), From=At+FVector2f(Any(-14,14),Any(-20,14));
        const FLinearColor& C=I%2?B:A;
        switch(S.Theme)
        {
        case Sawdust: Fx.Mote(I%3?ESpireBit::Spark:ESpireBit::Shard,From,Way,Any(1.5f,4),FMath::RandRange(16,38),C,.3f,.2f); break;
        // Memos: wide, slow and in no hurry to come down.
        case Paper: Fx.Mote(ESpireBit::Shard,From,Way*.7f,Any(6,11),FMath::RandRange(50,100),C,.05f,Any(-.16f,.16f)); break;
        case Voltage: { const FVector2f Kink(Any(-34,34),Any(-34,34)); Fx.Beam(From,From+Kink,2.4f,FMath::RandRange(5,12),C); Fx.Beam(From+Kink,From+Kink+FVector2f(Any(-26,26)+Dir*14,Any(-26,26)),1.6f,FMath::RandRange(5,12),B); break; }
        case Gearwork: Fx.Mote(ESpireBit::Star,From,Way,Any(12,24),FMath::RandRange(26,50),C,.34f,.3f,-.2f); if(I%4==0) Fx.Ring(From,6,Any(26,52),12,A); break;
        // Spores rise instead of falling.
        case Spores: Fx.Mote(I%3?ESpireBit::Glow:ESpireBit::Star,From,Way*.5f,Any(9,22),FMath::RandRange(40,90),C,-.05f,.04f); break;
        case Meltdown: Fx.Mote(I%3?ESpireBit::Drop:ESpireBit::Glow,From,Way*1.2f,I%3?Any(3,7):Any(26,48),FMath::RandRange(26,60),C,I%3?.36f:-.04f); break;
        case Rage:
            if(I%5==0) { const FVector2f To=From+FVector2f(Any(-70,70),Any(-90,20)); Fx.Beam(From,To,3.4f,9,A); Fx.Beam(To,To+FVector2f(Any(-40,40),Any(-40,40)),2,9,B); }
            else Fx.Mote(I%2?ESpireBit::Spike:ESpireBit::Glow,From,Way,Any(18,42),FMath::RandRange(10,34),C,I%2?0.f:-.12f,Any(-.2f,.2f));
            break;
        default: break;
        }
    }
}
void ASpireController::Tear(FVector2f From,FVector2f To,float Wide,uint32 Tone)
{
    if(Tears.Num()>=40) Tears.RemoveAt(0);
    FSpireTear T; T.A=From; T.B=To; T.Wide=Wide; T.Tone=Tone; T.Life=T.Long=34; T.Seed=FMath::RandHelper(1000);
    Tears.Add(T);
}
void ASpireController::Show(int32 Row,FVector2f At,int32 Way,int32 Time,float Scale,float Angle,bool bAlong)
{
    if(Shows.Num()>=16) Shows.RemoveAt(0);
    FSpireShow S; S.Row=Row; S.At=At; S.Face=Way; S.Life=S.Long=Time; S.Scale=Scale*FSpireArt::Texel; S.Angle=Angle; S.bAlong=bAlong; Shows.Add(S);
}
void ASpireController::FlairCut(bool bLast)
{
    const FSpireFlair& S=SpireFlair(Hero(),WornSkin(Hero()));
    if(Showpiece()) Show(FSpireArt::ArcSlash,FVector2f(X,Y-32),Face,18,FMath::Clamp(SwingReach/88,.9f,1.5f)*(bLast?1.2f:1.f),(Combo==1?-.6f:Combo==2?.2f:0.f)*Face);
    if(!S.Theme) return;
    Strew(Fx,S,{X+58.f*Face,Y-34},float(Face),bLast?12:6,bLast?1.3f:.9f);
    FSpireStroke Q; Q.Combo=Combo; Q.Face=Face; Q.Life=Q.Long=bLast?20:15; Q.At=FVector2f(X,Y-32); Q.Reach=SwingReach; Strokes.Add(Q);
    Show(FSpireArt::AddSlash,FVector2f(X+8.f*Face,Y-34),Face,bLast?18:15,SwingReach/(bLast?88.f:104.f),(Combo==1?-.7f:Combo==2?.25f:0.f)*Face);
}
void ASpireController::FlairHit(const FSpireEnemy& E)
{
    const FSpireFlair& S=SpireFlair(Hero(),WornSkin(Hero()));
    if(Showpiece()) Show(FSpireArt::ArcHit,FVector2f(E.X,E.Y-(E.Kind==3?56:32)),E.X>=X?1:-1,18,E.Kind==3?1.5f:1.f);
    if(!S.Theme) return;
    const float Dir=E.X>=X?1.f:-1.f; const FVector2f At(E.X,E.Y-(E.Kind==3?56:32));
    Strew(Fx,S,At,Dir,7,1);
    Fx.Flash(At,90*S.Much,7,SpireRgb(S.A,.7f));
    Show(FSpireArt::AddHit,At,Dir>0?1:-1,15,E.Kind==3?1.4f:1.f,Any(-.5f,.5f));
}
void ASpireController::FlairKill(const FSpireEnemy& E)
{
    using namespace SpireTheme;
    const FSpireFlair& S=SpireFlair(Hero(),WornSkin(Hero()));
    const FVector2f At(E.X,E.Y-(E.Kind==3?60:32)); const float Big=E.Kind==3?1.8f:1;
    if(Showpiece()) Show(FSpireArt::ArcKill,At,E.X>=X?1:-1,46,Big);
    if(!S.Theme) return;
    Strew(Fx,S,At,0,int32(22*Big),1.7f); Fx.Ring(At,16,200*Big*FMath::Min(1.5f,S.Much),18,SpireRgb(S.A));
    Show(FSpireArt::AddKill,At,E.X>=X?1:-1,34,Big*(SawForm==2?1.3f:1.f));
    // Each theme signs off in its own way.
    switch(S.Theme)
    {
    case Paper: for(int32 I=0;I<3;I++) Fx.Beam(At+FVector2f(-60,-30.f+I*30),At+FVector2f(60,-34.f+I*30),2,24,SpireRgb(S.B)); break;
    case Voltage: for(int32 I=0;I<3;I++) Fx.Beam(At+FVector2f(Any(-20,20),0),At+FVector2f(Any(-60,60),-320),6.f-I*1.5f,12+I*3,SpireRgb(I?S.A:S.B)); break;
    case Gearwork: for(int32 I=0;I<4;I++) Fx.Ring(At,10,60.f+I*46*Big,14+I*4,SpireRgb(I%2?S.B:S.A)); break;
    case Spores: Fx.Smoke(At,0,14,SpireRgb(S.A,.5f)); break;
    case Meltdown: Fx.Beam(At+FVector2f(0,40),At+FVector2f(0,-300),46*Big,18,SpireRgb(S.A,.7f)); Fx.Beam(At+FVector2f(0,40),At+FVector2f(0,-300),16*Big,22,SpireRgb(S.B)); break;
    case Rage:
        for(int32 I=0;I<3;I++) { const float Q=.5f+I*1.05f; const FVector2f Way(FMath::Cos(Q)*170*Big,FMath::Sin(Q)*170*Big); Tear(At-Way,At+Way,24*Big,I%2?S.B:S.A); }
        Fx.Flash(At,420*Big,14,SpireRgb(S.A,.8f)); Shake=FMath::Max(Shake,11.f);
        break;
    default: break;
    }
}
void ASpireController::FlairDash()
{
    const FSpireFlair& S=SpireFlair(Hero(),WornSkin(Hero()));
    if(!bRush) { bRush=true; Show(FSpireArt::AddDash+SawForm,{X,Y+2},Face,20,1,0,true); }
    if(S.Theme) Strew(Fx,S,{X-10.f*Face,Y-24},float(-Face),2,.6f);
}
void ASpireController::StepFlair()
{
    for(FSpireTear& T:Tears) { --T.Life; if(T.Life>18&&T.Life%4==0) Fx.Drip(T.A+(T.B-T.A)*Any(.15f,.85f),SpireRgb(T.Tone)); }
    Tears.RemoveAll([](const FSpireTear& T){ return T.Life<=0; });
    for(FSpireShow& Q:Shows) { --Q.Life; if(Q.bAlong) Q.At=FVector2f(X,Y+2); }
    Shows.RemoveAll([](const FSpireShow& Q){ return Q.Life<=0; });
    for(FSpireStroke& Q:Strokes) --Q.Life;
    Strokes.RemoveAll([](const FSpireStroke& Q){ return Q.Life<=0; });
}
void FSpireFx::Drip(FVector2f At,FLinearColor Color) { if(bBlood) Mote(ESpireBit::Drop,At,FVector2f(Any(-.6f,.6f),Any(0,1.4f)),Any(2,4.4f),FMath::RandRange(30,60),Color,.3f); }

void ASpireHUD::DrawFlair(FSpirePainter& P,const ASpireController& A,float Time)
{
    using namespace SpireTheme;
    const FSpireFlair& S=SpireFlair(A.Hero(),A.WornSkin(A.Hero()));
    for(const FSpireShow& Q:A.Shows)
        if(const FSpireFrame* One=Q.Row>=FSpireArt::ArcSlash?Art.Arc(Q.Row,1-(Q.Life-A.Between())/Q.Long):Art.SawAdd(A.WornSkin(A.Hero()),Q.Row,1-(Q.Life-A.Between())/Q.Long))
            P.Sprite(*One,Q.bAlong?FVector2f(FMath::Lerp(A.OldX,A.X,A.Between()),FMath::Lerp(A.OldY,A.Y,A.Between())+2):Q.At,FLinearColor(1.15f,1.15f,1.15f,1),Q.Face<0,Q.Scale,Q.Angle);
    // The arc made of light stands in until the drawn one is here.
    const bool bDrawn=A.Hero()==SpireHero::Saw&&Art.SawAdd(A.WornSkin(A.Hero()),FSpireArt::AddSlash,0);
    if(!bDrawn) for(const FSpireStroke& Q:A.Strokes)
    {
        const float K=1-(Q.Life-A.Between())/Q.Long, Fade=FMath::Clamp((1-K)*1.7f,0.f,1.f), R=Q.Reach*(.72f+.2f*K);
        const float From=(Q.Combo==1?95.f:Q.Combo==2?-28.f:-110.f), Whole=Q.Combo==2?56.f:Q.Combo==1?-190.f:185.f, To=From+Whole*FMath::Min(1.f,K*3.2f+.2f);
        auto On=[&](float Deg,float Far){ const float W=Deg*PI/180; return Q.At+FVector2f(FMath::Cos(W)*Far*Q.Face,FMath::Sin(W)*Far); };
        const int32 Steps=S.Theme==Voltage||S.Theme==Rage?13:18;
        for(int32 I=0;I<Steps;I++)
        {
            const float K0=float(I)/Steps, K1=float(I+1)/Steps, W0=From+(To-From)*K0, W1=From+(To-From)*K1; const uint32 C=I%2?S.B:S.A;
            float J0=0,J1=0;
            if(S.Theme==Voltage||S.Theme==Rage) { J0=11*FMath::Sin(I*5.3f+Q.Life*2.f); J1=11*FMath::Sin((I+1)*5.3f+Q.Life*2.f); }
            P.Line(On(W0,R+J0),On(W1,R+J1),2+9*K0*Fade,2+9*K1*Fade,SpireRgb(S.A,Fade*K0*.8f),SpireRgb(S.A,Fade*K1*.8f),true);
            switch(S.Theme)
            {
            // Torn edges: teeth that point outwards, sheets, rings of light, buds, or running metal.
            case Sawdust: case Rage: P.Line(On(W0,R+J0),On(W0+4,R+(S.Theme==Rage?34:16)*K0),5,.6f,SpireRgb(C,Fade*K0),SpireRgb(C,0)); break;
            case Paper: if(I%3==0) P.Rect(On(W0,R).X-5,On(W0,R).Y-7,10,13,SpireRgb(S.A,Fade*K0)); break;
            case Gearwork: if(I%3==0) P.Arc(On(W0,R),9,4,Time*500,Time*500+290,1,SpireRgb(C,Fade*K0),SpireRgb(S.B,Fade*K0),1); break;
            case Spores: if(I%2) P.Soft(Art.Glow,On(W0,R-6+K*22),FVector2f(24,24),SpireRgb(C,Fade*K0)); break;
            case Meltdown: P.Line(On(W0,R),On(W0,R)+FVector2f(0,34*K*K0),7,1.5f,SpireRgb(S.B,Fade*K0),SpireRgb(S.A,0),true); break;
            default: break;
            }
        }
        if(S.Theme==Rage) for(int32 I=0;I<Steps;I++) P.Line(On(From+(To-From)*I/Steps,R*.78f),On(From+(To-From)*(I+1)/Steps,R*.78f),4,4,SpireRgb(S.B,Fade*I/Steps),SpireRgb(S.B,Fade*I/Steps),true);
    }
    for(const FSpireTear& T:A.Tears)
    {
        // A rip in the air: ragged on both sides, dark in the middle, open for a moment and then running down.
        const float K=1-float(T.Life)/T.Long, Open=FMath::Min(1.f,K*7)*FMath::Clamp((1-K)*1.6f,0.f,1.f);
        const FVector2f D=T.B-T.A, Side=FVector2f(-D.Y,D.X).GetSafeNormal();
        FVector2f Up=T.A, Low=T.A; constexpr int32 Steps=12;
        for(int32 I=1;I<=Steps;I++)
        {
            const float Q=float(I)/Steps, Fat=FMath::Sin(Q*PI)*T.Wide*Open, R0=.55f+.45f*FMath::Sin(T.Seed+I*2.7f), R1=.55f+.45f*FMath::Sin(T.Seed*1.7f+I*3.9f);
            const FVector2f Mid=T.A+D*Q, U=Mid+Side*Fat*R0, L=Mid-Side*Fat*R1;
            const float Gap01=FMath::Max(1.f,(U-L).Size());
            P.Line((Up+Low)*.5f,Mid,Gap01*1.1f,Gap01*1.1f,SpireRgb(T.Tone,.95f*Open),SpireRgb(T.Tone,.95f*Open)); P.Line((Up+Low)*.5f,Mid,Gap01*.45f,Gap01*.45f,SpireRgb(0x12040a,.9f*Open),SpireRgb(0x12040a,.9f*Open));
            P.Line(Up,U,2.6f,2.6f,SpireRgb(0xffffff,.5f*Open),SpireRgb(T.Tone,Open)); P.Line(Low,L,2.6f,2.6f,SpireRgb(T.Tone,Open),SpireRgb(T.Tone,Open));
            if(I%3==0) P.Line(L,L+FVector2f(0,(16+T.Seed%5*5)*K*2.2f),3.6f,1,SpireRgb(T.Tone,Open),SpireRgb(T.Tone,.6f*Open));
            Up=U; Low=L;
        }
    }
}
