#include "Spire.h"
#include "SpirePaint.h"

// Where a floor comes from: a road of stretches with their own purpose, laid end to end, and side rooms off it.

namespace
{
    constexpr float Cell=48;
    float Snap(float At) { return Cell*FMath::CeilToInt(At/Cell); }
}

void ASpireController::BuildLevel()
{
    Platforms.Reset(); Shafts.Reset(); Blocks.Reset(); Chests.Reset(); Lifts.Reset(); Folk.Reset(); Seals.Reset(); Broken.Reset(); RunSeed=FMath::RandHelper(100000);
    Past.Reset(); Lates.Reset(); Crystals.Reset(); Splinters.Reset(); Fruits.Reset(); Lines.Reset(); Posts.Reset();
    Fights.Reset(); Finds.Reset(); NewFinds.Reset(); Fuses.Reset(); Flares.Reset(); Doors.Reset(); Vents.Reset(); Pools.Reset(); Forks.Reset();
    PastAt=Train=EchoDamage=Leap=Skips=WallTime=0; Rush=0; bOnEcho=bFloating=bDrunk=false;
    Stall=Fountain=0; Greet=Sold=Fading=0;
    const int32 Here=Realm();
    bHills=Here==SpireRealm::Hills;
    // Upper and middle, middle and lower, or all three; never the same mix twice running.
    do Layers=1+FMath::RandHelper(3); while(Layers==LayersWas);
    LayersWas=Layers;
    // Without an upper storey the painted places stand under an open sky.
    bOpen=!(Layers&1)&&Painted();

    // A long way off, so that spans measured while building do not end early.
    Gate=1e6f;
    Blocks.Add({-900,-10,0});
    float At=430;
    auto Road=[&](float Long,int32 Shelves)
    {
        // Open road: roamers, ledges, and shelves that only the place's own rule can reach.
        const float From=At;
        for(int32 I=0;I<Shelves;I++) Dress(From+Long*(I+.5f)/Shelves,true);
        Scatter(From,From+Long,0);
        At+=Long;
    };
    // A height every hero can jump to, well apart from the one next to it.
    auto Uneven=[&](float Other)
    {
        const float Lo=bHills?58.f:80.f, Hi=bHills?104.f:142.f;
        float Up=FMath::FRandRange(Lo,Hi);
        if(Other>0&&FMath::Abs(Up-Other)<24) Up=Other+(Other<(Lo+Hi)*.5f?1.f:-1.f)*FMath::FRandRange(24.f,34.f);
        return Up;
    };
    auto Fight=[&](int32 Waves,int32 Kind)
    {
        FSpireFight F{At+40,At+1000,Waves,Kind};
        // No two ledges at one height, so there is no level to settle on.
        const float One=Uneven(0), Two=Uneven(One), WideA=FMath::FRandRange(140.f,205.f), WideB=FMath::FRandRange(140.f,205.f);
        const float LeftAt=F.A+FMath::FRandRange(110.f,175.f), RightAt=F.B-FMath::FRandRange(310.f,370.f);
        Platforms.Emplace(LeftAt,Floor0-One,WideA); Platforms.Emplace(RightAt,Floor0-Two,WideB);
        if(FMath::FRand()<.6f) Platforms.Emplace(F.A+FMath::FRandRange(385.f,430.f),Floor0-FMath::Max(One,Two)-FMath::FRandRange(66.f,92.f),FMath::FRandRange(120.f,165.f));
        if(Here==SpireRealm::Orchard) Fruits.Add({FVector2f((F.A+F.B)*.5f,Floor0-232)});
        if(Here==SpireRealm::Laundry) Lines.Emplace(F.A+385,Floor0-118,190);
        Props.Add({FVector2f(LeftAt+WideA*.45f,Floor0-One),FMath::RandHelper(3)}); Props.Add({FVector2f(RightAt+WideB*.5f,Floor0-Two),FMath::RandHelper(3)});
        Fights.Add(F);
        At=F.B+70;
    };
    auto Gauntlet=[&]
    {
        // Timed blowholes between walls to vault; foes that wander into them pay too.
        const float From=At+60;
        for(int32 I=0;I<4;I++) Vents.Add({From+130+I*210,I*55});
        for(int32 I=0;I<2;I++) { const float P=From+235+I*420; Posts.Add({P-26,P+26,Floor0-(I?150.f:128.f)}); Platforms.Emplace(P-30,Floor0-(I?150.f:128.f),60); }
        Platforms.Emplace(From+340,Floor0-196,150); Chests.Add({FVector2f(From+415,Floor0-196),50});
        Spawn(1,From+560,Floor0,0,0); Spawn(0,From+80,Floor0,0,0);
        At+=1000;
    };
    // In the late places a stretch is kept free for the place's own rule.
    Stretches.Reset();
    auto Own=[&]
    {
        if(Here<SpireRealm::Saltworks) return;
        Stretches.Add(At+40); Spawn(FMath::RandHelper(2),At+StretchLong*.5f,Floor0,0,0);
        At+=StretchLong+80;
    };
    float Rooms[3]={0,0,0};
    auto Door=[&](int32 Kind,float Where){ Doors.Add({FVector2f(Where,Floor0),0,Kind,Kind==2?3:0}); Rooms[Kind]=Where; };

    // Combat, a choice, a way round, relief, danger, trade, then the hard fight before the guardian.
    Road(760+60*FMath::Min(Depth,4),1);
    Fight(Depth>3?3:2,0);
    Own();
    At=BuildFork(At,Layers);
    Fountain=At+190; if(Depth>1||FMath::FRand()<.5f) Door(0,At+470); Door(2,At+720); At+=880;
    if(FMath::FRand()<.5f) { Gauntlet(); Road(620,1); } else { Road(700,1); Gauntlet(); }
    Own();
    Stall=At+330; Door(1,At+760); At+=960;
    At=BuildFork(At,Layers==3?1+FMath::RandHelper(2):Layers);
    Own();
    Fight(Depth>2?3:2,Depth>1?1:0);
    Road(420,0);

    // The guardian's ground.
    const float Arena=Snap(At);
    Gate=Arena+1280;
    float ArenaUp[2]; ArenaUp[0]=Uneven(0); ArenaUp[1]=Uneven(ArenaUp[0]);
    if(bHills)
    {
        for(int32 I=0;I<2;I++) Platforms.Emplace(Arena+330+I*430,Floor0-ArenaUp[I],180);
        // Five of them, spread out so that no one stand frees them all.
        for(int32 I=0;I<5;I++) Folk.Add({Arena+130+I*230+FMath::FRandRange(-26.f,26.f),(I+Depth)%3,0,I*17});
    }
    else for(int32 I=0;I<2;I++) Platforms.Emplace(Arena+270+I*470,Floor0-ArenaUp[I],180);
    if(Here==SpireRealm::Orchard) for(int32 I=0;I<3;I++) Fruits.Add({FVector2f(Arena+200+I*330,Floor0-230)});
    if(Here==SpireRealm::Laundry) Lines.Emplace(Arena+495,Floor0-120,190);
    Props.Add({FVector2f(240,Floor0),1}); Props.Add({FVector2f(Arena+360,Floor0-ArenaUp[0]),0}); Props.Add({FVector2f(Arena+820,Floor0-ArenaUp[1]),2});
    Blocks.Add({Gate+134,Gate+1400,0});

    // Side rooms lie far beyond the gate; only their doors know the way.
    for(int32 K=0;K<3;K++)
    {
        if(Rooms[K]<=0) continue;
        const float A=Snap(Gate+3000+K*3600), Long=K==0?1010.f:620.f;
        Blocks.Add({A-1000,A,0}); Blocks.Add({A+Long,A+Long+1000,0});
        Platforms.Emplace(A-40,Floor0,Long+80);
        for(FSpireDoor& D:Doors) if(D.Kind==K) D.To=A+90;
        Doors.Add({FVector2f(A+70,Floor0),Rooms[K],3});
        if(K==0) { const float One=Uneven(0); Platforms.Emplace(A+FMath::FRandRange(220.f,270.f),Floor0-One,180); Platforms.Emplace(A+FMath::FRandRange(570.f,620.f),Floor0-Uneven(One),180); Fights.Add({A+16,A+Long-16,Depth>3?4:3,2}); }
        else { Platforms.Emplace(A+380,Floor0-110,170); for(int32 I=0;I<(K==1?3:2);I++) { FSpireChest C{FVector2f(A+300+I*110,Floor0),K==1?70:50}; C.bRich=I==0; Chests.Add(C); } }
    }

    BuildMires();
    BuildFixtures();
    // Nobody waits right behind the door.
    for(FSpireEnemy& E:Enemies)
    {
        if(E.X>=780) continue;
        E.Cool=FMath::Max(E.Cool,150);
        if(FMath::Abs(E.Y-Floor0)<4) { E.X=E.OldX=E.X+(780-E.X)*.8f; E.Left=FMath::Max(E.Left,420.f); E.Right=FMath::Max(E.Right,E.X); }
    }

    // Floors, cut open where a shaft passes through; storeys that are not there are solid.
    for(int32 T=-1;T<=1;T++)
    {
        float From=T?-900.f:-40.f;
        for(const FSpireShaft& S:Shafts) if(S.Tier==T) { Platforms.Emplace(From,FloorOf(T),S.A-From); From=S.B; }
        Platforms.Emplace(From,FloorOf(T),Gate+(T?1400:200)-From);
        if(!T) continue;
        float Solid=-900;
        for(const FSpireFork& F:Forks)
        {
            const float A=T<0?F.HighA:F.LowA, B=T<0?F.HighB:F.LowB;
            if(!A) continue;
            Blocks.Add({Solid,A,T}); Solid=B;
        }
        Blocks.Add({Solid,Gate+1400,T});
    }
    // Roamers were placed before the walls were; now everyone learns how far they can go.
    for(FSpireEnemy& E:Enemies) if(E.Right-E.Left>300) Span(TierAt(E.Y),E.X,E.Left,E.Right);
    for(FSpireEnemy& E:Enemies) for(const FSpireFight& F:Fights)
        if(TierAt(E.Y)==0) { if(E.X<F.A) E.Right=FMath::Min(E.Right,F.A-30); else if(E.X>F.B&&F.B<Gate) E.Left=FMath::Max(E.Left,F.B+30); }
    Spawn(3,Gate-420,Floor0,0,0);
    Enemies.Last().Left=Arena;
    // Now and then somebody with other people's gold comes through.
    bool bDry=true; for(const FSpireMire& M:Swamps) bDry&=!Fights.Num()||M.A>Fights[0].A;
    if(Depth>2&&bDry&&FMath::FRand()<.4f&&Fights.Num()) Raise(SpireSpecial::Collector,620,Floor0,30,Fights[0].A-40);
    ClearMires();
    RoomA=0; RoomB=Gate;
    // Somebody always leaves something to drink along the way.
    for(int32 I=0;I<2;I++)
    {
        const TArray<FVector>& L=Platforms;
        for(int32 Try=0;Try<30;Try++)
        {
            const FVector& Q=L[FMath::RandHelper(L.Num())];
            if(Q.Z>300||Q.X<700+I*Gate*.45f||Q.X>Gate*(.5f+I*.4f)||Q.Y<Floor0-240||Q.Y>Floor0) continue;
            FSpireFind F{FVector2f(Q.X+Q.Z*.3f,Q.Y),FVector2f(0,0),SpireItem::Potion}; F.bRest=true; Finds.Add(F);
            break;
        }
    }
    if(Has(SpireItem::Map)) for(FSpireDoor& D:Doors) D.Cracks=0;
    Stock();
    for(auto& Row:Seen) Row.Init(0,FMath::CeilToInt((Gate+200)/SeenStep));
}
float ASpireController::BuildFork(float From,int32 Which)
{
    // One rockfall across the road. The way on is over it, under it, or whichever the player likes.
    const float At=Snap(From+60);
    auto Grid=[](int32 Base,int32 Spread){ return Cell*(Base+FMath::RandRange(0,Spread)); };
    const bool bUp=(Which&1)!=0, bDown=(Which&2)!=0, bBoth=bUp&&bDown;
    const float Down=At+Grid(3,2), Up=At+(bBoth?Grid(14,2):Grid(4,2)), Fall=At+(bBoth?Grid(25,1):Grid(16,2)), Rise=At+(bBoth?Grid(35,2):Grid(25,2)), Drop=At+(bBoth?Grid(46,2):Grid(26,2));
    const float End=(bBoth?Drop:bUp?Drop:Rise)+Cell*9;
    FSpireFork F{0,0,0,0,Fall,0};
    const int32 First=Shafts.Num();
    if(bDown) { F.In[0]=First; F.Out[0]=First+(bBoth?2:1); Shafts.Add({Down,Down+240,0}); F.LowA=Down-Cell*5; F.LowB=Rise+Cell*10; }
    if(bUp) { F.In[1]=First+(bBoth?1:0); F.Out[1]=First+(bBoth?3:1); Shafts.Add({Up,Up+240,-1}); F.HighA=Up-Cell*5; F.HighB=Drop+Cell*10; }
    if(bDown) Shafts.Add({Rise,Rise+240,0});
    if(bUp) Shafts.Add({Drop,Drop+240,-1});
    Blocks.Add({Fall,Fall+144,0});
    if(bBoth&&FMath::FRand()<.5f)
    {
        // One of the two ways has fallen in as well.
        F.Shut=1+FMath::RandHelper(2);
        Blocks.Add(F.Shut==1?FSpireBlock{Fall+96,Fall+240,-1}:FSpireBlock{Fall-48,Fall+96,1});
    }
    // Chains hang in every shaft; some hold a lift, the others have footholds.
    for(int32 I=First;I<Shafts.Num();I++)
    {
        const FSpireShaft S=Shafts[I];
        if(FMath::RandHelper(5)<3)
        {
            for(int32 K=0;K<4;K++) Platforms.Emplace(K%2?S.A+6:S.B-116,FloorOf(S.Tier)+96+K*106,110);
            continue;
        }
        FSpireLift L;
        L.Shaft=I; L.A=S.A+38; L.B=S.B-38; L.Top=FloorOf(S.Tier); L.Low=FloorOf(S.Tier+1);
        // It waits on the road, whichever way it goes from there.
        L.Goal=S.Tier==0?0:1; L.Y=L.OldY=L.Goal?L.Low:L.Top;
        Lifts.Add(L);
        // A step to walk off on; without it the way out of the cage was a drop back down.
        Platforms.Emplace(L.B-6,L.Top,S.B-L.B+8);
    }
    auto Chest=[this](float X0,int32 Tier,int32 Gold){ Chests.Add({FVector2f(X0,FloorOf(Tier)),Gold}); };
    if(bDown) { Scatter(F.LowA+110,F.LowB-110,1); Chest(F.LowA+60,1,60); Chest(F.LowB-60,1,60); }
    if(bUp) { Scatter(F.HighA+110,F.HighB-110,-1); Chest(F.HighA+60,-1,60); Chest(F.HighB-60,-1,70); }
    Chest(Fall-60,0,40);
    if(F.Shut==1) Chest(Fall+300,-1,60);
    if(F.Shut==2) Chest(Fall-108,1,60);
    Scatter(At+60,End-60,0);
    Forks.Add(F);
    return End;
}
void ASpireController::Dress(float At,bool bShelf)
{
    // The place's own furniture, so that its rule has something to work on.
    const int32 Here=Realm();
    if(bShelf&&Here>=SpireRealm::Station)
    {
        Platforms.Emplace(At-90,Floor0-292,180);
        FSpireChest C{FVector2f(At,Floor0-292),110}; C.bHigh=true; Chests.Add(C);
        if(Here==SpireRealm::Orchard) Fruits.Add({FVector2f(At-190,Floor0-222)});
        // The late places have no fruit or line to climb by, so two uneven steps lead up.
        if(Here>=SpireRealm::Saltworks) { Platforms.Emplace(At-330,Floor0-FMath::FRandRange(84.f,104.f),130); Platforms.Emplace(At-215,Floor0-FMath::FRandRange(186.f,206.f),110); }
        if(Here==SpireRealm::Laundry) Lines.Emplace(At-232,Floor0-112,170);
        return;
    }
    if(Here==SpireRealm::Orchard) Fruits.Add({FVector2f(At+150,Floor0-FMath::FRandRange(190.f,240.f))});
    if(Here==SpireRealm::Laundry) Lines.Emplace(At+100,Floor0-118,190);
}
void ASpireController::Scatter(float A,float B,int32 Tier)
{
    // Small groups that make sense together, with room to breathe between them.
    const float Base=FloorOf(Tier);
    const bool bNative=Realm()>=SpireRealm::Station;
    int32 N=FMath::RandHelper(3);
    for(float At=A+40;At<B;At+=FMath::FRandRange(330.f,430.f),++N)
    {
        const bool bBelow=Tier>-1&&ShaftAt(At,Tier-1,190);
        bool bTaken=ShaftAt(At,Tier,150)!=nullptr;
        for(const FSpireBlock& K:Blocks) bTaken|=K.Tier==Tier&&At>K.A-110&&At<K.B+110;
        bool bShelf=false;
        if(!Tier) for(const FSpireChest& C:Chests) bShelf|=C.bHigh&&At>C.Pos.X-430&&At<C.Pos.X+230;
        if(bTaken) continue;
        // Casters favour the roofs, heavies the caves.
        const int32 Kind=bNative?N%2:Tier==-1?(N%3==0?0:1):Tier==1?(N%3==0?1:N%3==1?2:0):N%3;
        const float Top=Base-(bHills?FMath::FRandRange(58.f,100.f):FMath::FRandRange(80.f,146.f));
        float Half=0;
        if(!bBelow&&!bShelf)
        {
            const float Width=bHills||bNative?180.f:FMath::FRandRange(180.f,260.f);
            Platforms.Emplace(At-Width/2,Top,Width);
            if(!bHills&&FMath::FRand()<.4f) Platforms.Emplace(At+(FMath::FRand()<.5f?-215.f:75.f),Top-FMath::FRandRange(66.f,94.f),FMath::FRandRange(110.f,160.f));
            Half=Width/2-14;
            if(FMath::FRand()<.55f) Props.Add({FVector2f(At+FMath::FRandRange(-60.f,60.f),Kind==1?Base:Top),FMath::RandHelper(3)});
            if(!Tier&&N%2) Dress(At,false);
        }
        const bool bPerch=Kind==1&&Half>0&&!bNative;
        Spawn(Kind,At,bPerch?Top:Base,Tier,bPerch?Half:0);
        if(Depth>1&&N%3==0) Spawn(bNative?1-Kind:Kind==1?0:1,At-70,Base,Tier,0);
        // Later on, some stretches have a specialist among them.
        if(Depth>2&&FMath::FRand()<.05f*Depth) { const int32 Able[]={SpireSpecial::Understudy,SpireSpecial::Doorman,SpireSpecial::Lamplighter,SpireSpecial::Bellringer,SpireSpecial::Kettle,SpireSpecial::Crease}; float L=0,R=0; Span(Tier,At,L,R); Raise(Able[FMath::RandHelper(FMath::Min(5,Depth<4?2:Depth))],At+60,Base,L,R); }
    }
}
void ASpireController::Raise(int32 Special,float At,float Ledge,float Left,float Right)
{
    const int32 Life[SpireSpecial::Count]={0,54,96,60,14,120,58,70,62};
    FSpireEnemy E{At,Ledge,0,Life[Special],0};
    E.Special=Special; Toughen(E);
    E.Left=Left; E.Right=Right; E.Home=Ledge; E.X=E.OldX=FMath::Clamp(At,Left,Right); E.Cool=70;
    if(Fighting()) Arrivals.Add(E); else Enemies.Add(E);
}
void ASpireController::Fill(FSpireFight& F)
{
    // Each wave is a small plan: someone to press, someone to harass, and later someone to worry about.
    using namespace SpireSpecial;
    const bool bNative=Realm()>=SpireRealm::Station, bLast=F.Wave==F.Waves-1;
    static const int32 Early[4][4]={{0,0,-1,-1},{0,1,-1,-1},{0,0,1,-1},{2,0,-1,-1}};
    static const int32 Later[5][4]={{2,1,0,-1},{1,0,1,-1},{0,0,0,1},{2,2,-1,-1},{2,0,1,-1}};
    const int32* Plan=Depth<3&&!(Depth==2&&bLast)?Early[FMath::RandHelper(4)]:Later[FMath::RandHelper(5)];
    const int32 Old=Enemies.Num();
    int32 K=0;
    for(int32 I=0;I<4&&Plan[I]>=0;I++,K++)
    {
        // They arrive on both sides, never on top of the player.
        float At=K%2?F.B-90.f-K*34:F.A+90.f+K*34;
        if(FMath::Abs(At-X)<150) At=X<(F.A+F.B)*.5f?FMath::Min(F.B-60,X+260):FMath::Max(F.A+60,X-260);
        Spawn(bNative?Plan[I]%2:Plan[I],At,Floor0,0,0);
    }
    for(int32 I=Old;I<Enemies.Num();I++)
    {
        FSpireEnemy E=Enemies[I];
        E.Left=F.A+24; E.Right=F.B-24; E.X=E.OldX=FMath::Clamp(E.X,E.Left,E.Right);
        E.bSeen=true; E.Cool=50+I*7; E.Stun=26; E.Flash=5;
        if(bLast&&F.Kind&&I==Old)
        {
            // The leader: the same foe, half again as large a problem.
            const int32 Marks[]={SpireElite::Swift,SpireElite::Warded,SpireElite::Splitting,SpireElite::Vampiric,SpireElite::Volatile,SpireElite::Stormy};
            E.Elite=Marks[FMath::RandHelper(6)];
            if(Depth>4) E.Elite|=Marks[FMath::RandHelper(6)];
            E.HP=E.Max=E.Max*2; E.Ward=E.Elite&SpireElite::Warded?4:0;
        }
        Arrivals.Add(E);
        Fx.Ring({E.X,E.Y-26},120,14,18,SpireRgb(E.Elite?0xffb030:0xff5a4a)); Fx.Smoke({E.X,E.Y-20},0,10,SpireRgb(0x2a1430,.9f));
    }
    Enemies.SetNum(Old);
    // Specialists join from the third place on, one at a time, more often the deeper the run.
    if(Depth>2&&(bLast||FMath::FRand()<.12f*Depth))
    {
        const int32 Able[]={Understudy,Doorman,Crease,Lamplighter,Bellringer,Kettle};
        Raise(Able[FMath::RandHelper(Depth<4?2:Depth<5?5:6)],X<(F.A+F.B)*.5f?F.B-140:F.A+140,Floor0,F.A+24,F.B-24);
        Fx.Ring({X<(F.A+F.B)*.5f?F.B-140:F.A+140,Floor0-26},160,14,22,SpireRgb(0xc07aff));
    }
    Sfx(ESpireSound::Alert,X,1,.8f);
}
void ASpireController::StepFight(FSpireFight& F)
{
    if(F.State==2) return;
    if(F.State==0)
    {
        if(TierAt(Y)!=0||!bGround||X<F.A+110||X>F.B-110) return;
        F.State=1; F.Time=0; Shots.Reset(); bScratched=false; bUmbrella=Has(SpireItem::Umbrella);
        for(FSpireEnemy& E:Enemies) if(E.Kind!=3&&E.X>F.A&&E.X<F.B&&TierAt(E.Y)==0) { (E.bPerch?E.FloorL:E.Left)=F.A+24; (E.bPerch?E.FloorR:E.Right)=F.B-24; }
        Shake=FMath::Max(Shake,9.f); ShakeAt=FVector2f(0,9);
        for(const float G:{F.A,F.B}) Fx.Dust({G,Floor0},0,16,1.6f);
        Sfx(ESpireSound::LiftStop,X,1.3f,.7f);
        Label(X,Y-110,F.Kind==2?TEXT("CHALLENGE"):F.Kind==1?TEXT("ELITE FIGHT"):TEXT("SEALED IN"),F.Kind?0xffb030:0xff8a7a,3);
        return;
    }
    ++F.Time;
    int32 Left=0;
    for(const FSpireEnemy& E:Enemies) Left+=E.HP>0&&!E.Charm&&E.X>=F.A&&E.X<=F.B&&TierAt(E.Y)==0;
    if(Left||Arrivals.Num()) { if(F.Time>36) F.Time=36; return; }
    if(F.Time<36) return;
    if(F.Time==36&&F.Wave>=F.Waves) { F.Time=36; }
    if(F.Wave<F.Waves) { if(F.Time<62&&F.Wave) return; Fill(F); ++F.Wave; F.Time=0; return; }
    // A moment for the last one to fall before the gates lift.
    if(F.Time<70) return;
    F.State=2; ++Won;
    if(TonicLeft) --TonicLeft;
    const bool bPaid=Has(SpireItem::Bill)&&!bScratched;
    const int32 Prize=((F.Kind==2?80:F.Kind?50:25)+8*Depth)*(bPaid?2:1);
    if(bPaid) Label(X,Y-134,TEXT("NOT A SCRATCH"),0x7dffe0,2);
    if(F.Kind) Spill({(F.A+F.B)*.5f,Floor0-60},3,true);
    Loot+=Prize; Label(X,Y-110,FString::Printf(TEXT("+%d GOLD"),Prize),0xf5b83a,2.4f);
    for(const float G:{F.A,F.B}) Fx.Dust({G,Floor0},0,12,1.4f);
    Sfx(ESpireSound::Winch,X,1.2f,1.2f);
    Reward(F.Kind>0);
}
void ASpireController::Reward(bool bElite) { Offer(bElite?SpireBoon::Rare:SpireBoon::Common); }

