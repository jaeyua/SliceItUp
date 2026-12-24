#include "SpireLate.h"
#include "Spire.h"
#include "SpirePaint.h"
#include "SpireGuardian.h"

// What makes each guardian of the ten late places itself: the rule it lives by and what it does to its arena.
// The moves themselves are played by SpireGuardian.cpp; here some of them land in their own way.

namespace
{
    struct FOmenTone { uint32 Deep, Tone, Edge; };
    const FOmenTone& OmenTone(int32 Kind)
    {
        static const FOmenTone Tones[]={{0x0a2a4a,0x3c9ce0,0xd8f6ff},{0x4a1206,0xff6a1c,0xffe08a},{0x1c0a14,0x9a4a6a,0xf0c8d8},{0x2a2448,0xc8c0ff,0xffffff},{0x3a3010,0xffe890,0xffffff}};
        return Tones[FMath::Clamp(Kind,0,4)];
    }
    // How fast each of them comes on between moves.
    constexpr float Paces[]={1.5f,1.25f,1.35f,2.f,1.6f,2.1f,1.7f,2.1f,1.8f,1.1f};
    constexpr float SweepStep=92;
}
bool ASpireController::IsLate(const FSpireEnemy& E) const { return E.Look>=SpireLate::First&&E.Look<=SpireLate::Last; }
void ASpireController::Arena(const FSpireEnemy& E,float& L,float& R) const { L=E.Left; R=E.Right; KeepInFight(E.X,L,R); L=FMath::Max(L,E.X-900.f); R=FMath::Min(R,E.X+900.f); }
void ASpireController::AddOmen(int32 Kind,float A,float B,int32 Wait,int32 Life,int32 Damage,bool bFalse)
{
    if(Omens.Num()>=24||B-A<8) return;
    FSpireOmen O; O.A=A; O.B=B; O.Kind=Kind; O.Wait=Wait; O.Life=Life; O.Damage=Damage; O.bFalse=bFalse;
    Omens.Add(O);
}

// One rule each, also borrowed by the Leading Lady and by the last guardian of all.
void ASpireController::LateDominoes(const FSpireEnemy& E,int32 Many)
{
    // Pillars of salt go over one after another, away from the bishop. One of them holds.
    float L,R; Arena(E,L,R);
    const int32 Holds=1+FMath::RandHelper(FMath::Max(1,Many-1));
    for(int32 I=0;I<Many;I++)
    {
        const float At=E.X+(120.f+I*128)*E.Face;
        if(I!=Holds&&At>L&&At<R) AddLate({At,E.Y},56,13+Bite(),40+I*10,false);
    }
    Sfx(ESpireSound::Smash,E.X,1,.6f); Shake=FMath::Max(Shake,7.f);
}
void ASpireController::LateFlood(const FSpireEnemy& E)
{
    // The half the player stands in fills up; the other half stays dry.
    float L,R; Arena(E,L,R);
    const float Mid=(L+R)*.5f; const bool bLeft=X<Mid;
    AddOmen(SpireOmen::Water,bLeft?L-20:Mid,bLeft?Mid:R+20,84,230,8+Bite());
    Label(X,Y-104,TEXT("THE TIDE IS COMING IN"),0x9ad8ff,2.2f); Sfx(ESpireSound::Downfall,E.X,1,.7f);
}
void ASpireController::LateCurtains(const FSpireEnemy& E,int32 Many,int32 Kind)
{
    // Tall strips with gaps between them, the first where the player stands.
    float L,R; Arena(E,L,R);
    for(int32 I=0;I<Many;I++)
    {
        const float At=X+(I%2?1:-1)*((I+1)/2)*170.f;
        if(At>L&&At<R) AddOmen(Kind,At-42,At+42,52+I*8,12,14+Bite());
    }
    Sfx(ESpireSound::Cast,E.X,1,.6f);
}
void ASpireController::LatePages(const FSpireEnemy& E)
{
    // A storm of pages crosses the whole room, with one gap in it.
    float L,R; Arena(E,L,R);
    const int32 Many=FMath::Min(14,FMath::FloorToInt((R-L)/SweepStep)), Hole=1+FMath::RandHelper(FMath::Max(1,Many-3));
    for(int32 I=0;I<Many;I++)
    {
        if(I==Hole||I==Hole+1) continue;
        const float At=E.Face>0?L+(I+.5f)*SweepStep:R-(I+.5f)*SweepStep;
        AddOmen(SpireOmen::Column,At-SweepStep*.42f,At+SweepStep*.42f,54+I*9,8,12+Bite());
    }
    Sfx(ESpireSound::Snip,E.X,1.1f,.6f);
}
void ASpireController::LateCarousel(const FSpireEnemy& E)
{
    Carousel=330; CarouselWay=X>E.X?-1:1;
    Label(X,Y-104,TEXT("ROUND SHE GOES"),0xffc8e0,2.2f); Sfx(ESpireSound::Whistle,E.X,.9f,1.3f);
}
void ASpireController::LateFloorLight(const FSpireEnemy& E)
{
    float L,R; Arena(E,L,R);
    AddOmen(SpireOmen::Flash,L-20,R+20,58,6,15+Bite());
    Sfx(ESpireSound::Cast,E.X,1,1.4f);
}

