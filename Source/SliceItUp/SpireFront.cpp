#include "Spire.h"
#include "SpirePaint.h"

// Between runs: the front page, choosing a hero, the item shop's input, and the gallery with everyone's story.

namespace
{
    constexpr uint32 Pale=0xf2ead2, Gold=0xf4b73c, Mint=0x7dffe0, Dull=0x9fb4b4;
}

void ASpireController::UpdateHub(float DeltaSeconds)
{
    const FKey Number[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
    auto Press=[this](FKey Key){ return KeyPressed(Key); };
    auto Click=[this](float Pitch=1.f){ Sfx(ESpireSound::Select,Cam+480,1,Pitch); };
    // Let the last blow settle behind the menu.
    Clock+=FMath::Min(DeltaSeconds,.1f);
    while(Clock>=1.f/60) { Clock-=1.f/60; ++Ending; StepEffects(); }

    const int32 Turn=int32(Press(EKeys::D)||Press(EKeys::Right))-int32(Press(EKeys::A)||Press(EKeys::Left));
    auto Next=[&]{ NextHero(Turn); Look=0; Click(); };
    if(bShop)
    {
        if(Press(EKeys::E)||Press(EKeys::P)) { bShop=false; Line=ToShop; Click(.9f); return; }
        if(Press(EKeys::Q)) { ShopPage=(ShopPage+1)%ShopPages; Pick=0; if(ShopPage==ShopArms) ShowArm(FMath::Max(0,ArmOf(Hero()))); Click(1.2f); }
        for(int32 I=0;I<ShopPages;I++) if(Press(ShopKey(I))) { ShopPage=I; Pick=0; if(I==ShopArms) ShowArm(FMath::Max(0,ArmOf(Hero()))); Click(1.2f); }
        if(ArmRefused) --ArmRefused;
        if(ShopPage==ShopArms)
        {
            for(int32 I=0;I<ShopMany();I++) if(Press(TrailKey(I))) PickArm(I);
            if(Turn) { Next(); ShowArm(FMath::Max(0,ArmOf(Hero()))); }
        }
        else if(ShopPage) { for(int32 I=0;I<SpireTrailCount;I++) if(Press(TrailKey(I))) { PickTrail(I); Click(); } }
        else
        {
            for(int32 I=0;I<SpireLooks(Hero());I++) if(Press(Number[I])) { PickSkin(I); Click(); }
            if(Turn) Next();
        }
        if(Press(EKeys::Enter)) { AskPerks(); Click(.7f); }
        return;
    }
    if(Screen==FrontPage)
    {
        const int32 Before=Line;
        const int32 Down=int32(Press(EKeys::S)||Press(EKeys::Down))-int32(Press(EKeys::W)||Press(EKeys::Up));
        if(Down) Line=(Line+Down+FrontRows)%FrontRows;
        if(Line==ToResume&&!Holding()) Line=Down>0?ToPlay:ToSettings;
        int32 Chosen=-1;
        for(int32 I=0;I<FrontRows;I++)
        {
            if(Hover==Number[I]&&Hover!=HoverWas) Line=I;
            if(I==ToResume&&!Holding()) continue;
            if(Press(Number[I])) { Line=I; Chosen=I; }
        }
        if(Line==ToResume&&!Holding()) Line=ToPlay;
        HoverWas=Hover;
        if(Press(EKeys::Enter)||Press(EKeys::SpaceBar)) Chosen=Line;
        if(Line!=Before&&Chosen<0) Sfx(ESpireSound::Select,Cam+480,.5f,1.3f);
        if(Chosen<0) return;
        Click(Chosen==ToPlay?.8f:1.f);
        if(Chosen==ToResume) { Resume(); return; }
        if(Chosen==ToPlay) Screen=SelectPage;
        if(Chosen==ToGallery) { Screen=GalleryPage; Look=WornSkin(Hero()); }
        if(Chosen==ToShop) bShop=true;
        if(Chosen==ToSettings) { SetTab=SetLine=0; Drag=-1; }
        return;
    }
    if(Screen==StylePage) { UpdateWardrobe(); return; }
    if(Press(EKeys::P)) { Line=Screen==GalleryPage?ToGallery:ToPlay; Screen=FrontPage; Click(.9f); return; }
    const TArray<int32> Here=Roster(SpireClassOf(Hero()));
    for(int32 I=0;I<Here.Num()&&I<8;I++) if(Press(Number[I])) { Profile->Hero=Here[I]; Look=WornSkin(Here[I]); Click(); }
    for(int32 I=0;I<SpireClassCount;I++) if(Press(ClassKey(I))||(Press(EKeys::Q)&&I==(SpireClassOf(Hero())+1)%SpireClassCount)) { Profile->Hero=Roster(I)[0]; Look=WornSkin(Hero()); Click(1.2f); break; }
    if(Turn) { Next(); Look=WornSkin(Hero()); }
    if(Screen==GalleryPage)
    {
        if(Press(EKeys::H)||Press(EKeys::Enter)) { Look=(Look+1)%(SpireLooks(Hero())+1); Click(1.2f); }
        if(Press(EKeys::E)) { bMoves=!bMoves; Click(1.1f); }
        return;
    }
    if(Press(EKeys::E)) { bShop=true; Click(); return; }
    if(Press(EKeys::R)&&Hero()==SpireHero::Fashion) { OpenWardrobe(); Click(1.2f); return; }
    auto Buy=[this](int32& Level)
    {
        const int32 Cost=UpgradeCost(Level);
        if(Profile->Bank>=Cost) { Profile->Bank-=Cost; ++Level; Save(); Sfx(ESpireSound::Buy,Cam+480); }
    };
    if(Press(EKeys::H)) Buy(Profile->Health);
    if(Press(EKeys::G)) Buy(Profile->Power);
    if(Press(EKeys::Enter)) { AskPerks(); Click(.7f); }
}

void ASpireHUD::DrawKit(FSpirePainter& P,int32 Piece,float X,float Y,float W,float H,uint32 Tint,float Alpha)
{
    if(const FSpireFrame* F=Art.Ui(FSpireArt::UiKit,Piece)) { P.Nine(*F,Art.KitInset(Piece),X,Y,W,H,SpireRgb(Tint,Alpha)); return; }
    P.Rect(X,Y,W,H,SpireRgb(0x35506a,Alpha)); P.Fade(X+2,Y+2,W-4,H-4,SpireRgb(0x16283a,Alpha),SpireRgb(0x0a121e,Alpha));
}
void ASpireHUD::DrawSign(FSpirePainter& P,int32 Group,int32 Index,FVector2f At,float Size,uint32 Tint,float Alpha)
{
    // Size is that of the whole cell, so that every sign of a group comes out alike.
    static const float Cells[]={48,1,1,48,32,48,1,48};
    if(const FSpireFrame* F=Art.Ui(Group,Index)) P.Sprite(*F,At,SpireRgb(Tint,Alpha),false,Size/(Group==FSpireArt::UiKit?float(F->W):Cells[Group]));
}
void ASpireHUD::DrawBack(FSpirePainter& P,const ASpireController& A,const TCHAR* Title,bool bLit)
{
    DrawKit(P,bLit?FSpireArt::ButtonHover:FSpireArt::Button,A.BackTop.X-A.BackHalf.X,A.BackTop.Y-A.BackHalf.Y,A.BackHalf.X*2,A.BackHalf.Y*2);
    DrawSign(P,FSpireArt::UiMenu,FSpireArt::Back,A.BackTop+FVector2f(-42,0),32);
    P.Text(TEXT("BACK"),A.BackTop.X-18,A.BackTop.Y-8,SpireRgb(0xffffff),2.2f);
    P.Text(Title,192,28,SpireRgb(Gold),4);
}
float ASpireHUD::DrawWrapped(FSpirePainter& P,const FString& Words,float X,float Y,float Wide,float Scale,uint32 Tone,float Gap)
{
    const int32 Most=FMath::Max(8,int32(Wide/(6*Scale)));
    int32 From=0;
    while(From<Words.Len())
    {
        int32 To=FMath::Min(Words.Len(),From+Most);
        if(To<Words.Len()) { int32 Cut=To; while(Cut>From&&Words[Cut]!=TEXT(' ')) --Cut; if(Cut>From) To=Cut; }
        P.Text(Words.Mid(From,To-From),X,Y,SpireRgb(Tone),Scale);
        Y+=Gap; From=To;
        while(From<Words.Len()&&Words[From]==TEXT(' ')) ++From;
    }
    return Y;
}

const TCHAR* SpireClassName(int32 Class)
{
    static const TCHAR* Names[SpireClassCount]={TEXT("VANGUARD"),TEXT("REAPER"),TEXT("CONDUCTOR"),TEXT("OMEN"),TEXT("THE CREATOR")};
    return Names[FMath::Clamp(Class,0,SpireClassCount-1)];
}
TArray<int32> ASpireController::Roster(int32 Class) const
{
    TArray<int32> Out;
    for(int32 I=0;I<SpireHero::Count;I++) if(SpireClassOf(I)==Class) Out.Add(I);
    return Out;
}
void ASpireController::NextHero(int32 Way)
{
    // Through one class and on into the next.
    TArray<int32> All;
    for(int32 C=0;C<SpireClassCount;C++) All.Append(Roster(C));
    for(int32 I=0;I<All.Num();I++) if(All[I]==Hero()) { Profile->Hero=All[(I+Way+All.Num())%All.Num()]; return; }
}
void ASpireHUD::DrawFrontPage(FSpirePainter& P,const ASpireController& A,float Time)
{
    // The scene stays bright; only the side with the words is shaded.
    for(int32 I=0;I<8;I++) P.Rect(-130.f+I*70,0,70,540,SpireRgb(0x05080f,.62f*(1-I/8.f)));
    P.Rect(-130,0,1220,540,SpireRgb(0x05080f,.12f));
    P.Soft(Art.Glow,FVector2f(680,448),FVector2f(240,26),SpireRgb(0x000000,.6f),0,false);
    P.Sprite(Art.Hero(A.Hero(),A.WornSkin(A.Hero()),ESpireClip::Run,FMath::Frac(Time*1.25f)),FVector2f(680,446),FLinearColor(1.06f,1.06f,1.06f,1),false,2.2f);
    P.Text(TEXT("SLICE"),42,54,SpireRgb(Pale),9); P.Text(TEXT("IT UP"),42,124,SpireRgb(Pale),9);
    // Now and then a blade of light crosses the name.
    const float Cut=FMath::Fmod(Time,5.f)/.45f;
    if(Cut<1) P.Line(FVector2f(30+Cut*300,196-Cut*90),FVector2f(30+FMath::Max(0.f,Cut-.35f)*300,196-FMath::Max(0.f,Cut-.35f)*90),5,1,SpireRgb(0xffffff),SpireRgb(Mint,.2f),true);
    P.Text(SpireRealmInfo(A.Title).Name,44,205,SpireRgb(SpireRealmInfo(A.Title).Tone),1.7f);
    const TCHAR* Names[]={TEXT("PLAY"),TEXT("HEROES"),TEXT("ITEM SHOP"),TEXT("SETTINGS"),TEXT("CONTINUE")};
    const int32 Signs[]={FSpireArt::Resume,FSpireArt::Help,FSpireArt::Coin,FSpireArt::Settings,FSpireArt::Resume};
    const bool bHeld=A.Holding();
    const int32 First=bHeld?int32(ASpireController::ToResume):0;
    const float Tall=bHeld?26.f:28.f;
    if(bHeld) Names[0]=TEXT("NEW RUN");
    for(int32 I=0;I<ASpireController::FrontRows;I++)
    {
        if(I==ASpireController::ToResume&&!bHeld) continue;
        const FVector2f At=A.FrontRow(I);
        const bool bOn=A.Line==I&&!A.bTouch||A.Line==I&&A.bPad;
        const float Out=bOn?6.f:0.f;
        if(bOn||I==First) P.Soft(Art.Glow,At,FVector2f(380,130),SpireRgb(Mint,I==First?.2f+.05f*FMath::Sin(Time*4):.2f));
        DrawKit(P,bOn||(I==First&&A.bTouch)?FSpireArt::ButtonHover:FSpireArt::Button,At.X-142+Out,At.Y-Tall,284,Tall*2);
        if(I==1) DrawSign(P,FSpireArt::UiClass,0,At+FVector2f(-108+Out,0),38); else DrawSign(P,FSpireArt::UiMenu,Signs[I],At+FVector2f(-108+Out,0),36);
        const bool bRun=I==ASpireController::ToResume;
        P.Text(Names[I],At.X-78+Out,At.Y-(bRun?17:9),SpireRgb(bOn||I==First?0xffffff:Pale),2.5f);
        if(bRun) P.Text(FString::Printf(TEXT("FLOOR %d WITH %s"),A.HeldFloor(),SpireHeroInfo(FMath::Clamp(A.Profile->Held[1],0,SpireHero::Count-1)).Name),At.X-78+Out,At.Y+7,SpireRgb(Mint),1.6f);
    }
    P.Sprite(Art.Icons[5],FVector2f(918,42),FLinearColor(1,1,1,1),false,1.4f);
    P.Text(FString::FromInt(A.Profile->Bank),898,34,SpireRgb(Gold),2.6f,1);
    if(!A.bTouch||A.bPad) P.Text(A.bPad?TEXT("CROSS  SELECT"):TEXT("W / S  CHOOSE     ENTER  SELECT     M  MUTE"),930,508,SpireRgb(Pale,.8f),1.5f,1);
}
