#include "Spire.h"
#include "SpirePaint.h"
#include "SpireLore.inl"

// The gallery: everyone's face, one hero's big picture, their story and how they fight. The hero row is shared with the page where one is chosen.

namespace
{
    constexpr uint32 Pale=0xf2ead2, Gold=0xf4b73c, Mint=0x7dffe0, Dull=0x9fb4b4;
    constexpr int32 CardWide=264, CardTall=228, CardFrames=12, FaceSize=96;

    /** How many lines DrawWrapped will need. */
    int32 LinesOf(const FString& Words,float Wide,float Scale)
    {
        const int32 Most=FMath::Max(8,int32(Wide/(6*Scale)));
        int32 From=0, Lines=0;
        while(From<Words.Len())
        {
            int32 To=FMath::Min(Words.Len(),From+Most);
            if(To<Words.Len()) { int32 Cut=To; while(Cut>From&&Words[Cut]!=TEXT(' ')) --Cut; if(Cut>From) To=Cut; }
            ++Lines; From=To;
            while(From<Words.Len()&&Words[From]==TEXT(' ')) ++From;
        }
        return Lines;
    }
    struct FPart { FString Head, Words; uint32 Tone; };
    float TallOf(const TArray<FPart>& Parts,float Wide,float Scale)
    {
        float Tall=0;
        for(const FPart& Q:Parts) if(Q.Words.Len()) Tall+=(Q.Head.Len()?Scale*11:0)+LinesOf(Q.Words,Wide,Scale)*Scale*11+8;
        return Tall-8;
    }
}
#ifdef SPIRE_WEB
void SpireForget(const FString& Sheet);
#else
static void SpireForget(const FString&) {}
#endif

int32 SpireClassOf(int32 Hero) { return Lore[FMath::Clamp(Hero,0,int32(SpireHero::Count)-1)].Class; }

const FSpireFrame* FSpireArt::Portrait(int32 Who,int32 Look,float Alpha) const
{
	if(Card<0||CardLook!=Who*8+Look||!bLoaded[CardSheet+Card]) return nullptr;
	static FSpireFrame F;
	const int32 I=FMath::Clamp(int32(Alpha*CardFrames),0,CardFrames-1);
	F.Sheet=int16(CardSheet+Card); F.U=I%7*(CardWide+2); F.V=I/7*(CardTall+2); F.W=CardWide; F.H=CardTall;
	F.Offset=FVector2f(Who==SpireHero::Dagny?-74.f:-124.f,-196);
	return &F;
}
const FSpireFrame* FSpireArt::Face(int32 Who,int32 Look) const
{
	if(!bLoaded[FaceSheet]) return nullptr;
	static FSpireFrame F;
	const int32 I=Who<SpireHero::First?Who*5+Look:SpireHero::First*5+(Who-SpireHero::First)*(SpireTierCount+1)+Look+(Who>SpireHero::Saw?1:0); // The sawhand has seven.
	F.Sheet=int16(FaceSheet); F.U=I%21*(FaceSize+1); F.V=I/21*(FaceSize+1); F.W=F.H=FaceSize; F.Offset=FVector2f(-FaceSize*.5f,-FaceSize);
	return &F;
}

