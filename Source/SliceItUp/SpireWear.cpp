#include "Spire.h"
#include "SpirePaint.h"
#include "SpireSew.h"
#include "SpireWear.inl"

// The wardrobe: pick each piece of an outfit and its colour, see it move, keep it. Looks only, never strength.

namespace
{
    constexpr uint32 Rarity[6]={0xb8c8d0,0x4aa8ff,0xc06cff,0xffb030,0xff5ad0,0xffe27a};
    const TCHAR* RarityName[6]={TEXT("COMMON"),TEXT("RARE"),TEXT("EPIC"),TEXT("LEGENDARY"),TEXT("MYTHICAL"),TEXT("TITAN")};
    enum { Top, Pants, Shoes, Hair, Mask, Lens, Blades };
    const uint32* Dye(int32 Rack,int32 Piece,int32 Colour)
    {
        if(Rack<4) return Swatch[Rack][Colour];
        if(Rack==Mask) return MaskTone[Piece][Colour];
        if(Rack==Lens) return LensTone[Piece][Colour];
        return BladeTone[Piece];
    }
}

FKey ASpireController::WearKey(int32 Part,int32 I)
{
    const FKey Tabs[]={EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6,EKeys::F7};
    const FKey Cells[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight};
    const FKey Dyes[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive};
    return Part==0?Tabs[I]:Part==1?Cells[I]:Dyes[I];
}
int32 ASpireController::WearMany(int32 Part) const
{
    const FSpireRack& R=Racks[Rack];
    return Part==0?7:Part==1?R.Many:(Rack>=Mask&&Rack<Blades&&!Draft[Rack])||R.Colours<2?0:R.Colours;
}
FVector2f ASpireController::WearAt(int32 Part,int32 I) const
{
    if(Part==0) return FVector2f(386.f+I*83,112);
    if(Part==1) return FVector2f(392.f+I%6*96,194.f+I/6*96);
    return FVector2f(384.f+I*68,430);
}
void ASpireController::OpenWardrobe()
{
    const TArray<int32>& Last=Profile->Wear;
    for(int32 I=0;I<14;I++) Draft[I]=0;
    if(Last.Num()>=14) for(int32 I=0;I<7;I++)
    {
        Draft[I]=FMath::Clamp(Last[I],0,Racks[I].Many-1);
        Draft[I+7]=FMath::Clamp(Last[I+7],0,Racks[I].Colours-1);
    }
    Screen=StylePage; Rack=0; Saved=0;
}
void ASpireController::UpdateWardrobe()
{
    auto Press=[this](FKey Key){ return KeyPressed(Key); };
    auto Click=[this](float Pitch=1.f){ Sfx(ESpireSound::Select,Cam+480,1,Pitch); };
    if(Saved>0) --Saved;
    if(Press(EKeys::P)) { Screen=SelectPage; Click(.9f); return; }
    const int32 Up=int32(Press(EKeys::S)||Press(EKeys::Down)||Press(EKeys::E))-int32(Press(EKeys::W)||Press(EKeys::Up));
    if(Up) { Rack=(Rack+Up+7)%7; Click(1.2f); }
    for(int32 I=0;I<7;I++) if(Press(WearKey(0,I))) { Rack=I; Click(1.2f); }
    int32 Piece=-1, Colour=-1;
    const int32 Side=int32(Press(EKeys::D)||Press(EKeys::Right))-int32(Press(EKeys::A)||Press(EKeys::Left));
    if(Side) Piece=(Draft[Rack]+Side+Racks[Rack].Many)%Racks[Rack].Many;
    for(int32 I=0;I<WearMany(1);I++) if(Press(WearKey(1,I))) Piece=I;
    for(int32 I=0;I<WearMany(2);I++) if(Press(WearKey(2,I))) Colour=I;
    if(Press(EKeys::Q)&&WearMany(2)) Colour=(Draft[Rack+7]+1)%WearMany(2);
    if(Piece>=0||Colour>=0)
    {
        if(Piece>=0) { Draft[Rack]=Piece; if(Rack>=Mask) Draft[Rack+7]=0; }
        if(Colour>=0) Draft[Rack+7]=Colour;
        // A mask covers hair and glasses, so touching those takes it off.
        if(Rack==Hair||(Rack==Lens&&Draft[Lens])) Draft[Mask]=0;
        Saved=0; Click(Piece>=0?1.f:1.3f);
    }
    if(Press(EKeys::R))
    {
        for(int32 I=0;I<7;I++) { Draft[I]=FMath::RandHelper(Racks[I].Many); Draft[I+7]=FMath::RandHelper(Racks[I].Colours); }
        if(FMath::RandHelper(2)) Draft[Mask]=0;
        Saved=0; Click(1.5f);
    }
    if(Press(EKeys::Enter))
    {
        Profile->Wear.Reset();
        for(int32 I=0;I<14;I++) Profile->Wear.Add(Draft[I]);
        // An outfit of one's own replaces a finished one from the shop, which stays owned.
        Profile->Looks[Hero()]&=255;
        Save(); Saved=150;
        Sfx(ESpireSound::Buy,Cam+480);
    }
}
FString ASpireController::WearSpec() const
{
    // Nothing chosen means the usual look, which has a sheet of its own.
    int32 Worn[14];
    const bool bTrying=Phase==ESpirePhase::Hub&&!bShop&&Screen==StylePage;
    if(!bTrying&&Profile->Wear.Num()<14) return FString();
    int32 Any=0;
    for(int32 I=0;I<14;I++)
    {
        const FSpireRack& R=Racks[I%7];
        Worn[I]=bTrying?Draft[I]:FMath::Clamp(Profile->Wear[I],0,(I<7?R.Many:R.Colours)-1);
        Any+=Worn[I];
    }
    if(!Any) return FString();
    FString Out=TEXT("body");
    for(const int32 I:{Pants,Shoes,Top,Hair,Mask,Lens,Blades})
    {
        if((I==Hair||I==Lens)&&Worn[Mask]) continue;
        const FSpireRack& R=Racks[I];
        const FSpireGarb& G=R.Garbs[Worn[I]];
        if(!G.File[0]) continue;
        if(I<4) Out+=FString::Printf(TEXT("|%s_%s:%s:%s"),R.Kind,G.File,R.Kind,R.Dyes[Worn[I+7]]);
        else if(I==Blades) Out+=FString::Printf(TEXT("|%s_%s"),R.Kind,G.File);
        else Out+=FString::Printf(TEXT("|%s_%s_%d"),R.Kind,G.File,Worn[I+7]);
    }
    return Out;
}
uint32 ASpireController::BladeMark(bool bBack) const { return BladeTone[Profile->Wear.Num()<14?0:FMath::Clamp(Profile->Wear[Blades],0,11)][bBack]; }
uint32 ASpireController::ClothTone() const
{
    static const uint32 Cloth[5]={0x8a88a0,0xd8707c,0xaebc88,0x86a0e0,0xfffaf0};
    return Cloth[Profile->Wear.Num()<14?0:FMath::Clamp(Profile->Wear[7],0,4)];
}

