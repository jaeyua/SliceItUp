#include "SpireArms.h"
#include "Spire.h"
#include "SpirePaint.h"
#include "SpireArmNames.inl"
#include "SpireArmFrames.inl"
#include "SpireArcFrames.inl"

// The bought weapons: what they do, how they get into a hero's hands, and the shop page that sells them.

namespace
{
    constexpr uint32 Pale=0xf2ead2, Gold=0xf4b73c, Mint=0x7dffe0, Dull=0x9fb4b4, Warm=0xff8a7a;
    /** Heroes in the order of the tables, which leave the fashionista out. */
    int32 Row(int32 Hero) { return Hero>=SpireHero::Late?0:Hero>SpireHero::Fashion?Hero-1:Hero; }
}

const TCHAR* SpireArmName(int32 Hero,int32 Kind) { return ArmNames[Row(Hero)][1+Kind]; }
const TCHAR* SpireArmLook(int32 Hero,int32 Look) { return Look?ArmNames[Row(Hero)][3+Look]:TEXT("AS MADE"); }
int32 SpireArmPrice(int32 Kind) { return Kind==SpireArm::Special?1500:600; }
int32 SpireArmLookPrice(int32 Look) { const int32 Price[]={0,200,600,1600,4000,10000}; return Price[FMath::Clamp(Look,0,SpireTierCount)]; }
int32 SpireArmTrait(int32 Hero)
{
    using namespace SpireArm;
    static const uint8 Trait[SpireHero::Count]={Fire,Shove,Echo,Fire,Storm,Echo,Luck,Bleed, Storm,Fire,Echo,Shove,Bleed,Frost,
        Echo,Fire,Bleed,Stun,Venom,Shove,Stun,Bleed,Frost,Venom, Storm,Echo,Bleed,Fire,Luck,Storm,Stun,Shove,Shove,Bleed};
    return Trait[FMath::Clamp(Hero,0,int32(SpireHero::Count)-1)];
}
static const TCHAR* TraitText(int32 Trait)
{
    static const TCHAR* Text[]={TEXT("THE THIRD BLOW SETS ENEMIES ON FIRE"),TEXT("THE THIRD BLOW CHILLS. TWO IN A ROW FREEZE"),TEXT("THE THIRD BLOW SENDS LIGHTNING ON TO THREE MORE"),
        TEXT("THE THIRD BLOW POISONS"),TEXT("THE THIRD BLOW MAKES ENEMIES BLEED"),TEXT("THE THIRD BLOW THROWS ENEMIES FAR BACK"),TEXT("THE THIRD BLOW STUNS"),
        TEXT("THE THIRD BLOW LANDS AGAIN AT HALF STRENGTH"),TEXT("THE THIRD BLOW HAS A 1 IN 3 CHANCE TO LAND TWICE")};
    return Text[Trait];
}

// ---- What they do