void ASpireHUD::Hang(int32 Who,int32 Look,float Time)
{
    // Two sheets take turns, so that leafing through never keeps more than two of these in memory.
    const int32 Asked=Who*8+Look;
    if(Asked!=CardAsked) { CardAsked=Asked; CardSince=Time; }
    if(Art.CardLook==Asked&&Art.Card>=0) { SheetResources[FSpireArt::CardSheet+Art.Card]=SheetTextures[FSpireArt::CardSheet+Art.Card]->GetResource(); return; }
    // Only what someone stops at is fetched.
    if(Time-CardSince<.12f) return;
    const FString File=FString::Printf(TEXT("card_%s"),*FSpireArt::SheetName(FSpireArt::LookSheet(Who,Look)));
    if(CardNext!=Asked) { if(CardFile.Len()) SpireForget(CardFile); CardNext=Asked; CardFile=File; }
    const int32 Slot=Art.Card==0?1:0, Sheet=FSpireArt::CardSheet+Slot;
    if(Art.bLoaded[Sheet]&&SheetTextures[Sheet]) { SheetTextures[Sheet]->ReleaseResource(); SheetTextures[Sheet]=nullptr; SheetResources[Sheet]=nullptr; }
    Art.bLoaded[Sheet]=false;
    if(Fetch(Sheet,File)) { Art.Card=Slot; Art.CardLook=Asked; }
}
void ASpireHUD::DrawFace(FSpirePainter& P,int32 Who,int32 Look,FVector2f At,FVector2f Size,float Scale,FLinearColor Color)
{
    const FSpireFrame* Whole=Art.Face(Who,Look);
    if(!Whole) return;
    // A window onto the middle of the picture, open at the bottom: hats and blades may be cut, chins are not.
    FSpireFrame F=*Whole;
    F.W=FMath::Min(FaceSize,int32(Size.X/Scale)); F.H=FMath::Min(FaceSize,int32(Size.Y/Scale));
    F.U+=(FaceSize-F.W)/2; F.V+=FaceSize-F.H; F.Offset=FVector2f(-F.W*.5f,-F.H);
    P.Sprite(F,At,Color,false,Scale);
}

void ASpireHUD::DrawClassTabs(FSpirePainter& P,const ASpireController& A)
{
    for(int32 I=0;I<SpireClassCount;I++)
    {
        const FVector2f At=A.ClassTab(I);
        const bool bOn=SpireClassOf(A.Hero())==I, bLit=bOn||A.Hover==A.ClassKey(I);
        DrawKit(P,bOn?FSpireArt::TabOn:FSpireArt::Tab,At.X-58,At.Y-22,116,44,bLit?0xffffff:0xa8b4bc);
        DrawSign(P,FSpireArt::UiClass,I,At+FVector2f(-43,0),24,bLit?0xffffff:0xa8b4bc);
        const FString Name=I==SpireClassCount-1?FString(TEXT("CREATOR")):FString(SpireClassName(I));
        const float Scale=FMath::Min(1.7f,78.f/(6*Name.Len()));
        P.Text(Name,At.X+13,At.Y-Scale*3.5f,SpireRgb(I==SpireClassCount-1?Gold:bOn?0xffffff:Dull),Scale,.5f);
    }
}
void ASpireHUD::DrawRoster(FSpirePainter& P,const ASpireController& A,float Y,float Time)
{
    const TArray<int32> Here=A.Roster(SpireClassOf(A.Hero()));
    for(int32 K=0;K<Here.Num();K++)
    {
        const int32 I=Here[K];
        const FVector2f C(A.RosterX(K),Y);
        const bool bOn=I==A.Hero();
        const FSpireHeroInfo& One=SpireHeroInfo(I);
        if(bOn) P.Soft(Art.Glow,C,FVector2f(180,200),SpireRgb(One.Tone,.4f+.08f*FMath::Sin(Time*4)));
        DrawKit(P,bOn?FSpireArt::SlotOn:FSpireArt::Slot,C.X-37,C.Y-42,74,84);
        DrawFace(P,I,A.WornSkin(I),FVector2f(C.X,C.Y+22),FVector2f(68,61),.85f,bOn?FLinearColor(1.1f,1.1f,1.1f,1):SpireRgb(0xa8b0b8));
        // Every side of Jay has the same name, so those go by what they do.
        static const TCHAR* Sides[]={TEXT("HACKER"),TEXT("FASHION"),TEXT("GUITAR"),TEXT("GYM"),TEXT("UNMASKED"),TEXT("LETTERS"),TEXT("SAW")};
        const FString Tag=I==SpireHero::Organist?FString(TEXT("ORGAN")):I==SpireHero::Saw?FString(Sides[6]):I>=SpireHero::Jay&&I<=SpireHero::Unanswered?FString(Sides[I-SpireHero::Jay]):FString(One.Name);
        const float Scale=FMath::Min(1.6f,67.f/(6*Tag.Len()));
        P.Rect(C.X-34,C.Y+21,68,18,SpireRgb(0x05080f,.8f));
        P.Text(Tag,C.X+.5f,C.Y+30-Scale*3.5f,SpireRgb(bOn?One.Tone:Pale),Scale,.5f);
        if(!A.bTouch&&!A.bPad) P.Text(FString::FromInt(K+1),C.X-31,C.Y-36,SpireRgb(bOn?One.Tone:Dull),1.4f);
    }
}

