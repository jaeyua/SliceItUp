#include "Spire.h"
#include "SpirePaint.h"

// How blessings look: the cards, the row of what is held, and what they do to the people they touch.

namespace
{
    constexpr uint32 Ink=0x070d18, Pale=0xf2ead2, Gold=0xf4b73c, Mint=0x7dffe0, Dull=0x9fb4b4;
}

float ASpireHUD::DrawWrapped(FSpirePainter& P,const FString& S,float X,float Y,float Wide,float Scale,uint32 Tone,uint32 Digits,float Alpha,float Align)
{
    const int32 Most=FMath::Max(1,FMath::FloorToInt(Wide/(6*Scale)));
    float Down=0;
    for(int32 From=0;From<S.Len();)
    {
        // As many whole words as fit.
        int32 To=FMath::Min(From+Most,S.Len());
        if(To<S.Len()) { int32 Cut=To; while(Cut>From&&S[Cut]!=TEXT(' ')) --Cut; if(Cut>From) To=Cut; }
        float At=X-(To-From)*6*Scale*Align;
        for(int32 I=From;I<To;)
        {
            int32 End=I;
            bool bDigit=false;
            while(End<To&&S[End]!=TEXT(' ')) { bDigit|=S[End]>=TEXT('0')&&S[End]<=TEXT('9'); ++End; }
            if(End>I) P.Text(S.Mid(I,End-I),At,Y+Down,SpireRgb(bDigit?Digits:Tone,Alpha),Scale);
            At+=(End-I+1)*6*Scale; I=End+1;
        }
        From=To; while(From<S.Len()&&S[From]==TEXT(' ')) ++From;
        Down+=9.6f*Scale;
    }
    return Down;
}
void ASpireHUD::DrawBoonIcon(FSpirePainter& P,int32 Id,FVector2f At,float Size,float Alpha,float Time)
{
    const FSpireBoonInfo& B=SpireBoonInfo(Id);
    const uint32 Tone=SpireFamilyInfo(B.Family).Tone, Second=SpireFamilyInfo(B.Other<0?B.Family:B.Other).Tone;
    if(const FSpireFrame* Own=Id<SpireBoon::Hotfix?Art.Ui(FSpireArt::UiBoon,Id):nullptr)
    {
        // Small ones sit on a dark disc so they read against anything.
        if(Size<40) { P.Soft(Art.Disc,At,FVector2f(Size,Size)*1.12f,SpireRgb(0x0a1420,.85f*Alpha),0,false); P.Soft(Art.Hoop,At,FVector2f(Size,Size)*1.18f,SpireRgb(SpireRarityInfo(B.Rarity).Tone,.8f*Alpha),0,false); }
        P.Sprite(*Own,At,FLinearColor(1,1,1,Alpha),false,Size/(Size<40?56.f:48.f));
        return;
    }
    P.Soft(Art.Disc,At,FVector2f(Size,Size),SpireRgb(0x0a1420,.95f*Alpha),0,false);
    P.Soft(Art.Glow,At,FVector2f(Size,Size)*.95f,SpireRgb(Tone,.55f*Alpha));
    auto Dot=[&](float X,float Y,float R,uint32 C){ P.Soft(Art.Disc,At+FVector2f(X,Y)*Size,FVector2f(R,R)*Size,SpireRgb(C,Alpha),0,false); };
    auto Cut=[&](float X0,float Y0,float X1,float Y1,float W0,float W1,uint32 C){ P.Line(At+FVector2f(X0,Y0)*Size,At+FVector2f(X1,Y1)*Size,W0*Size,W1*Size,SpireRgb(C,Alpha),SpireRgb(C,Alpha)); };
    // A sign per family, with one, two or three marks for its place in it.
    switch(B.Family)
    {
    case SpireBoon::Bleed: Dot(0,.08f,.34f,Tone); Cut(0,-.3f,0,.04f,.02f,.27f,Tone); Dot(-.06f,.1f,.1f,0xffd0d0); break;
    case SpireBoon::Fire: Dot(0,.12f,.36f,Tone); Cut(.02f,-.32f,0,.08f,.02f,.3f,Tone); Cut(-.16f,-.1f,-.1f,.12f,.02f,.16f,Tone); Dot(0,.17f,.2f,0xffe08a); break;
    case SpireBoon::Storm: Cut(.12f,-.32f,-.1f,.03f,.07f,.1f,Tone); Cut(-.1f,.02f,.12f,-.02f,.09f,.09f,0xffffff); Cut(.12f,-.03f,-.1f,.33f,.1f,.02f,Tone); break;
    case SpireBoon::Frost: for(int32 I=0;I<3;I++) { const float K=I*1.047f; Cut(-FMath::Cos(K)*.3f,-FMath::Sin(K)*.3f,FMath::Cos(K)*.3f,FMath::Sin(K)*.3f,.055f,.055f,Tone); } Dot(0,0,.16f,0xffffff); break;
    case SpireBoon::Venom: Dot(0,.06f,.4f,Tone); Dot(-.07f,.02f,.11f,0x16240a); Dot(.08f,.02f,.11f,0x16240a); Cut(0,-.32f,0,-.1f,.07f,.07f,0xd8f0b0); break;
    case SpireBoon::Swift: for(int32 I=0;I<3;I++) Cut(-.26f+I*.04f,-.16f+I*.16f,.2f+I*.04f,-.16f+I*.16f,.02f,.09f,I==1?0xffffff:Tone); break;
    case SpireBoon::Guard: Cut(0,-.28f,0,.05f,.42f,.4f,Tone); Cut(0,.05f,0,.32f,.4f,.02f,Tone); Cut(0,-.2f,0,.22f,.07f,.04f,0xfff6d0); break;
    case SpireBoon::Patch: Cut(-.12f,-.17f,-.28f,0,.06f,.06f,Tone); Cut(-.28f,0,-.12f,.17f,.06f,.06f,Tone); Cut(.12f,-.17f,.28f,0,.06f,.06f,Tone); Cut(.28f,0,.12f,.17f,.06f,.06f,Tone); Cut(.06f,-.2f,-.06f,.2f,.05f,.05f,0xffffff); break;
    default: Dot(-.1f,-.07f,.25f,Tone); Dot(.1f,-.07f,.25f,Tone); Cut(0,-.03f,0,.29f,.38f,.02f,Tone); Dot(-.12f,-.1f,.08f,0xffffff); break;
    }
    const int32 Marks=B.Family==SpireBoon::Patch||B.Rarity>=SpireBoon::Legendary?0:Id%4;
    for(int32 I=0;I<Marks;I++) Dot((I-(Marks-1)*.5f)*.13f,.4f,.07f,0xffffff);
    if(B.Rarity>=SpireBoon::Legendary) for(int32 I=0;I<5;I++)
    {
        const float K=Time*.8f+I*1.2566f;
        P.Soft(Art.Star,At+FVector2f(FMath::Cos(K),FMath::Sin(K))*Size*.46f,FVector2f(1,1)*Size*.3f,SpireRgb(I%2?Second:SpireRarityInfo(B.Rarity).Tone,Alpha));
    }
    P.Soft(Art.Hoop,At,FVector2f(Size,Size)*1.03f,SpireRgb(SpireRarityInfo(B.Rarity).Tone,Alpha),0,false);
}
void ASpireHUD::DrawCard(FSpirePainter& P,const ASpireController& A,int32 Id,int32 Level,int32 Opens,FVector2f At,float Size,float Alpha,bool bLit,float Time)
{
    const FSpireBoonInfo& B=SpireBoonInfo(Id);
    const FSpireFamilyInfo& Kin=SpireFamilyInfo(B.Family);
    const FSpireRarityInfo& Grade=SpireRarityInfo(B.Rarity);
    const float W=A.CardW*Size, H=A.CardH*Size, X=At.X-W*.5f, Y=At.Y-H*.5f;
    const bool bGrand=B.Rarity>=SpireBoon::Epic;
    if(bLit||bGrand) P.Soft(Art.Glow,At,FVector2f(W*1.5f,H*1.35f),SpireRgb(Grade.Tone,((bLit?.34f:.12f)+.05f*FMath::Sin(Time*3))*Alpha));
    const int32 Face=FMath::Min(B.Rarity,int32(SpireBoon::Fusion));
    const FSpireFrame* Frame=Art.Ui(FSpireArt::UiCard,Face);
    if(Frame)
    {
        const float T=FSpireArt::Texel*Size;
        P.Sprite(*Frame,At,FLinearColor(1,1,1,Alpha),false,T);
        P.Soft(Art.Glow,FVector2f(At.X,Y+93*Size),FVector2f(190,190)*Size,SpireRgb(Kin.Tone,.35f*Alpha));
        const float Shine=(bLit?.75f:bGrand?.4f:.15f)*(1+.2f*FMath::Sin(Time*3))*Alpha;
        P.Sprite(*Art.Ui(FSpireArt::UiCardGlow,Face),At,FLinearColor(Shine,Shine,Shine,1),false,T,0,true);
    }
    else
    {
        P.Rect(X-3,Y-3,W+6,H+6,SpireRgb(Grade.Tone,Alpha)); P.Rect(X,Y,W,H,SpireRgb(Ink,Alpha));
        P.Fade(X+4*Size,Y+4*Size,W-8*Size,H*.5f,SpireRgb(Kin.Tone,.3f*Alpha),SpireRgb(Kin.Tone,.02f*Alpha));
    }
    if(bGrand)
    {
        // Sparks climb the edges of the better ones.
        for(int32 I=0;I<10;I++)
        {
            const float K=FMath::Frac(Time*(.16f+.02f*(I%4))+I*.37f);
            P.Soft(Art.Star,FVector2f(I%2?X+W-10:X+10,Y+H*(1-K)),FVector2f(22,22)*(1-K*.6f),SpireRgb(Grade.Tone,FMath::Sin(K*3.14f)*.9f*Alpha));
        }
    }
    DrawBoonIcon(P,Id,FVector2f(At.X,Y+93*Size),72*Size,Alpha,Time);
    const float Fit=FMath::Min(2.3f,(A.CardW-62)/(6*FString(B.Name).Len()));
    P.Text(B.Name,At.X,Y+160*Size,SpireRgb(0xffffff,Alpha),Fit*Size,.5f);
    P.Text(FString::Printf(TEXT("%s %s"),Grade.Name,B.Other<0?Kin.Name:TEXT("COMBO")),At.X,Y+182*Size,SpireRgb(Kin.Tone,Alpha),1.35f*Size,.5f);
    DrawWrapped(P,A.BoonText(Id,Level),At.X,Y+203*Size,W-66*Size,1.5f*Size,Pale,Gold,Alpha,.5f);
    // How it fits what is already held.
    float Foot=Y+H-40*Size;
    if(B.Levels>1)
    {
        const FString Now=Level>1?FString::Printf(TEXT("LEVEL %d TO %d"),Level-1,Level):FString(TEXT("NEW"));
        P.Text(Now,At.X,Foot-4*Size,SpireRgb(Level>1?Mint:Dull,Alpha),1.35f*Size,.5f);
        for(int32 I=0;I<B.Levels;I++) P.Rect(At.X+(I-(B.Levels-1)*.5f)*20*Size-8*Size,Foot-14*Size,16*Size,4*Size,SpireRgb(I<Level-1?Kin.Tone:I==Level-1?0xffffff:0x2a3640,Alpha));
        Foot-=32*Size;
    }
    else Foot-=8*Size;
    if(Opens>=0) { P.Text(FString::Printf(TEXT("UNLOCKS %s"),SpireBoonInfo(Opens).Name),At.X,Foot,SpireRgb(Mint,Alpha),1.3f*Size,.5f); Foot-=15*Size; }
    const TArray<int32> Kinfolk=A.WorksWith(Id);
    if(Kinfolk.Num())
    {
        P.Text(TEXT("WORKS WITH"),X+42*Size,Foot,SpireRgb(Dull,Alpha),1.3f*Size);
        for(int32 I=0;I<FMath::Min(5,Kinfolk.Num());I++) DrawBoonIcon(P,Kinfolk[I],FVector2f(X+(136+I*22)*Size,Foot+5*Size),22*Size,Alpha,Time);
    }
}
void ASpireHUD::DrawCards(FSpirePainter& P,const ASpireController& A,float Time)
{
    const float In=FMath::Min(1.f,A.Shown/.25f), Out=A.Taken>=0?FMath::Clamp((A.Taking-.28f)/.27f,0.f,1.f):0.f;
    P.Rect(-130,0,1220,540,SpireRgb(0x04060c,.8f*In*(1-Out)));
    P.Soft(Art.Streak,FVector2f(480,44),FVector2f(900,110),SpireRgb(Gold,.3f*In*(1-Out)));
    P.Text(A.bPatching?TEXT("PATCH NOTES: CHANGE ONE RULE"):TEXT("CHOOSE A BLESSING"),480,26,SpireRgb(Gold,In*(1-Out)),3.6f,.5f);
    for(int32 I=0;I<A.Cards.Num();I++)
    {
        const int32 Id=A.Cards[I];
        // They rise one after another; the chosen one swells while the others sink away.
        const float K=FMath::Clamp((A.Shown-I*.09f)/.3f,0.f,1.f), Ease=1-(1-K)*(1-K)*(1-K);
        const bool bMine=A.Taken==I, bLit=A.Line==I&&A.Taken<0;
        const float Gone=A.Taken>=0&&!bMine?FMath::Clamp(A.Taking/.2f,0.f,1.f):0.f;
        const FVector2f At=A.CardAt(I)+FVector2f(0,(1-Ease)*170+Gone*60-(bLit?6.f:0.f));
        const float Alpha=Ease*(1-Gone)*(1-Out);
        if(Alpha<=.01f) continue;
        const float Size=1+(bMine?.07f*FMath::Sin(FMath::Min(1.f,A.Taking/.3f)*3.14f*.5f):bLit?.015f:0.f);
        DrawCard(P,A,Id,A.Boons[Id]+1,A.CardOpens.IsValidIndex(I)?A.CardOpens[I]:-1,At,Size,Alpha,bLit||bMine,Time);
        if(bMine)
        {
            const uint32 Tone=SpireRarityInfo(SpireBoonInfo(Id).Rarity).Tone;
            const float B=FMath::Min(1.f,A.Taking/.4f);
            P.Soft(Art.Ring,At,FVector2f(1,1)*(200+B*700),SpireRgb(Tone,1-B)); P.Soft(Art.Glow,At,FVector2f(700,700),SpireRgb(Tone,.6f*(1-B)));
            for(int32 J=0;J<16;J++) { const float Q=J*.3927f; P.Soft(Art.Star,At+FVector2f(FMath::Cos(Q)*(140+B*260),FMath::Sin(Q)*(170+B*230)),FVector2f(44,44)*(1-B*.6f),SpireRgb(Tone,1-B)); }
        }
    }
    if(A.Taken>=0) return;
    const bool bMouse=!A.bTouch&&!A.bPad;
    auto Button=[&](FVector2f At,FVector2f Half,const FString& Name,bool bCan,bool bLit,uint32 Tone)
    {
        P.Rect(At.X-Half.X-1.5f,At.Y-Half.Y-1.5f,Half.X*2+3,Half.Y*2+3,SpireRgb(bLit?Tone:0x33424f,In));
        P.Fade(At.X-Half.X,At.Y-Half.Y,Half.X*2,Half.Y*2,SpireRgb(bLit?0x20445a:0x142230,In),SpireRgb(0x0a121e,In));
        P.Text(Name,At.X,At.Y-8,SpireRgb(bCan?Tone:0x5a6874,In),1.7f,.5f);
    };
    Button({300,478},{116,25},FString::Printf(TEXT("%sSWAP CARDS (%d)"),bMouse?TEXT("R  "):A.bPad?TEXT("SQ  "):TEXT(""),A.Swaps()),A.Swaps()>0,A.Hover==EKeys::R&&A.Swaps()>0,Mint);
    Button({660,478},{116,25},FString::Printf(TEXT("%s%d GOLD INSTEAD"),bMouse?TEXT("G  "):A.bPad?TEXT("TR  "):TEXT(""),A.SkipGold()),true,A.Hover==EKeys::G,Gold);
    if(A.bTouch&&!A.bPad) { if(A.Line>=0) Button({480,478},{58,25},TEXT("TAKE"),true,true,0xffffff); else P.Text(TEXT("TAP A CARD"),480,470,SpireRgb(Dull,In),1.5f,.5f); }
    else P.Text(A.bPad?TEXT("CROSS TAKE"):TEXT("ENTER TAKE"),480,471,SpireRgb(Dull,In),1.4f,.5f);
}
void ASpireHUD::DrawBuild(FSpirePainter& P,const ASpireController& A,float Time)
{
    // Everything held, in a row under the bars.
    const float X0=A.bTouch&&!A.bPad?88.f:36.f;
    for(int32 I=0;I<A.Order.Num();I++)
    {
        const int32 Id=A.Order[I];
        const FVector2f At(X0+(I%12)*25,92.f+(I/12)*27);
        const bool bRest=Id==SpireBoon::PaperArmour&&A.ArmourWait;
        DrawBoonIcon(P,Id,At,23,bRest?.35f:.92f,Time);
        for(int32 K=0;K<A.Boons[Id]&&SpireBoonInfo(Id).Levels>1;K++) P.Rect(At.X-7+K*5,At.Y+12,4,2,SpireRgb(0xffffff,.9f));
    }
    float X=26;
    auto Tag=[&](const FString& S,uint32 Tone){ P.Text(S,X,64,SpireRgb(Tone),1.3f); X+=S.Len()*7.8f+14; };
    if(A.Hero()==SpireHero::Bastian||A.Hero()==SpireHero::Tamsin) X=168;
    if(A.Hero()==SpireHero::Fashion) X=230;
    if(A.Whetted) Tag(FString::Printf(TEXT("SHARP +%d%%"),A.Whetted*10),0xffd8a0);
    if(A.TonicLeft) Tag(TEXT("TONIC +30%"),0xff9ac0);
    if(A.SkipTime) Tag(FString::Printf(TEXT("SKIP +%d%%"),A.SkipBonus),Mint);
    if(A.Judged) Tag(TEXT("JUDGEMENT"),0xffd45e);
    if(A.Keys) Tag(FString::Printf(TEXT("KEYS %d"),A.Keys),Gold);
}
void ASpireHUD::DrawAfflicted(FSpirePainter& P,const FSpireEnemy& E,const FSpireFrame& F,FVector2f At,float Head,float Size,float Time)
{
    if(E.HP<=0) return;
    const float Tall=E.Kind==3?66.f:30.f;
    if(E.Ice)
    {
        // Under ice: pale blue, with a few hard facets around the feet.
        P.Sprite(F,At,SpireRgb(0x8ad8ff,.8f),E.Face<0,Size,0,E.Look<SpireRealm::Nursery||E.bTwin);
        P.Soft(Art.Glow,At+FVector2f(0,-Tall),FVector2f(Tall*3.4f,Tall*4),SpireRgb(0x9adcff,.4f));
        for(int32 I=0;I<5;I++) { const float X=At.X+(I-2)*Tall*.45f, H=Tall*(.5f+.35f*FMath::Abs(FMath::Sin(I*2.1f+E.Max))); P.Line({X+(I-2)*3.f,E.Y-H},{X,E.Y+2},1,11,SpireRgb(0xf4fdff,.95f),SpireRgb(0x7cc8f0,.75f)); }
    }
    else if(E.Chill) P.Soft(Art.Glow,At+FVector2f(0,-Tall*.4f),FVector2f(Tall*2.6f,Tall*1.6f),SpireRgb(0x8ad0ff,.1f+.07f*E.Chill));
    if(E.Burn) for(int32 I=0;I<4;I++)
    {
        const float K=FMath::Frac(Time*1.7f+I*.27f);
        P.Soft(Art.Glow,At+FVector2f(FMath::Sin(I*2.4f+Time*3)*Tall*.5f,-K*Tall*1.9f),FVector2f(1,1.5f)*(Tall*1.1f*(1-K*.7f)),SpireRgb(K<.4f?0xffc050:0xff5a1a,.75f*(1-K)));
    }
    if(E.Venom) P.Soft(Art.Glow,At+FVector2f(0,-Tall),FVector2f(Tall*2.4f,Tall*2.8f),SpireRgb(0x6ab020,.16f+.02f*FMath::Min(12,E.Venom)));
    // Counts over the head, only for what is there.
    struct FMark { int32 N; uint32 Tone; };
    const FMark Marks[]={{E.Bleed,0xff4a55},{E.Burn?1:0,0xff9a3a},{E.Chill,0xbfeaff},{E.Venom,0x9adf4a}};
    int32 Some=0;
    for(const FMark& M:Marks) Some+=M.N>0;
    float X=At.X-(Some-1)*12.f;
    for(const FMark& M:Marks) if(M.N)
    {
        P.Soft(Art.Disc,{X,Head-9},FVector2f(19,19),SpireRgb(0x05080f,.85f),0,false); P.Soft(Art.Hoop,{X,Head-9},FVector2f(19,19),SpireRgb(M.Tone),0,false);
        if(M.N>1||M.Tone!=0xff9a3a) P.Text(FString::FromInt(M.N),X+.6f,Head-14,SpireRgb(M.Tone),1.2f,.5f); else P.Soft(Art.Disc,{X,Head-9},FVector2f(9,9),SpireRgb(M.Tone),0,false);
        X+=24;
    }
}
void ASpireHUD::DrawHaunts(FSpirePainter& P,const ASpireController& A,float Time)
{
    const FLinearColor Shade=SpireRgb(0x5affc8);
    for(const FSpireHaunt& H:A.Haunts)
    {
        if(H.Time<0) continue;
        if(H.Kind==0)
        {
            for(int32 I=0;I<4;I++)
            {
                const float K=FMath::Frac(Time*1.5f+I*.25f+H.Pos.X*.01f);
                P.Soft(Art.Glow,H.Pos+FVector2f((I-1.5f)*15,-4-K*26),FVector2f(30,42)*(1-K*.6f),SpireRgb(K<.4f?0xffc050:0xff5a1a,.8f*(1-K)));
            }
            continue;
        }
        const float K=H.Time<24?H.Time/24.f:1-(H.Time-24)/16.f;
        const FSpireFrame& F=Art.Hero(A.Hero(),A.WornSkin(A.Hero()),H.Time<24?ESpireClip::Guard:ESpireClip::SlashC,H.Time<24?0.f:FMath::Min(.99f,(H.Time-24)/16.f));
        P.Sprite(F,H.Pos+FVector2f(0,2),FLinearColor(Shade.R,Shade.G,Shade.B,.7f*K),H.Face<0,FSpireArt::Texel,0,true);
    }
    if(A.Boons[SpireBoon::SundaySun])
    {
        const FVector2f S=A.SunAt();
        P.Soft(Art.Glow,S,FVector2f(120,120),SpireRgb(0xff9a2a,.7f)); P.Soft(Art.Star,S,FVector2f(90,90),SpireRgb(0xffe08a,.9f),Time*1.5f); P.Soft(Art.Disc,S,FVector2f(24,24),SpireRgb(0xfff4c0),0,false);
    }
    if(A.Boons[SpireBoon::PaperArmour]&&!A.ArmourWait) P.Soft(Art.Ring,FVector2f(A.X,A.Y-30),FVector2f(92,104),SpireRgb(0xfff0d0,.35f+.1f*FMath::Sin(Time*3)));
    if(A.bDouble) P.Soft(Art.Star,FVector2f(A.X,A.Y-30),FVector2f(130,130),SpireRgb(0x6affd0,.6f),Time*2);
}
