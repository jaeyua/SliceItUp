#include "Spire.h"
#include "SpirePaint.h"

// The foes that only turn up later: each breaks one habit the early places teach.

bool ASpireController::StepSpecial(FSpireEnemy& E,float DX,float DY)
{
    using namespace SpireSpecial;
    if(!E.Special) return false;
    const float Far=FMath::Abs(DX);
    const bool bLevel=FMath::Abs(DY)<70, bNear=Far<Sight(560)&&FMath::Abs(DY)<(E.Special==Crease?330:230);
    auto Stride=[&E](float Pace){ E.X=FMath::Clamp(E.X+E.Face*Pace,E.Left,E.Right); E.Walk+=FMath::Abs(Pace); };
    auto Ready=[&E](int32 For){ E.Wind=E.Long=For; };
    const float Here=E.X+DX;
    if(E.Spell)
    {
        const int32 T=--E.Spell;
        switch(E.Special)
        {
        case Understudy:
            // Off stage, then back on behind the player: a thin red line shows where first.
            if(T==58) { E.bGone=true; Fx.Smoke({E.X,E.Y-26},0,12,SpireRgb(0x2a1030,.95f)); Sfx(ESpireSound::Shade,E.X,.8f); }
            if(T==32)
            {
                E.X=E.OldX=FMath::Clamp(X-78.f*Face,E.Left,E.Right); E.Face=X>=E.X?1:-1; E.bGone=false;
                Fx.Smoke({E.X,E.Y-26},0,8,SpireRgb(0x2a1030,.9f)); Sfx(ESpireSound::Alert,E.X,1,1.4f);
            }
            if(T==8) { Blow(E,E.X+48*E.Face,62,15,false); E.Push=9.f*E.Face; }
            if(!T) { E.Cool=100; E.bGone=false; E.Recover=30; }
            break;
        case Crease:
            // Folds itself away, and a slit opens beside the player, on whatever they stand on.
            if(T==SlitOpen)
            {
                E.bGone=true; Fx.Smoke({E.X,E.Y-40},0,6,SpireRgb(0x140a24,.9f)); Sfx(ESpireSound::Shade,E.X,.8f,1.3f);
                float L=0,R=0;
                E.ToY=FloorUnder(X,Y-4);
                if(!Ledge(X,E.ToY,L,R)||R-L<30) { L=X-20; R=X+20; }
                E.ToX=X-62.f*Face; if(E.ToX<L||E.ToX>R) E.ToX=X+62.f*Face;
                E.ToX=FMath::Clamp(E.ToX,L,R); E.Left=L; E.Right=R; E.Face=X>=E.ToX?1:-1;
                Sfx(ESpireSound::Snip,E.ToX,1,.8f);
            }
            if(T==SlitOut)
            {
                E.X=E.OldX=E.ToX; E.Y=E.Home=E.ToY; E.bGone=false; E.bAloft=false; E.Rise=0; E.Push=0;
                Fx.Ring({E.X,E.Y-40},20,120,12,SpireRgb(0xb07aff)); Sfx(ESpireSound::Swing,E.X,1,1.3f);
            }
            if(T==SlitSlash) E.Face=X>=E.X?1:-1;
            if(T==SlitSlash/2) Blow(E,E.X+46*E.Face,64,15,false);
            if(!T) { E.Cool=110; E.Recover=30; }
            break;
        case Bellringer:
            if(T==28)
            {
                int32 Out=0;
                for(const FSpireEnemy& O:Enemies) Out+=O.Special==Clapper&&O.HP>0;
                Sfx(ESpireSound::Toll,E.X,1,1.3f); Fx.Ring({E.X,E.Y-46},20,300,22,SpireRgb(0xffd070));
                for(int32 S=-1;S<=1&&Out<4;S+=2,Out++)
                {
                    FSpireEnemy C{FMath::Clamp(E.X+S*64.f,E.Left,E.Right),E.Y,0,14,0};
                    C.Special=Clapper; Toughen(C); C.Left=E.Left; C.Right=E.Right; C.bSeen=true; C.Cool=40; C.Home=E.Home;
                    Arrivals.Add(C); Fx.Ring({C.X,C.Y-16},70,10,14,SpireRgb(0xffd070));
                }
            }
            if(!T) E.Cool=250;
            break;
        case Kettle:
            if(T%4==0) Fx.Smoke({E.X,E.Y-54},0,2,SpireRgb(0xf0f4ff,.7f));
            if(T==18)
            {
                Fx.Ring({E.X,E.Y-30},24,320,16,SpireRgb(0xffd8b0)); Fx.Flash({E.X,E.Y-30},280,10,SpireRgb(0xffb070)); Shake=FMath::Max(Shake,9.f); Sfx(ESpireSound::BossSlam,E.X,.9f,1.5f);
                if(FMath::Abs(X-E.X)<150&&FMath::Abs(Y-E.Y)<130) Hurt(16,&E);
            }
            if(!T) { E.Cool=120; E.Recover=40; }
            break;
        default: E.Spell=0; break;
        }
        return true;
    }
    if(E.Wind)
    {
        if(--E.Wind) return true;
        switch(E.Special)
        {
        case Doorman: Blow(E,E.X+58*E.Face,78,17,true); E.Recover=56; E.Cool=70; break;
        case Clapper: E.Push=8.f*E.Face; Blow(E,E.X+34*E.Face,42,8,false); E.Cool=60; break;
        case Kettle: Blow(E,E.X+46*E.Face,66,14,false); E.Cool=E.HP*2<E.Max?34:56; break;
        case Lamplighter:
        {
            FSpireShot S{{E.X+18.*E.Face,E.Y-62.},{FMath::Clamp(double(DX)/44,-8.5,8.5),-5.2},false,9,150};
            S.Kind=ESpireShot::Lamp; S.Turn=E.Move; Shots.Add(S);
            Sfx(ESpireSound::Throw,E.X,1,1.2f); E.Recover=22; E.Cool=95; E.Move=(E.Move+1)%4;
            break;
        }
        default: Blow(E,E.X+44*E.Face,56,12,false); E.Cool=60; break;
        }
        return true;
    }
    if(!bNear&&E.Special!=Collector) return true;
    if(!E.bSeen&&bNear) { E.bSeen=true; E.Alert=40; Sfx(ESpireSound::Alert,E.X); E.Turn=0; }
    if(!E.bSeen||E.Recover) return true;
    E.Face=DX>=0?1:-1;
    switch(E.Special)
    {
    case Understudy:
        if(!E.Cool&&Far<440) E.Spell=66; else if(Far<150&&E.Left<E.X-4&&E.X+4<E.Right) { E.Face=-E.Face; Stride(1.7f); E.Face=-E.Face; } else if(Far>260) Stride(2.4f);
        break;
    case Doorman:
        // Turns slowly, so getting round it works.
        if(E.Move!=E.Face) { if(++E.Turn<26) E.Face=E.Move?E.Move:E.Face; else { E.Turn=0; E.Move=E.Face; } } else E.Turn=0;
        if(!E.Move) E.Move=E.Face;
        if(!E.Cool&&Far<104&&bLevel&&DX*E.Face>0) Ready(34); else if(Far>60) Stride(1.25f);
        break;
    case Crease:
        if(!E.Cool&&(!bLevel||Far>150)) E.Spell=SlitOpen+30; else if(!E.Cool&&Far<72&&bLevel) Ready(24); else if(Far>52&&bLevel) Stride(1.7f);
        break;
    case Bellringer:
        if(!E.Cool&&Far<520) E.Spell=60; else if(Far<210) { E.Face=-E.Face; Stride(1.7f); E.Face=-E.Face; }
        break;
    case Clapper: if(!E.Cool&&Far<76&&bLevel) Ready(18); else if(Far>40) Stride(3); break;
    case Kettle:
    {
        // The hotter it gets, the faster it comes.
        const float Heat3=1-float(E.HP)/E.Max;
        if(Ticks%12==0&&Heat3>.3f) Fx.Smoke({E.X,E.Y-54},0,1,SpireRgb(0xf0f4ff,.4f+.4f*Heat3));
        if(!E.Cool&&Heat3>.55f&&Far<130&&E.Turn++%2==0) { E.Spell=60; Sfx(ESpireSound::Whistle,E.X,.6f,1.5f); }
        else if(!E.Cool&&Far<92&&bLevel) Ready(FMath::RoundToInt(28-10*Heat3)); else if(Far>50) Stride(1.4f+2.1f*Heat3);
        break;
    }
    case Lamplighter:
        if(!E.Cool&&Far<430&&Far>70) Ready(36); else if(Far<170) { E.Face=-E.Face; Stride(1.5f); E.Face=-E.Face; } else if(Far>330) Stride(1.5f);
        break;
    case Collector:
        // Wants nothing but the way out; corner it before it is gone.
        if(++E.Turn>900) { E.HP=0; Fx.Smoke({E.X,E.Y-26},0,16,SpireRgb(0x2a1a10,.95f)); Label(E.X,E.Y-90,TEXT("GOT AWAY"),0xffe08a,2); return true; }
        if(E.Rush) { --E.Rush; E.Face=E.Move; Stride(8.5f); if(Ticks%3==0) Fx.Dust({E.X,E.Y},-E.Face,1,.8f); return true; }
        if((E.X<=E.Left+6&&DX>0)||(E.X>=E.Right-6&&DX<0)) { if(Far<150) { E.Rush=40; E.Move=DX>0?1:-1; Sfx(ESpireSound::Roll,E.X); } }
        else if(Far<420) { E.Face=-E.Face; Stride(3.7f); }
        break;
    default: break;
    }
    (void)Here;
    return true;
}
void ASpireController::EliteFell(FSpireEnemy& E)
{
    if(E.Special==SpireSpecial::Collector&&E.Turn<=900) { Loot+=80+10*Depth; Label(E.X,E.Y-120,FString::Printf(TEXT("+%d GOLD"),80+10*Depth),0xf5b83a,2.6f); Spill({E.X,E.Y-30},4,true); }
    if(!E.Elite) return;
    Spill({E.X,E.Y-30},1,true);
    Label(E.X,E.Y-126,TEXT("ELITE DOWN"),0xffb030,2.4f);
    if(E.Elite&SpireElite::Splitting) for(int32 S=-1;S<=1;S+=2)
    {
        FSpireEnemy C{FMath::Clamp(E.X+S*40.f,E.Left,E.Right),E.Y,E.Kind,E.Max/6,E.Max/6};
        C.Look=E.Look; C.Special=E.Special; C.Left=E.Left; C.Right=E.Right; C.Home=E.Home; C.bSeen=true; C.Cool=50; C.Stun=20;
        Arrivals.Add(C); Fx.Ring({C.X,C.Y-20},90,10,14,SpireRgb(0xffb030));
    }
    if(E.Elite&SpireElite::Volatile) { AddLate({E.X,E.Y},115,16,58,false); Sfx(ESpireSound::Cast,E.X,1,.6f); }
}
