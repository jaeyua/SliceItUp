#include "Spire.h"
#include "SpirePaint.h"
#include "SpireLate.h"

// The people of the late places, two to each: one that comes at the player and one that makes them move.
// A wind-up always comes first (E.Wind counts down), the blow lands when it runs out, and an opening follows.

namespace
{
    // Health before the floor is counted in: the first and the second of each place. The last place borrows from all.
    constexpr int32 WildLife[][2]={{78,96},{70,44},{40,92},{72,58},{42,74},{50,84},{66,38},{88,70},{82,64}};
    constexpr int32 KeeperLife[]={430,460,450,470,460,490,480,500,520,540};
    int32 Who(const FSpireEnemy& E) { return E.Look*2+E.Kind; }
    enum
    {
        Deacon=SpireLate::Salt*2, Pillarwife, Ladle, Slagling, Eel, EmptyDiver, Prophorse, Prompter, Waxdrone, Smoker,
        Paperleech, Blotter, Lensmonk, Startick, Ticketbear, Stiltchoir, Rootstag, Mourner
    };
}
void ASpireController::LateSpawn(FSpireEnemy& E) const
{
    if(!IsLate(E)) return;
    // There are two peoples to a place, no third.
    if(E.Kind==2) E.Kind=1;
    E.HP=E.Kind==3?KeeperLife[E.Look-SpireLate::First]:WildLife[FMath::Min(E.Look-SpireLate::First,8)][E.Kind];
}
bool ASpireController::Rooted(const FSpireEnemy& E) const { return IsLate(E)&&E.Kind<3&&!E.Special&&(Who(E)==Pillarwife||Who(E)==Prompter); }
bool ASpireController::StepWild(FSpireEnemy& E,float DX,float DY)
{
    if(!IsLate(E)||E.Look>=SpireLate::Morning||E.Kind>1||E.Special||E.bTwin) return false;
    const float Off=FMath::Abs(DX);
    const bool bLevel=FMath::Abs(DY)<70, bNear=Off<Sight(560)&&FMath::Abs(DY)<300;
    const FLinearColor Tone=SpireRgb(SpireRealmInfo(E.Look).Tone);
    auto Stride=[&E](float Pace){ E.X=FMath::Clamp(E.X+E.Face*Pace,E.Left,E.Right); E.Walk+=FMath::Abs(Pace); };
    auto Away=[&](float Pace){ E.Face=-E.Face; Stride(Pace); E.Face=-E.Face; };
    auto Ready=[&E](int32 For,int32 Move){ E.Wind=E.Long=For; E.Move=Move; };
    auto Send=[&](ESpireShot Kind,FVector2D From,FVector2D Speed,int32 Damage,int32 Life){ FSpireShot S{From,Speed,E.Charm>0,E.Charm?Damage*2:Damage,Life}; S.Kind=Kind; Shots.Add(S); };
    // Warned blows on the floor. Whoever is bound to the player aims them at old friends.
    auto Under=[&](float At,float Reach,int32 Damage,int32 Wait){ if(At>E.Left-60&&At<E.Right+60) AddLate({At,FloorUnder(At,E.Y-4)},Reach,Damage,Wait,E.Charm>0); };
    // The same, wherever the player stands: a ledge is no shelter from these.
    auto Mark=[&](float At,float Reach,int32 Damage,int32 Wait){ if(E.Charm) Under(E.X+DX,Reach,Damage,Wait); else AddLate({At,FloorUnder(At,FMath::Min(Y,E.Y)-4)},Reach,Damage,Wait,false); };

    if(E.Rush)
    {
        --E.Rush;
        const int32 Kind=Who(E);
        Stride(Kind==Eel?9.f:Kind==Prophorse?8.f:Kind==Rootstag?8.6f:Kind==Waxdrone?8.f:6.2f);
        if(!E.Charm&&!E.Turn&&FMath::Abs(X-E.X)<30&&FMath::Abs(Y-E.Y)<(Kind==Eel||Kind==Paperleech?30:44)) { E.Turn=1; Hurt(Kind==Rootstag||Kind==Prophorse?14:11,&E); }
        if(E.Charm&&E.Rush%8==0) Blow(E,E.X+20*E.Face,40,12,false);
        if(Ticks%4==0) Fx.Dust({E.X,E.Y},-E.Face,1,.8f);
        // Runs into its own wall and has to shake it off.
        const bool bWall=E.X<=E.Left+1||E.X>=E.Right-1;
        if(bWall) { if(Kind==Rootstag||Kind==Prophorse) { E.Stun=46; Shake=FMath::Max(Shake,5.f); Sfx(ESpireSound::Land,E.X,1,.7f); } E.Rush=0; }
        if(!E.Rush) { E.Cool=70; E.Recover=26; }
        return true;
    }
    if(E.Wind)
    {
        --E.Wind;
        // The second swing of whoever has two, a beat later than expected.
        if(E.Wind) return true;
        const int32 Way=E.Face;
        E.Cool=62;
        switch(Who(E))
        {
        case Deacon:
            // The censer goes out, and on its way back it is heavier.
            if(!E.Move) { Blow(E,E.X+62*Way,58,13,false); Under(E.X+62.f*Way,52,12,34); E.Cool=78; }
            else { Blow(E,E.X+30*Way,46,11,false); E.Push=-7.f*Way; }
            break;
        case Pillarwife:
            // She never moves. The salt does.
            for(int32 I=0;I<3;I++) Under(E.X+(90.f+I*104)*Way,46,13,20+I*13);
            if(DY<-44) Mark(X,46,13,46);
            Sfx(ESpireSound::Smash,E.X,.9f,.7f); Fx.Ring({E.X,E.Y-40},20,170,14,Tone); E.Recover=30; E.Cool=110;
            break;
        case Ladle:
            if(!E.Move) { Blow(E,E.X+52*Way,56,13,false); break; }
            {
                FSpireShot S{{E.X+22.*Way,E.Y-66.},{FMath::Clamp(double(DX)/51,-8.5,8.5),-5.2},E.Charm>0,10,150};
                S.Kind=ESpireShot::Lamp; S.Turn=0; Shots.Add(S);
            }
            Sfx(ESpireSound::Throw,E.X,1,.8f); E.Recover=24; E.Cool=100;
            break;
        case Slagling: E.Rush=34; E.Turn=0; Sfx(ESpireSound::Roll,E.X,.9f,1.3f); break;
        case Eel: E.Rush=40; E.Turn=0; Sfx(ESpireSound::Zap,E.X,.7f,1.3f); break;
        case EmptyDiver:
            if(!E.Move) { Blow(E,E.X+58*Way,70,16,true); E.Recover=48; E.Cool=80; break; }
            Send(ESpireShot::Orb,{E.X+24.*Way,E.Y-50.},{2.4*Way,0},11,210); Sfx(ESpireSound::Cast,E.X,.8f,1.4f); E.Recover=24; E.Cool=100;
            break;
        case Prophorse: E.Rush=52; E.Turn=0; Sfx(ESpireSound::Dash,E.X,1,.7f); break;
        case Prompter:
            // Whispers the player's next three lines, always half a step behind them.
            for(int32 I=0;I<3;I++) Mark(X+Vx*I*10,44,11,34+I*24);
            Label(E.X,E.Y-104,TEXT("PSST"),0xffc0d8,1.8f); Sfx(ESpireSound::Alert,E.X,.8f,1.5f); E.Recover=24; E.Cool=130;
            break;
        case Waxdrone: E.Rush=30; E.Turn=0; Sfx(ESpireSound::Swing,E.X,.8f,1.7f); break;
        case Smoker:
            if(!E.Move) { Blow(E,E.X+44*Way,52,12,false); break; }
            for(int32 I=0;I<2;I++) Send(ESpireShot::Orb,{E.X+26.*Way,E.Y-34.-I*40},{(2.8-I*.5)*Way,0},9,130);
            Fx.Smoke({E.X+30.f*Way,E.Y-44},Way,12,SpireRgb(0xf0d8a0,.7f)); Sfx(ESpireSound::Cast,E.X,.8f,.7f); E.Recover=24; E.Cool=105;
            break;
        case Paperleech: E.Rush=16; E.Turn=0; Sfx(ESpireSound::Snip,E.X,.7f,1.5f); break;
        case Blotter:
            if(!E.Move) { Blow(E,E.X+50*Way,66,15,true); E.Recover=40; break; }
            Send(ESpireShot::Wave,{E.X+30.*Way,E.Y-12.},{4.4*Way,0},12,120); Fx.Smoke({E.X+30.f*Way,E.Y-10},Way,10,SpireRgb(0x1a1830,.95f)); Sfx(ESpireSound::Shade,E.X,.9f,.8f); E.Recover=24; E.Cool=95;
            break;
        case Lensmonk:
        {
            // A blade of light at knee height, as long as the room. The thin line shows it while the monk aims.
            Fx.Beam({E.X+24.f*Way,E.Y-24},{E.X+460.f*Way,E.Y-24},9,16,Tone); Sfx(ESpireSound::BossSlam,E.X,.7f,1.8f); E.Recover=30; E.Cool=110;
            if(E.Charm) Blow(E,E.X+200*Way,220,14,false);
            else if(DX*Way>0&&Off<460&&Y>E.Y-30&&Y<E.Y+20) Hurt(14,&E);
            break;
        }
        case Startick:
            // Goes off, and has to grow its light back.
            Fx.Ring({E.X,E.Y-14},16,190,14,Tone); Fx.Flash({E.X,E.Y-14},220,10,Tone); Blow(E,E.X,88,13,false); E.Recover=50; E.Cool=130;
            break;
        case Ticketbear:
            Blow(E,E.X+(E.Move?70:54)*Way,E.Move?66:62,E.Move?16:12,E.Move>0);
            if(!E.Move) { E.Push=6.f*Way; Ready(30,1); E.Recover=0; } else { E.Recover=46; E.Cool=84; }
            break;
        case Stiltchoir:
            if(!E.Move) { Blow(E,E.X+36*Way,46,13,false); Under(E.X+110.f*Way,44,12,22); Under(E.X-60.f*Way,44,12,38); break; }
            for(int32 S=-1;S<=1;S+=2) Send(ESpireShot::Wave,{E.X+S*30.,E.Y-12.},{S*4.4,0},11,110);
            Fx.Ring({E.X,E.Y-60},20,220,18,Tone); Sfx(ESpireSound::Toll,E.X,.8f,1.7f); E.Recover=24; E.Cool=110;
            break;
        case Rootstag:
            if(!E.Move) { Blow(E,E.X+56*Way,60,14,false); break; }
            E.Rush=54; E.Turn=0; Sfx(ESpireSound::Dash,E.X,1,.55f);
            break;
        default:
            // The mourner's roots come up where the player is, then where they were going.
            Mark(X,50,12,40); Mark(X+Vx*26,50,12,66);
            Fx.Ring({E.X,E.Y-40},20,180,18,Tone); Sfx(ESpireSound::Downfall,E.X,.7f,1.4f); E.Recover=26; E.Cool=115;
            break;
        }
        return true;
    }
    if(!bNear) return true;
    if(!E.bSeen) { E.bSeen=true; E.Alert=40; Sfx(ESpireSound::Alert,E.X); }
    if(E.Recover) return true;
    E.Face=DX>=0?1:-1;
    const bool bFree=!E.Cool;
    // Those who like some distance fight all the same once there is none left.
    const bool bCorner=E.bPerch||E.X<E.Left+6||E.X>E.Right-6;
    // Someone waiting on a ledge gets company: close enough to jump up after them.
    if(DY<-44&&Perched>30&&Off>240&&!Rooted(E)) { Stride(2.2f); return true; }
    switch(Who(E))
    {
    case Deacon: if(bFree&&bLevel&&Off<56) Ready(22,1); else if(bFree&&bLevel&&Off<120) Ready(32,0); else if(Off>82) Stride(1.5f); break;
    case Pillarwife: if(bFree&&Off<380) Ready(44,0); break;
    case Ladle: if(bFree&&bLevel&&Off<92) Ready(26,0); else if(bFree&&Off>140&&Off<420) Ready(38,1); else if(Off>230||(Off>60&&Off<130)) Stride(1.5f); break;
    case Slagling: if(bFree&&bLevel&&Off<240) Ready(24,0); else if(Off>120) Stride(2.6f); break;
    case Eel: if(bFree&&bLevel&&Off<330&&(Off>60||bCorner)) Ready(32,0); else if(Off<130) Away(2.2f); else if(Off>270) Stride(2.4f); break;
    case EmptyDiver: if(bFree&&bLevel&&Off<112) Ready(40,0); else if(bFree&&Off>170&&Off<430) Ready(36,1); else if(Off>76) Stride(1.05f); break;
    case Prophorse: if(bFree&&bLevel&&Off<400&&(Off>90||bCorner)) Ready(38,0); else if(Off<150) Away(1.9f); else if(Off>360) Stride(2); break;
    case Prompter: if(bFree&&Off<470) Ready(42,0); break;
    case Waxdrone: if(bFree&&bLevel&&Off<260) Ready(28,0); else if(Off>190) Stride(2.4f); else if(Off<90) Away(1.8f); break;
    case Smoker: if(bFree&&bLevel&&Off<84) Ready(24,0); else if(bFree&&Off<390&&Off>120) Ready(38,1); else if(Off>250||(Off>58&&Off<110)) Stride(1.4f); break;
    case Paperleech: if(bFree&&bLevel&&Off<130) Ready(20,0); else if(Off>84) Stride(2.9f); break;
    case Blotter: if(bFree&&bLevel&&Off<100) Ready(34,0); else if(bFree&&Off>150&&Off<400) Ready(36,1); else if(Off>70) Stride(1.25f); break;
    case Lensmonk: if(bFree&&bLevel&&Off<430) Ready(48,0); else if(Off<180) Away(1.4f); else if(Off>380) Stride(1.4f); break;
    case Startick: if(bFree&&Off<66&&bLevel) { Ready(38,0); Sfx(ESpireSound::Clink,E.X,.8f,1.8f); } else if(bFree||Off>150) Stride(3.1f); else if(Off<110) Away(2.2f); break;
    case Ticketbear: if(bFree&&bLevel&&Off<104) Ready(32,0); else if(Off>62) Stride(1.7f); break;
    case Stiltchoir: if(bFree&&bLevel&&Off<94) Ready(28,0); else if(bFree&&Off<360&&Off>130) Ready(42,1); else if(Off>170||(Off>60&&Off<120)) Stride(1.8f); break;
    case Rootstag: if(bFree&&bLevel&&Off<96) Ready(26,0); else if(bFree&&bLevel&&Off<430&&Off>150) Ready(40,1); else if(Off>66) Stride(1.8f); break;
    default: if(bFree&&Off<440) Ready(44,0); else if(Off<190) Away(1.2f); else if(Off>400) Stride(1.2f); break;
    }
    return true;
}
