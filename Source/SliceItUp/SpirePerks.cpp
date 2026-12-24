#include "SpirePerks.h"
#include "Spire.h"
#include "SpirePaint.h"

// The sixteen perks: their words, what they change, and the page where two of them are picked before a run.
// Every hook in the rest of the game is one call into this file.

namespace
{
    constexpr uint32 Ink=0x070d18, Pale=0xf2ead2, Gold=0xf4b73c, Mint=0x7dffe0, Dull=0x9fb4b4, Warm=0xff8a7a;
    constexpr int32 Columns=4, StartLine=SpirePerk::Count;
    int32 BitsIn(int32 Mask) { int32 N=0; for(;Mask;Mask&=Mask-1) ++N; return N; }
}

const FSpirePerkInfo& SpirePerkInfo(int32 Id)
{
    static const FSpirePerkInfo Info[SpirePerk::Count]={
        {TEXT("NIGHT OWL"),TEXT("+12% DAMAGE"),TEXT("-10% MAX HEALTH")},
        {TEXT("EARLY BIRD"),TEXT("+40% DAMAGE ON THE FIRST HIT ON EACH ENEMY"),TEXT("-4% DAMAGE ON EVERY HIT AFTER THAT")},
        {TEXT("PACKED LUNCH"),TEXT("CARRY A POTION THAT OPENS ITSELF WHEN YOUR HEALTH IS LOW"),TEXT("POTIONS HEAL 10% LESS")},
        {TEXT("WINDOW SHOPPER"),TEXT("THE MERCHANT ASKS 15% LESS"),TEXT("ENEMIES DROP 8% LESS GOLD")},
        {TEXT("LIGHT SLEEPER"),TEXT("SURVIVE ONE DEADLY HIT ON EVERY FLOOR"),TEXT("-15% MAX HEALTH")},
        {TEXT("HEAVY BOOTS"),TEXT("DIVING SLAMS HIT 35% WIDER"),TEXT("ROLLS AND DASHES GO 8% LESS FAR")},
        {TEXT("LOOSE LACES"),TEXT("ONE EXTRA ROLL WHEN YOU ARE OUT OF ENERGY"),TEXT("TAKE 8% MORE DAMAGE")},
        {TEXT("SPARE KEY"),TEXT("ONE LOCKED DOOR ON EVERY FLOOR OPENS FOR FREE"),TEXT("15% LESS GOLD FROM CHESTS")},
        {TEXT("BIG POCKETS"),TEXT("CARRY FIVE BOMBS INSTEAD OF THREE"),TEXT("BOMBS DEAL 8% LESS DAMAGE")},
        {TEXT("METRONOME"),TEXT("EVERY FIFTH SWING IN A ROW IS A CRITICAL HIT"),TEXT("COMBOS END 15% SOONER")},
        {TEXT("STURDY UMBRELLA"),TEXT("LAVA, ACID AND OTHER POOLS HURT HALF AS MUCH"),TEXT("FLOOR VENTS HURT 20% MORE")},
        {TEXT("COLD COFFEE"),TEXT("YOUR ULTIMATE RETURNS 18% FASTER"),TEXT("YOUR SKILL TAKES 10% LONGER TO RETURN")},
        {TEXT("LUCKY SOCK"),TEXT("SWAP THE CARDS ONCE FOR FREE AT EVERY CHOICE"),TEXT("START THE RUN AT 90% HEALTH")},
        {TEXT("OLD MAP"),TEXT("CHESTS AND TREASURE DOORS SHOW ON YOUR MAP"),TEXT("ONE MORE ELITE ENEMY ON EVERY FLOOR")},
        {TEXT("BORROWED COAT"),TEXT("START WITH A RANDOM COMMON BLESSING"),TEXT("THE FIRST MERCHANT ASKS 20% MORE")},
        {TEXT("UNFINISHED BOOK"),TEXT("+4% DAMAGE FOR EVERY BOSS YOU BEAT"),TEXT("-6% DAMAGE FROM THE START")}};
    return Info[FMath::Clamp(Id,0,int32(SpirePerk::Count)-1)];
}

// ---- What they do