bool ASpireController::BarsLate(const FSpireEnemy& E,const FSpireMove& M) const
{
    // Once morning is in the room nothing borrowed works any more: only the plain moves are left.
    return E.Look==SpireLate::Morning&&E.Stage>2&&M.Phase==2;
}
void ASpireController::TurnLate(FSpireEnemy& E)
{
    if(!IsLate(E)) return;
    Omens.Reset(); Carousel=0; E.Hits=0; E.Echo=0;
    static const TCHAR* const Second[]={TEXT("THE PILLARS WAKE"),TEXT("OFF COMES THE CLAPPER"),TEXT("THE TANKS GIVE WAY"),TEXT("SHE HAS AN UNDERSTUDY"),TEXT("THE KING COMES APART"),TEXT("STOP THE PRESSES"),TEXT("NOW THERE ARE TWO"),TEXT("THE RIDE STARTS"),TEXT("IT STANDS UP"),TEXT("THE ROOM FOLDS")};
    static const TCHAR* const Third[]={TEXT("NOT A DROP LEFT"),TEXT("SPLIT DOWN THE MIDDLE"),TEXT("THE SUIT IS EMPTY"),TEXT("EVERY PART SHE EVER PLAYED"),TEXT("ONLY THE SWARM NOW"),TEXT("YOU ARE THE HEADLINE"),TEXT("THE LIGHT TURNS SOLID"),TEXT("NO NET, NO RING"),TEXT("IT COMES INTO BLOOM"),TEXT("MORNING. JUST THE TWO OF YOU")};
    const int32 I=E.Look-SpireLate::First;
    Label(E.X,E.Y-252,E.Stage>2?Third[I]:Second[I],0xfff0d8,2.f);
    // The last duel is short: whoever slips first loses it.
    if(E.Look==SpireLate::Morning&&E.Stage>2) E.HP=FMath::Min(E.HP,E.Max/4);
}