void ASpireHUD::DrawGallery(FSpirePainter& P,const ASpireController& A,float Time)
{
    const int32 Who=A.Hero(), Skin=FMath::Clamp(A.Look,0,SpireLooks(Who));
    const FSpireHeroInfo& Me=SpireHeroInfo(Who);
    const FSpireLore& Tale=Lore[Who];
    P.Rect(-130,0,1220,540,SpireRgb(0x05080f,.55f));
    DrawBack(P,A,TEXT("HEROES"),A.Hover==EKeys::P);
    const FVector2f Stand(166,370);
    P.Soft(Art.Glow,Stand+FVector2f(0,-110),FVector2f(480,500),SpireRgb(Me.Tone,.36f));
    P.Soft(Art.Streak,Stand+FVector2f(0,4),FVector2f(420,40),SpireRgb(Me.Tone,.8f));
    P.Soft(Art.Glow,Stand+FVector2f(0,6),FVector2f(260,34),SpireRgb(0x000000,.8f),0,false);
    // The big picture; the face stands in while it is on its way. An outfit sewn in the wardrobe has no picture, so the figure wears it.
    if(Who==SpireHero::Fashion&&!Skin&&A.WearSpec().Len()) P.Sprite(Art.Hero(Who,0,ESpireClip::Idle,FMath::Frac(Time)),Stand,FLinearColor(1.08f,1.08f,1.08f,1),false,3.3f);
    else if(const FSpireFrame* F=Art.Portrait(Who,Skin,FMath::Frac(Time/1.2f))) P.Sprite(*F,Stand,FLinearColor(1.06f,1.06f,1.06f,1),false,1.5f);
    else DrawFace(P,Who,Skin,Stand+FVector2f(0,-30),FVector2f(192,192),2,FLinearColor(1,1,1,.45f+.15f*FMath::Sin(Time*6)));
    const bool bHave=!Skin||A.OwnsSkin(Who,Skin-1);
    const FVector2f Dress(176,412);
    DrawKit(P,A.Hover==EKeys::H?FSpireArt::ButtonHover:FSpireArt::Button,Dress.X-136,Dress.Y-24,272,48);
    P.Text(SpireLookName(Who,Skin),Dress.X,Dress.Y-15,SpireRgb(Skin?SpireTierInfo(Skin-1).Tone:Pale),1.8f,.5f);
    P.Text(bHave?TEXT("NEXT LOOK >"):TEXT("IN THE SHOP  NEXT LOOK >"),Dress.X,Dress.Y+3,SpireRgb(Pale),bHave?1.7f:1.6f,.5f);

    DrawKit(P,FSpireArt::Panel,336,84,598,352);
    P.Text(Me.Name,360,102,SpireRgb(Me.Tone),4.2f);
    DrawSign(P,FSpireArt::UiClass,Tale.Class,FVector2f(376,150),28);
    P.Text(SpireClassName(Tale.Class),396,143,SpireRgb(Gold),2);
    for(int32 I=0;I<2;I++)
    {
        const FVector2f At=A.TalePage+FVector2f(I?A.TaleHalf.X*.5f:-A.TaleHalf.X*.5f,0);
        const bool bOn=A.bMoves==(I>0);
        DrawKit(P,bOn?FSpireArt::TabOn:FSpireArt::Tab,At.X-62,At.Y-24,124,48,bOn||A.Hover==EKeys::E?0xffffff:0xa8b4bc);
        P.Text(I?TEXT("MOVES"):TEXT("STORY"),At.X,At.Y-8,SpireRgb(bOn?0xffffff:Pale),2.2f,.5f);
    }
    TArray<FPart> Parts;
    float Wide=550;
    if(A.bMoves)
    {
        Wide=330;
        Parts.Add({TEXT(""),FString(Me.Weapon),Mint});
        Parts.Add({TEXT(""),FString::Printf(TEXT("%s %s"),Me.Passive[0],Me.Passive[1]),Pale});
        Parts.Add({Me.Skill,Me.SkillText,Pale});
        Parts.Add({Me.Ultimate,Me.UltimateText,Pale});
        // They show off everything they do, one after another.
        const float X=712, Y=172, W=200, H=158;
        P.Rect(X-2,Y-2,W+4,H+4,SpireRgb(Me.Tone,.7f)); P.Fade(X,Y,W,H,SpireRgb(0x1a2838),SpireRgb(0x080e18));
        P.Soft(Art.Glow,FVector2f(X+W*.5f,Y+H*.55f),FVector2f(190,150),SpireRgb(Me.Tone,.35f));
        struct FAct { ESpireClip Clip; float Long; bool bLoop; };
        static const FAct Acts[]={{ESpireClip::Select,.9f,false},{ESpireClip::Idle,1.f,true},{ESpireClip::SlashA,.45f,false},{ESpireClip::SlashB,.45f,false},{ESpireClip::SlashC,.6f,false},{ESpireClip::Run,1.4f,true},{ESpireClip::Cast,.7f,false},{ESpireClip::Idle,1.f,true}};
        float T=FMath::Fmod(Time,6.5f);
        int32 At=0;
        while(At<7&&T>=Acts[At].Long) T-=Acts[At++].Long;
        if(Art.bLoaded[FSpireArt::LookSheet(Who,Skin)]) P.Sprite(Art.Hero(Who,Skin,Acts[At].Clip,Acts[At].bLoop?FMath::Frac(T/(Acts[At].Clip==ESpireClip::Run?.7f:1.f)):FMath::Min(.99f,T/Acts[At].Long)),FVector2f(X+W*.5f-8,Y+H-14),FLinearColor(1.08f,1.08f,1.08f,1),false,1.9f);
        const TCHAR* Stats[]={TEXT("POWER"),TEXT("REACH"),TEXT("SPEED"),TEXT("HEALTH")};
        for(int32 I=0;I<4;I++)
        {
            P.Text(Stats[I],X,346.f+I*20,SpireRgb(Pale),1.7f);
            for(int32 K=0;K<5;K++) P.Rect(X+76+K*25,346.f+I*20,21,12,SpireRgb(K<Me.Bars[I]?Me.Tone:0x2a3640));
        }
    }
    else
    {
        Parts.Add({TEXT(""),Tale.Who,Mint});
        Parts.Add({TEXT(""),Tale.Story,Pale});
        Parts.Add({TEXT("TIES"),Tale.Ties,Pale});
    }
    // As large as the page allows, so that it can be read on a phone.
    float Scale=2.3f;
    while(Scale>1.5f&&TallOf(Parts,Wide,Scale)>246) Scale-=.05f;
    float Y=174;
    for(const FPart& Q:Parts)
    {
        if(!Q.Words.Len()) continue;
        if(Q.Head.Len()) { P.Text(Q.Head,360,Y,SpireRgb(Gold),Scale); Y+=Scale*11; }
        Y=DrawWrapped(P,Q.Words,360,Y,Wide,Scale,Q.Tone,Scale*11)+8;
    }

    DrawClassTabs(P,A);
    DrawRoster(P,A,484,Time);
    if(!A.bTouch||A.bPad) P.Text(A.bPad?TEXT("SQUARE  LOOK   TRIANGLE  PAGE"):TEXT("A / D  HERO   H  LOOK   E  PAGE"),176,490,SpireRgb(Pale),1.5f,.5f);
}