int32 ASpireController::PerkHealth(int32 Whole) const
{
    return Whole*((Perk(SpirePerk::NightOwl)?90:100)-(Perk(SpirePerk::LightSleeper)?15:0))/100;
}
float ASpireController::PerkMight(FSpireEnemy& E)
{
    float More=1;
    if(Perk(SpirePerk::NightOwl)) More+=.12f;
    if(Perk(SpirePerk::EarlyBird)) { More+=E.bWoken?-.04f:.4f; E.bWoken=true; }
    if(Perk(SpirePerk::UnfinishedBook)) More+=.04f*Chapters-.06f;
    return More;
}
int32 ASpireController::PerkPrice(int32 Price)
{
    float Part=1;
    if(Perk(SpirePerk::WindowShopper)) Part-=.15f;
    if(Perk(SpirePerk::BorrowedCoat))
    {
        // The first merchant of the run, also when that floor is tried again.
        if(!CoatFloor) CoatFloor=Depth;
        if(CoatFloor==Depth) Part+=.2f;
    }
    return Part==1?Price:FMath::Max(5,5*FMath::RoundToInt(Price*Part/5));
}
bool ASpireController::PerkKey()
{
    if(!Perk(SpirePerk::SpareKey)||bKeyUsed) return false;
    bKeyUsed=true; Label(X,Y-86,TEXT("SPARE KEY"),Gold,2);
    return true;
}
void ASpireController::StartPerks()
{
    // Called on a clean slate, before the first floor is laid out.
    Chapters=CoatFloor=0; bLunch=Perk(SpirePerk::PackedLunch); bSpareRoll=true; Beats=0; bBeat=bBombing=false;
}
void ASpireController::PerkFirst()
{
    // Called once the first floor stands.
    if(Perk(SpirePerk::LuckySock)) { HP=MaxHealth()*9/10; Drain=float(HP)/MaxHealth(); }
    if(!Perk(SpirePerk::BorrowedCoat)) return;
    TArray<int32> Able;
    for(int32 I=0;I<SpireBoon::Count;I++) if(Usable(I)&&SpireBoonInfo(I).Rarity==SpireBoon::Common) Able.Add(I);
    if(Able.Num()) Take(Able[FMath::RandHelper(Able.Num())]);
}
void ASpireController::PerkFloor()
{
    // Called on every new floor: what comes back, and who else turned up.
    bKeyUsed=bSlept=false;
    if(!Perk(SpirePerk::OldMap)) return;
    TArray<int32> Able;
    for(int32 I=0;I<Enemies.Num();I++) { const FSpireEnemy& E=Enemies[I]; if(E.Kind!=3&&!E.Special&&!E.Elite&&!E.bPerch&&E.X>900&&E.X<Gate-600&&TierAt(E.Y)==0) Able.Add(I); }
    if(!Able.Num()) return;
    FSpireEnemy E=Enemies[Able[FMath::RandHelper(Able.Num())]];
    const int32 Marks[]={SpireElite::Swift,SpireElite::Warded,SpireElite::Vampiric,SpireElite::Volatile,SpireElite::Stormy};
    E.Elite=Marks[FMath::RandHelper(5)]; E.HP=E.Max=E.Max*2; E.Ward=E.Elite&SpireElite::Warded?4:0;
    E.X=E.OldX=FMath::Clamp(E.X+40,E.Left,E.Right);
    Enemies.Add(E);
}
void ASpireController::StepPerks()
{
    if(Energy>=100) bSpareRoll=true;
    if(HP<=0&&Perk(SpirePerk::LightSleeper)&&!bSlept)
    {
        bSlept=true; HP=FMath::Max(1,MaxHealth()/10); Safe=120; Freeze=14; Slow=20;
        Label(X,Y-100,TEXT("WIDE AWAKE"),0x9ad8ff,3); Fx.Ring({X,Y-28},420,20,26,SpireRgb(0x9ad8ff)); Fx.Flash({X,Y-28},300,14,SpireRgb(0x9ad8ff)); Sfx(ESpireSound::Renew,X,1.2f,.8f);
    }
    if(HP>0&&bLunch&&HP<MaxHealth()*3/10)
    {
        bLunch=false; Label(X,Y-100,TEXT("LUNCH TIME"),0x8affa0,2.4f);
        Fx.Ring({X,Y-28},20,240,18,SpireRgb(0x8affa0)); Sfx(ESpireSound::Renew,X,1,1.2f);
        Heal(PerkPotion(MaxHealth()*35/100));
    }
}

// ---- Picking two