void ASpireController::TemperArm(FSpireHeroInfo& Me)
{
    // After everything else that shapes a swing, so that it is a share of that. Another shape fights with its own hands.
    const int32 Kind=ArmOf(Hero());
    bArmed=Kind>=0&&!Devil;
    if(!bArmed) return;
    auto Part=[](int32& Of,int32 Percent){ Of=FMath::Max(1,(Of*Percent+50)/100); };
    if(Kind==SpireArm::Light)
    {
        Part(Me.Damage,78); Part(Me.Finisher,78); Part(Me.Time,78); Part(Me.Cool,78);
        Me.Time=FMath::Max(7,Me.Time); Me.Cool=FMath::Max(6,Me.Cool); Me.Reach-=6; Me.Power*=.85f;
    }
    else if(Kind==SpireArm::Heavy) { Part(Me.Damage,142); Part(Me.Finisher,142); Part(Me.Time,138); Part(Me.Cool,138); Me.Reach+=12; Me.Power+=.25f; }
    else { Part(Me.Damage,95); Part(Me.Finisher,95); }
}
int32 ASpireController::ArmMight(int32 Bonus) const
{
    // Bought strength is worth the same per second in every hand.
    if(!bArmed||bEcho) return Bonus;
    const int32 Kind=ArmOf(Hero());
    return Kind==SpireArm::Light?Bonus*78/100:Kind==SpireArm::Heavy?Bonus*138/100:Bonus;
}
void ASpireController::ArmLanded(FSpireEnemy& E,int32 Damage)
{
    if(!bArmed||E.HP<=0||E.Down||E.bGone) return;
    const int32 Kind=ArmOf(Hero());
    if(Kind==SpireArm::Light) return;
    const bool bBoss=E.Kind==3;
    if(Kind==SpireArm::Heavy) { E.Stun=FMath::Max(E.Stun,bBoss?12:42); if(!bBoss) E.Wind=0; return; }
    const FVector2f At(E.X,E.Y-(bBoss?60:30));
    switch(SpireArmTrait(Hero()))
    {
    case SpireArm::Fire: Burns(E,3); Fx.Sparks(At,0,8,.8f,SpireRgb(0xff8a3a)); break;
    case SpireArm::Frost: Chills(E,3); Fx.Sparks(At,0,8,.7f,SpireRgb(0xbfeaff)); break;
    case SpireArm::Storm: Arc(At,3,12*BoonScale(),&E); break;
    case SpireArm::Venom: Poisons(E,3); Fx.Sparks(At,0,8,.7f,SpireRgb(0x9ae84a)); break;
    case SpireArm::Bleed: Bleeds(E,2); break;
    case SpireArm::Shove: E.Push=(E.X>=X?1.f:-1.f)*(bBoss?3.f:15.f); if(!bBoss) E.Wind=0; Fx.Ring(At,16,130,12,SpireRgb(SpireHeroInfo(Hero()).Tone)); break;
    case SpireArm::Stun: E.Stun=FMath::Max(E.Stun,bBoss?16:60); if(!bBoss) E.Wind=0; Fx.Flash(At,120,8,SpireRgb(0xfff0b0)); break;
    case SpireArm::Echo: Zap(E,Damage*.5f,SpireHeroInfo(Hero()).Tone); Fx.Ring(At,10,90,12,SpireRgb(SpireHeroInfo(Hero()).Tone)); break;
    default: if(FMath::RandHelper(3)==0) { Label(E.X,E.Y-112,TEXT("LUCKY"),Gold,2); Zap(E,float(Damage),Gold); Fx.Sparks(At,0,14,1,SpireRgb(0xffd860)); } break;
    }
}

// ---- Buying them

void ASpireController::ShowArm(int32 I)
{
    ArmRefused=0;
    if(Hero()==SpireHero::Fashion||Hero()>=SpireHero::Late) return;
    if(I<SpireArm::Kinds) { ArmPick=I; ArmLook=ArmLookOf(Hero(),I); }
    else ArmLook=I-SpireArm::Kinds;
}
void ASpireController::PickArm(int32 I)
{
    if(Hero()==SpireHero::Fashion||Hero()>=SpireHero::Late) return;
    const int32 Who=Hero(), Wanted=I-SpireArm::Kinds;
    // The first press shows it on the hero, the second one buys it or puts it in their hands.
    if(!bPad&&(Wanted<0?ArmPick!=I:ArmLook!=Wanted)) { ShowArm(I); Sfx(ESpireSound::Select,Cam+480,.7f,1.2f); return; }
    int32& Mine=Profile->Arms[Who];
    const bool bHas=OwnsArm(Who,ArmPick);
    auto Refuse=[this](int32 Why){ ArmRefused=Why*200+120; Sfx(ESpireSound::Block,Cam+480,.8f,.8f); };
    auto Hold=[&](int32 Number){ Mine=(Mine&~(3<<18))|Number<<18; };
    if(Wanted<0)
    {
        if(!bHas)
        {
            if(Profile->Bank<SpireArmPrice(ArmPick)) { Refuse(0); return; }
            Profile->Bank-=SpireArmPrice(ArmPick); Mine|=1<<ArmPick; Hold(ArmPick+1); Sfx(ESpireSound::Buy,Cam+480);
        }
        else { Hold(ArmOf(Who)==ArmPick?0:ArmPick+1); Sfx(ESpireSound::Pickup,Cam+480,1,1.1f); }
    }
    else
    {
        if(!bHas) { Refuse(1); return; }
        if(!OwnsArmLook(Who,ArmPick,Wanted))
        {
            if(Profile->Bank<SpireArmLookPrice(Wanted)) { Refuse(0); return; }
            Profile->Bank-=SpireArmLookPrice(Wanted); Mine|=1<<(2+5*ArmPick+Wanted); Sfx(ESpireSound::Buy,Cam+480);
        }
        else Sfx(ESpireSound::Pickup,Cam+480,1,1.1f);
        Mine=(Mine&~(7<<(20+3*ArmPick)))|Wanted<<(20+3*ArmPick); Hold(ArmPick+1);
    }
    ArmRefused=0; Save();
}