void ASpireController::BeginLate(FSpireEnemy& E,const FSpireMove& M)
{
    if(!IsLate(E)) return;
    E.Before=E.HP;
    // The one move that waits for the player says so.
    if(E.Look==SpireLate::Morning&&M.Kind==SpireMoveKind::Charge&&E.Stage<3) { Label(E.X,E.Y-190,TEXT("WAITING"),0xc8d8ff,1.9f); Sfx(ESpireSound::Clink,E.X,1,.6f); }
}
bool ASpireController::LandLate(FSpireEnemy& E,const FSpireMove& M,int32 Hit01)
{
    if(!IsLate(E)) return false;
    const FLinearColor Tone=SpireRgb(SpireRealmInfo(E.Look).Tone);
    const int32 Light=11+Bite(), Heavy=17+Bite();
    const float Floor=E.Y;
    float L,R; Arena(E,L,R);
    auto Send=[&](ESpireShot Kind,FVector2D From,FVector2D Speed,int32 Damage,int32 Life){ FSpireShot S{From,Speed,false,Damage,Life}; S.Kind=Kind; Shots.Add(S); };
    auto Flare=[&](float Size){ Fx.Ring({E.X,Floor-60},24,Size,16,Tone); Fx.Flash({E.X,Floor-60},200,10,Tone); };
    switch(E.Look)
    {
    case SpireLate::Salt:
        if(M.Kind==SpireMoveKind::Spikes) { LateDominoes(E,7); return true; }
        if(M.Kind==SpireMoveKind::Charge)
        {
            // Everything it has drunk so far comes down at once, but never on both sides.
            E.Fury=FuryLength; Flare(300);
            for(int32 I=0;I<4;I++) { const float At=X-Face*(I*120.f); if(At>L&&At<R) AddLate({At,Floor},52,Light+2,46+I*12,false); }
            Sfx(ESpireSound::BossSlam,E.X); return true;
        }
        break;
    case SpireLate::Bells:
        if(M.Kind==SpireMoveKind::Ring) E.Echo=34; // the second toll, see StepLate
        if(M.Kind==SpireMoveKind::Orbs)
        {
            // A ladle of it across the floor. It stays hot.
            for(int32 I=0;I<3;I++) { const float At=X+(I-1)*165.f; if(At>L&&At<R) AddOmen(SpireOmen::Heat,At-38,At+38,48+FMath::Abs(I-1)*10,150,9+Bite()); }
            Fx.Sparks({E.X+70.f*E.Face,Floor-70},E.Face,26,1.3f,SpireRgb(0xffb040)); Sfx(ESpireSound::Throw,E.X,1,.6f); return true;
        }
        if(M.Kind==SpireMoveKind::Slam&&M.Hits==1&&M.Phase==2)
        {
            // The bell comes down over the player. Under its rim is the only safe place on the floor.
            const float At=FMath::Clamp(X,L,R);
            for(int32 S=-1;S<=1;S+=2) AddOmen(SpireOmen::Heat,S<0?At-250:At+52,S<0?At-52:At+250,50,14,Heavy);
            Fx.Ring({At,Floor-40},260,60,46,Tone); Label(At,Floor-150,TEXT("STAY UNDER THE BELL"),0xffd890,1.9f); Sfx(ESpireSound::Toll,At,1.1f,.7f);
            return true;
        }
        if(M.Kind==SpireMoveKind::Charge) { E.Fury=FuryLength; Flare(420); Sfx(ESpireSound::Toll,E.X,1.2f,.5f); return true; }
        break;
    case SpireLate::Tides:
        if(M.Kind==SpireMoveKind::Wall) { LateFlood(E); return true; }
        if(M.Kind==SpireMoveKind::Orbs)
        {
            // Slow bubbles that drift after the player; easy to outwalk, bad to forget.
            for(int32 I=0;I<2;I++) Send(ESpireShot::Orb,{E.X+90.*E.Face,Floor-60.-I*46},{2.3*E.Face,0},Light,230);
            Sfx(ESpireSound::Cast,E.X,1,1.3f); return true;
        }
        if(M.Kind==SpireMoveKind::Charge) { E.Fury=FuryLength; Flare(360); Label(X,Y-104,TEXT("THE WATER LEARNS YOUR DODGE"),0x9ad8ff,2.f); Sfx(ESpireSound::Downfall,E.X); return true; }
        break;
    case SpireLate::Stage:
        if(M.Kind==SpireMoveKind::Rain) { LateCurtains(E,E.Stage>1?5:3,SpireOmen::Column); return true; }
        if(M.Kind==SpireMoveKind::Blink) { AddLate({E.X,Floor},92,Light+3,40,false); return false; }
        if(M.Kind==SpireMoveKind::Repeat)
        {
            // Three acts, three borrowed parts.
            if(!Hit01) Label(E.X,Floor-190,TEXT("PREVIOUSLY..."),0xffc0d8,2.f);
            if(Hit01==0) LateDominoes(E,5);
            else if(Hit01==1) for(int32 S=-1;S<=1;S+=2) Send(ESpireShot::Wave,{E.X+S*70.,Floor-12.},{S*5.2,0},Light,130);
            else LateFlood(E);
            return true;
        }
        break;
    case SpireLate::Hive:
        if(M.Kind==SpireMoveKind::Orbs||(M.Kind==SpireMoveKind::Wall&&E.Stage>2))
        {
            // One flight along the floor to jump, then one above it to stay under.
            Send(ESpireShot::Wave,{E.X+70.*E.Face,Floor-12.},{5.6*E.Face,0},Light,150);
            E.Echo=M.Kind==SpireMoveKind::Wall?64:36; Sfx(ESpireSound::Cast,E.X,1,1.5f); return true;
        }
        break;
    case SpireLate::Edition:
        if(M.Kind==SpireMoveKind::Orbs&&M.Phase==2) { LatePages(E); return true; }
        if(M.Kind==SpireMoveKind::Charge) { E.Fury=FuryLength; E.Hits=0; Flare(320); Label(X,Y-104,TEXT("EVERY THIRD BLOW IS PRINTED BACK"),0xf4e8d0,2.f); Sfx(ESpireSound::Snip,E.X); return true; }
        break;
    case SpireLate::Parallax:
        if(M.Kind==SpireMoveKind::Wall)
        {
            // Two bars of light either side of the player, then the lens itself. The bars go out first.
            for(int32 S=-1;S<=1;S+=2) AddOmen(SpireOmen::Column,X+S*105.f-20,X+S*105.f+20,30,26,Light);
            AddLate({X,Floor},96,Heavy,96,false); Sfx(ESpireSound::Cast,E.X,1,1.5f); return true;
        }
        if(M.Kind==SpireMoveKind::Rain)
        {
            // Five fists of light, two of them only for show: those throw no shadow on the floor.
            const int32 Show=FMath::RandHelper(4);
            for(int32 I=0;I<5;I++) { const float At=X+(I%2?1:-1)*((I+1)/2)*112.f; if(At>L&&At<R) AddOmen(SpireOmen::Column,At-40,At+40,62,12,Heavy,I==Show||I==Show+1); }
            Sfx(ESpireSound::Cast,E.X,1,1.2f); return true;
        }
        if(M.Kind==SpireMoveKind::Spikes)
        {
            LateFloorLight(E);
            for(int32 S=-1;S<=1;S+=2) AddOmen(SpireOmen::Column,X+S*230.f-30,X+S*230.f+30,58,40,Light);
            return true;
        }
        break;
    case SpireLate::Carnival:
        if(M.Kind==SpireMoveKind::Orbs)
        {
            // The hat skims out along the floor, and comes home.
            Send(ESpireShot::Wave,{E.X+70.*E.Face,Floor-12.},{7.*E.Face,0},Light,70);
            E.Echo=96; E.Way=E.Face; Sfx(ESpireSound::Throw,E.X,1,1.2f); return true;
        }
        if(M.Kind==SpireMoveKind::Spin&&!Hit01&&!Carousel) LateCarousel(E);
        break;
    case SpireLate::Antlers:
        if(M.Kind==SpireMoveKind::Charge)
        {
            // It roars, and the herd runs from both ends.
            E.Fury=FuryLength; Flare(380); Shake=FMath::Max(Shake,10.f);
            Send(ESpireShot::Wave,{L+10.,Floor-12.},{5.4,0},Light,150); Send(ESpireShot::Wave,{R-10.,Floor-12.},{-4.4,0},Light,190);
            Sfx(ESpireSound::Downfall,E.X,1.1f,.6f); return true;
        }
        if(M.Kind==SpireMoveKind::Spikes) { for(int32 I=0;I<4;I++) { const float At=E.X+(150.f+I*170)*E.Face; if(At>L&&At<R) AddOmen(SpireOmen::Thorn,At-40,At+40,30+I*10,190,8+Bite()); } Sfx(ESpireSound::Smash,E.X,1,.7f); return true; }
        break;
    case SpireLate::Morning:
        if(M.Kind==SpireMoveKind::Charge)
        {
            // Nobody took the bait. A short breath, no blow.
            E.Recover=26; Fx.Dust({E.X,Floor},0,6,1); return true;
        }
        if(M.Kind==SpireMoveKind::Spikes)
        {
            // Every room on the way here had a rule. It remembers all of them.
            static const TCHAR* const From[]={TEXT("THE CATHEDRAL"),TEXT("THE AQUARIUM"),TEXT("THE UNDERSTAGE"),TEXT("THE ARCHIVE"),TEXT("THE OBSERVATORY"),TEXT("THE CARNIVAL")};
            const int32 Which=E.Way++%6;
            Label(X,Y-128,From[Which],0xd8d0ff,2.4f);
            if(Which==0) LateDominoes(E,7); else if(Which==1) LateFlood(E); else if(Which==2) LateCurtains(E,5,SpireOmen::Column); else if(Which==3) LatePages(E); else if(Which==4) LateFloorLight(E); else LateCarousel(E);
            return true;
        }
        break;
    default: break;
    }
    if(M.Kind==SpireMoveKind::Repeat&&M.Hits>1)
    {
        // A string of these comes back once, after its last blow, and leaves time to walk off.
        Sfx(ESpireSound::Swing,E.X,1,.75f+.08f*Hit01); Shake=FMath::Max(Shake,4.f);
        if(InReach(E,M.Ahead,20,56)) Hurt(Light,&E); // a high jump clears the whole string
        if(Hit01==M.Hits-1) AddLate({E.X+M.Ahead*.7f*E.Face,Floor},M.Ahead*.5f,Light,52,false);
        return true;
    }
    // What a plain blow leaves behind in the wilder phases.
    const bool bBody=M.Kind==SpireMoveKind::Slash||M.Kind==SpireMoveKind::Low||M.Kind==SpireMoveKind::Slam||M.Kind==SpireMoveKind::Thrust;
    if(bBody&&E.Look==SpireLate::Bells&&E.Stage>2&&E.Fury)
    {
        // The other half of the bell strikes the other side of the room.
        const float At=FMath::Clamp(X+(X-E.X),L+30,R-30);
        AddLate({At,Floor},70,Light,48,false);
    }
    if(bBody&&E.Look==SpireLate::Antlers&&E.Stage>2&&Hit01==M.Hits-1&&!Hurting)
    {
        int32 Thorns=0; for(const FSpireOmen& O:Omens) Thorns+=O.Kind==SpireOmen::Thorn;
        const float At=E.X+M.Ahead*.8f*E.Face;
        if(Thorns<3&&At>L&&At<R) AddOmen(SpireOmen::Thorn,At-34,At+34,44,210,8+Bite());
    }
    return false;
}
void ASpireController::StepLateRules(FSpireEnemy& E)
{
    // Runs every tick, whatever the guardian is busy with.
    if(!IsLate(E)) return;
    float L,R; Arena(E,L,R);
    const int32 Light=11+Bite();
    auto Send=[&](FVector2D From,FVector2D Speed,int32 Life,ESpireShot Kind){ FSpireShot S{From,Speed,false,Light,Life}; S.Kind=Kind; Shots.Add(S); };
    if(E.Echo&&!--E.Echo)
    {
        if(E.Look==SpireLate::Bells) { for(int32 S=-1;S<=1;S+=2) Send({E.X+S*60.,E.Y-12.},{S*5.4,0},130,ESpireShot::Wave); Sfx(ESpireSound::Toll,E.X,.9f,1.2f); Fx.Ring({E.X,E.Y-60},20,240,16,SpireRgb(0xffd890)); }
        if(E.Look==SpireLate::Hive) { for(int32 I=0;I<3;I++) Send({E.X+(40.-I*34)*E.Face,E.Y-86.},{5.6*E.Face,0},150,ESpireShot::Orb); Sfx(ESpireSound::Cast,E.X,.9f,1.8f); }
        if(E.Look==SpireLate::Carnival)
        {
            const float From=E.Way>0?FMath::Min(R,E.X+520):FMath::Max(L,E.X-520);
            Send({From,E.Y-12.},{-7.*E.Way,0},70,ESpireShot::Wave); Sfx(ESpireSound::Whistle,From,.6f,1.6f);
        }
    }
    if(E.Look==SpireLate::Tides)
    {
        for(FSpireShot& S:Shots) if(!S.Friendly&&S.Kind==ESpireShot::Orb)
        {
            const FVector2D To=(FVector2D(X,Y-26)-S.Pos).GetSafeNormal()*2.3;
            S.Vel+=(To-S.Vel)*.035;
        }
        // Where a roll ends the water rolls after it.
        if(E.Stage>2&&E.Fury&&Roll==1) AddLate({X,E.Y},58,Light,40,false);
    }
    if(E.Look==SpireLate::Edition&&E.Fury&&E.Stage>2)
    {
        if(E.HP<E.Before&&++E.Hits%3==0) { AddLate({X,E.Y},62,Light,44,false); Label(X,Y-92,TEXT("REPRINT"),0xf4e8d0,1.8f); }
    }
    if(E.Look==SpireLate::Morning&&E.Act&&E.Stage<3)
    {
        const FSpireMove& M=SpireMove(E.Act);
        const int32 At=ActTick(E,M.At[0]);
        if(M.Kind==SpireMoveKind::Charge&&E.ActAt>10&&E.ActAt<At&&E.HP<E.Before)
        {
            // Struck while it waits: one step past the player, one cut. The ring shows where; there is time to roll.
            const int32 Way=X>=E.X?1:-1;
            Fx.Smoke({E.X,E.Y-50},0,14,SpireRgb(0xc8d8ff)); E.X=E.OldX=FMath::Clamp(X+Way*110.f,L,R); E.Face=X>=E.X?1:-1;
            Fx.Beam({X-200,E.Y-40},{X+200,E.Y-40},3,26,SpireRgb(0xffffff)); AddLate({X,E.Y},120,17+Bite(),34,false);
            Label(X,Y-104,TEXT("TOO EAGER"),0xc8d8ff,2.2f); Sfx(ESpireSound::Parry,E.X,1,.6f);
            E.Act=0; E.Chain=0; E.Cool=64;
        }
    }
    E.Before=E.HP;
}
/** Between moves: walks up to the player at its own pace. The moves are StepGuardian's. */
bool ASpireController::StepLateKeeper(FSpireEnemy& E,float DX,float DY)
{
    if(E.Kind!=3||!IsLate(E)) return false;
    const float Off=FMath::Abs(DX);
    if(Off>Sight(620)||FMath::Abs(DY)>320) return true;
    if(!E.bSeen) { E.bSeen=true; E.Alert=40; E.Cool=FMath::Max(E.Cool,50); Sfx(ESpireSound::Alert,E.X,1,.55f); }
    // The wind-up of its answer to a ledge, which SpirePerch.cpp lands by itself.
    if(E.Wind) { if(!--E.Wind) { E.Recover=18; E.Cool=FMath::Max(E.Cool,16); } return true; }
    if(E.Recover) return true;
    E.Face=DX>=0?1:-1;
    const float Pace=Paces[E.Look-SpireLate::First]*(E.Stage>2?1.35f:E.Stage>1?1.15f:1.f);
    if(Off>100) { E.X=FMath::Clamp(E.X+E.Face*FMath::Min(Pace,Off-100),E.Left,E.Right); E.Walk+=Pace; }
    return true;
}
void ASpireController::StepOmens()
{
    const FSpireEnemy* Keeper=nullptr;
    for(const FSpireEnemy& E:Enemies) if(E.Kind==3&&E.HP>0&&IsLate(E)) Keeper=&E;
    if(!Keeper) { Omens.Reset(); Carousel=0; return; }
    if(Stopped) return;
    if(Carousel)
    {
        --Carousel;
        // Half a second to notice it, then the floor turns; it turns back halfway through.
        if(Carousel<300&&!Dash&&!OnChain) X=FMath::Clamp(X+(Carousel>150?1.f:-1.f)*CarouselWay*1.25f,RoomLow(),RoomHigh());
        if(Carousel==178) { Label(X,Y-104,TEXT("AND BACK"),0xffc8e0,2.f); Sfx(ESpireSound::Whistle,X,.7f,1.6f); }
    }
    const float Base=Keeper->Y;
    for(FSpireOmen& O:Omens)
    {
        ++O.Time;
        if(O.Time==O.Wait&&!O.bFalse)
        {
            Shake=FMath::Max(Shake,5.f); Sfx(O.Kind==SpireOmen::Water?ESpireSound::Freeze:O.Kind==SpireOmen::Heat?ESpireSound::Block:ESpireSound::Slam,(O.A+O.B)*.5f,.7f,O.Kind==SpireOmen::Column?1.4f:.8f);
            Fx.Sparks({(O.A+O.B)*.5f,Base-6},0,14,1,SpireRgb(OmenTone(O.Kind).Tone));
        }
        if(O.bFalse||O.Time<O.Wait||O.Time>=O.Wait+O.Life||Safe||OnChain) continue;
        if(X<O.A+6||X>O.B-6||Y>Base+12) continue;
        const float Up=Base-Y;
        if(O.Kind==SpireOmen::Column?Up>300:Up>9) continue;
        const int32 Held=Guard; if(O.Kind!=SpireOmen::Column&&O.Kind!=SpireOmen::Flash) Guard=0;
        Hurt(O.Damage,nullptr); Guard=FMath::Max(Guard,Held);
        // Out by the nearer edge, so that one mistake is one hit.
        if(O.Kind<=SpireOmen::Thorn) { Push=X-O.A<O.B-X?-9.f:9.f; V=-8.6f; bGround=false; Y-=2; Jumps=FMath::Max(Jumps,1); }
        break;
    }
    Omens.RemoveAll([](const FSpireOmen& O){ return O.Time>=O.Wait+O.Life; });
}