FVector2f ASpireController::PerkAt(int32 I) { return FVector2f(101.f+I%Columns*138,126.f+I/Columns*92); }
FKey ASpireController::PerkKeyOf(int32 I)
{
    // Only fingers and the mouse use these; the keyboard and the pad walk the grid.
    const FKey Cells[SpirePerk::Count]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,
        EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven};
    return Cells[I];
}
int32 ASpireController::PerksPicked() const { return BitsIn(PerkDraft[0]>=0?PerkDraft[1]>=0?3:1:PerkDraft[1]>=0?2:0); }
void ASpireController::AskPerks()
{
    // The last two come back already picked, so that starting again is one press.
    bPerks=true; PerkDraft[0]=PerkDraft[1]=-1;
    int32 N=0;
    for(int32 I=0;I<SpirePerk::Count&&N<SpirePerk::Most;I++) if(Profile->Perks>>I&1) PerkDraft[N++]=I;
    PerkLine=N==SpirePerk::Most?StartLine:0; PerkSeen=N?PerkDraft[N-1]:0; HoverWas=Hover;
}
void ASpireController::PickPerk(int32 Id)
{
    PerkSeen=Id;
    if(PerkDraft[0]==Id) { PerkDraft[0]=PerkDraft[1]; PerkDraft[1]=-1; Sfx(ESpireSound::Select,Cam+480,1,.8f); return; }
    if(PerkDraft[1]==Id) { PerkDraft[1]=-1; Sfx(ESpireSound::Select,Cam+480,1,.8f); return; }
    // With both hands full, the one picked first makes room.
    if(PerkDraft[0]<0) PerkDraft[0]=Id;
    else { if(PerkDraft[1]>=0) PerkDraft[0]=PerkDraft[1]; PerkDraft[1]=Id; }
    Sfx(ESpireSound::Pickup,Cam+480,.8f,1.2f);
}
void ASpireController::UpdatePerks()
{
    auto Press=[this](FKey A,FKey B){ return int32(KeyPressed(A)||KeyPressed(B)); };
    if(KeyPressed(EKeys::P)) { bPerks=false; HoverWas=Hover; Sfx(ESpireSound::Select,Cam+480,1,.9f); return; }
    const int32 Across=Press(EKeys::D,EKeys::Right)-Press(EKeys::A,EKeys::Left), Down=Press(EKeys::S,EKeys::Down)-Press(EKeys::W,EKeys::Up);
    const int32 Before=PerkLine;
    if(PerkLine==StartLine) { if(Across<0||Down<0) PerkLine=StartLine-1; }
    else if(Across>0&&PerkLine%Columns==Columns-1) PerkLine=StartLine;
    else if(Across) PerkLine=FMath::Max(PerkLine-PerkLine%Columns,PerkLine+Across);
    else if(Down) PerkLine=PerkLine+Down*Columns>=StartLine?StartLine:FMath::Max(PerkLine%Columns,PerkLine+Down*Columns);
    for(int32 I=0;I<SpirePerk::Count;I++)
    {
        if(Hover==PerkKeyOf(I)&&Hover!=HoverWas) PerkLine=I;
        if(KeyPressed(PerkKeyOf(I))) { PerkLine=I; PickPerk(I); }
    }
    if(Hover==EKeys::G&&Hover!=HoverWas) PerkLine=StartLine;
    HoverWas=Hover;
    if(PerkLine!=Before) { if(PerkLine<StartLine) PerkSeen=PerkLine; Sfx(ESpireSound::Select,Cam+480,.5f,1.3f); }
    const bool bSet=PerksPicked()==SpirePerk::Most;
    bool bGo=KeyPressed(EKeys::G);
    if(KeyPressed(EKeys::Enter)||KeyPressed(EKeys::SpaceBar))
    {
        if(PerkLine==StartLine) bGo=true;
        else
        {
            const int32 Had=PerksPicked();
            PickPerk(PerkLine);
            // On to the next one, and to the start once there are two.
            if(PerksPicked()==SpirePerk::Most) PerkLine=StartLine;
            else if(PerksPicked()>Had) { PerkLine=(PerkLine+1)%SpirePerk::Count; PerkSeen=PerkLine; }
        }
    }
    if(!bGo) return;
    if(!bSet) { PerkLine=PerkSeen; Sfx(ESpireSound::Block,Cam+480,.7f,.8f); return; }
    PerkMask=1<<PerkDraft[0]|1<<PerkDraft[1]; Profile->Perks=PerkMask; bPerks=false;
    StartRun(); Sfx(ESpireSound::Select,Cam+480,1.2f,.7f);
}