int32 ASpireController::Usable() const
{
    if(TierAt(Y)!=0||!bGround||Fighting()) return 0;
    if(Stall&&FMath::Abs(X-Stall)<80) return 1;
    if(Fountain&&!bDrunk&&FMath::Abs(X-Fountain)<56) return 2;
    for(int32 I=0;I<Doors.Num();I++) if(FMath::Abs(X-Doors[I].Pos.X)<44&&!Doors[I].Cracks&&!(Doors[I].bUsed&&Doors[I].Kind!=1)) return 3+I;
    return 0;
}
bool ASpireController::Use()
{
    const int32 What=Usable();
    if(!What)
    {
        const int32 Cage=LiftHere();
        if(Cage<0) return false;
        RideLift(Cage);
        return true;
    }
    if(What==1) { Phase=ESpirePhase::Trade; Shown=0; Line=0; Refused=0; Greet=80; Vx=0; Sfx(ESpireSound::Select,X); Sfx(ESpireSound::Pickup,X,1,.8f); return true; }
    if(What==2)
    {
        bDrunk=true; Heal(MaxHealth()*2/5*(Boons[SpireBoon::Hotfix]?7:5)/5); Energy=100;
        Fx.Ring({X,Y-28},20,240,22,SpireRgb(0xff9ac0)); Fx.Sparks({Fountain,Y-50},0,34,1.1f,SpireRgb(0xffd0e0)); Sfx(ESpireSound::Renew,X);
        return true;
    }
    FSpireDoor& D=Doors[What-3];
    if(D.Kind==1&&!D.bUsed)
    {
        const bool bSpare=PerkKey();
        if(!Keys&&!bSpare) { Label(X,Y-86,TEXT("LOCKED"),0xf5b83a,2.2f); Sfx(ESpireSound::Block,X,.7f); return true; }
        if(!bSpare) --Keys;
        Sfx(ESpireSound::Chest,X);
    }
    D.bUsed=D.Kind!=3;
    X=OldX=D.To; Fading=24; V=Vx=Push=Rush=0; Roll=Dash=Swing=0; Safe=FMath::Max(Safe,30); Jumps=2;
    RoomA=0; RoomB=Gate;
    if(D.Kind!=3)
    {
        RoomA=X-90; RoomB=RoomA+(D.Kind==0?1010:620);
        if(D.Kind==2) Label(X,Y-100,TEXT("A SECRET ROOM"),0xf5b83a,2.6f);
    }
    Cam=OldCam=CamGoal(X-430);
    Shots.Reset(); Haunts.Reset(); Scarf.Reset();
    Sfx(ESpireSound::Dive,X,.8f,.7f);
    return true;
}
void ASpireController::StepRooms()
{
    if(Fading) --Fading;
    if(Greet) --Greet;
    if(Sold) --Sold;
    StepScenery();
    // By index: a finished fight opens the cards, and what falls can add to the lists.
    for(int32 I=0;I<Fights.Num();I++) StepFight(Fights[I]);
    for(const FSpireVent& W:Vents)
    {
        const int32 T=VentAt(W);
        if(FMath::Abs(W.X-X)>900) continue;
        const uint32 Tone=SpireRealmInfo(Realm()).Tone;
        if(T==VentWarn) Sfx(ESpireSound::Cast,W.X,.35f,1.5f);
        if(T>VentWarn&&T<VentBlow&&T%6==0) Fx.Smoke({W.X,Floor0-4},0,1,SpireRgb(Tone,.4f));
        if(T==VentBlow) Sfx(ESpireSound::Dive,W.X,.6f,1.3f);
        if(T<VentBlow) continue;
        if(T%3==0) Fx.Sparks({W.X+FMath::FRandRange(-12.f,12.f),Floor0-FMath::FRandRange(0.f,130.f)},0,1,.8f,SpireRgb(Tone));
        if(!Root&&FMath::Abs(X-W.X)<24&&Y>Floor0-150&&TierAt(Y)==0) Hurt(PerkVent(9),nullptr);
        if(T%20==0) for(FSpireEnemy& E:Enemies) if(E.HP>0&&E.Kind!=3&&TierAt(E.Y)==0&&FMath::Abs(E.X-W.X)<28) { Zap(E,14*BoonScale(),Tone); E.Stun=FMath::Max(E.Stun,16); }
    }
    for(FSpirePool& L:Pools)
    {
        ++L.Time;
        if(L.Time%30!=10||FMath::Abs(X-L.Pos.X)>46||FMath::Abs(Y-L.Pos.Y)>16) continue;
        if(L.Element==1) { Vx*=.2f; Energy=FMath::Max(0.f,Energy-22); }
        Hurt(PerkPool(L.Element==1?4:7),nullptr);
    }
    Pools.RemoveAll([](const FSpirePool& L){ return L.Time>270; });
}