void ASpireHUD::DrawOmens(FSpirePainter& P,const ASpireController& A,float Time)
{
    float Base=ASpireController::Floor0;
    for(const FSpireEnemy& E:A.Enemies) if(E.Kind==3&&A.IsLate(E)) Base=E.Y;
    for(const FSpireOmen& O:A.Omens)
    {
        const FOmenTone& C=OmenTone(O.Kind);
        const float Wide=O.B-O.A, Mid=(O.A+O.B)*.5f;
        const bool bTall=O.Kind==SpireOmen::Column;
        if(O.Time<O.Wait)
        {
            // Fills from the middle outwards and beats faster towards the end.
            const float K=float(O.Time)/FMath::Max(1,O.Wait), Beat=.55f+.45f*FMath::Sin(K*K*34);
            if(!O.bFalse) { P.Rect(O.A,Base-2,Wide,5,SpireRgb(C.Deep,.75f)); P.Rect(Mid-Wide*.5f*K,Base-2,Wide*K,5,SpireRgb(C.Tone,.55f+.4f*Beat)); }
            for(int32 S=-1;S<=1;S+=2) { const float At=S<0?O.A:O.B; P.Line({At,Base+2},{At,Base-(bTall?210.f:16.f)},3,1,SpireRgb(C.Edge,.5f+.4f*Beat),SpireRgb(C.Edge,0),true); }
            if(bTall) P.Fade(O.A,Base-250,Wide,250,SpireRgb(C.Tone,0),SpireRgb(C.Tone,.08f+.2f*K*Beat));
            continue;
        }
        const float Age=float(O.Time-O.Wait), Rest=float(O.Wait+O.Life-O.Time), Full=FMath::Min(1.f,FMath::Min((Age+3)/6,(Rest+2)/10));
        switch(O.Kind)
        {
        case SpireOmen::Water:
        {
            P.Fade(O.A,Base-20*Full,Wide,20*Full+6,SpireRgb(C.Tone,.78f),SpireRgb(C.Deep,.92f));
            for(float At=O.A;At<O.B-4;At+=24) { const float H=FMath::Sin(At*.05f+Time*3)*2.4f, N=FMath::Sin((At+24)*.05f+Time*3)*2.4f; P.Line({At,Base-20*Full+H},{FMath::Min(At+24,O.B),Base-20*Full+N},2.4f,2.4f,SpireRgb(C.Edge,.9f),SpireRgb(C.Edge,.9f)); }
            break;
        }
        case SpireOmen::Heat:
            P.Fade(O.A,Base-5,Wide,10,SpireRgb(C.Edge,.95f*Full),SpireRgb(C.Tone,.9f*Full));
            P.Fade(O.A,Base-54,Wide,50,SpireRgb(C.Tone,0),SpireRgb(C.Tone,(.3f+.1f*FMath::Sin(Time*9+O.A))*Full));
            break;
        case SpireOmen::Thorn:
            for(int32 I=0;I*13.f<Wide-6;I++)
            {
                const float At=O.A+7+I*13, H=(20+13*FMath::Abs(FMath::Sin(I*2.3f+O.A)))*Full, Lean=FMath::Sin(I*1.7f)*7;
                P.Line({At,Base+3},{At+Lean,Base-H},9,1,SpireRgb(C.Deep),SpireRgb(C.Tone)); P.Line({At-1,Base-H*.3f},{At+Lean,Base-H},2,1,SpireRgb(C.Edge,.3f),SpireRgb(C.Edge,.9f));
            }
            break;
        case SpireOmen::Column:
            if(O.bFalse) { P.Fade(O.A,Base-420,Wide,420,SpireRgb(C.Tone,0),SpireRgb(C.Tone,.1f*Full)); break; }
            P.Fade(O.A,Base-420,Wide,424,SpireRgb(C.Tone,.35f*Full),SpireRgb(C.Tone,.75f*Full));
            P.Fade(Mid-Wide*.28f,Base-420,Wide*.56f,424,SpireRgb(C.Edge,.5f*Full),SpireRgb(C.Edge,.95f*Full));
            break;
        default:
            P.Rect(O.A,Base-9,Wide,12,SpireRgb(C.Tone,.9f)); P.Rect(O.A,Base-6,Wide,5,SpireRgb(C.Edge));
            break;
        }
    }
}