void ASpireHUD::DrawPerk(FSpirePainter& P,int32 Id,FVector2f At,float Size,float Alpha)
{
    if(!Art.bLoaded[FSpireArt::PerkSheet]) { P.Text(FString(SpirePerkInfo(Id).Name).Mid(0,1),At.X,At.Y-Size*.25f,SpireRgb(Gold,Alpha),Size/16,.5f); return; }
    FSpireFrame F; F.Sheet=FSpireArt::PerkSheet; F.U=Id%8*48; F.V=Id/8*48; F.W=F.H=48; F.Offset=FVector2f(-24,-24);
    P.Sprite(F,At,FLinearColor(1,1,1,Alpha),false,Size/48);
}
void ASpireHUD::DrawPerks(FSpirePainter& P,const ASpireController& A,float Time)
{
    P.Rect(-130,0,1220,540,SpireRgb(0x05080f,A.Phase==ESpirePhase::Hub?.72f:.94f));
    DrawBack(P,A,TEXT("PICK TWO PERKS"),A.Hover==EKeys::P);
    P.Text(TEXT("A GOOD SIDE AND A COST, FOR THIS RUN"),930,38,SpireRgb(Dull),1.3f,1);
    auto Mine=[&](int32 I){ return A.PerkDraft[0]==I||A.PerkDraft[1]==I; };
    for(int32 I=0;I<SpirePerk::Count;I++)
    {
        const FVector2f At=A.PerkAt(I);
        const bool bMine=Mine(I), bLit=A.PerkLine==I&&(!A.bTouch||A.bPad);
        if(bMine) P.Soft(Art.Glow,At,FVector2f(200,150),SpireRgb(Gold,.3f+.05f*FMath::Sin(Time*4)));
        P.Rect(At.X-66,At.Y-43,132,86,SpireRgb(bLit?0xffffff:bMine?Gold:0x33424f));
        P.Fade(At.X-64,At.Y-41,128,82,SpireRgb(bMine?0x3a3020:0x1a2838),SpireRgb(bMine?0x171208:0x080e18));
        DrawPerk(P,I,At+FVector2f(0,-10),52);
        P.Text(SpirePerkInfo(I).Name,At.X,At.Y+24,SpireRgb(bMine?0xffffff:Pale),1.3f,.5f);
        if(bMine) DrawSign(P,FSpireArt::UiMenu,FSpireArt::Check,At+FVector2f(50,-28),24);
    }
    constexpr float Left=596, Wide=334;
    auto Words=[&](int32 Id,float Y,float Icon,float Name,float Small,float Gap)
    {
        const FSpirePerkInfo& Info=SpirePerkInfo(Id);
        const float X=Left+Icon+22;
        DrawPerk(P,Id,FVector2f(Left+12+Icon*.5f,Y+12+Icon*.5f),Icon);
        P.Text(Info.Name,X,Y+10,SpireRgb(0xffffff),Name);
        const float Next=DrawWrapped(P,Info.Good,X,Y+14+Name*9,Left+Wide-X-8,Small,Mint,Gap);
        DrawWrapped(P,Info.Cost,X,Next+3,Left+Wide-X-8,Small,Warm,Gap);
    };
    // What is being looked at, then the two that are coming along.
    P.Rect(Left,83,Wide,116,SpireRgb(0x5a6a78)); P.Fade(Left+2,85,Wide-4,112,SpireRgb(0x1a2838),SpireRgb(0x080e18));
    Words(A.PerkSeen,86,66,2,1.4f,14);
    for(int32 K=0;K<SpirePerk::Most;K++)
    {
        const float Y=211.f+K*107;
        const int32 Id=A.PerkDraft[K];
        P.Rect(Left,Y,Wide,97,SpireRgb(Id>=0?Gold:0x33424f)); P.Fade(Left+2,Y+2,Wide-4,93,SpireRgb(Id>=0?0x2c2618:0x101a26),SpireRgb(0x080e18));
        if(Id>=0) Words(Id,Y,50,1.6f,1.35f,12);
        else P.Text(K?TEXT("SECOND PERK"):TEXT("FIRST PERK"),Left+Wide*.5f,Y+40,SpireRgb(0x5a6a78),1.8f,.5f);
    }
    const int32 Short=SpirePerk::Most-A.PerksPicked();
    const FVector2f At=A.PerkGo;
    if(!Short) P.Soft(Art.Glow,At,FVector2f(420,100),SpireRgb(Mint,.24f+.06f*FMath::Sin(Time*4)));
    DrawButton(P,At,A.PerkGoHalf,Short?FString::Printf(TEXT("PICK %d MORE"),Short):FString(A.bPad?TEXT("CROSS   START"):A.bTouch?TEXT("START"):TEXT("ENTER   START")),Mint,!Short&&(A.PerkLine==StartLine||A.bTouch),!Short,2.4f);
}
void ASpireHUD::DrawPerksHeld(FSpirePainter& P,const ASpireController& A)
{
    // The two of this run, small, beside the bars; one that is used up for now goes dim.
    float X=float(FMath::Min(300,170+A.Profile->Health*12))+48;
    for(int32 I=0;I<SpirePerk::Count;I++)
    {
        if(!A.Perk(I)) continue;
        const bool bSpent=(I==SpirePerk::PackedLunch&&!A.bLunch)||(I==SpirePerk::LightSleeper&&A.bSlept)||(I==SpirePerk::SpareKey&&A.bKeyUsed)||(I==SpirePerk::LooseLaces&&!A.bSpareRoll);
        DrawPerk(P,I,FVector2f(X,34),28,bSpent?.35f:1.f);
        X+=30;
    }
}