void ASpireController::Stock()
{
    // Three blessings, better than the usual luck of the draw, and four other things.
    Wares.Reset();
    const float Rise=1+.14f*(Depth-1);
    for(const int32 Id:Deal(3,SpireBoon::Common)) Wares.Add({SpireWare::Boon,Id,PerkPrice(5*FMath::RoundToInt(SpireRarityInfo(SpireBoonInfo(Id).Rarity).Price*Rise/5))});
    TArray<int32> Rest={SpireWare::BigPotion,SpireWare::Whetstone,SpireWare::Tonic,SpireWare::Dice,SpireWare::Key};
    while(Rest.Num()>3) Rest.RemoveAt(FMath::RandHelper(Rest.Num()));
    auto Good=[&](int32 Kind){ Wares.Add({Kind,0,PerkPrice(5*FMath::RoundToInt(SpireWareInfo(Kind).Price*Rise/5))}); };
    Good(SpireWare::Potion);
    for(const int32 Kind:Rest) Good(Kind);
}
void ASpireController::Buy(int32 Slot)
{
    if(!Wares.IsValidIndex(Slot)||Wares[Slot].bSold) return;
    FSpireWare& W=Wares[Slot];
    const bool bBoon=W.Kind==SpireWare::Boon;
    if(Loot<W.Price||(bBoon&&Boons[W.Id]>=SpireBoonInfo(W.Id).Levels)||((W.Kind==SpireWare::Potion||W.Kind==SpireWare::BigPotion)&&HP>=MaxHealth()))
    {
        Refused=24; Sfx(ESpireSound::Block,Cam+480,.8f,.8f); return;
    }
    Loot-=W.Price;
    // Gold already sent home from earlier floors is what gets spent last.
    if(Loot<Kept) { Profile->Bank-=Kept-Loot; Kept=Loot; Save(); }
    W.bSold=true; Sold=50;
    Sfx(ESpireSound::Buy,Cam+480,1.2f);
    switch(W.Kind)
    {
    case SpireWare::Boon: Take(W.Id); break;
    case SpireWare::Potion: Heal(PerkPotion(MaxHealth()*35/100*(Boons[SpireBoon::Hotfix]?7:5)/5)); break;
    case SpireWare::BigPotion: Heal(PerkPotion(MaxHealth()*3/4)); break;
    case SpireWare::Whetstone: ++Whetted; break;
    case SpireWare::Tonic: TonicLeft=2; break;
    case SpireWare::Dice: ++Dice; break;
    default: ++Keys; break;
    }
}
float ASpireController::CamGoal(float At) const
{
    // Small rooms sit in the middle of the picture; the road follows the player.
    if(RoomA<=0) return FMath::Clamp(At,0.f,FMath::Max(0.f,Gate-830));
    return RoomB-RoomA<960?(RoomA+RoomB)*.5f-480:FMath::Clamp(At,RoomA,RoomB-960);
}
void ASpireController::UpdateTrade(float DeltaSeconds)
{
    Shown+=DeltaSeconds;
    if(Refused) --Refused;
    if(Sold) --Sold;
    if(Greet) --Greet;
    if(Shown<.25f) return;
    const FKey Slots[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven};
    const int32 Turn=int32(KeyPressed(EKeys::D)||KeyPressed(EKeys::Right))-int32(KeyPressed(EKeys::A)||KeyPressed(EKeys::Left));
    const int32 Many=Wares.Num();
    if(Turn&&Many) { Line=(Line+Turn+Many)%Many; Sfx(ESpireSound::Select,Cam+480,.5f,1.3f); }
    const bool bUp=KeyPressed(EKeys::W)||KeyPressed(EKeys::Up), bDown=KeyPressed(EKeys::S)||KeyPressed(EKeys::Down);
    if(bDown&&Line<3) { Line=FMath::Min(Many-1,Line+3); Sfx(ESpireSound::Select,Cam+480,.5f,1.3f); }
    if(bUp&&Line>=3) { Line=FMath::Min(2,Line-3); Sfx(ESpireSound::Select,Cam+480,.5f,1.3f); }
    int32 Chosen=-1;
    for(int32 I=0;I<Many&&I<7;I++)
    {
        if(Hover==Slots[I]&&Hover!=HoverWas&&Line!=I) { Line=I; Sfx(ESpireSound::Select,Cam+480,.4f,1.3f); }
        if(!KeyPressed(Slots[I])) continue;
        if(bTouch&&!bPad&&Line!=I) { Line=I; Sfx(ESpireSound::Select,Cam+480,.6f,1.2f); } else Chosen=I;
    }
    HoverWas=Hover;
    if(KeyPressed(EKeys::Enter)||KeyPressed(EKeys::SpaceBar)) Chosen=Line;
    if(Chosen>=0) { Line=Chosen; Buy(Chosen); }
    if(KeyPressed(EKeys::F)||KeyPressed(EKeys::P)||KeyPressed(EKeys::E)) { Phase=ESpirePhase::Run; Clock=0; Sfx(ESpireSound::Select,Cam+480); }
}