void ASpireHUD::DressUp(const ASpireController& A)
{
    // Two sheets take turns, so the old outfit stays on until the new one is sewn.
    const FString Spec=A.WearSpec();
    if(Spec!=WearAsked)
    {
        WearAsked=Spec;
        if(Spec.Len()==0) { Art.Wear=-1; WearNext=-1; return; }
        WearNext=Art.Wear==FSpireArt::WearSheet?FSpireArt::WearSheet+1:FSpireArt::WearSheet;
        if(Art.bLoaded[WearNext]&&SheetTextures[WearNext]) { SheetTextures[WearNext]->ReleaseResource(); SheetTextures[WearNext]=nullptr; }
        Art.bLoaded[WearNext]=false;
        SpireStack(FSpireArt::SheetName(WearNext),Spec);
    }
    if(WearNext>=0) { Want(WearNext); if(Art.bLoaded[WearNext]) { Art.Wear=WearNext; WearNext=-1; } }
}
void ASpireHUD::DrawGarb(FSpirePainter& P,int32 RackAt,int32 Piece,int32 Colour,FVector2f At,float Size)
{
    const FSpireGarb& G=Racks[RackAt].Garbs[Piece];
    if(!G.File[0])
    {
        P.Arc(At,Size*.26f,3,0,360,1,SpireRgb(0x9fb4b4),SpireRgb(0x9fb4b4)); P.Line(At+FVector2f(-Size,Size)*.18f,At+FVector2f(Size,-Size)*.18f,3,3,SpireRgb(0x9fb4b4),SpireRgb(0x9fb4b4));
        return;
    }
    if(!Art.bLoaded[FSpireArt::GarbSheet]) return;
    const int32 I=G.Icon+(RackAt==Blades?0:Colour);
    FSpireFrame F; F.U=1+I%27*74; F.V=1+I/27*74; F.W=F.H=72; F.Offset=FVector2f(-36,-36); F.Sheet=int16(FSpireArt::GarbSheet);
    P.Sprite(F,At,FLinearColor(1,1,1,1),false,Size/72);
}
void ASpireHUD::DrawWardrobe(FSpirePainter& P,const ASpireController& A,float Time)
{
    constexpr uint32 Pale=0xf2ead2, Gold=0xf4b73c, Mint=0x7dffe0, Dull=0x9fb4b4;
    P.Rect(-130,0,1220,540,SpireRgb(0x05080f,.6f));
    DrawBack(P,A,TEXT("WARDROBE"),A.Hover==EKeys::P);
    const FVector2f Stand(172,400);
    P.Soft(Art.Glow,Stand+FVector2f(0,-120),FVector2f(480,520),SpireRgb(BladeTone[A.Draft[Blades]][0],.3f));
    P.Soft(Art.Streak,Stand+FVector2f(0,4),FVector2f(420,40),SpireRgb(BladeTone[A.Draft[Blades]][1],.8f));
    P.Soft(Art.Glow,Stand+FVector2f(0,6),FVector2f(260,34),SpireRgb(0x000000,.8f),0,false);
    // Mostly standing still, to be looked at; now and then a run and a cut.
    const float Loop=FMath::Fmod(Time,8.f);
    const ESpireClip Act=Loop<4?ESpireClip::Idle:Loop<6?ESpireClip::Run:Loop<6.5f?ESpireClip::SlashA:Loop<7?ESpireClip::SlashB:ESpireClip::Idle;
    const float Alpha=Loop<4?FMath::Frac(Loop):Loop<6?FMath::Frac((Loop-4)/.65f):Loop<6.5f?(Loop-6)/.5f:Loop<7?(Loop-6.5f)/.5f:FMath::Frac(Loop);
    P.Sprite(Art.Hero(SpireHero::Fashion,0,Act,Alpha),Stand,FLinearColor(1.1f,1.1f,1.1f,1),false,3.9f);
    if(WearNext>=0) P.Text(TEXT("SEWING..."),172,118,SpireRgb(Dull),1.6f,.5f);
    const FSpireRack& R=Racks[A.Rack];
    DrawKit(P,FSpireArt::Panel,336,84,604,376);
    for(int32 I=0;I<7;I++)
    {
        const FVector2f At=A.WearAt(0,I);
        const bool bOn=A.Rack==I;
        DrawKit(P,bOn?FSpireArt::TabOn:FSpireArt::Tab,At.X-40,At.Y-20,80,40,bOn||A.Hover==A.WearKey(0,I)?0xffffff:0xa8b4bc);
        P.Text(Racks[I].Name,At.X,At.Y-5,SpireRgb(bOn?0xffffff:Dull),1.3f,.5f);
    }
    for(int32 I=0;I<R.Many;I++)
    {
        const FVector2f At=A.WearAt(1,I);
        const bool bOn=A.Draft[A.Rack]==I, bLit=A.Hover==A.WearKey(1,I);
        const uint32 Tone=Rarity[R.Garbs[I].Rarity];
        if(bOn) P.Soft(Art.Glow,At,FVector2f(190,190),SpireRgb(Tone,.4f));
        P.Rect(At.X-44,At.Y-44,88,88,SpireRgb(bOn?0xffffff:bLit?Pale:Tone)); P.Fade(At.X-42,At.Y-42,84,84,SpireRgb(bOn?0x34506a:0x1c2c40),SpireRgb(0x0c1420));
        P.Rect(At.X-42,At.Y+38,84,4,SpireRgb(Tone));
        DrawGarb(P,A.Rack,I,I==A.Draft[A.Rack]||A.Rack<Mask?A.Draft[A.Rack+7]:0,At-FVector2f(0,2),72);
    }
    const FSpireGarb& Now=R.Garbs[A.Draft[A.Rack]];
    const float NameY=R.Many>6?342:A.Rack==Blades?342:262;
    P.Text(Now.Name,352,NameY,SpireRgb(Pale),2.3f);
    P.Text(RarityName[Now.Rarity],352,NameY+24,SpireRgb(Rarity[Now.Rarity]),1.5f);
    if((A.Rack==Hair||A.Rack==Lens)&&A.Draft[Mask]) P.Text(TEXT("COVERED BY YOUR MASK. PICK ONE TO TAKE THE MASK OFF."),352,NameY+46,SpireRgb(Gold),1.4f);
    if(A.Rack==Blades)
    {
        // The marks the pair leaves on foes: a diamond for the front hand, a crescent for the back.
        const uint32* Q=BladeTone[A.Draft[Blades]];
        const FVector2f C(364,410);
        for(const float S:{-1.f,1.f}) { P.Line(C-FVector2f(0,9*S),C+FVector2f(7,0),4,4,SpireRgb(Q[0]),SpireRgb(Q[0])); P.Line(C-FVector2f(0,9*S),C-FVector2f(7,0),4,4,SpireRgb(Q[0]),SpireRgb(Q[0])); }
        P.Text(TEXT("FRONT DAGGER'S MARK"),384,404,SpireRgb(Dull),1.4f);
        P.Arc(FVector2f(624,410),9,5,40,320,1,SpireRgb(Q[1]),SpireRgb(0xffffff),1); P.Text(TEXT("BACK DAGGER'S MARK"),644,404,SpireRgb(Dull),1.4f);
    }
    if(const int32 Many=A.WearMany(2))
    {
        P.Text(TEXT("COLOR"),352,382,SpireRgb(Gold),1.5f);
        for(int32 I=0;I<Many;I++)
        {
            const FVector2f At=A.WearAt(2,I);
            const uint32* Q=Dye(A.Rack,A.Draft[A.Rack],I);
            const bool bOn=A.Draft[A.Rack+7]==I;
            P.Rect(At.X-27,At.Y-21,54,42,SpireRgb(bOn?0xffffff:A.Hover==A.WearKey(2,I)?Pale:0x3a4a58)); P.Rect(At.X-24,At.Y-18,48,36,SpireRgb(0x0a121e));
            P.Rect(At.X-22,At.Y-16,30,32,SpireRgb(Q[0])); P.Rect(At.X+8,At.Y-16,14,32,SpireRgb(Q[1]));
        }
    }
    DrawButton(P,A.WearRandom,FVector2f(78,26),A.bTouch?TEXT("RANDOMIZE"):A.bPad?TEXT("TR  RANDOM"):TEXT("R  RANDOM"),0xffb0e8,A.Hover==EKeys::R,true,1.6f);
    DrawButton(P,A.WearSave,FVector2f(78,26),A.Saved?TEXT("SAVED"):A.bTouch?TEXT("SAVE LOOK"):A.bPad?TEXT("CROSS  SAVE"):TEXT("ENTER  SAVE"),Mint,true,true,1.6f);
    if(!A.bTouch||A.bPad) P.Text(A.bPad?TEXT("UP / DOWN  CATEGORY     LEFT / RIGHT  PIECE     SQUARE  COLOR"):TEXT("W / S  CATEGORY     A / D  PIECE     Q  COLOR"),638,486,SpireRgb(Dull),1.4f,.5f);
}