// ---- Putting them in a hero's hands

const FSpireFrame& FSpireArt::WithArm(const FSpireFrame& Body,int32 Frame) const
{
    // Light, then the hero without the usual weapon, then the new one. The caller only keeps it for this picture.
    FSpireFrame* H=Holding[HoldingAt]; HoldingAt=(HoldingAt+1)%64;
    H[0]=Body; H[0].Sheet=int16(Armed.Bare);
    const int32 At=ArmFirst[Armed.Weapon]+Frame*2;
    for(int32 I=0;I<2;I++)
    {
        const int16* Q=ArmFrames[At+I];
        FSpireFrame& F=H[1+I]; F=FSpireFrame();
        F.U=Q[0]; F.V=Q[1]; F.W=Q[2]; F.H=Q[3]; F.Offset=FVector2f(Q[4],Q[5]); F.Sheet=int16(Armed.Arm);
        if(F.W) (I?H[0].Under:H[0].Over)=&F;
    }
    return H[0];
}
const FSpireFrame* FSpireArt::Arc(int32 Row,float Alpha) const
{
	if(Armed.Arc<0||!bLoaded[Armed.Arc]) return nullptr;
	const int32 First=Row==ArcSlash?0:Row==ArcHit?8:16, Num=Row==ArcKill?14:8;
	const int16* Q=ArcFrames[Armed.Piece][First+FMath::Clamp(FMath::FloorToInt(Alpha*Num),0,Num-1)];
	static FSpireFrame F;
	F=FSpireFrame(); F.U=Q[0]; F.V=Q[1]; F.W=Q[2]; F.H=Q[3]; F.Offset=FVector2f(Q[4],Q[5]); F.Sheet=int16(Armed.Arc);
	return &F;
}
bool ASpireController::Showpiece() const
{
	const int32 Kind=ArmOf(Hero());
	return Kind>=0&&!Devil&&ArmLookOf(Hero(),Kind)>=4&&ArcFrames[Row(Hero())*2+ArmLookOf(Hero(),Kind)-4][0][2]>0;
}
int32 ASpireHUD::WantArm(const FString& Name)
{
    int32 Oldest=0;
    for(int32 I=0;I<FSpireArt::ArmSlots;I++)
    {
        if(ArmNamed[I]==Name) { ArmSeen[I]=ArmTurn; return Art.bLoaded[FSpireArt::ArmSheet+I]?FSpireArt::ArmSheet+I:-1; }
        if(ArmSeen[I]<ArmSeen[Oldest]) Oldest=I;
    }
    if(!FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Art")/Name+TEXT(".png"))) return -1;
    const int32 Sheet=FSpireArt::ArmSheet+Oldest;
    if(Art.bLoaded[Sheet]&&SheetTextures[Sheet]) { SheetTextures[Sheet]->ReleaseResource(); SheetTextures[Sheet]=nullptr; }
    Art.bLoaded[Sheet]=false; SheetResources[Sheet]=nullptr;
    Fetch(Sheet,Name);
    if(!Art.bLoaded[Sheet]) { ArmNamed[Oldest]=FString(); ArmSeen[Oldest]=0; return -1; }
    ArmNamed[Oldest]=Name; ArmSeen[Oldest]=ArmTurn;
    return Sheet;
}
void ASpireHUD::DressArm(const ASpireController& A)
{
    ++ArmTurn;
    const int32 Who=A.Hero(), Skin=A.WornSkin(Who);
    const bool bHub=A.Phase==ESpirePhase::Hub, bSale=bHub&&A.bShop&&A.ShopPage==A.ShopArms;
    ArmIcons=-1;
    int32 Kind=A.ArmOf(Who), Dress=Kind<0?0:A.ArmLookOf(Who,Kind);
    if(bSale) { Kind=A.ArmPick; Dress=A.ArmLook; }
    else if(bHub&&(A.bShop||A.Screen==ASpireController::GalleryPage)) Kind=-1;
    if(Who==SpireHero::Fashion||Who>=SpireHero::Late) Kind=-1;
    if(Kind<0) { Art.Armed=FSpireArt::FArmed(); return; }
    const TCHAR* File=ArmNames[Row(Who)][0];
    if(bSale) ArmIcons=WantArm(FString::Printf(TEXT("armicons_%s"),File));
    const TCHAR* Look[]={TEXT("base"),TEXT("common"),TEXT("rare"),TEXT("legendary"),TEXT("mythical"),TEXT("titan")};
    const int32 Bare=WantArm(FString::Printf(TEXT("%s_%s_bare"),File,Look[Skin])), Arm=WantArm(FString::Printf(TEXT("arm_%s_%d_%s"),File,Kind+1,Look[Dress]));
    if(Bare>=0&&Arm>=0) { Art.Armed.Who=Who; Art.Armed.Look=Skin; Art.Armed.Weapon=Row(Who)*SpireArm::Kinds+Kind; Art.Armed.Bare=Bare; Art.Armed.Arm=Arm;
        Art.Armed.Arc=-1; Art.Armed.Piece=Row(Who)*2+FMath::Max(0,Dress-4);
        if(Dress>=4&&ArcFrames[Art.Armed.Piece][0][2]>0) Art.Armed.Arc=WantArm(FString::Printf(TEXT("arc_%s_%s"),File,Look[Dress]));
        return;
    }
    // Until the new one is here the last one stays in hand, unless it was somebody else's.
    if(Art.Armed.Who!=Who||Art.Armed.Look!=Skin||!bSale) { Art.Armed=FSpireArt::FArmed(); return; }
    ArmSeen[Art.Armed.Bare-FSpireArt::ArmSheet]=ArmSeen[Art.Armed.Arm-FSpireArt::ArmSheet]=ArmTurn;
}

// ---- The shop's page

void ASpireHUD::DrawArmIcon(FSpirePainter& P,int32 Kind,int32 ArmLook,FVector2f At,float Size,float Alpha)
{
    if(ArmIcons<0) return;
    FSpireFrame F; F.Sheet=int16(ArmIcons); F.U=1+(Kind*6+ArmLook)*74; F.V=1; F.W=F.H=72; F.Offset=FVector2f(-36,-36);
    P.Sprite(F,At,FLinearColor(1,1,1,Alpha),false,Size/72);
}
void ASpireHUD::DrawArms(FSpirePainter& P,const ASpireController& A,float Time)
{
    const int32 Who=A.Hero(), Kind=A.ArmPick, Dress=A.ArmLook;
    const FSpireHeroInfo& Me=SpireHeroInfo(Who);
    // The hero tries it out.
    const FVector2f Stand(150,384);
    const float Loop=FMath::Fmod(Time,5.2f);
    const ESpireClip Act=Loop<2.2f?ESpireClip::Idle:Loop<2.65f?ESpireClip::SlashA:Loop<3.1f?ESpireClip::SlashB:Loop<3.7f?ESpireClip::SlashC:ESpireClip::Run;
    const float Alpha=Loop<2.2f?FMath::Frac(Loop/1.1f):Loop<2.65f?(Loop-2.2f)/.45f:Loop<3.1f?(Loop-2.65f)/.45f:Loop<3.7f?(Loop-3.1f)/.6f:FMath::Frac((Loop-3.7f)/.65f);
    P.Soft(Art.Glow,Stand+FVector2f(0,-90),FVector2f(380,420),SpireRgb(Me.Tone,.3f));
    P.Soft(Art.Streak,Stand+FVector2f(0,4),FVector2f(300,34),SpireRgb(Me.Tone,.8f));
    P.Sprite(Art.Hero(Who,A.WornSkin(Who),Act,FMath::Min(.999f,Alpha)),Stand,FLinearColor(1.1f,1.1f,1.1f,1),false,2.4f);
    // A showpiece shows its slash as well, and what it does to whoever is on the other end.
    if(Dress>=4&&Loop>=2.2f&&Loop<4.6f)
    {
        const int32 Blow=Loop<2.65f?0:Loop<3.1f?1:2; const float Since=Loop-(Blow==0?2.2f:Blow==1?2.65f:3.1f);
        const float Tilt[]={0.f,-.6f,.2f};
        if(Since>.1f&&Since<.42f) if(const FSpireFrame* One=Art.Arc(FSpireArt::ArcSlash,(Since-.1f)/.32f)) P.Sprite(*One,Stand+FVector2f(0,-52),FLinearColor(1.1f,1.1f,1.1f,1),false,2.4f,Tilt[Blow]);
        if(Blow==2&&Since>.3f) if(const FSpireFrame* One=Art.Arc(FSpireArt::ArcKill,(Since-.3f)/1.2f)) P.Sprite(*One,Stand+FVector2f(66,-150),FLinearColor(1.1f,1.1f,1.1f,1),false,1.5f);
    }
    P.Text(Me.Name,Stand.X,92,SpireRgb(Me.Tone),3,.5f); P.Text(Me.Role,Stand.X,120,SpireRgb(Dull),1.4f,.5f);
    DrawButton(P,FVector2f(330,466),FVector2f(94,28),A.bTouch?TEXT("< HERO"):TEXT("A  < HERO"),0xffb0e8,A.Hover==EKeys::A,true,2);
    DrawButton(P,FVector2f(530,466),FVector2f(94,28),A.bTouch?TEXT("HERO >"):TEXT("HERO >  D"),0xffb0e8,A.Hover==EKeys::D,true,2);
    if(Who==SpireHero::Fashion||Who>=SpireHero::Late)
    {
        P.Text(TEXT("THE FASHIONISTA'S DAGGERS"),612,220,SpireRgb(Pale),2.4f,.5f); P.Text(TEXT("ARE IN THE WARDROBE: CHOOSE THE HERO, THEN STYLE"),612,256,SpireRgb(Dull),1.6f,.5f);
        return;
    }
    const TCHAR* Kinds[]={TEXT("LIGHT"),TEXT("HEAVY"),TEXT("SPECIAL")};
    const uint32 Tones[]={Mint,0xffa03c,0xc89aff};
    auto Frame=[&](int32 I,uint32 Tone,bool bOn)
    {
        const FVector2f At=A.ArmAt(I), Half=A.ArmHalf(I);
        const bool bLit=A.bPad?A.Pick==I:A.Hover==A.TrailKey(I);
        if(bOn) P.Soft(Art.Glow,At,Half*3.f,SpireRgb(Tone,.28f));
        P.Rect(At.X-Half.X,At.Y-Half.Y,Half.X*2,Half.Y*2,SpireRgb(bLit?0xffffff:Tone,bOn||bLit?1.f:.45f));
        P.Fade(At.X-Half.X+2,At.Y-Half.Y+2,Half.X*2-4,Half.Y*2-4,SpireRgb(bOn?0x263a50:0x162230),SpireRgb(0x080e18));
    };
    auto Price=[&](FVector2f At,int32 Cost,float Size)
    {
        const FString S=FString::FromInt(Cost);
        const float W=P.TextWidth(S,Size)+18;
        P.Sprite(Art.Icons[5],FVector2f(At.X-W*.5f+6,At.Y+Size*4),FLinearColor(1,1,1,1),false,Size*.42f);
        P.Text(S,At.X-W*.5f+18,At.Y,SpireRgb(A.Profile->Bank>=Cost?Gold:0xa08a5a),Size);
    };
    for(int32 I=0;I<SpireArm::Kinds;I++)
    {
        const FVector2f At=A.ArmAt(I);
        const bool bOn=Kind==I, bHas=A.OwnsArm(Who,I), bHeld=A.ArmOf(Who)==I;
        Frame(I,Tones[I],bOn);
        P.Text(Kinds[I],At.X-95,At.Y-68,SpireRgb(Tones[I]),1.5f);
        if(!A.bTouch&&!A.bPad) P.Text(FString::FromInt(I+1),At.X+95,At.Y-68,SpireRgb(Dull),1.3f,1);
        DrawArmIcon(P,I,bOn?Dress:A.ArmLookOf(Who,I),At+FVector2f(0,-16),86);
        const FString Name=SpireArmName(Who,I);
        P.Text(Name,At.X,At.Y+32,SpireRgb(0xffffff),FMath::Min(1.7f,196.f/(6*Name.Len())),.5f);
        if(bHeld) P.Text(bOn?TEXT("IN HAND, PUT IT AWAY"):TEXT("IN HAND"),At.X,At.Y+54,SpireRgb(Mint),1.4f,.5f);
        else if(bHas) P.Text(bOn?TEXT("USE THIS ONE"):TEXT("OWNED"),At.X,At.Y+54,SpireRgb(Pale),1.4f,.5f);
        else { Price(At+FVector2f(bOn?-34:0,52),SpireArmPrice(I),1.7f); if(bOn) P.Text(TEXT("BUY"),At.X+42,At.Y+53,SpireRgb(A.Profile->Bank>=SpireArmPrice(I)?0xffffff:0x7a8890),1.6f,.5f); }
    }
    const bool bMine=A.OwnsArm(Who,Kind);
    for(int32 I=0;I<=SpireTierCount;I++)
    {
        const FVector2f At=A.ArmAt(SpireArm::Kinds+I);
        const uint32 Tone=I?SpireTierInfo(I-1).Tone:Dull;
        const bool bOn=Dress==I, bHas=bMine&&A.OwnsArmLook(Who,Kind,I), bWorn=bMine&&A.ArmLookOf(Who,Kind)==I;
        Frame(SpireArm::Kinds+I,Tone,bOn);
        P.Text(I?SpireTierInfo(I-1).Name:TEXT("USUAL"),At.X,At.Y-67,SpireRgb(Tone),1.3f,.5f);
        DrawArmIcon(P,Kind,I,At+FVector2f(0,-15),72);
        // Long names take two lines.
        const FString Name=SpireArmLook(Who,I);
        DrawWrapped(P,Name,At.X,At.Y+26,96,1.15f,Pale,Pale,1,.5f);
        if(bWorn) P.Text(TEXT("WORN"),At.X,At.Y+55,SpireRgb(Mint),1.4f,.5f);
        else if(bHas) P.Text(bOn?TEXT("WEAR IT"):TEXT("OWNED"),At.X,At.Y+55,SpireRgb(0xffffff),1.4f,.5f);
        else if(I) Price(At+FVector2f(0,54),SpireArmLookPrice(I),1.4f);
    }
    const TCHAR* Trade[]={TEXT("28% FASTER, 22% LESS DAMAGE A BLOW, SHORTER REACH. +8% CHANCE OF A CRITICAL HIT"),TEXT("42% MORE DAMAGE A BLOW, LONGER REACH, 38% SLOWER. THE THIRD BLOW STUNS"),TEXT("")};
    if(A.ArmRefused) P.Text(A.ArmRefused>200?TEXT("BUY THE WEAPON FIRST, THEN ITS LOOKS"):TEXT("NOT ENOUGH GOLD YET. RUNS EARN MORE"),612,411,SpireRgb(Warm),1.6f,.5f);
    else DrawWrapped(P,Kind==SpireArm::Special?FString(TraitText(SpireArmTrait(Who)))+TEXT(". 5% LESS DAMAGE"):FString(Trade[Kind]),612,405,620,1.5f,Pale,Gold,1,.5f);
}
