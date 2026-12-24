#include "Spire.h"
#if WITH_EDITOR
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif
#include "SpirePaint.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Async/Async.h"

namespace
{
    constexpr float GroundY=ASpireController::Floor0;
    const int PropDamage[]={26,40,34};
}

ASpireMode::ASpireMode()
{
    PlayerControllerClass=ASpireController::StaticClass();
    HUDClass=ASpireHUD::StaticClass();
    DefaultPawnClass=nullptr;
}
void ASpireController::BeginPlay()
{
    Super::BeginPlay();
    Profile=Cast<USpireSave>(UGameplayStatics::LoadGameFromSlot(TEXT("Saltspire"),0));
    if(!Profile) Profile=NewObject<USpireSave>(this);
    // Skins used to share two numbers between eight heroes.
    if(!Profile->Looks.Num()) for(int32 I=0;I<SpireHero::First;I++) Profile->Looks.Add(int32(uint32(Profile->Owned)>>(I*4)&15u)|(Profile->Worn>>(I*3)&7)<<8);
    while(Profile->Looks.Num()<SpireHero::Count) Profile->Looks.Add(0);
    while(Profile->Arms.Num()<SpireHero::Count) Profile->Arms.Add(0);
    if(Profile->Version<1) { Profile->Version=1; Profile->Bank*=10; } // gold is counted in tens now
    Fx.Floor=[this](float PX,float PY){ return FloorUnder(PX,PY); };
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
    StartSound();
    for(int32 I=0;I<SpireSetting::Count;I++) Choose(I,Profile->Settings.IsValidIndex(I)?Profile->Settings[I]:SpireSettingInfo(I).First,false);
    if(Holding()) Kept=Loot=Profile->Held[2];
    Title=FMath::RandHelper(SpireRealm::Stops); ToHub();
}
void ASpireController::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Speaker) Speaker->Stop();
    if(Stream) Stream->OnSoundWaveProceduralUnderflow.Unbind();
    Super::EndPlay(Reason);
}
void ASpireController::StartSound()
{
    Mixer=MakeShared<FSpireMixer,ESPMode::ThreadSafe>();
    Mixer->Bake();
    // The score takes a few seconds to render, so it fades in once a worker has finished it.
    Async(EAsyncExecution::Thread,[Mix=Mixer]{ Mix->BakeMusic(); });
    Stream=NewObject<USoundWaveProcedural>(this);
    Stream->SetSampleRate(FSpireMixer::Rate);
    Stream->NumChannels=2;
    Stream->Duration=INDEFINITELY_LOOPING_DURATION;
    Stream->SoundGroup=SOUNDGROUP_Default;
    Stream->bLooping=false;
    // One endless stream carries the whole mix; the audio thread asks for more as it plays.
    Stream->OnSoundWaveProceduralUnderflow.BindLambda([Mix=Mixer](USoundWaveProcedural* Wave,int32 Needed)
    {
        const int32 Frames=FMath::Max(Needed/2,256);
        TArray<int16> Chunk;
        Chunk.SetNumUninitialized(Frames*2);
        Mix->Render(Chunk.GetData(),Frames);
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Chunk.GetData()),Chunk.Num()*sizeof(int16));
    });
    Speaker=UGameplayStatics::SpawnSound2D(this,Stream,1.f,1.f,0.f,nullptr,false,false);
}
void ASpireController::UpdateMusic()
{
    if(!Mixer) return;
    if(Hero()==SpireHero::Movement&&!bSolo) { bSolo=true; Async(EAsyncExecution::Thread,[Mix=Mixer]{ Mix->BakeSolo(); }); }
    if(Hero()==SpireHero::Saw&&!bForms&&Phase!=ESpirePhase::Hub) { bForms=true; for(int32 F=0;F<3;F++) Async(EAsyncExecution::Thread,[Mix=Mixer,F]{ Mix->BakeForm(F); }); }
    if(Hero()==SpireHero::Organist&&!bOrgan) { bOrgan=true; Async(EAsyncExecution::Thread,[Mix=Mixer]{ Mix->BakeOrgan(); }); }
    const int32 Here=Phase==ESpirePhase::Hub?0:Realm();
    if(Mixer->Enter(Here))
        for(int32 Part=0;Part<3;Part++) Async(EAsyncExecution::Thread,[Mix=Mixer,Here,Part]{ Mix->BakePlace(Here,Part); });
    // The score listens to the fight: how many are close, how hard the last seconds were, how the Warden fares.
    float Close=0, Foe=0, Anger=0;
    if(Phase!=ESpirePhase::Hub) for(const FSpireEnemy& E:Enemies)
    {
        if(E.HP<=0||!E.bSeen) continue;
        if(E.Kind==3) { if(!Facing(E)) continue; Foe=1; Anger=E.HP<E.Max*.5f?1.f:0.f; }
        else if(FMath::Abs(E.X-X)<460&&Gap(E,Y)<230) Close+=.6f;
    }
    Heat=FMath::Max(Heat*.996f,FMath::Min(1.f,Close));
    const bool bMenu=Phase==ESpirePhase::Hub||((Phase==ESpirePhase::Won||Phase==ESpirePhase::Fallen)&&Ending>150);
    const bool bOver=Phase==ESpirePhase::Won||Phase==ESpirePhase::Fallen;
    // Silence hangs over the Warden's last fall.
    const float Level=Slow||(bOver&&!bMenu)||Intro>64?0.f:Phase==ESpirePhase::Pause?.35f:1.f;
    Mixer->Music(bMenu,TierAt(Y),Heat,Foe,Anger,Level);
    // Quiet through a transformation, so that the next piece lands with the new form.
    Mixer->Form(!bMenu&&Hero()==SpireHero::Saw?SawForm:-1,SawCut?.12f:Level);
    Mixer->Perform((Presto>0||Recital>0)&&!bMenu&&!bOver,Phase==ESpirePhase::Pause);
}
void ASpireController::Sfx(ESpireSound Sound,float AtX,float Volume,float Pitch)
{
    if(Mixer) Mixer->Play(Sound,Volume,(AtX-Cam-480)/800,Pitch*FMath::FRandRange(.94f,1.06f));
}
void ASpireController::Save()
{
    if(Profile->Held.Num()>2) Profile->Held[2]=Kept;
    UGameplayStatics::SaveGameToSlot(Profile,TEXT("Saltspire"),0);
}
bool ASpireController::Locked() const
{
    return Enemies.ContainsByPredicate([](const FSpireEnemy& E){return E.Kind==3 && E.HP>0;});
}
float ASpireController::FloorUnder(float PX,float PY) const
{
    float Best=FloorOf(1);
    for(const FVector& L:Platforms)
        if(PX>=L.X&&PX<=L.X+L.Z&&L.Y>=PY&&L.Y<Best) Best=L.Y;
    for(const FSpireLift& L:Lifts) if(PX>=L.A&&PX<=L.B&&L.Y>=PY&&L.Y<Best) Best=L.Y;
    return Best;
}
void ASpireController::Label(float LX,float LY,const FString& Message,uint32 Color,float Scale)
{
    // Stack above anything that has just popped up in the same place.
    for(int I=Labels.Num()-1;I>=0;I--)
        if(Labels[I].Life>16&&FMath::Abs(Labels[I].X-LX)<70&&FMath::Abs(Labels[I].Y-LY)<17) { LY=Labels[I].Y-19; I=Labels.Num(); }
    FSpireText T{LX+FMath::FRandRange(-8.f,8.f),LY,Message};
    T.Color=SpireRgb(Color);
    T.Scale=Scale;
    Labels.Add(T);
}
void ASpireController::StartRun()
{
    Phase=ESpirePhase::Run;
    // The places always come in the same order, each harder than the one before.
    Start=0; Leaving=Stair=Opened=Entered=0; Loading=1; Loaded=0; Emerge=EmergeLength; LayersWas=0; Shade=0; BestSkip=0;
    OnChain=0; Depth=1; Kept=Toll=Quilt=Patch=Aim=0; Arrive=ArriveLength; Arrivals.Reset();
    Profile->Runs++;
    Save();
    X=OldX=110; Y=OldY=GroundY; V=Push=Cam=OldCam=Clock=Vx=Walk=Shake=Punch=0; Energy=100; Drain=1;
    CamY=OldCamY=0; Well=Storm=Charge=Casting=Ulting=Intro=0; bMet=false; Heat=0; bEcho=bShop=false; Allies.Reset();
    Face=1; HP=MaxHealth(); Jumps=2; Grace=6;
    Roll=Guard=Safe=Bolt=Nova=Combo=Chain=Cool=Swing=Freeze=JumpBuffer=Strike=Loot=0;
    Dash=Hurting=Throwing=Slow=RunTicks=0; bDive=false; bGround=true;
    Enemies.Reset(); Shots.Reset(); Platforms.Reset(); Labels.Reset(); Props.Reset(); Drops.Reset(); Trails.Reset(); Scarf.Reset(); Fx.Reset();
    ResetFour(); ResetNine(true); ResetGuests(true); ResetSaw(true); ResetOrgan(); ResetBuild(); StartPerks(); HP=MaxHealth();
    BuildLevel(); PerkFirst(); PerkFloor(); KeepStage();
#if WITH_EDITOR
    // For testing: start the game with -SpireFloor=3 to begin on that floor.
    int32 First=1;
    FParse::Value(FCommandLine::Get(),TEXT("SpireFloor="),First);
    while(Depth<First) NextFloor();
#endif
}
void ASpireController::NextFloor()
{
    // Straight through the door: gold is banked, wounds mend a little, and the next floor is waiting.
    ++Depth;
    Profile->Bank+=Loot-Kept; Kept=Loot;
    Profile->Deepest=FMath::Max(Profile->Deepest,Depth);
    Save();
    Sfx(ESpireSound::Win,Cam+480);
    const int32 Mend=FMath::Min(MaxHealth()/4,MaxHealth()-HP);
    HP+=Mend; Drain=float(HP)/MaxHealth();
    X=OldX=110; Y=OldY=GroundY; V=Push=Vx=Cam=OldCam=CamY=OldCamY=0; Face=1; Energy=100;
    Swing=Roll=Guard=Dash=Well=Storm=Slow=Freeze=Intro=Ulting=JumpBuffer=Strike=Casting=Throwing=0;
    bMet=bDive=false; bGround=true; Heat=0; Safe=60; Aim=0; OnChain=0; Arrive=ArriveLength;
    Enemies.Reset(); Shots.Reset(); ResetNine(false); ResetGuests(false); ResetSaw(false); Bats.Reset(); Labels.Reset(); Props.Reset(); Drops.Reset(); Arrivals.Reset(); Trails.Reset(); Scarf.Reset(); Allies.Reset(); Fx.Reset();
    Haunts.Reset(); Lull=Judged=Focus=0; Bracing=0; Flocks.Reset(); Leaving=Opened=Entered=0; Emerge=EmergeLength;
    BuildLevel(); PerkFloor(); KeepStage();
}
int32 ASpireController::MaxHealth() const
{
    return PerkHealth(SpireHeroInfo(Hero()).Health+15*Profile->Health+int32(Boon(SpireBoon::FullPlate)))-Toll;
}
int ASpireController::Held() const
{
    for(int I=0;I<Props.Num();I++) if(Props[I].State==1) return I;
    return -1;
}
int ASpireController::Reachable() const
{
    int Best=-1;
    float Near=52;
    for(int I=0;I<Props.Num();I++)
    {
        const float D=FMath::Abs(Props[I].Pos.X-X)+FMath::Abs(Props[I].Pos.Y-Y)*.8f;
        if(Props[I].State==0&&D<Near) { Near=D; Best=I; }
    }
    return Best;
}
void ASpireController::Grab()
{
    const int Have=Held();
    if(Have>=0)
    {
        FSpireProp& P=Props[Have];
        P.State=2;
        P.Pos=FVector2f(X+12*Face,Y-38);
        P.Vel=FVector2f(16.5f*Face,-1.3f);
        Throwing=18; Swing=Guard=0;
        Sfx(ESpireSound::Throw,X);
        Fx.Sparks(P.Pos,Face,6,.6f,SpireRgb(0xffffff));
        return;
    }
    if(Use()) return;
    const int Take=Reachable();
    if(Take<0) { ThrowBomb(); return; }
    if(Take>=0) { Props[Take].State=1; Sfx(ESpireSound::Pickup,X); Fx.Dust(Props[Take].Pos,0,3,.6f); }
}
void ASpireController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if(!Profile) return;
    auto Press=[this](FKey Key){return KeyPressed(Key);};
    UpdateTouch();
    UpdatePad();
    UpdateMouse();
    UpdatePointer();
    UpdateMusic();
    if(Options.bRumble&&Shake>ShakeWas+3) PlayDynamicForceFeedback(FMath::Min(1.f,Shake*.08f),.16f,true,true,true,true);
    ShakeWas=Shake;
    if(Press(EKeys::M)&&Mixer) { bMuted=!bMuted; Mixer->Mute(bMuted); }
    if(SetTab>=0) { UpdateSettings(); return; }
    if(bPerks) { UpdatePerks(); return; }
    if(Press(EKeys::P)&&(Phase==ESpirePhase::Run||Phase==ESpirePhase::Pause)) Sfx(ESpireSound::Select,Cam+480);
    if(Press(EKeys::P))
    {
        // The same button steps back: from a page to the pause menu, from there into the fight.
        if(Phase==ESpirePhase::Run) { Phase=ESpirePhase::Pause; Page=PauseMain; Line=0; return; }
        if(Phase==ESpirePhase::Pause&&Page==PauseMain) Phase=ESpirePhase::Run;
        else if(Phase==ESpirePhase::Pause) { Line=Page==PauseHelp?DoHelp:DoLeave; Page=PauseMain; return; }
    }
    if(Phase==ESpirePhase::Pause) { UpdatePause(); return; }
    if(Phase==ESpirePhase::Choice) { UpdateChoice(DeltaSeconds); return; }
    if(Phase==ESpirePhase::Trade) { UpdateTrade(DeltaSeconds); return; }
    if(Phase==ESpirePhase::Fallen)
    {
        Clock+=FMath::Min(DeltaSeconds,.1f);
        while(Clock>=1.f/60) { Clock-=1.f/60; ++Ending; StepEffects(); }
        UpdateFallen();
        return;
    }
    if(Phase!=ESpirePhase::Run)
    {
        UpdateHub(DeltaSeconds);
        return;
    }
    if(Leaving||Stair||Emerge) HurryAlong();
    if(SawCut>9&&(Profile->Arms[SpireHero::Saw]&SawTo)&&(Press(EKeys::J)||Press(EKeys::SpaceBar)||Press(EKeys::Enter)||Press(EKeys::LeftMouseButton))) SawCut=9;
    if(Ulting||Intro||Leaving||Stair||Emerge||Loading||SawCut||Melt)
    {
        Clock+=FMath::Min(DeltaSeconds,.1f);
        while(Clock>=1.f/60) { Clock-=1.f/60; Step(); }
        return;
    }
    if(Press(EKeys::SpaceBar)||(!OnChain&&(Press(EKeys::W)||Press(EKeys::Up)))) JumpBuffer=8;
    if(Press(EKeys::J)||Press(EKeys::LeftMouseButton)||(Options.bHoldAttack&&!Strike&&!Cool&&KeyDown(EKeys::J))) Strike=9;
    if(Press(EKeys::F)||Press(EKeys::MiddleMouseButton)) { Grab(); if(Phase!=ESpirePhase::Run) return; }
    if(Press(EKeys::R)&&!Throwing) ThrowBomb();
    if(Press(EKeys::C)&&SawForm==1&&bGround) SawBack();
    if((Press(EKeys::LeftShift)||Press(EKeys::RightShift))&&!Roll&&!Dash&&(Energy>=RollCost()||PerkRoll()))
    {
        if(Energy<RollCost()) bSpareRoll=false;
        Energy=FMath::Max(0.f,Energy-RollCost()); Roll=14; Safe=FMath::Max(Safe,17); Guard=Swing=0; bDive=false;
        if(KeyDown(EKeys::A)||KeyDown(EKeys::Left)) Face=-1;
        if(KeyDown(EKeys::D)||KeyDown(EKeys::Right)) Face=1;
        Fx.Dust({X,Y},-Face,7);
        Sfx(ESpireSound::Roll,X);
        Styled(2); for(FSpireEnemy& E:Enemies) E.bCut=false;
        BoonRoll();
    }
    if(Press(EKeys::E)&&!Roll&&!Guard&&Energy>=GuardCost())
    {
        Guard=13; Energy-=GuardCost(); Swing=0;
        Fx.Ring({X+10*Face,Y-28},12,74,10,SpireRgb(0x7dffe0,.7f));
    }
    if(Press(EKeys::K)||Press(EKeys::RightMouseButton)) Skill();
    if(Press(EKeys::Q)) Ultimate();
    // Finishing the Warden plays out in slow motion.
    Clock+=FMath::Min(DeltaSeconds,.1f)*(Slow?.3f:1.f);
    while(Clock>=1.f/60 && Phase==ESpirePhase::Run){Clock-=1.f/60; Step();}
}
void ASpireController::PickSkin(int32 Tier)
{
    const int32 Who=Hero();
    if(Tier>=SpireLooks(Who)) return;
    if(!OwnsSkin(Who,Tier))
    {
        if(Profile->Bank<SpireTierInfo(Tier).Price) return;
        Profile->Bank-=SpireTierInfo(Tier).Price;
        Profile->Looks[Who]|=1<<Tier;
        Sfx(ESpireSound::Buy,Cam+480);
    }
    // Choosing the one already worn goes back to the usual look.
    const int32 Next=WornSkin(Who)==Tier+1?0:Tier+1;
    Profile->Looks[Who]=(Profile->Looks[Who]&255)|Next<<8;
    Save();
}
void ASpireController::Hit(FSpireEnemy& E,int Damage,bool Pierce,float Power)
{
    if(E.HP<=0||E.Down||E.bGone) return;
    const float Dir=E.X>=X?1.f:-1.f;
    const FVector2f At(E.X-Dir*8,E.Y-(E.Kind==3?52:32)+FMath::FRandRange(-6.f,6.f));
    // An open weak spot goes through every kind of guard, once.
    const bool bBreach=E.Exploit&&!bEcho;
    if(bBreach) { Breach(E); Pierce=true; }
    // A feint that was seen coming leaves its owner wide open.
    const bool bCaught=E.Seen&&E.Wind&&!bEcho&&Hero()==SpireHero::Unmasked;
    if(bCaught) { E.Seen=0; E.Wind=0; Pierce=true; E.Stun=FMath::Max(E.Stun,E.Kind==3?20:60); Label(E.X,E.Y-(E.Kind==3?150:104),TEXT("SAW THAT"),0xff4a1a,2.2f); Fx.Ring({E.X,E.Y-34},20,190,14,SpireRgb(0xff4a1a)); }
    // A door only opens for its own blow, or for somebody at its back.
    const bool bShut=!bBreach&&E.Special==SpireSpecial::Doorman&&!E.Stun&&!E.Recover&&!bEcho&&(X-E.X)*E.Face>0;
    const bool bBlocked=bShut||(!Pierce&&E.Kind==2&&!E.Look&&!E.Stun&&!E.Wind&&(X-E.X)*E.Face>0);
    if(bBlocked) Damage=4;
    else Damage+=ArmMight(3*Profile->Power);
    if(bBreach) Damage=Damage*7/4+12;
    if(bCaught) Damage=Damage*2+6;
    // Without its shadow a foe has nothing to brace against.
    if(E.bBare&&!bBlocked) Damage=Damage*7/5;
    if(Style&&!bEcho&&!bBlocked) Damage=Damage*(25+Style)/25;
    if(E.Paint&&!bBlocked) Damage=Damage*(E.Kind==3?23:26)/20;
    bool bCrit=false;
    if(!bEcho&&Buff[SpireItem::Giant-SpireItem::Buff0]) { Damage=Damage*7/5; Power*=1.25f; }
    if(!bEcho&&!bBlocked) Damage=Empower(E,Damage,bCrit);
    if(E.Signed)
    {
        // However hard the blow, it only strikes one line off the paper.
        Damage=0; Freeze=FMath::Max(Freeze,3);
        Label(E.X,E.Y-98,--E.Signed?FString::Printf(TEXT("SEAL %d"),E.Signed):FString(TEXT("RELEASED")),0x7dffc0,2);
        Fx.Ring(At,14,90,12,SpireRgb(0x5cf0b0)); Fx.Sparks(At,Dir,14,.9f,SpireRgb(0x8effc8));
        Sfx(ESpireSound::Clink,E.X,1.1f,1.4f);
        if(!E.Signed) { Damage=E.HP; Sfx(ESpireSound::Sever,E.X); }
    }
    if(E.Ward&&!bEcho&&!bBlocked)
    {
        // Wards take a number of blows, not an amount of harm.
        --E.Ward; Damage=FMath::Max(1,Damage/5); Fx.Shatter(At,Dir,2); Sfx(ESpireSound::Clink,E.X,1,1.3f);
        if(!E.Ward) { Label(E.X,E.Y-104,TEXT("WARD BROKEN"),0x9ad8ff,2); E.Stun=FMath::Max(E.Stun,40); Fx.Ring(At,20,160,14,SpireRgb(0x9ad8ff)); }
    }
    if(Halted(E))
    {
        // Nothing arrives until time does.
        E.Held+=Damage; E.Flash=4; E.bSeen=true; Freeze=FMath::Max(Freeze,2);
        Fx.Sparks(At,Dir,8,.6f,SpireRgb(0xffe0a0)); Fx.Ring(At,8,60,8,SpireRgb(0xdce4f0)); Sfx(ESpireSound::Clink,E.X,.7f,1.2f);
        return;
    }
    E.HP-=Damage; E.Flash=7; E.bSeen=true;
    if(E.Kind!=1) E.Push=FMath::Sign(E.X-X)*(E.Kind==3?1.f:5.f*Power);
    if(bBlocked)
    {
        Freeze=FMath::Max(Freeze,2); Shake=FMath::Max(Shake,3.f);
        Fx.Sparks(At,-Dir,18,.8f,SpireRgb(0xffe6a0));
        Fx.Flash(At,70,6,SpireRgb(0xfff0c0));
        Label(E.X,E.Y-78,TEXT("BLOCKED"),0xa9c6d8);
        Sfx(ESpireSound::Block,E.X);
    }
    else
    {
        Sfx(Power>1.2f||bCrit?ESpireSound::Crunch:ESpireSound::Hit,E.X,FMath::Min(1.2f,.7f+Power*.3f));
        Freeze=FMath::Max(Freeze,FMath::RoundToInt(3.5f*Power));
        Shake=FMath::Max(Shake,4.5f*Power); ShakeAt=FVector2f(Dir*5*Power,0);
        Punch=FMath::Max(Punch,.012f*Power);
        Fx.Impact(At,Dir,.62f*Power,SpireRgb(SpireHeroInfo(Hero()).Tone));
        if(E.Look==1||E.Look==SpireRealm::Station) Fx.Shatter(At,Dir,2); else if(E.Look>=SpireRealm::Hush) Fx.Sparks(At,Dir,16,1,SpireRgb(SpireRealmInfo(E.Look).Tone)); else if(E.Look==2) Fx.Sparks(At,Dir,16,1,SpireRgb(0xe8f4ff)); else Fx.Blood(At,Dir,.55f*Power);
        Label(E.X,E.Y-(E.Kind==3?128:78),bCrit?FString::Printf(TEXT("%d!"),Damage):FString::FromInt(Damage),bCrit?0xff6a3a:Power>1.2f?0xffa03c:0xffe9a8,bCrit?3.f:Power>1.2f?2.6f:1.9f);
        if(bCrit) { Fx.Sparks(At,Dir,12,1.2f,SpireRgb(0xfff0b0)); Fx.Flash(At,130,7,SpireRgb(0xffb050)); }
    }
    if(E.HP<=0&&E.Look==2&&Bound())
    {
        // Next of Kin: the nearest name on her list pays instead.
        int32 Next=-1;
        for(int32 I=0;I<Folk.Num();I++) if(!Folk[I].State&&(Next<0||FMath::Abs(Folk[I].X-E.X)<FMath::Abs(Folk[Next].X-E.X))) Next=I;
        Folk[Next].State=2; Folk[Next].Time=0;
        E.HP=1; E.Down=DownLength; E.Wind=E.Spell=E.Recover=E.Stun=E.Pull=E.Mark=E.MarkTime=0; E.Push=0;
        Seals.Reset();
        Freeze=10; Slow=FMath::Max(Slow,16); Shake=12; Punch=.05f;
        Fx.Beam({E.X,E.Y-60},{Folk[Next].X,Floor0-30},7,34,SpireRgb(0x5cf0b0));
        Fx.Sparks(At,Dir,40,1.4f,SpireRgb(0xe8f4ff));
        Label(E.X,E.Y-150,TEXT("ANOTHER PAYS"),0x7dffc0,2.6f);
        Sfx(ESpireSound::Crunch,E.X,1.2f,.7f); Sfx(ESpireSound::Renew,E.X,1.2f);
        return;
    }
    if(E.HP<=0)
    {
        const int Gain=PerkFoeGold((Boons[SpireBoon::Cache]?7:5)*(E.Kind==3?(E.Look>=2?120:90)+20*Depth:E.Special==SpireSpecial::Clapper?2:(E.Elite?36:E.Special?16:8)+2*Depth)/5);
        if(E.Kind==3&&Hero()==SpireHero::Jay) PatchDue=110;
        Loot+=Gain; if(E.Kind==3) ++Chapters;
        Label(E.X,E.Y-100,FString::Printf(TEXT("+%d GOLD"),Gain),0xf5b83a);
        // Porcelain breaks; it does not bleed.
        const bool bBleeds=Fx.bBlood;
        if(E.Look>=SpireRealm::Station) { Fx.bBlood=false; const FLinearColor Own=SpireRgb(SpireRealmInfo(E.Look).Tone); Fx.Sparks(At,0,E.Kind==3?70:26,1.5f,Own); Fx.Ring(At,20,E.Kind==3?420.f:170.f,E.Kind==3?30:16,Own); }
        if(E.bTwin) { Shade=4; HP=FMath::Min(MaxHealth(),HP+15); Label(X,Y-104,TEXT("SHADOW WON BACK"),0xd8c0ff,2.2f); }
        if(E.Look==2) { Fx.bBlood=false; Fx.Sparks(At,0,60,1.7f,SpireRgb(0xe8f4ff)); Fx.Ring(At,20,420,30,SpireRgb(0x5cf0b0)); }
        if(E.Look==1) { Fx.bBlood=false; for(int I=0;I<3;I++) Fx.Shatter(At+FVector2f(0,I*14.f-14),I%2?-Dir:Dir,2); Sfx(ESpireSound::Shatter,E.X,1.2f,.8f); }
        Fx.Kill(At,Dir,E.Kind==3);
        Fx.bBlood=bBleeds;
        if(Hero()==SpireHero::Ren&&E.Kind!=3) RaiseGhost(FVector2f(E.X,E.Y));
        Sfx(E.Kind==3?ESpireSound::BossDeath:ESpireSound::Kill,E.X);
        Freeze=E.Kind==3?14:8; Shake=E.Kind==3?18.f:10.f; Punch=E.Kind==3?.09f:.04f;
        if(E.Kind==3&&Hero()==SpireHero::Bastian) { Patch=E.Look+1; Label(X,Y-96,TEXT("NEW PATCH"),0x8fd4ec,2.4f); }
        if(E.Kind==3) { for(FSpireEnemy& O:Enemies) if(O.bTwin&&O.HP>0) { O.HP=0; Fx.Smoke({O.X,O.Y-24},0,14,SpireRgb(0x1a1030,.9f)); } Train=0; for(FSpireLate& L:Lates) L.Time=0; }
        if(E.Kind==3) Slow=70;
        // Fallen foes leave something to throw.
        else if(FMath::FRand()<.5f)
        {
            FSpireProp P{FVector2f(E.X,E.Y-30),2};
            P.State=3; P.Vel=FVector2f(Dir*2.5f,-7);
            Drops.Add(P);
        }
        if(E.Kind==3) Spill(At,3,true);
        NineFell(E); SawFell(E);
        EliteFell(E);
        BoonFell(E);
    }
    if(!bBlocked) { Landed(E,Damage); SawLanded(E,Damage); if(!bEcho) FlairHit(E); if(E.HP<=0) FlairKill(E); if(!bEcho) BoonHit(E,bCrit); }
    if(bBlocked||bEcho) return;
    using namespace SpireItem;
    if(Buff[Supper-Buff0]&&!SupperWait) { SupperWait=16; HP=FMath::Min(MaxHealth(),HP+2); }
    if(Buff[Voice-Buff0]) Zap(E,Damage*.35f,0xc89aff);
    if(Has(Bell)&&++Cheer>=20)
    {
        Cheer=0; Label(X,Y-110,TEXT("DING"),0xffc060,3.2f); Fx.Ring({X,Y-30},30,760,26,SpireRgb(0xffc060)); Sfx(ESpireSound::Toll,X,1.2f,1.7f); Shake=FMath::Max(Shake,8.f);
        for(FSpireEnemy& O:Enemies) if(O.HP>0&&FMath::Abs(O.X-X)<380&&Gap(O,Y)<160) { O.Wind=O.Spell=0; O.bGone=false; O.Stun=FMath::Max(O.Stun,O.Kind==3?40:110); }
    }
}
void ASpireController::Hurt(int Damage,FSpireEnemy* E)
{
    if(Stopped&&!(E&&!Halted(*E))) return;
    if(Safe) { if(Roll>2) Dodged(); return; }
    if(Lean) { SlipAway(E); return; }
    if(Guard)
    {
        const FVector2f At(X+20*Face,Y-30);
        if(E){E->Stun=95; E->Wind=0; Hit(*E,28,true,1.3f);}
        Safe=22; Freeze=9; Shake=7;
        Sfx(ESpireSound::Parry,X);
        Label(X,Y-74,TEXT("PARRY"),0x7dffe0,2.6f);
        Fx.Ring(At,20,190,14,SpireRgb(0x9dffe8));
        Fx.Flash(At,210,9,SpireRgb(0x7dffe0));
        Fx.Sparks(At,Face,24,1.1f,SpireRgb(0xd8fff4));
        BoonParry(E);
        return;
    }
    if(BoonHurt(E)) return;
    if(Style) { --Style; Repeats=0; }
    if(bUmbrella)
    {
        bUmbrella=false; Safe=44; Freeze=5; Label(X,Y-84,TEXT("KIND UMBRELLA"),0x7dffe0,2.1f);
        Fx.Ring({X,Y-40},30,170,14,SpireRgb(0x7dffe0)); Sfx(ESpireSound::Block,X,1,1.3f); return;
    }
    if(Hero()==SpireHero::Bastian&&!Quilt)
    {
        // The quilt steps in front.
        Quilt=QuiltLength; Safe=34; Freeze=6; Shake=6;
        if(E) { E->Push=FMath::Sign(E->X-X)*7; E->Stun=FMath::Max(E->Stun,24); }
        Fx.Ring({X,Y-34},20,150,14,SpireRgb(0x8fd4ec)); Fx.Sparks({X,Y-34},0,18,.9f,SpireRgb(0xf4c35a));
        Label(X,Y-84,TEXT("QUILTED"),0x8fd4ec,2.3f);
        Sfx(ESpireSound::Block,X,1,.7f);
        return;
    }
    Sfx(ESpireSound::Hurt,X);
    const float Scale[]={.55f,1,1.5f};
    Damage=FMath::Max(1,FMath::RoundToInt(Damage*Scale[Options.Challenge]*(1+.2f*FMath::Min(Depth-1,3)+.07f*FMath::Clamp(Depth-4,0,3)+.03f*FMath::Max(0,Depth-7))));
    if(Crusted()) Damage=(Damage+1)/2;
    if(Buff[SpireItem::Stone-SpireItem::Buff0]) Damage=(Damage+1)/2;
    if(Boons[SpireBoon::Firewall]) Damage=FMath::Max(1,Damage*17/20);
    Damage=PerkBear(BearSaw(BearNine(Bear(Damage))));
    bScratched=true; Cheer=0;
    if(E&&E->Elite&SpireElite::Vampiric) { E->HP=FMath::Min(E->Max,E->HP+E->Max/6); Fx.Beam({X,Y-30},{E->X,E->Y-30},5,18,SpireRgb(0xff3a5a)); }
    HP-=Damage; Safe=Options.Challenge==0?70:48; Push=E?FMath::Sign(X-E->X)*10:-Face*7;
    if(OnChain) { OnChain=0; LetGo=20; }
    Shake=11; Freeze=6; Hurting=14; Swing=0; bDive=false; Dash=0;
    Fx.Blood({X,Y-30},E&&E->X>X?-1.f:1.f,.6f);
    Fx.Flash({X,Y-30},150,8,SpireRgb(0xff4040));
    Label(X,Y-70,FString::FromInt(-Damage),0xff5a5a,2.2f);
}
void ASpireController::StepProps()
{
    for(FSpireProp& P:Props)
    {
        if(P.State==1) { P.Pos=FVector2f(X-6*Face,Y-52); P.Angle=0; continue; }
        if(P.State==0) continue;
        const float Old=P.Pos.Y;
        P.Vel.Y+=P.State==2?.16f:.45f;
        P.Pos+=P.Vel;
        P.Angle+=.42f*FMath::Sign(P.Vel.X);
        const float Ground=FloorUnder(P.Pos.X,Old-1);
        if(P.State==3)
        {
            if(P.Vel.Y>0&&P.Pos.Y>=Ground) { P.Pos.Y=Ground; P.State=0; P.Angle=0; }
            continue;
        }
        bool bBreak=P.Vel.Y>0&&P.Pos.Y>=Ground;
        for(auto& E:Enemies)
            if(!bBreak&&E.HP>0&&FMath::Abs(E.X-P.Pos.X)<(E.Kind==3?34:26)&&P.Pos.Y<E.Y+4&&P.Pos.Y>E.Y-(E.Kind==3?110:66))
            {
                const bool bWas=bEcho; bEcho|=P.Type>2;
                Hit(E,P.Type>2?Perk(SpirePerk::BigPockets)?11:12:PropDamage[P.Type],true,1.35f); bEcho=bWas;
                if(E.HP>0) { E.Stun=FMath::Max(E.Stun,E.Kind==3?26:70); E.Wind=0; }
                bBreak=true;
            }
        if(bBreak||InRock(P.Pos.X,P.Pos.Y))
        {
            Fx.Shatter(P.Pos,FMath::Sign(P.Vel.X),P.Type%3);
            bBombing=P.Type>2; Burst(P); bBombing=false;
            Sfx(ESpireSound::Shatter,P.Pos.X);
            P.State=-1;
        }
    }
    Props.RemoveAll([](const FSpireProp& P){return P.State<0;});
    Props.Append(Drops);
    Drops.Reset();
}
void ASpireController::StepScarf()
{
    // A short rope trailing from the collar.
    const FVector2f Collar(X-3*Face,Y-(Roll||bDive?22:44));
    if(!Scarf.Num()) { Scarf.Init(Collar,9); ScarfOld=Scarf; }
    for(int I=1;I<Scarf.Num();I++)
    {
        const FVector2f Here=Scarf[I];
        FVector2f Speed=(Here-ScarfOld[I])*.86f;
        Speed.X-=.28f*Face; Speed.Y+=.24f+.22f*FMath::Sin(Ticks*.13f+I*.8f);
        ScarfOld[I]=Here;
        Scarf[I]=Here+Speed;
    }
    Scarf[0]=ScarfOld[0]=Collar;
    for(int Pass=0;Pass<3;Pass++)
        for(int I=1;I<Scarf.Num();I++)
        {
            const FVector2f D=Scarf[I]-Scarf[I-1];
            const float L=FMath::Max(.01f,D.Size());
            Scarf[I]=Scarf[I-1]+D*(5.2f/L);
        }
}
void ASpireController::StepEffects()
{
    ++Ticks;
    Fx.Amount=Options.bFine?1.f:.45f; Fx.Glare=Options.Glare; Fx.bBlood=Options.bBlood;
    Fx.Step();
    Shake*=.86f; if(Shake<.2f) Shake=0;
    ShakeAt*=.7f;
    Punch*=.87f;
    for(auto& L:Labels){--L.Life; L.Y-=L.Life>30?2.6f:.35f;}
    Labels.RemoveAll([](const FSpireText& L){return L.Life<=0;});
    for(auto& T:Trails) --T.Life;
    Trails.RemoveAll([](const FSpireTrail& T){return T.Life<=0;});
}
void ASpireController::Pose(ESpireClip& Clip,float& Alpha) const
{
    Alpha=0;
    if(Phase==ESpirePhase::Hub) { Clip=ESpireClip::Idle; Alpha=FMath::Frac(Ticks/96.f); return; }
    if(Ulting) { Clip=ESpireClip::Ultimate; Alpha=1-float(Ulting)/UltLength; return; }
    if(Dash) { Clip=ESpireClip::Dash; Alpha=.5f; return; }
    if(Roll&&Hero()==SpireHero::Saw&&SawForm!=1) { Clip=ESpireClip::Dash; Alpha=1-Roll/14.f; return; }
    if(Roll) { Clip=ESpireClip::Roll; Alpha=1-Roll/14.f; return; }
    if(Hurting) { Clip=ESpireClip::Hurt; return; }
    if(OnChain&&!Swing&&!Casting&&!Throwing) { 
        // Hand over hand, matched to the distance covered; holding down lets go into a slide.
        if(!Grip) { Clip=ESpireClip::Hang; Alpha=FMath::Frac(Ticks/72.f); }
        else if(Slip>SlideAfter) { Clip=ESpireClip::Slide; Alpha=FMath::Frac(Ticks/22.f); }
        else { Clip=Grip>0?ESpireClip::Climb:ESpireClip::ClimbDown; Alpha=FMath::Frac(Walk/57.f); }
        return;
    }
    if(bDive) { Clip=ESpireClip::Dive; Alpha=FMath::Frac(Ticks/11.f); return; }
    if(Swing)
    {
        Clip=Combo==0?ESpireClip::SlashA:Combo==1?ESpireClip::SlashB:ESpireClip::SlashC;
        Alpha=.1f+.9f*(1-float(Swing)/SwingMax);
        return;
    }
    if(Casting) { Clip=Hero()==SpireHero::Iko&&PaperOut?(PaperOut==1?ESpireClip::CastB:ESpireClip::CastC):ESpireClip::Cast; Alpha=1-Casting/22.f; return; }
    if(Throwing) { Clip=ESpireClip::Throw; Alpha=1-Throwing/18.f; return; }
    if(Guard) { Clip=ESpireClip::Guard; return; }
    if(!bGround) { Clip=V<1?ESpireClip::Jump:ESpireClip::Fall; Alpha=FMath::Frac(Ticks/16.f); return; }
    if(FMath::Abs(Vx)>.7f) { Clip=ESpireClip::Run; Alpha=FMath::Frac(Walk/118.f); return; }
    Clip=ESpireClip::Idle; Alpha=FMath::Frac(Ticks/96.f);
}
bool ASpireController::Cinematic()
{
    if(Passing()||StepSawCut()) return true;
    if(!bMet&&TierAt(Y)==0&&!RoomA)
        for(const FSpireEnemy& E:Enemies)
        {
            if(E.Kind!=3||E.HP<=0||FMath::Abs(E.X-X)>=560) continue;
            // One that was struck from afar skips its entrance: the fight is already on.
            if(E.HP<E.Max) bMet=true;
            else if(bGround) { bMet=true; Intro=IntroLength; Strike=JumpBuffer=0; Shots.Reset(); }
        }
    if(!Ulting&&!Intro) return false;
    OldX=X; OldY=Y; OldCam=Cam; OldCamY=CamY;
    for(FSpireAlly& G:Allies) G.Old=G.Pos;
    for(FSpireEnemy& E:Enemies)
    {
        E.OldX=E.X;
        if(!Intro||E.Kind!=3) continue;
        // The view glides over to the Warden, who wakes and brings the sword down.
        E.Face=-1;
        const float Goal=CamGoal(Intro>34?E.X-560:X-378);
        Cam=FMath::Lerp(Cam,Goal,.07f);
        if(Intro==96) { E.bSeen=true; E.Wind=30; }
        if(E.Wind&&Intro<96) --E.Wind;
        if(E.Recover) --E.Recover;
        if(Intro==64)
        {
            E.Wind=0; E.Recover=22; E.Cool=70;
            const FVector2f At(E.X+92*E.Face,E.Y-4);
            Shake=16; ShakeAt=FVector2f(0,12); Punch=.06f;
            Sfx(ESpireSound::BossSlam,E.X,1.1f,.85f);
            const bool bGreen=E.Look==2||E.Look==SpireRealm::Hush;
            Fx.Dust(At,0,26,2.2f); Fx.Sparks(At,0,34,1.3f,SpireRgb(bGreen?0x8effc8:0xff8a4a)); Fx.Ring(At,20,320,20,SpireRgb(bGreen?0x5cf0b0:0xff7a4a,.9f)); Fx.Flash(At,300,12,SpireRgb(bGreen?0x40e0a0:0xff6a3a));
        }
    }
    if(Intro) { --Intro; return true; }
    --Ulting;
    Safe=FMath::Max(Safe,14);
    if(Hero()==SpireHero::Saw) SawFrame();
    else if(Hero()>=SpireHero::Marlowe&&Hero()<=SpireHero::Ligaya) GuestFrame();
    else if(Hero()>=SpireHero::Gil&&Hero()<=SpireHero::Wren) NineFrame();
    else if(Ulting==BlowAt(false)) Unleash();
    if(Ulting==BlowAt(true)) FourUltimate(true);
    if(Ulting==22&&Hero()==SpireHero::Bastian) TuckIn(200);
    if(Ulting>30&&Ulting%6==0) { Punch=FMath::Min(.05f,Punch+.018f); Fx.Ring({X,Y-28},150,20,12,SpireRgb(SpireHeroInfo(Hero()).Tone,.5f)); }
    return true;
}
void ASpireController::Step()
{
    if(Slow) --Slow;
    if(Freeze)
    {
        // Hit-stop: fighters hold still, sparks keep a little life.
        --Freeze;
        // Music does not wait for a hit-stop, so neither do its chords.
        if(Recital) Recite();
        OldX=X; OldY=Y; OldCam=Cam; OldCamY=CamY;
        for(auto& G:Allies) G.Old=G.Pos;
        for(auto& E:Enemies) E.OldX=E.X;
        if(Freeze%3==0) Fx.Step();
        return;
    }
    StepEffects();
    if(Cinematic()) return;
    ++RunTicks;
    OldX=X; OldY=Y; OldCam=Cam; OldCamY=CamY;
    for(int* Timer:{&Roll,&Guard,&Safe,&Cool,&Bolt,&Nova,&Chain,&Grace,&Swing,&Hurting,&Throwing,&Casting,&WallTime})
        if(*Timer>0) --*Timer;
    CarryPlayer();
    StepFixtures();
    Energy=FMath::Min(100.f,Energy+.43f);
    int Dir=int(KeyDown(EKeys::D)||KeyDown(EKeys::Right))-int(KeyDown(EKeys::A)||KeyDown(EKeys::Left));
    const bool bDown=KeyDown(EKeys::S)||KeyDown(EKeys::Down);
    if(Dir&&!Roll&&!Dash) Face=Dir;
    const bool bUp=KeyDown(EKeys::W)||KeyDown(EKeys::Up)||bHigh;
    const bool bHolding=Climb(Dir,bUp&&!bDown,(bDown||bLow)&&!bUp);
    const bool bRiding=StepLifts(Dir,bUp,bDown);
    if(bRiding) Dir=0;
    // Quick to start and stop, a touch looser in the air; planted while swinging on the ground.
    const float Want=Dir*(Swing>SwingMax/2&&bGround?1.6f:SpireHeroInfo(Hero()).Speed*Pace()*(Buff[0]?1.25f:1.f));
    Vx=FMath::Lerp(Vx,Want,bGround?.42f:.24f);
    if(!OnChain) X=FMath::Clamp(X+(Dash?25*PerkStride()*Face:Roll?8*PerkStride()*Face:Vx)+Push+Rush,RoomLow(),RoomHigh());
    if(bGround&&!Roll) Walk+=FMath::Abs(X-OldX);
    Push*=.77f;
    Rush=bGround&&!Roll?Rush*.8f:Rush*.985f;
    if(FMath::Abs(Rush)<.2f||(Dir&&Dir*Rush<0)) Rush=0;

    if(Strike&&Roll&&!Dash&&Roll<12&&Energy>=15)
    {
        // Attacking out of a roll cuts straight through everyone in the way.
        Strike=0; Roll=0; Dash=7; Energy-=15; DashFrom=X; V=0;
        Cool=16; Safe=FMath::Max(Safe,14);
        Sfx(ESpireSound::Dash,X);
        for(auto& E:Enemies) E.bCut=false;
        Fx.Flash({X,Y-28},170,9,SpireRgb(0x7dffe0));
        Fx.Dust({X,Y},-Face,9,1.3f);
    }
    if(Dash)
    {
        for(auto& E:Enemies)
            if(!E.bCut&&E.HP>0&&FMath::Abs(E.X-X)<30&&Gap(E,Y)<64) { E.bCut=true; Hit(E,30,true,1.3f); }
        Sweep({X,Y-30},34,40,Face);
        if(InRock(X+30*Face,Y)) Dash=1;
        if(!--Dash)
        {
            Fx.Beam({DashFrom-46*Face,Y-27},{X+130*Face,Y-29},11,17,SpireRgb(SpireHeroInfo(Hero()).Tone));
            Swing=SwingMax=12; Combo=0; Chain=PerkChain(40);
            CutThreads(DashFrom,X+40*Face); CutThreads(DashFrom,X+40*Face);
            EchoDamage=30; EchoReach=170;
        }
    }

    if(JumpBuffer&&bDown&&bGround&&FMath::Abs(Y-FloorOf(TierAt(Y)))>2)
    {
        // Down and jump drops through a ledge.
        JumpBuffer=Grace=0; Y+=2; V=2; Jumps=1;
    }
    if(JumpBuffer&&!bGround&&WallTime&&!Dash&&!OnChain)
    {
        // Kick off a wall: up and away, and the second jump comes back.
        JumpBuffer=Grace=WallTime=Roll=0; V=-10.6f; Push=-WallSide*11.f; Vx=-WallSide*4.f; Face=-WallSide; Jumps=1; bDive=false; X-=WallSide*6.f;
        const FVector2f At(X+WallSide*13.f,Y-14);
        Fx.Dust(At,-WallSide,12,1.4f); Fx.Ring(At,10,90,11,SpireRgb(0xbfeee0)); Fx.Sparks(At,-WallSide,8,.7f,SpireRgb(0xffe8b0));
        Sfx(ESpireSound::Jump,X,1.1f,1.35f); Sfx(ESpireSound::Land,X,.8f,1.3f);
    }
    if(JumpBuffer&&Jumps&&!Dash)
    {
        if(bFloating) { Leap=26; Fx.Ring({X,Y-24},20,130,14,SpireRgb(0xffc06a)); }
        if(!Grace) Fx.Ring({X,Y-4},14,80,10,SpireRgb(0xbfeee0,.55f));
        Fx.Dust({X,Y},0,6);
        Sfx(ESpireSound::Jump,X,1,Grace?1.f:1.25f);
        const int32 Spare=(Has(SpireItem::Shoe)?2:1)+(Boons[SpireBoon::ExtraJump]?1:0);
        Jumps=Grace?Spare:FMath::Min(Jumps,Spare)-1; Grace=JumpBuffer=0; V=-11; bDive=false;
    }
    if(JumpBuffer) --JumpBuffer;

    if(Strike&&!bGround&&(bDown||bLow)&&!bDive&&!Roll&&!Dash)
    {
        bDive=true; Strike=0; V=-3.5f; Swing=0;
        Sfx(ESpireSound::Dive,X);
    }
    float Old=Y;
    if(Dash||bHolding) V=bHolding&&!OnChain?V:0;
    else V=bDive?FMath::Min(V+1.15f,14.f):V+(bFloating?0.f:.43f);
    if(V>1.7f&&!bDive&&!Dash&&Has(SpireItem::Star)&&(KeyDown(EKeys::SpaceBar)||KeyDown(EKeys::W))) { V=1.7f; if(Ticks%7==0) Fx.Sparks({X,Y-8},0,1,.3f,SpireRgb(0xd8f4ff)); }
    // Leaning on a wall slows the fall.
    if(WallTime>6&&V>2.6f&&!bDive&&!Dash&&Dir==WallSide) { V=2.6f; if(Ticks%5==0) Fx.Dust({X+WallSide*13.f,Y-8},-WallSide,1,.7f); }
    if(!OnChain) { Y+=V; Collide(); }
    const bool bWasGround=bGround&&!OnChain;
    float Fall=V;
    bGround=false;
    if(!OnChain) for(const auto& L:Platforms)
        if(X>=L.X&&X<=L.X+L.Z&&Old<=L.Y&&Y>=L.Y&&!(bDown&&!bDive&&!bWasGround&&FMath::Abs(L.Y-FloorOf(TierAt(L.Y)))>2)){Y=L.Y; V=0; Grace=7; Jumps=2; bGround=true;}
    if(!OnChain) for(const FSpireLift& L:Lifts)
        if(X>=L.A-8&&X<=L.B+8&&Old<=L.Y+.5f&&Y>=L.Y&&V>=0) { Y=L.Y; V=0; Grace=7; Jumps=2; bGround=true; }
    LandOnRealm(Old,Fall);
    if(Fixtures.Num()) LandOnFixtures(Old);
    if(bGround&&!bWasGround&&!bDive&&Roll&&Fall>3)
    {
        // Rolling as the ground arrives skips the player off it like a stone, faster every time.
        Skips=FMath::Min(Skips+1,6); BestSkip=FMath::Max(BestSkip,Skips);
        Rush=Face*(1.6f+Skips*1.15f); V=-6.1f-Skips*.25f; bGround=bOnEcho=false; Grace=0; Jumps=2; Fall=0;
        Energy=FMath::Min(100.f,Energy+38); Safe=FMath::Max(Safe,12);
        Fx.Ring({X,Y-2},14,100+Skips*22.f,12,SpireRgb(0x9dffe8)); Fx.Dust({X,Y},-Face,8+Skips*2,1.3f);
        Label(X,Y-66,FString::Printf(TEXT("SKIP %d"),Skips),0x9dffe8,1.7f+Skips*.16f);
        Sfx(ESpireSound::Skip,X,1,.86f+Skips*.12f);
        for(auto& E:Enemies) if(FMath::Abs(E.X-X)<74&&Gap(E,Y)<56) Hit(E,8+7*Skips,true,.7f+Skips*.12f);
        if(Boons[SpireBoon::SkipStone]) { SkipTime=180; SkipBonus=FMath::RoundToInt(FMath::Min(BoonAt(SpireBoon::SkipStone,Boons[SpireBoon::SkipStone],true),Skips*Boon(SpireBoon::SkipStone))); }
        if(Boons[SpireBoon::Grounded]) Blast({X,Y-20},170,Boon(SpireBoon::Grounded),0x7fc8ff);
    }
    else if(bGround) Skips=0;
    if(bGround&&!bWasGround&&Fall>4) { Fx.Dust({X,Y},0,bDive?16:8,bDive?1.6f:1.f); Sfx(bDive?ESpireSound::Slam:ESpireSound::Land,X); }
    if(bDive)
    {
        if(V>0) for(auto& E:Enemies)
        {
            const float Tall=E.Kind==3?96:58;
            if(E.HP<=0||FMath::Abs(E.X-X)>(E.Kind==3?46:34)||Y<E.Y-Tall||Y>E.Y-Tall*.35f) continue;
            // Bounce off heads.
            Hit(E,27,true,1.15f);
            V=-9.5f; Jumps=FMath::Max(Jumps,1); bDive=false;
            Fx.Ring({X,Y},16,120,11,SpireRgb(0xffe08a));
            break;
        }
        if(bGround)
        {
            bDive=false; Shake=FMath::Max(Shake,8.f); ShakeAt=FVector2f(0,8); Cool=10;
            Fx.Ring({X,Y-6},24,240*PerkSlam(),15,SpireRgb(0xffd08a));
            Fx.Flash({X,Y-8},190,9,SpireRgb(0xffb060,.8f));
            Fx.Sparks({X,Y-6},0,26,1,SpireRgb(0xffd27a));
            for(auto& E:Enemies)
                if(FMath::Abs(E.X-X)<88*PerkSlam()&&Gap(E,Y)<50) Hit(E,20,true,1.1f);
            if(!Sweep({X,Y-20},50,30,Face)) Loud(0);
            if(Boons[SpireBoon::Grounded]) Blast({X,Y-20},170,Boon(SpireBoon::Grounded),0x7fc8ff);
            EchoDamage=30; EchoReach=88*PerkSlam();
        }
    }

    if(Strike&&!Cool&&!Roll&&!Dash&&!bDive)
    {
        Strike=0; Beats=Chain?Beats+1:1; bBeat=Perk(SpirePerk::Metronome)&&Beats%5==0; Combo=Chain?(Combo+1)%3:0; Chain=PerkChain(52);
        FSpireHeroInfo Me=SpireHeroInfo(Hero());
        const bool bLast=Combo==2;
        Temper(Me,bLast); TemperNine(Me,bLast); TemperGuests(Me,bLast); TemperSaw(Me,bLast); TemperArm(Me);
        Styled(0);
        Swing=SwingMax=Me.Time+(bLast?5:0); SwingReach=Me.Reach; FlairCut(bLast);
        Cool=Me.Cool+(bLast?4:0);
        Throwing=0;
        Sfx(ESpireSound(int32(ESpireSound::SwingRen)+Hero()),X,bLast?1.25f:1.f,bLast?.84f:Combo==1?1.09f:1.f);
        if(bGround) Push+=Face*(bLast?4.2f:2.f);
        CutThreads(X-20*Face,X+Me.Reach*Face);
        if(!Sweep({X+Me.Reach*.5f*Face,Y-34},Me.Reach*.5f+14,66,Face)&&bLast) Loud(1);
        EchoDamage=Me.Damage+(bLast?Me.Finisher:0); EchoReach=Me.Reach; bLastBlow=bLast;
        for(auto& E:Enemies)
            if((E.X-X)*Face>=-20&&FMath::Abs(E.X-X)<Me.Reach+(E.Kind==3?14:0)&&Gap(E,Y)<69&&!InRock((E.X+X)*.5f,Y))
            {
                Hit(E,Me.Damage+(bLast?Me.Finisher:0),Me.bPierce,Me.Power+(bLast?.4f:0));
                if(bLast) ArmLanded(E,Me.Damage+Me.Finisher);
                if(bLast&&Hero()==SpireHero::Verrine&&E.HP>0) { E.Stun=FMath::Max(E.Stun,E.Kind==3?18:54); E.Wind=0; }
            }
        if(Hero()==SpireHero::Organist) { Volley(Me,bLast); EchoReach=90; }
        bLastBlow=bBeat=bArmed=false;
    }
    else if(Strike) --Strike;

    if((Roll||Dash||bDive)&&(Dash||Ticks%2==0))
    {
        FSpireTrail T{FVector2f(X,Y),ESpireClip::Idle,0,Face,Dash?16:10};
        Pose(T.Clip,T.Alpha);
        Trails.Add(T);
    }
    if(bGround&&FMath::Abs(Vx)>3&&Ticks%11==0) Fx.Dust({X-6*Face,Y},-Face,1,.8f);
    if(bGround&&!Roll&&FMath::Abs(Vx)>3&&Ticks%15==0) Sfx(ESpireSound::Step,X);

    StepPerched(); StepRoot(); StepFashion(); StepFour(); StepNine(); StepGuests(); StepSaw(); StepFlair(); StepOrgan(); StepMires(); StepOmens();
    for(auto& E:Enemies)
    {
        E.OldX=E.X;
        E.Drain=FMath::Max(float(E.HP)/E.Max,E.Drain-.012f);
        if(E.HP<=0) continue;
        if(Halted(E)) { if(E.Flash) --E.Flash; E.Push=0; continue; }
        E.X=FMath::Clamp(E.X+E.Push,E.Left,E.Right); E.Push*=.76f;
        if(E.Pull)
        {
            E.X=FMath::Clamp(FMath::Lerp(E.X,E.Pull,.24f),E.Left,E.Right);
            if(FMath::Abs(E.X-E.Pull)<6||E.X==E.Left||E.X==E.Right) E.Pull=0;
        }
        if(E.Flash) --E.Flash;
        if(E.Down)
        {
            if(--E.Down==RiseLength) { E.Flash=0; Fx.Ring({E.X,E.Y-10},200,20,30,SpireRgb(0x5cf0b0)); Fx.Flash({E.X,E.Y-40},300,24,SpireRgb(0x40e0a0)); }
            if(E.Down<RiseLength) E.HP=FMath::Max(E.HP,FMath::RoundToInt(E.Max*.6f*(1-float(E.Down)/RiseLength)));
            E.Drain=float(E.HP)/E.Max; E.Cool=30;
            continue;
        }
        if(E.Recover) --E.Recover;
        if(E.Alert) --E.Alert;
        if(E.Paint) --E.Paint;
        if(E.Exploit) --E.Exploit;
        if(E.Front) --E.Front; if(E.Back) --E.Back;
        if(E.Stun){--E.Stun; if(!E.bGone) { E.Spell=0; E.Act=0; E.Chain=0; } else --E.Stun; if(!E.bGone||!E.Spell) { E.bGone=false; if(E.Stun<0) E.Stun=0; continue; } E.Stun=0; }
        // Chilled feet are slow, and a perfect hour holds everyone back.
        if((Lull&&Ticks%3)||(E.Chill&&Ticks%3==0)||(Root&&E.Kind==3&&Ticks%2)) continue;
        if(E.Cool) --E.Cool;
        // A bound foe looks for its old friends, everyone else for the player.
        const int32 Foe=E.Charm?Nearest(E.X,E.Y,460,int32(&E-Enemies.GetData()),true):-1;
        if(E.Charm&&Foe<0) { E.Wind=0; continue; }
        float DX=(Foe<0?X:Enemies[Foe].X)-E.X,DY=(Foe<0?Y:Enemies[Foe].Y)-E.Y;
        const FSpireFuse* Lure=Foe<0&&E.Kind!=3?Decoy(E.X,E.Y):nullptr;
        if(Lure) { DX=Lure->Pos.X-E.X; DY=Lure->Pos.Y-E.Y; }
        if(StepLeap(E,DX,DY,Foe<0&&!Lure)) continue;
        if(StepGuardian(E,DX,DY)) continue;
        if(StepSpecial(E,DX,DY)) continue;
        if(StepNative(E,DX,DY)) continue;
        if(E.Look==2&&StepProxy(E,DX)) continue;
        const bool Boss=E.Kind==3,Ranged=E.Kind==1&&!E.Look,bBox=E.Kind==1&&E.Look;
        float Reach=Boss?(E.Look?150:135):Ranged?470:bBox?150:E.Kind==2&&E.Look?112:83;
        if(E.Wind)
        {
            if(!--E.Wind)
            {
                E.Recover=22;
                if(Ranged)
                {
                    Shots.Add(FSpireShot{{E.X+18*E.Face,E.Y-48},FVector2D(DX,DY).GetSafeNormal()*5,E.Charm>0,E.Charm?26:13});
                    Fx.Flash({E.X+18*E.Face,E.Y-48},110,9,SpireRgb(0xb060ff));
                    Sfx(ESpireSound::Cast,E.X);
                }
                else
                {
                    Sfx(Boss?ESpireSound::BossSlam:ESpireSound::Swing,E.X,1,Boss?1.f:.8f);
                    if(Boss)
                    {
                        const FVector2f At(E.X+92*E.Face,E.Y-4);
                        Shake=FMath::Max(Shake,9.f); ShakeAt=FVector2f(0,9);
                        const bool bGreen=E.Look==2;
                        Fx.Dust(At,0,18,1.8f); Fx.Sparks(At,0,24,1,SpireRgb(bGreen?0x8effc8:0xff8a4a));
                        Fx.Ring(At,20,200,14,SpireRgb(bGreen?0x5cf0b0:0xff7a4a,.8f)); Fx.Flash(At,180,9,SpireRgb(bGreen?0x40e0a0:0xff6a3a));
                        if(bGreen) ++E.Turn;
                        if(E.Look==1)
                        {
                            // Mother spits embers once cracked, and calls for her children when badly hurt.
                            ++E.Turn;
                            if(E.HP<E.Max*.7f) for(int I=0;I<3;I++) Shots.Add(FSpireShot{{E.X+80*E.Face,E.Y-70},{(4.2-I*.7)*E.Face,-3.4+I*2.1},false,10,130});
                            if(E.HP<E.Max*.5f&&E.Turn%3==0&&Enemies.Num()<6) for(int I=0;I<2;I++)
                            {
                                FSpireEnemy Child{FMath::Clamp(E.X+(I?-150.f:150.f),E.Left,E.Right),E.Y,0,34,34};
                                Child.Look=1; Child.Left=E.Left; Child.Right=E.Right; Child.bSeen=true; Child.Cool=50;
                                Arrivals.Add(Child);
                                Fx.Ring({Child.X,Child.Y-20},90,10,16,SpireRgb(0xff9a5a));
                            }
                        }
                    }
                    if(FMath::Abs(DX)<Reach&&FMath::Abs(DY)<(Boss?96:51)&&DX*E.Face>=-15)
                    {
                        if(Lure) {} else if(Foe<0) Hurt(Boss?25:14,&E);
                        else { bEcho=true; Hit(Enemies[Foe],24,true,1); bEcho=false; }
                    }
                }
                E.Cool=Boss?40:55;
            }
        }
        else if(FMath::Abs(DX)<Sight(480)&&FMath::Abs(DY)<230)
        {
            if(!E.bSeen) { E.bSeen=true; E.Alert=40; Sfx(ESpireSound::Alert,E.X,1,E.Kind==3?.55f:1.f); }
            E.Face=DX>=0?1:-1;
            if(FMath::Abs(DX)<Reach-12&&(Ranged||FMath::Abs(DY)<65)&&!E.Cool) E.Wind=Boss?(E.HP<E.Max/2?22:30):Ranged?36:23;
            else if(!Ranged&&!bBox&&FMath::Abs(DX)>(Boss&&E.Look?(E.Look==2?112:90):44)&&!E.Recover) { const float Pace=Boss?(E.Look==2?1.35f:E.Look?1.6f:1.85f):E.Kind==0?(E.Look?2.9f:2.45f):E.Look?1.5f:1.f; E.X=FMath::Clamp(E.X+E.Face*Pace,E.Left,E.Right); E.Walk+=Pace; }
        }
    }
    for(FSpireEnemy& E:Enemies)
    {
        if(!E.Elite||E.HP<=0||E.Stun||Halted(E)) continue;
        if(E.Elite&SpireElite::Swift)
        {
            if(E.Cool&&Ticks%2) --E.Cool;
            if(!E.Wind&&!E.Recover&&FMath::Abs(E.Push)<.5f) E.X=FMath::Clamp(E.X+(E.X-E.OldX)*.4f,E.Left,E.Right);
        }
        if(E.Elite&SpireElite::Stormy&&E.bSeen&&Ticks%170==0&&FMath::Abs(E.X-X)<520) AddLate({X,FloorUnder(X,Y-4)},62,12,56,false);
    }
    for(auto& S:Shots)
    {
        if((Stopped||(Lull&&Ticks%3))&&!S.Friendly) continue;
        S.Pos+=S.Vel; --S.Life;
        if(S.Kind==ESpireShot::Lamp)
        {
            S.Vel.Y+=.25;
            const float Ledge=FloorUnder(S.Pos.X,S.Pos.Y-S.Vel.Y-1);
            if(S.Vel.Y>0&&S.Pos.Y>=Ledge-6)
            {
                S.Life=0;
                const uint32 Tones[]={0xff8a3a,0xbfeaff,0x9adf4a,0x7ac8ff};
                if(!S.Friendly) Pools.Add({FVector2f(S.Pos.X,Ledge),S.Turn%4});
                Fx.Flash(FVector2f(S.Pos),150,9,SpireRgb(Tones[S.Turn%4])); Fx.Sparks(FVector2f(S.Pos),0,14,1,SpireRgb(Tones[S.Turn%4])); Sfx(ESpireSound::Shatter,S.Pos.X,.6f,1.4f);
                continue;
            }
        }
        if(S.Kind==ESpireShot::Case||S.Kind==ESpireShot::Fruit)
        {
            S.Vel.Y+=S.Kind==ESpireShot::Case?.21:.24;
            if(S.Vel.Y>0&&S.Pos.Y>=FloorUnder(S.Pos.X,S.Pos.Y-S.Vel.Y-1)-10)
            {
                S.Life=0;
                const FVector2f At(S.Pos);
                if(S.Kind==ESpireShot::Fruit) { FSpireFruit F{At+FVector2f(0,-92)}; F.bThrown=true; CutFruit(F); Fruits.Add(F); }
                else
                {
                    // A case that misses can be thrown back.
                    Fx.Dust(At,0,8,1); Sfx(ESpireSound::Land,At.X,1,.8f);
                    if(Props.Num()+Drops.Num()<12) Drops.Add({FVector2f(At.X,At.Y+10),1});
                }
                continue;
            }
        }
        if(S.Kind!=ESpireShot::Shard) for(FSpireCrystal& C:Crystals)
        {
            if(C.bGone||C.Time<6||FMath::Abs(S.Pos.X-C.X)>CrystalHalf||S.Pos.Y<CrystalTop(C)||S.Pos.Y>C.Base) continue;
            if(S.Friendly) { if(C.Time>14&&S.Kind!=ESpireShot::Beast) Smash(C,S.Vel.X<0?-1:1,false); }
            else { S.Life=0; Fx.Sparks(FVector2f(S.Pos),0,10,.8f,SpireRgb(0xd8f6ff)); Sfx(ESpireSound::Block,S.Pos.X,.7f,1.4f); }
            break;
        }
        if(S.Friendly) for(FSpireFruit& F:Fruits) if(!F.State&&(F.Pos-FVector2f(S.Pos)).Size()<44) CutFruit(F);
        for(const FSpireFruit& F:Fruits) if(F.State==1&&S.Kind!=ESpireShot::Wave&&(F.Pos-FVector2f(S.Pos)).Size()<FruitPull) { const FVector2D D=FVector2D(F.Pos)-S.Pos; S.Vel+=D.GetSafeNormal()*.3; break; }
        if(S.Life<=0) continue;
        if(InRock(S.Pos.X,S.Pos.Y)) { S.Life=0; Fx.Sparks(FVector2f(S.Pos),0,8,.7f,SpireRgb(0xffe0b0)); continue; }
        if(S.Kind==ESpireShot::Orb&&Ticks%2==0) Fx.Flash(FVector2f(S.Pos),S.Friendly?34.f:40.f,12,S.Friendly?SpireRgb(0x3fe0b0,.6f):SpireRgb(0x9a3cff,.6f));
        if(S.Kind==ESpireShot::Beast)
        {
            // Beasts gallop along the ground and splash ink behind them.
            S.Pos.Y=FMath::Min(S.Pos.Y+3.0,double(FloorUnder(S.Pos.X,S.Pos.Y)-20));
            if(Ticks%3==0) Fx.Smoke(FVector2f(S.Pos)+FVector2f(0,8),-FMath::Sign(float(S.Vel.X)),1,SpireRgb(0x3a2a6a,.7f));
        }
        if(S.Friendly&&S.Kind!=ESpireShot::Orb&&S.Kind!=ESpireShot::Lamp)
        {
            // Passes through, hitting everyone in it every so often.
            if(++S.Turn%12==1||S.Turn==1)
                for(auto& E:Enemies)
                    if(E.HP>0&&FMath::Abs(E.X-S.Pos.X)<62&&(E.Kind==3?Gap(E,S.Pos.Y)<30:FMath::Abs(E.Y-25-S.Pos.Y)<52)) Hit(E,S.Damage,true,.9f);
        }
        else if(S.Friendly)
        {
            for(auto& E:Enemies)
                if(E.HP>0&&!E.Charm&&FMath::Abs(E.X-S.Pos.X)<(E.Kind==3?38:23)&&(E.Kind==3?Gap(E,S.Pos.Y)<20:FMath::Abs(E.Y-25-S.Pos.Y)<32))
                {Hit(E,S.Damage); S.Life=0; break;}
        }
        else if(FMath::Abs(X-S.Pos.X)<17&&FMath::Abs(Y-24-S.Pos.Y)<25)
        {
            if(Guard)
            {
                S.Friendly=true; S.Vel*=-1.6; S.Damage*=2;
                Sfx(ESpireSound::Parry,X);
                Fx.Ring(FVector2f(S.Pos),12,110,11,SpireRgb(0x9dffe8)); Fx.Sparks(FVector2f(S.Pos),Face,14,.9f,SpireRgb(0x9dffe8));
                Freeze=5; Label(X,Y-74,TEXT("PARRY"),0x7dffe0,2.6f);
                BoonParry(nullptr);
            }
            else {Hurt(S.Damage,nullptr); S.Life=0;}
        }
    }
    StepPowers();
    StepBoons();
    StepContracts();
    StepRealm();
    StepLevel();
    StepRooms();
    StepLoot();
    StepProps();
    StepScarf();
    Shots.RemoveAll([](const FSpireShot& S){return S.Life<=0;});
    Enemies.RemoveAll([](const FSpireEnemy& E){return E.HP<=0;});
    Enemies.Append(Arrivals); Arrivals.Reset();
    if(Arrive) --Arrive;
    ++Entered;
    // The gate ahead starts to open as soon as someone who may pass comes near.
    if(!Locked()&&!RoomA&&TierAt(Y)==0&&FMath::Abs(Gate-X)<560) { if(!Opened) Sfx(ESpireSound::Win,Gate,.5f,.7f); Opened=FMath::Min(Opened+(Gate-X<200?2:1),64); }
    const float MaxHP=MaxHealth();
    if(HP>0&&HP<MaxHP*.3f&&Ticks%54==0) Sfx(ESpireSound::Heartbeat,Cam+480);
    Drain=FMath::Max(HP/MaxHP,Drain-.006f);
    // Camera eases ahead of where the player is facing.
    const float Goal=CamGoal(X-430+Face*52);
    Cam=FMath::Lerp(Cam,Goal,Dash?.16f:.085f);
    // Each storey frames itself; inside a shaft the view follows the climb.
    const int32 Tier=TierAt(Y);
    float GoalY=Tier*Storey;
    const bool bClimb=Tier>-1&&ShaftAt(X,Tier-1,30)&&Y<FloorOf(Tier)-90;
    if(bClimb) GoalY=FMath::Clamp(Y-330,(Tier-1)*Storey,Tier*Storey);
    if(bRiding) for(const FSpireLift& L:Lifts) if(L.Ride) GoalY=TierAt(L.Goal?L.Low:L.Top)*Storey;
    CamY=FMath::Lerp(CamY,GoalY,bRiding?.34f:V>8?.2f:.1f);
    StepPerks();
    if(HP<=0&&Has(SpireItem::Minute))
    {
        Curios&=~(1u<<(SpireItem::Minute-SpireItem::Curio0));
        HP=MaxHealth()*2/5; Safe=130; Freeze=16; Slow=24; Lull=120;
        Label(X,Y-100,TEXT("TAKEN BACK"),0x9ad8ff,3); Fx.Ring({X,Y-28},500,20,30,SpireRgb(0x9ad8ff)); Fx.Flash({X,Y-28},360,16,SpireRgb(0x9ad8ff)); Sfx(ESpireSound::Renew,X,1.2f,.7f);
    }
    if(HP<=0&&!Settle()&&!Encore())
    {
        Phase=ESpirePhase::Fallen;
        Fx.Kill({X,Y-28},-Face,false);
        Sfx(ESpireSound::Lose,Cam+480);
        Profile->Bank+=Loot-Kept; Kept=Loot; Profile->Deepest=FMath::Max(Profile->Deepest,Depth); Save(); Ending=0; Line=0; Shown=0;
    }
    else if(!RoomA&&X>Gate-52&&TierAt(Y)==0&&bGround&&!Locked()&&!Slow&&Opened>40&&Phase==ESpirePhase::Run) { Leaving=LeaveLength; Swing=Roll=Dash=Guard=Casting=Throwing=0; }
}
