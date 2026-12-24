#include "Spire.h"
#include "SpirePaint.h"
#include "SpireSew.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "TextureResource.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

namespace
{
    constexpr float Ground=442, Tx=FSpireArt::Texel, Bay=256*FSpireArt::Texel;
    constexpr uint32 InkHex=0x070c16, MintHex=0x7dffe0, GoldHex=0xf5b83a, PaleHex=0xf2ead2, RedHex=0xe5343f;

    float Noise01(int32 N,int32 Seed)
    {
        return FMath::Frac(FMath::Abs(FMath::Sin(N*12.9898f+Seed*78.233f)*43758.5453f));
    }
    UTexture2D* MakeTexture(int32 Size,const TArray<FColor>& Data,TextureFilter Filter)
    {
        UTexture2D* T=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8);
        if(!T) return nullptr;
        T->Filter=Filter;
        T->SRGB=true;
        T->NeverStream=true;
        T->AddressX=T->AddressY=TA_Clamp;
        FTexture2DMipMap& Mip=T->GetPlatformData()->Mips[0];
        void* Out=Mip.BulkData.Lock(LOCK_READ_WRITE);
        FMemory::Memcpy(Out,Data.GetData(),Data.Num()*sizeof(FColor));
        Mip.BulkData.Unlock();
        T->UpdateResource();
        return T;
    }
}

bool ASpireHUD::Prepare()
{
    if(!PixelTexture||!SoftTexture||!SoftAddTexture)
    {
        Art.Bake();
        SheetTextures.SetNum(FSpireArt::SheetCount);
        PixelTexture=MakeTexture(FSpireArt::PixelSize,Art.Pixel,TF_Nearest);
        SoftTexture=MakeTexture(FSpireArt::SoftSize,Art.Soft,TF_Bilinear);
        // Additive canvas blending ignores alpha, so glows need their shape in the colour channels too.
        for(FColor& C:Art.Soft) C.R=C.G=C.B=C.A;
        SoftAddTexture=MakeTexture(FSpireArt::SoftSize,Art.Soft,TF_Bilinear);
        Art.Pixel.Empty();
        Art.Soft.Empty();
    }
    return PixelTexture&&SoftTexture&&SoftAddTexture&&PixelTexture->GetResource()&&SoftTexture->GetResource()&&SoftAddTexture->GetResource();
}

void ASpireHUD::Want(int32 Sheet)
{
    SheetSeen[Sheet]=ArmTurn;
    if(Art.bLoaded[Sheet]) SheetResources[Sheet]=SheetTextures[Sheet]->GetResource();
    else Fetch(Sheet,FSpireArt::SheetName(Sheet));
}
bool ASpireHUD::Fetch(int32 Sheet,const FString& Name)
{
    UTexture2D* T=nullptr;
#ifndef SPIRE_WEB
    if(Sheet==FSpireArt::WearSheet||Sheet==FSpireArt::WearSheet+1) T=SpireSewn(Name);
    else
#endif
    {
#ifndef SPIRE_WEB
        // Reading one takes a few hundredths of a second, so each picture on screen reads one at most. The rest are asked for again.
        if(SheetRead==ArmTurn) return false;
#endif
        const FString File=FPaths::ProjectContentDir()/TEXT("Art")/Name+TEXT(".png");
        if(!FPaths::FileExists(File)) return false;
        SheetRead=ArmTurn;
        T=FImageUtils::ImportFileAsTexture2D(File);
    }
    if(!T) return false;
    T->Filter=TF_Nearest;
    T->NeverStream=true;
    T->AddressX=T->AddressY=TA_Clamp;
    T->UpdateResource();
    SheetTextures[Sheet]=T;
    SheetResources[Sheet]=T->GetResource();
    Art.bLoaded[Sheet]=SheetResources[Sheet]!=nullptr;
    return Art.bLoaded[Sheet];
}

void ASpireHUD::Forget()
{
#ifndef SPIRE_WEB
    // What nobody asked for in half a minute leaves memory: a sheet takes eight megabytes. Weapons, outfits and the gallery's big pictures make room by themselves.
    if(ArmTurn%60) return;
    for(int32 I=0;I<FSpireArt::SheetCount;I++)
    {
        const bool bOwnRoom=I==FSpireArt::WearSheet||I==FSpireArt::WearSheet+1||(I>=FSpireArt::ArmSheet&&I<FSpireArt::PerkSheet)||(I>=FSpireArt::CardSheet&&I<FSpireArt::SawSheet);
        if(!Art.bLoaded[I]||bOwnRoom||ArmTurn-SheetSeen[I]<1800) continue;
        if(SheetTextures[I]) SheetTextures[I]->ReleaseResource();
        SheetTextures[I]=nullptr; SheetResources[I]=nullptr; Art.bLoaded[I]=false;
    }
#endif
}

void ASpireHUD::DrawSky(FSpirePainter& P,float Cam,float Time)
{
    P.Screen();
    P.Fade(-130,0,1220,190,SpireRgb(0x5b2350),SpireRgb(0xc8413f));
    P.Fade(-130,190,1220,200,SpireRgb(0xc8413f),SpireRgb(0xff9a4a));
    P.Rect(-130,390,1220,150,SpireRgb(0xff9a4a));
    const FVector2f Sun(610-Cam*.02f,250);
    P.Soft(Art.Glow,Sun,FVector2f(620,620),SpireRgb(0xffb35c,.55f));
    P.Soft(Art.Glow,Sun,FVector2f(210,210),SpireRgb(0xffe9b0,.95f));
    for(int32 I=0;I<7;I++)
    {
        const float X=FMath::Fmod(I*263+Time*(4+I%3)-Cam*.06f+9000,1400.f)-220;
        P.Sprite(Art.Clouds[I%3],FVector2f(X,120+Noise01(I,1)*190),SpireRgb(I%2?0xf0705a:0xffa268,.55f),I%2==0,2.2f);
    }
    const uint32 Tones[]={0xd9605a,0x9c3b56,0x59264a};
    for(int32 L=0;L<3;L++)
    {
        const float Step=210-L*14, Shift=Cam*(.1f+L*.1f);
        const int32 First=FMath::FloorToInt(Shift/Step)-1;
        for(int32 I=First;I<First+9;I++)
            P.Sprite(Art.Spires[((I*7+L*3)%4+4)%4],FVector2f(I*Step-Shift-60+Noise01(I,L)*70,470+Noise01(I,L+9)*50),SpireRgb(Tones[L]),false,1.5f+L*.35f);
        P.Fade(-130,300,1220,190,SpireRgb(0xff8a4c,0),SpireRgb(0xff8a4c,.42f));
    }
}

void ASpireHUD::DrawHills(FSpirePainter& P,const ASpireController& A,float Cam,float Time,bool bDistant)
{
    // Desks to the horizon under a wide afternoon sky.
    if(!Art.bLoaded[FSpireArt::HillSheet])
    {
        P.Fade(Cam-170,-30,1300,330,SpireRgb(0x7fa8bc),SpireRgb(0xf8ecc4)); P.Fade(Cam-170,300,1300,280,SpireRgb(0xb8c8a0),SpireRgb(0x7a9070));
        return;
    }
    const float Drift=Cam*.03f+Time*1.5f, Wide=960;
    for(int32 I=FMath::FloorToInt((Drift-180)/Wide);I<=FMath::FloorToInt((Drift+1140)/Wide);I++)
    {
        // Every other copy is mirrored, so the clouds always meet.
        const bool bBack=I&1;
        P.Sprite(Art.Hill(FSpireArt::HillSky),FVector2f(Cam-Drift+(bBack?I+1:I)*Wide,0),FLinearColor(1,1,1,1),bBack);
    }
    P.Fade(Cam-170,-40,1300,41,SpireRgb(0x7ea6ba),SpireRgb(0x7ea6ba));
    const FVector2f Sun(Cam+700-Cam*.02f,150);
    P.Soft(Art.Glow,Sun,FVector2f(700,620),SpireRgb(0xfff2c0,.3f));
    constexpr float Tile=768*Tx;
    for(int32 L=0;L<(bDistant?1:2);L++)
    {
        const float Shift=Cam*(L?.42f:.18f);
        for(int32 I=FMath::FloorToInt((Shift-180)/Tile);I<=FMath::FloorToInt((Shift+1140)/Tile);I++)
            P.Sprite(Art.Hill(L?FSpireArt::HillMid:FSpireArt::HillFar),FVector2f(Cam-Shift+I*Tile,L?-64.f:-88.f));
        P.Fade(Cam-170,Ground-190,1300,200,SpireRgb(0xfff4d0,0),SpireRgb(L?0x5a7060:0xe8e8c0,L?.55f:.3f));
    }
    // The shadows of clouds passing over.
    for(int32 I=0;I<3;I++)
        P.Soft(Art.Glow,FVector2f(Cam-200+FMath::Fmod(I*520+Time*16-Cam*.42f+90000,1500.f),Ground-70),FVector2f(560,120),SpireRgb(0x24443c,.35f),0,false);
}
void ASpireHUD::DrawFolk(FSpirePainter& P,const ASpireController& A,float Time)
{
    if(!Art.bLoaded[FSpireArt::HillSheet]) return;
    const FSpireEnemy* Boss=nullptr;
    for(const FSpireEnemy& E:A.Enemies) if(E.Look==2) Boss=&E;
    for(const FSpireSeal& S:A.Seals)
    {
        const float K=float(S.Time)/A.SealLength, Near=FMath::Min(1.f,float(S.Time)/A.SealFall);
        const bool bFell=S.Time>=A.SealFall;
        P.Soft(Art.Glow,S.Pos+FVector2f(0,-4),FVector2f(260,70),SpireRgb(bFell?0x50f0a8:0x10a870,.35f+.4f*Near));
        if(bFell) P.Fade(S.Pos.X-48,S.Pos.Y-560,96,560,SpireRgb(0x60ffb8,0),SpireRgb(0xc8ffe4,.65f*FMath::Max(0.f,1-(S.Time-A.SealFall)/18.f)));
        else P.Rect(S.Pos.X-64,S.Pos.Y-3,128*Near,3,SpireRgb(S.bFriendly?0x5cf0b0:0xff5a4a,.8f));
        P.Sprite(Art.Seal(K),S.Pos+FVector2f(0,2));
    }
    for(const FSpireFolk& F:A.Folk)
    {
        const int32 Frames=F.State==2?14:8;
        const float Alpha=F.State==2?FMath::Min(.999f,F.Time*13/60.f/Frames):FMath::Frac(F.Time*(F.State?10.f:8.f)/60/Frames);
        const float Fade=F.State==1?FMath::Clamp((110-F.Time)/30.f,0.f,1.f):1.f;
        // Freed, they run for home.
        const float Run=F.State==1?FMath::Max(0,F.Time-34)*2.6f:0;
        const FVector2f At(F.X-Run,ASpireController::Floor0+2);
        P.Soft(Art.Glow,At+FVector2f(0,1),FVector2f(52,12),SpireRgb(0x000000,.5f*Fade),0,false);
        if(F.State==0&&Boss)
        {
            // The thread to her sags, and light runs along it towards her.
            const FVector2f From=At+FVector2f(0,-42), To(FMath::Lerp(Boss->OldX,Boss->X,A.Between()),Boss->Y-(Boss->Down?24.f:92.f));
            const float Sag=FMath::Min(70.f,FMath::Abs(To.X-From.X)*.16f);
            const uint32 Hue=F.Thread>1?0x18c484:0xffc85a;
            FVector2f Last=From;
            for(int32 I=1;I<=12;I++)
            {
                const float Q=I/12.f;
                const FVector2f Next=From+(To-From)*Q+FVector2f(0,Sag*4*Q*(1-Q)+FMath::Sin(Time*5+I+F.X)*1.5f);
                P.Line(Last,Next,3.4f,3.4f,SpireRgb(0x0a4a38,.75f),SpireRgb(0x0a4a38,.75f)); P.Line(Last,Next,1.7f,1.7f,SpireRgb(Hue),SpireRgb(Hue));
                if(FMath::Abs(FMath::Frac(Time*.7f+F.X*.01f)-Q)<.06f) P.Soft(Art.Star,Next,FVector2f(46,46),SpireRgb(0xd8fff0),Time*4);
                Last=Next;
            }
            P.Soft(Art.Glow,From,FVector2f(64,64),SpireRgb(Hue,.6f));
            if(A.bMet&&!A.Intro&&A.Options.bTips&&FMath::Abs(A.X-F.X)<110) P.Text(TEXT("CUT THE THREAD"),F.X,ASpireController::Floor0-100,SpireRgb(PaleHex),1.6f,.5f);
        }
        P.Sprite(Art.Folk(F.Who,F.State,Alpha),At,FLinearColor(1.1f,1.1f,1.1f,Fade),F.State==1?Run>0:Boss&&Boss->X<F.X);
    }
}

void ASpireHUD::DrawHall(FSpirePainter& P,const ASpireController& A,float Cam,float Time,int32 Tier)
{
    const bool bOutside=A.Painted();
    if(Tier&&A.Phase!=ESpirePhase::Hub&&!(A.Layers&(Tier<0?1:2))) return;
    // One storey up, the same place is mostly sky.
    if(bOutside&&Tier<1) { if(A.bHills) DrawHills(P,A,Cam,Time,Tier<0); else DrawRealm(P,A,Cam,Time,Tier<0); if(Tier) return; }
    // Drawn in the storey's own coordinates: its floor is always at Ground.
    if(Tier<0)
    {
        // Rooftops: open sky, a broken parapet and rigging.
        const int32 From=FMath::FloorToInt((Cam-180)/Bay), To=FMath::FloorToInt((Cam+1140)/Bay);
        P.Fade(Cam-170,Ground-190,1300,194,SpireRgb(0x3a1838,0),SpireRgb(0x2a1430,.75f));
        for(int32 I=From;I<=To;I++)
        {
            const float X=I*Bay;
            for(int32 K=0;K<4;K++)
            {
                const float H=34+Noise01(I*4+K,60)*58, W=62+Noise01(I*4+K,61)*26, PX=X+K*Bay/4;
                P.Fade(PX,Ground-H,W,H+4,SpireRgb(0x54304e),SpireRgb(0x1c1428));
                P.Rect(PX,Ground-H,W,4,SpireRgb(0xc8705a,.8f));
                P.Rect(PX+W-3,Ground-H,3,H,SpireRgb(0x120c1c,.5f));
            }
            const float Pole=X+80+Noise01(I,62)*160;
            P.Rect(Pole,Ground-300,7,300,SpireRgb(0x241828)); P.Rect(Pole,Ground-300,2,300,SpireRgb(0xd0785a,.7f));
            for(int32 K=0;K<9;K++)
            {
                // A torn pennant rippling in the evening wind.
                const float Y0=Ground-292+FMath::Sin(Time*3+K*.7f+I)*K*1.1f, Y1=Ground-292+FMath::Sin(Time*3+(K+1)*.7f+I)*(K+1)*1.1f;
                P.Line(FVector2f(Pole+7+K*11,Y0+14),FVector2f(Pole+18+K*11,Y1+14),34-K*2.6f,31.4f-K*2.6f,SpireRgb(I%2?0x9c2e3c:0x2c7a78),SpireRgb(I%2?0xc84a44:0x44a498));
            }
            P.Sprite(Art.Lamp,FVector2f(Pole+4,Ground-96));
            P.Soft(Art.Glow,FVector2f(Pole+4,Ground-96),FVector2f(220,220),SpireRgb(0x1fbf96,.4f));
        }
        return;
    }
    if(Tier>0)
    {
        // Caves: cold stone, crystals that light themselves, slow drips.
        const int32 From=FMath::FloorToInt((Cam-180)/Bay), To=FMath::FloorToInt((Cam+1140)/Bay);
        P.Rect(Cam-170,-20,1300,Ground+30,SpireRgb(0x080c1c));
        for(int32 I=From;I<=To;I++) P.Sprite(Art.Walls[2],FVector2f(I*Bay,46),SpireRgb(0x5a5aa8));
        P.Fade(Cam-170,40,1300,Ground-30,SpireRgb(0x060818,.75f),SpireRgb(0x141040,.35f));
        for(int32 I=From*3;I<=To*3+3;I++)
        {
            const float X=I*Bay/3+Noise01(I,70)*70, H=26+Noise01(I,71)*64, Lean=(Noise01(I,72)-.5f)*34;
            const bool bRoof=I%3==0;
            const float Y=bRoof?74.f:Ground+4;
            const uint32 Hue=I%2?0x9a60ff:0x30c8ff;
            const FVector2f Root(X,Y), Tip(X+Lean,bRoof?Y+H:Y-H);
            for(int32 K=-1;K<=1;K++)
            {
                const FVector2f End=Root+(Tip-Root)*(K?.62f:1.f)+FVector2f(K*13,0);
                P.Line(Root+FVector2f(K*8,0),End,15.f-FMath::Abs(K)*4,0,SpireRgb(0x181440),SpireRgb(Hue));
                P.Line(Root+FVector2f(K*8+3,0),End,3,0,SpireRgb(Hue,.2f),SpireRgb(0xffffff,.9f));
            }
            P.Soft(Art.Glow,(Root+Tip)*.5f,FVector2f(190,190),SpireRgb(Hue,.32f+.06f*FMath::Sin(Time*1.4f+I)));
            const float Fall=FMath::Frac(Time*.45f+Noise01(I,73));
            P.Rect(X+40,80+Fall*Fall*(Ground-80),1.6f,7,SpireRgb(0x9ad8ff,.7f));
        }
        P.Fade(Cam-170,Ground-90,1300,94,SpireRgb(0x1a4aa0,0),SpireRgb(0x1a4aa0,.34f));
        return;
    }
    if(!bOutside)
    {
    const int32 First=FMath::FloorToInt((Cam-180)/Bay), Last=FMath::FloorToInt((Cam+1140)/Bay);
    auto Kind=[](int32 I){ const int32 K=((I%5)+5)%5; return K==0||K==3?0:K==1?1:K==4?1:2; };
    P.Rect(Cam-170,-20,1300,72,SpireRgb(0x070e17));
    for(int32 I=First;I<=Last;I++) P.Sprite(Art.Walls[Kind(I)],FVector2f(I*Bay,46));

    for(int32 I=First;I<=Last;I++)
    {
        const float X=I*Bay;
        // Sunlight falling through the windows onto the stone and floor.
        if(Kind(I)<2)
        {
            const FVector2f W(X+192,Kind(I)?215.f:223.f);
            P.Soft(Art.Glow,W,FVector2f(470,470),SpireRgb(0xff7a3c,.34f));
            P.Soft(Art.Glow,W,FVector2f(230,230),SpireRgb(0xffb070,.24f));
            const float Pulse=.10f+.02f*FMath::Sin(Time*.7f+I);
            const float HalfW=Kind(I)?56.f:66.f;
            for(int32 K=0;K<3;K++)
                P.Line(FVector2f(W.X+(K-1)*HalfW*.6f,W.Y-20),FVector2f(W.X-150+(K-1)*HalfW*1.1f,Ground+4),HalfW*.55f,HalfW*1.15f,SpireRgb(0xffb070,Pulse*1.3f),SpireRgb(0xff8a50,0),true);
            P.Soft(Art.Glow,FVector2f(W.X-140,Ground+4),FVector2f(330,60),SpireRgb(0xff9a5a,.3f));
        }
        else
        {
            P.Sprite(Art.Banner,FVector2f(X+92,150)); P.Sprite(Art.Banner,FVector2f(X+296,150));
        }
    }
    for(int32 I=First;I<=Last;I++)
    {
        const float X=I*Bay;
        // Timber scaffolding between bays.
        if(((I%2)+2)%2==0)
        {
            for(int32 K=0;K<3;K++) P.Sprite(Art.Scaffold,FVector2f(X,66+K*192));
            P.Tile(Art.Beam,FVector2f(X-60,104),0,128); P.Tile(Art.Beam,FVector2f(X+132,104),0,96);
        }
        else
        {
            const float Swing=FMath::Sin(Time*.8f+I*2)*3;
            for(int32 K=0;K<5+((I%3)+3)%3;K++) P.Sprite(Art.Chain,FVector2f(X+Swing*K*K*.06f,60+K*36));
        }
        for(int32 S=0;S<2;S++)
        {
            const FVector2f L(X+(S?322.f:62.f),238);
            const float F=.82f+.1f*FMath::Sin(Time*7+I*3+S)+.08f*FMath::Sin(Time*17+I+S*5);
            P.Sprite(Art.Lamp,L);
            P.Soft(Art.Glow,L,FVector2f(290,290),SpireRgb(0x1fbf96,.42f*F));
            P.Soft(Art.Glow,L,FVector2f(74,74),SpireRgb(0x9affdf,.75f*F));
            P.Soft(Art.Streak,L,FVector2f(150,20),SpireRgb(0x8effd8,.4f*F));
        }
    }
    // Dim the hall a little so fighters carry the brightest values.
    P.Rect(Cam-170,40,1300,Ground-30,SpireRgb(0x0a1020,.2f));
    P.Fade(Cam-170,Ground-120,1300,124,SpireRgb(0x0a2028,0),SpireRgb(0x0a2028,.62f));
    }

    if(A.Phase!=ESpirePhase::Hub)
    {
        DrawGates(P,A,Time);
    }
}

void ASpireHUD::DrawLift(FSpirePainter& P,const ASpireController& A,const FSpireLift& L,const FSpireShaft& S,float Time)
{
    // Oak, iron and rope: a hoist with a treadwheel on top and a stone weight on the far side.
    const uint32 Oak=0x7a4e30, Dark=0x3a2418, Pale=0xb07a48, Iron=0x3a444e, Hemp=0xc8a468;
    const float Y=L.OldY+(L.Y-L.OldY)*A.Between(), Mid=(S.A+S.B)*.5f, Head=L.Top-172;
    const FVector2f Wheel(Mid,Head+8);
    const float Turn=(Y-L.Top)*.022f;
    auto Plank=[&](FVector2f U,FVector2f V,float Wide)
    {
        P.Line(U,V,Wide+3,Wide+3,SpireRgb(0x140b08),SpireRgb(0x140b08));
        P.Line(U,V,Wide,Wide,SpireRgb(Oak),SpireRgb(Dark));
        const FVector2f D=(V-U).GetSafeNormal(), N(-D.Y*Wide*.28f,D.X*Wide*.28f);
        P.Line(U+N,V+N,Wide*.2f,Wide*.2f,SpireRgb(Pale,.7f),SpireRgb(Pale,.35f));
    };
    // Gallows over the upper floor.
    Plank(FVector2f(S.A-14,L.Top),FVector2f(S.A-14,Head-6),13); Plank(FVector2f(S.B+14,L.Top),FVector2f(S.B+14,Head-6),13);
    Plank(FVector2f(S.A-14,L.Top-58),FVector2f(S.A+44,Head+4),8); Plank(FVector2f(S.B+14,L.Top-58),FVector2f(S.B-44,Head+4),8);
    Plank(FVector2f(S.A-34,Head),FVector2f(S.B+34,Head),15);
    // The weight rides the other way.
    const float WeightX=S.B-44, WeightY=L.Top+L.Low-Y-40;
    P.Line(FVector2f(WeightX,Head),FVector2f(WeightX,WeightY-34),2.4f,2.4f,SpireRgb(Hemp,.55f),SpireRgb(Hemp,.55f));
    P.Rect(WeightX-15,WeightY-34,30,40,SpireRgb(0x10171d)); P.Fade(WeightX-13,WeightY-32,26,36,SpireRgb(0x4a5a62),SpireRgb(0x26323a)); P.Rect(WeightX-15,WeightY-18,30,5,SpireRgb(Iron));
    // Treadwheel.
    for(int32 K=0;K<4;K++) { const FVector2f D(FMath::Cos(Turn+K*.785f)*33,FMath::Sin(Turn+K*.785f)*33); P.Line(Wheel-D,Wheel+D,5,5,SpireRgb(Dark),SpireRgb(Oak)); }
    for(int32 K=0;K<16;K++)
    {
        const float U=Turn+K*.3927f, W=U+.3927f;
        const FVector2f D0(FMath::Cos(U),FMath::Sin(U)), D1(FMath::Cos(W),FMath::Sin(W));
        P.Line(Wheel+D0*36,Wheel+D1*36,10,10,SpireRgb(0x140b08),SpireRgb(0x140b08)); P.Line(Wheel+D0*36,Wheel+D1*36,7,7,SpireRgb(K%2?Oak:Pale),SpireRgb(Oak));
        P.Line(Wheel+D0*31,Wheel+D0*41,2,2,SpireRgb(Iron),SpireRgb(Iron));
    }
    P.Soft(Art.Disc,Wheel,FVector2f(20,20),SpireRgb(Iron),0,false); P.Rect(Wheel.X-3,Wheel.Y-3,6,6,SpireRgb(0x8a98a2));
    // The cage: rope, yoke, posts, rail and deck.
    const float Roof=Y-104;
    for(int32 K=-1;K<=1;K+=2) P.Line(FVector2f(Mid+K*5,Wheel.Y+20),FVector2f(Mid+K*3,Roof),3,3,SpireRgb(Hemp),SpireRgb(0x8a6c3c));
    P.Line(FVector2f(Mid,Roof-16),FVector2f(L.A+8,Roof+3),3,3,SpireRgb(Hemp),SpireRgb(Hemp)); P.Line(FVector2f(Mid,Roof-16),FVector2f(L.B-8,Roof+3),3,3,SpireRgb(Hemp),SpireRgb(Hemp));
    Plank(FVector2f(L.A,Roof+4),FVector2f(L.B,Roof+4),9);
    for(int32 K=0;K<2;K++) { const float X=K?L.B-7:L.A+7; Plank(FVector2f(X,Roof+6),FVector2f(X,Y),8); P.Rect(X-6,Y-14,12,5,SpireRgb(Iron)); P.Rect(X-6,Roof+12,12,5,SpireRgb(Iron)); }
    P.Line(FVector2f(L.A+10,Y-4),FVector2f(L.A+42,Roof+10),4,4,SpireRgb(Dark),SpireRgb(Dark)); P.Line(FVector2f(L.B-10,Y-4),FVector2f(L.B-42,Roof+10),4,4,SpireRgb(Dark),SpireRgb(Dark));
    P.Rect(L.A-8,Y-1,L.B-L.A+16,16,SpireRgb(0x140b08));
    for(float X=L.A-6;X<L.B+4;X+=22) { const float W=FMath::Min(20.f,L.B+6-X); P.Fade(X,Y,W,11,SpireRgb(Pale),SpireRgb(Oak)); P.Rect(X+W*.5f-1,Y+3,2,2,SpireRgb(Dark)); }
    P.Rect(L.A-8,Y+11,L.B-L.A+16,4,SpireRgb(Iron));
    // A lantern swings from the yoke.
    const FVector2f Lamp(L.A+34+FMath::Sin(Time*2)*2,Roof+34);
    P.Line(FVector2f(L.A+34,Roof+8),Lamp,1.6f,1.6f,SpireRgb(Iron),SpireRgb(Iron));
    P.Soft(Art.Glow,Lamp+FVector2f(0,6),FVector2f(170,170),SpireRgb(0xffa040,.38f)); P.Rect(Lamp.X-5,Lamp.Y,10,13,SpireRgb(0x1a1210)); P.Rect(Lamp.X-3,Lamp.Y+2,6,9,SpireRgb(0xffd890));
}

void ASpireHUD::DrawWorld(FSpirePainter& P,const ASpireController& A,float Cam,float Time)
{
    // Whatever stands in the level itself, in world coordinates.
    auto Kind=[](int32 I){ const int32 K=((I%5)+5)%5; return K==0||K==3?0:K==1?1:K==4?1:2; };
    DrawScenery(P,A,Cam);
    DrawFixtures(P,A,Cam,Time);
    // Stains stay on the wall for the rest of the run.
    for(const FSpireDecal& D:A.Fx.Decals)
    {
        if(D.bFloor||A.Painted()||ASpireController::TierAt(D.Pos.Y)<0) continue;
        // Nothing sticks to an open window.
        const bool bHall=ASpireController::TierAt(D.Pos.Y)==0;
        const int32 I=FMath::FloorToInt(D.Pos.X/Bay);
        const float WX=FMath::Abs(D.Pos.X-I*Bay-192), WY=FMath::Abs(D.Pos.Y-223);
        if(bHall&&((Kind(I)==0&&WX+WY<104)||(Kind(I)==1&&WX<78&&WY<145))) continue;
        P.Sprite(Art.Splats[D.Art],D.Pos,SpireRgb(bHall?0xffffff:0xa090d0,.82f),false,Tx*D.Size,D.Angle);
    }
    for(const FSpireShaft& S:A.Shafts)
    {
        // The throat of the shaft: dark stone, a chain on each side.
        const float Top=ASpireController::FloorOf(S.Tier);
        const bool bSky=S.Tier<0&&A.Painted();
        P.Fade(S.A,Top,S.B-S.A,128,SpireRgb(0x14283a,bSky?.55f:1.f),SpireRgb(0x0a1420,bSky?.8f:1.f)); P.Fade(S.A,Top+128,S.B-S.A,bSky?26:110,SpireRgb(0x0a1420,bSky?.8f:1.f),SpireRgb(0x0a1420,0));
        for(int32 K=0;K<14;K++) { P.Sprite(Art.Chain,FVector2f(S.A+22,Top+8+K*36)); P.Sprite(Art.Chain,FVector2f(S.B-22,Top+8+K*36)); }
        const FSpireLift* Lift=nullptr;
        for(const FSpireLift& L:A.Lifts) if(L.Top==Top&&L.A>S.A&&L.B<S.B) Lift=&L;
        if(Lift&&Art.Lift(A.Realm(),0,0,0)) DrawCage(P,A,*Lift,false,Time);
        else if(Lift) DrawLift(P,A,*Lift,S,Time);
        const float Bob=FMath::Sin(Time*4)*5;
        if(!Lift) for(int32 K=0;K<2;K++) P.Line(FVector2f((S.A+S.B)*.5f+(K?-12:12),Top-44+Bob),FVector2f((S.A+S.B)*.5f,Top-30+Bob),4,4,SpireRgb(MintHex,.55f),SpireRgb(MintHex,.55f));
    }
    for(const FSpireChest& C:A.Chests)
    {
        const float K=FMath::Min(1.f,C.Open/12.f);
        const FVector2f At=C.Pos;
        if(!C.Open) P.Soft(Art.Glow,At+FVector2f(0,-18),FVector2f(150,120),SpireRgb(0xffb030,.4f+.12f*FMath::Sin(Time*3)));
        if(const FSpireFrame* Coffer=C.Tier<0?nullptr:Art.Coffer(C.Tier,!C.Open?(C.Near&&C.Near<45?1:0):C.Open<60?2:3,!C.Open?(C.Near&&C.Near<45?C.Near/45.f:FMath::Frac(Time*.83f)):C.Open<60?C.Open/60.f:FMath::Frac(Time*.83f)))
        {
            P.Sprite(*Coffer,At+FVector2f(0,3)); continue;
        }
        if(const FSpireFrame* Box=Art.Room(FSpireArt::RoomPiece,C.Open?FSpireArt::ChestOpen:FSpireArt::ChestShut))
        {
            if(C.bRich||C.bHigh) P.Soft(Art.Star,At+FVector2f(0,-26),FVector2f(90,90),SpireRgb(0xffd860,.4f),Time*.6f);
            if(C.Open&&C.Open<30) P.Fade(At.X-24,At.Y-28-90*K,48,90*K,SpireRgb(0xffd860,0),SpireRgb(0xffe9a0,.7f*(1-C.Open/34.f)));
            P.Sprite(*Box,At+FVector2f(0,3)); continue;
        }
        P.Rect(At.X-25,At.Y-24,50,26,SpireRgb(0x160c10)); P.Fade(At.X-23,At.Y-22,46,22,SpireRgb(0x8a4a2c),SpireRgb(0x4a2420));
        P.Rect(At.X-15,At.Y-22,5,22,SpireRgb(GoldHex)); P.Rect(At.X+10,At.Y-22,5,22,SpireRgb(GoldHex));
        if(C.Open) { P.Rect(At.X-20,At.Y-26,40,6,SpireRgb(0x2a1008)); P.Fade(At.X-20,At.Y-26-60*K,40,60*K,SpireRgb(0xffd860,0),SpireRgb(0xffd860,.6f*(1-C.Open/34.f))); }
        P.Rect(At.X-26,At.Y-38-K*9,52,15,SpireRgb(0x160c10)); P.Fade(At.X-24,At.Y-36-K*9,48,11,SpireRgb(0xc87a40),SpireRgb(0x7a3c28));
        P.Rect(At.X-15,At.Y-36-K*9,5,11,SpireRgb(0xffe08a)); P.Rect(At.X+10,At.Y-36-K*9,5,11,SpireRgb(0xffe08a));
        if(!C.Open) P.Rect(At.X-4,At.Y-26,8,9,SpireRgb(0xffe99a));
    }

    DrawStones(P,A,Cam,Time);
    for(const FVector& L:A.Platforms)
    {
        const int32 Tier=ASpireController::TierAt(L.Y);
        const float Floor=ASpireController::FloorOf(Tier);
        if(L.Y>=Floor-1||L.X+L.Z<Cam-140||L.X>Cam+1100) continue;
        // Shaft footholds hang from chains; ledges stand on timber.
        const bool bHang=Tier>-1&&A.ShaftAt(L.X+L.Z*.5f,Tier-1,0);
        const float X=L.X, W=L.Z, Y=L.Y;
        // Stones have been drawn with what they stand in.
        bool bStone=false;
        for(const FSpirePost& S:A.Stones) bStone|=S.Top==Y&&S.A==X;
        if(bStone) continue;
        if(A.Scened())
        {
            bool bPost=false;
            for(const FSpirePost& K:A.Posts) bPost|=K.Top==Y&&X<K.B&&X+W>K.A;
            if(bPost) continue;
            const bool bHigh=Y<Floor-250;
            P.Soft(Art.Glow,FVector2f(X+W*.5f,bHigh?Y+20:Floor),FVector2f(W*1.2f,bHigh?90.f:22.f),bHigh?SpireRgb(GoldHex,.18f):SpireRgb(0x100818,.6f),0,bHigh);
            if(const FSpireFrame* Table=Art.Scene(FSpireArt::SceneOf(A.Realm()),FSpireArt::SceneTable)) { DrawLedge(P,*Table,X,Y-18,W); continue; }
        }
        if(A.bHills&&Art.bLoaded[FSpireArt::HillSheet]) { P.Soft(Art.Glow,FVector2f(X+W*.5f,Floor),FVector2f(W*1.2f,22),SpireRgb(0x10241c,.6f),0,false); DrawLedge(P,Art.Hill(FSpireArt::HillTable),X,Y-15,W); continue; }
        if(!bHang) for(float Q=Y+16;Q<Floor-8;Q+=192) P.Tile(Art.Scaffold,FVector2f(X+W*.5f-22,Q),0,30,SpireRgb(0x8a8f9a));
        P.Sprite(Art.SlabEnd,FVector2f(X+W-2,Y)); P.Sprite(Art.SlabEnd,FVector2f(X+2,Y),FLinearColor(1,1,1,1),true);
        for(float K=0;K<W;K+=128*Tx) P.Tile(Art.Slab,FVector2f(X+K,Y),0,FMath::Min(128.f,(W-K)/Tx));
    }
    if(A.Scened()) DrawRealmThings(P,A,Cam,Time); else DrawPosts(P,A);
    DrawRooms(P,A,Cam,Time);
    const int32 Near=A.Phase==ESpirePhase::Run?A.Reachable():-1;
    for(int32 I=0;I<A.Props.Num();I++)
    {
        const FSpireProp& R=A.Props[I];
        if(R.State==1) continue;
        const float Lift=R.State==0?(R.Type==2?5.f:R.Type==1?15.f:13.f):0;
        const FVector2f At=R.Pos+FVector2f(0,-Lift);
        if(I==Near&&A.Held()<0)
        {
            P.Soft(Art.Glow,At,FVector2f(80,80),SpireRgb(MintHex,.5f));
            P.Text(A.bTouch?TEXT("GRAB"):TEXT("F"),At.X,At.Y-36,SpireRgb(PaleHex),1.9f,.5f);
        }
        if(R.State==2) P.Soft(Art.Streak,At-R.Vel*2.f,FVector2f(120,26),SpireRgb(0xfff0c8,.8f),FMath::Atan2(R.Vel.Y,R.Vel.X));
        if(R.Type<3) P.Sprite(Art.Props[R.Type],At,FLinearColor(1.15f,1.15f,1.15f,1),false,Tx,R.Angle);
        else { P.Soft(Art.Glow,At,FVector2f(80,80),SpireRgb(SpireItemInfo(SpireItem::Bomb0+R.Type-3).Tone,.6f)); 
            const int32 Thrown=SpireItem::Bomb0+R.Type-3;
            if(A.Profile->Trail&&R.State==2) if(const FSpireFrame* T=Art.Bomb(FSpireArt::ShopTrail,A.Profile->Trail-1,FMath::Frac(Time*1.75f))) P.Sprite(*T,At,FLinearColor(1,1,1,1),false,1.8f,FMath::Atan2(R.Vel.Y,R.Vel.X));
            const FSpireFrame* Own=Thrown>=SpireItem::More?Art.Bomb(FSpireArt::BombFlight,Thrown-SpireItem::More,FMath::Frac(FMath::Abs(R.Angle)*.16f)):nullptr;
            if(Own) P.Sprite(*Own,At,FLinearColor(1,1,1,1),R.Vel.X<0,1.8f); else DrawItem(P,Thrown,At,32);
        }
    }
}

void ASpireHUD::DrawThreat(FSpirePainter& P,const ASpireController& A,const FSpireEnemy& E,FVector2f At)
{
    // The ground a move is about to cover fills in the half second before it lands.
    const FSpireMove& M=SpireMove(E.Act);
    int32 Next=0;
    for(int32 I=0;I<M.Hits&&!Next;I++) if(A.ActTick(E,M.At[I])>=E.ActAt) Next=A.ActTick(E,M.At[I]);
    const float K=1-(Next-E.ActAt)/30.f;
    if(!Next||K<=0) return;
    const FLinearColor Clear=SpireRgb(0xff2a3a,0), Red=SpireRgb(0xff2a3a,.12f+.42f*K*K);
    const float F=float(E.Face), Floor=E.Y+2;
    auto Zone=[&](float From,float To,float Tall){ const float L=FMath::Min(From,To),R=FMath::Max(From,To); P.Fade(L,Floor-Tall,R-L,Tall+2,Clear,Red); };
    switch(M.Kind)
    {
    case SpireMoveKind::Slash: case SpireMoveKind::Repeat: case SpireMoveKind::Thrust: Zone(At.X,At.X+M.Ahead*F,30); break;
    case SpireMoveKind::Low: Zone(At.X,At.X+M.Ahead*F,15); P.Line({At.X,Floor-2},{At.X+M.Ahead*F,Floor-2},3,2,SpireRgb(0xffc060,.8f*K),SpireRgb(0xffc060,.3f*K)); break;
    case SpireMoveKind::Slam: { const float C=At.X+M.Ahead*.7f*F,H=M.Ahead*.62f; Zone(C-H,C+H,30); P.Soft(Art.Ring,{C,Floor-6},FVector2f(1,.3f)*H*(2.8f-.7f*K),SpireRgb(0xff6a3a,.3f+.7f*K)); break; }
    case SpireMoveKind::Spin: { const float B=FMath::Max<float>(M.Behind,M.Ahead*.85f); Zone(At.X-B*F,At.X+M.Ahead*F,30); break; }
    case SpireMoveKind::Back: Zone(At.X-(M.Behind+30)*F,At.X+40*F,30); break;
    case SpireMoveKind::Ring: Zone(At.X-150,At.X+150,34); break;
    case SpireMoveKind::Charge: Zone(At.X-130,At.X+130,24); break;
    case SpireMoveKind::Beam: P.Line({At.X+60*F,Floor-48},{At.X+720*F,Floor-48},2+10*K,2+10*K,SpireRgb(0xff3a4a,.2f+.5f*K),SpireRgb(0xff3a4a,.1f+.3f*K)); break;
    case SpireMoveKind::Blink: if(E.Aim!=E.X) P.Soft(Art.Ring,{E.Aim,Floor-6},FVector2f(1,.3f)*(190-70*K),SpireRgb(0xff6a3a,.3f+.7f*K)); break;
    default: P.Soft(Art.Star,At+FVector2f(M.Ahead*.45f*F,-96),FVector2f(1,1)*(150-80*K),SpireRgb(0xff8a5a,.4f+.6f*K),A.Ticks*.05f); break;
    }
}
void ASpireHUD::DrawActors(FSpirePainter& P,const ASpireController& A,float Time)
{
    const float T=A.Between();
    DrawFolk(P,A,Time);
    for(const FSpireEnemy& E:A.Enemies)
    {
        const bool bBoss=E.Kind==3;
        if(E.bGone) { DrawSpecial(P,A,E,FVector2f(E.X,E.Y+2),Time); continue; }
        const ESpireSkin Skin=ESpireSkin(SpireHeroCount+E.Kind);
        ESpireClip Clip=ESpireClip::Idle;
        float Alpha=FMath::Frac(Time*.7f+E.Max*.13f);
        const bool bProxy=E.Look==2;
        const bool bNative=E.Look>=SpireRealm::Station;
        const float WindMax=bNative?float(E.Long):bBoss?30.f:E.Kind==1?36.f:23.f;
        if(E.Stun||E.Flash>3) Clip=ESpireClip::Hurt;
        else if(E.Wind) { Clip=ESpireClip::Windup; Alpha=1-E.Wind/WindMax; }
        else if(E.Recover) { Clip=ESpireClip::Strike; Alpha=1-E.Recover/22.f; }
        else if(FMath::Abs(E.X-E.OldX)>.2f&&FMath::Abs(E.Push)<.5f) { Clip=ESpireClip::Run; Alpha=FMath::Frac(E.Walk/(bBoss?130.f:78.f)); }
        FVector2f At(FMath::Lerp(E.OldX,E.X,T),E.Y+2-HoistUp(E));
        if(E.Flash&&A.Freeze) At.X+=(A.Freeze%2?2.f:-2.f);
        int32 Row=Clip==ESpireClip::Run?1:Clip==ESpireClip::Hurt?2:Clip==ESpireClip::Windup?3:Clip==ESpireClip::Strike?4:0;
        if(bProxy&&E.Down) { const bool bRise=E.Down<A.RiseLength; Row=bRise?8:5; Alpha=bRise?1-float(E.Down)/A.RiseLength:1-float(E.Down-A.RiseLength)/(A.DownLength-A.RiseLength); }
        else if(bProxy&&E.Spell&&!E.Stun) { Row=E.Move==1?6:7; Alpha=1-float(E.Spell)/A.SpellLength; }
        const FSpireFrame* Own=E.Special?Art.Special(E.Special==SpireSpecial::Lamplighter?6+E.Move%4:E.Special==SpireSpecial::Collector?5:E.Special==SpireSpecial::Crease?10:E.Special-1,0,0):nullptr;
        if(E.Special) DrawSpecial(P,A,E,At,Time);
        else if(E.bTwin) Own=&Art.Hero(A.Hero(),A.WornSkin(A.Hero()),Clip==ESpireClip::Windup?ESpireClip::Guard:Clip==ESpireClip::Strike?ESpireClip::SlashC:Clip,Alpha);
        else if(bNative)
        {
            if(E.Rush&&E.Look==SpireRealm::Orchard) { Row=1; Alpha=FMath::Frac(E.Walk/90.f); }
            if(bBoss&&E.Spell&&!E.Stun) { Row=6; Alpha=1-E.Spell/62.f; }
            Own=Art.Native(E.Look-SpireRealm::Station,bBoss?2:E.Kind,Row,Alpha);
        }
        if(bBoss&&!E.Look&&E.Stun) Own=Art.Guard(0,2,0);
        if(bBoss&&!E.Stun&&!E.Down)
        {
            const FSpireFrame* Now=nullptr;
            if(E.Act)
            {
                const FSpireMove& M=SpireMove(E.Act);
                Now=Art.GuardMove(M,float(E.ActAt)/FMath::Max(1,A.ActTick(E,M.Length)));
                // Without a picture of its own it winds up towards the next blow and follows through after it.
                if(!Now&&!E.Recover) { int32 Was=0,Next=0; for(int32 I=0;I<M.Hits&&!Next;I++) { const int32 Q=A.ActTick(E,M.At[I]); if(Q>=E.ActAt) Next=Q; else Was=Q+12; } if(Next) { Clip=ESpireClip::Windup; Alpha=FMath::Clamp(float(E.ActAt-Was)/FMath::Max(1,Next-Was),0.f,1.f); Row=3; } }
            }
            else if(E.Stage>1&&(Row==0||Row==1)) Now=Art.Guard(E.Look,4+E.Stage*2-2+Row,Alpha);
            // The Warden of the first floor: one set of pictures for everything it does.
            if(!Now&&!E.Look) Now=Art.Guard(0,Clip==ESpireClip::Run?1:Clip==ESpireClip::Windup?3:Clip==ESpireClip::Strike?4:0,Alpha);
            if(Now) Own=Now;
        }
        const FSpireFrame& F=Own?*Own:bNative?Art.Actor(Skin,Clip,Alpha):bProxy?Art.Proxy(Row,Alpha):E.Look?Art.Doll(E.Kind,Clip,Alpha):Art.Actor(Skin,Clip,Alpha);
        const float Size=bBoss&&!E.Look?Tx*1.12f:Tx;
        const bool bCaster=E.Kind==1&&!E.Look;
        if(bNative) DrawRealmFoe(P,A,E,At,Time);
        const float Face=float(E.Face);
        auto On=[&](FVector2f Q){ return At+FVector2f(Q.X*Face,Q.Y)*Size; };

        P.Soft(Art.Glow,FVector2f(At.X,E.Y+3),FVector2f(bBoss?130.f:74.f,16),SpireRgb(0x000000,.6f),0,false);
        P.Soft(Art.Glow,At+FVector2f(0,bBoss?-56.f:-32.f),FVector2f(1,1)*(bBoss?260.f:130.f),SpireRgb(bCaster?0x7a3cff:bProxy?0x5cf0b0:E.Look?0xffb080:0xff4a3a,.16f));
        if(E.Wind&&!E.Special)
        {
            // Telegraph: a gathering glare on the weapon and the danger zone on the floor.
            const float K=1-E.Wind/WindMax;
            const FLinearColor Warn=bCaster?SpireRgb(0xb060ff,.5f+.5f*K):SpireRgb(0xff5a3a,.4f+.6f*K);
            P.Soft(Art.Glow,On(F.Tip),FVector2f(1,1)*(40+70*K),Warn);
            P.Soft(Art.Star,On(F.Tip),FVector2f(1,1)*(150-90*K)*(bBoss?1.6f:1.f),Warn,Time*2);
            if(!bCaster&&!(E.Look==SpireRealm::Station&&(E.Kind==1||E.Move)))
            {
                const float W=bNative?(bBoss?202.f:E.Look==SpireRealm::Orchard&&!E.Kind?132.f:E.Kind?112.f:100.f):bBoss?(E.Look?150.f:135.f):!E.Look?83.f:E.Kind==1?150.f:E.Kind==2?112.f:83.f;
                P.Fade(E.Face>0?At.X:At.X-W*K,E.Y-26,W*K,28,SpireRgb(0xff2a3a,0),SpireRgb(0xff2a3a,.5f));
            }
        }
        if(E.Act) DrawThreat(P,A,E,At);
        if(E.Special) {}
        else if(E.bTwin) { P.Sprite(F,At,SpireRgb(0x9a5aff,.8f),E.Face<0,Size*1.07f,0,true); P.Sprite(F,At,E.Flash>4?FLinearColor(9,9,9,1):SpireRgb(0x120a22),E.Face<0,Size); }
        else P.Sprite(F,At,E.Flash>4?FLinearColor(9,9,9,1):E.Flash?FLinearColor(1.6f,1.3f,1.3f,1):FLinearColor(1,1,1,1),E.Face<0,Size);
        if(E.Hoist||A.Stopped) DrawHalted(P,A,E,F,At,Size,Time);
        if(E.Charm)
        {
            P.Sprite(F,At,SpireRgb(0xffd060,.3f+.1f*FMath::Sin(Time*8)),E.Face<0,Size,0,true);
            for(int32 K=0;K<2;K++) P.Line(FVector2f(At.X+(K?-15:15)+FMath::Sin(Time*3+K)*4,E.Y-190),On(FVector2f(K?-5:5,-26)),1.6f,1.6f,SpireRgb(0xffd870,0),SpireRgb(0xffe9a0,.9f));
        }
        if(E.Signed)
        {
            // Under contract: a green outline, and a stamp overhead for every blow it will still take.
            P.Sprite(F,At,SpireRgb(0x40f0a0,.4f+.12f*FMath::Sin(Time*7)),E.Face<0,Size,0,true);
            for(int32 K=0;K<E.Signed;K++) { const FVector2f Q(At.X+(K-(E.Signed-1)*.5f)*17,E.Y-104); P.Soft(Art.Glow,Q,FVector2f(34,34),SpireRgb(0x30e098,.6f)); P.Soft(Art.Disc,Q,FVector2f(13,13),SpireRgb(0x14805c),0,false); P.Soft(Art.Star,Q,FVector2f(20,20),SpireRgb(0xd8fff0)); }
        }
        if(E.bBid) { const FVector2f Coin=At+FVector2f(0,(bBoss?-176.f:-92.f)+FMath::Sin(Time*4)*3); P.Soft(Art.Glow,Coin,FVector2f(60,60),SpireRgb(0xffcf4a,.6f)); P.Sprite(Art.Icons[5],Coin,FLinearColor(1.2f,1.2f,1.2f,1),false,1.1f); }
        if(E.Mark) P.Soft(Art.Star,At+FVector2f(0,bBoss?-60.f:-32.f),FVector2f(1,1)*(40.f+E.MarkTime),SpireRgb(0xb8ff9a,.8f),Time*4);
        if(!E.Look&&!E.Special)
        {
            P.Soft(Art.Glow,On(F.Eye),FVector2f(1,1)*(bBoss?34.f:20.f),SpireRgb(E.Kind==1?0xd890ff:0xff4a2a,.6f));
            if(E.Kind==1) P.Soft(Art.Glow,On(F.Tip),FVector2f(1,1)*(44+6*FMath::Sin(Time*5)),SpireRgb(0xa050ff,.75f));
            if(bBoss) P.Soft(Art.Glow,(On(F.Tip)+On(F.Hand))*.5f,FVector2f(120,120),SpireRgb(0xff3040,.22f));
            if(E.Recover>10&&E.Kind!=1)
                P.Arc(At+FVector2f(0,bBoss?-52.f:-30.f),bBoss?118.f:68.f,bBoss?46.f:26.f,-95,FMath::Lerp(75.f,-30.f,(E.Recover-10)/12.f),E.Face,SpireRgb(0xff3a3a,(E.Recover-10)/14.f),SpireRgb(0xffd8b0,(E.Recover-10)/12.f));
        }

        const float Head=E.Y-(E.Special?(E.Special==SpireSpecial::Clapper?52.f:104.f):bBoss?(E.Look?196.f:150.f):E.Kind==1?96.f:E.Look?(E.Kind==0?52.f:112.f):84.f);
        if(E.Alert>10||E.Wind)
        {
            const float Pop=E.Wind?1.f:FMath::Min(1.f,(40-E.Alert)/6.f);
            if(A.Options.bWarn&&E.Wind) P.Soft(Art.Hoop,FVector2f(At.X,At.Y-44),FVector2f(150,150)*(1+.012f*FMath::Min(40,E.Wind)),SpireRgb(0xffe040,.95f),0,false);
            P.Text(TEXT("!"),At.X+1,Head-24*Pop*(A.Options.bWarn?1.8f:1.f),SpireRgb(E.Wind?0xff5a3a:0xffd23c),(A.Options.bWarn?6.f:3.2f)*Pop,.5f);
        }
        if(E.Stun) for(int32 I=0;I<3;I++)
        {
            const float Q=Time*5+I*2.09f;
            P.Soft(Art.Star,FVector2f(At.X+FMath::Cos(Q)*20,Head+8+FMath::Sin(Q)*5),FVector2f(30,30),SpireRgb(0xffe07a));
        }
        if(E.Front||E.Back)
        {
            // A diamond for the front dagger, a crescent for the back one: told apart by shape as well as colour.
            const FVector2f Mid(At.X,Head-(bBoss?16.f:12.f));
            const FLinearColor One=SpireRgb(A.MarkTone(false),FMath::Min(1.f,E.Front/40.f)), Two=SpireRgb(A.MarkTone(true),FMath::Min(1.f,E.Back/40.f)), Rim=SpireRgb(0x0a0812,.9f);
            if(E.Front) { const FVector2f C=Mid-FVector2f(E.Back?11:0,0); P.Soft(Art.Glow,C,FVector2f(44,44),One); P.Line(C-FVector2f(0,9),C+FVector2f(0,9),1,1,Rim,Rim); for(const float S:{-1.f,1.f}) { P.Line(C-FVector2f(0,8*S),C+FVector2f(6,0),3.4f,3.4f,One,One); P.Line(C-FVector2f(0,8*S),C-FVector2f(6,0),3.4f,3.4f,One,One); } }
            if(E.Back) { const FVector2f C=Mid+FVector2f(E.Front?11:0,0); P.Soft(Art.Glow,C,FVector2f(44,44),Two); P.Arc(C,8,5,40,320,1,Two,SpireRgb(0xffffff,Two.A*.9f),1); }
        }
        if(E.Seen) { const FVector2f Q(At.X,Head-14); const FLinearColor C=SpireRgb(0xff4a1a,E.Wind?1.f:.65f); P.Arc(Q+FVector2f(0,8),17,3,215,325,1,C,C); P.Arc(Q-FVector2f(0,8),17,3,35,145,1,C,C); P.Soft(Art.Disc,Q,FVector2f(6,E.Wind?14.f:9.f),C,0,false); }
        if(E.Exploit)
        {
            // The weak spot: brackets that keep closing on it until somebody uses it.
            const float Pulse=.5f+.5f*FMath::Sin(Time*9), Half=(bBoss?46.f:25.f)+5*Pulse, See=FMath::Min(1.f,E.Exploit/40.f);
            const FVector2f Mid(At.X,At.Y-(bBoss?66.f:36.f));
            P.Soft(Art.Glow,Mid,FVector2f(Half,Half)*3.4f,SpireRgb(0x5ff0c0,.4f*See));
            for(const float SX:{-1.f,1.f}) for(const float SY:{-1.f,1.f})
            {
                const FVector2f C=Mid+FVector2f(SX,SY)*Half;
                P.Line(C,C-FVector2f(SX*Half*.5f,0),2.6f,2.6f,SpireRgb(0x5ff0c0,See),SpireRgb(0xffffff,See)); P.Line(C,C-FVector2f(0,SY*Half*.5f),2.6f,2.6f,SpireRgb(0x5ff0c0,See),SpireRgb(0xffffff,See));
            }
            P.Soft(Art.Star,Mid,FVector2f(1,1)*(26+16*Pulse),SpireRgb(0xeafff6,See),Time*3);
        }
        DrawElite(P,E,F,At,Head,Size,Time);
        DrawAfflicted(P,E,F,At,Head,Size,Time);
        if(!bBoss&&(E.HP<E.Max))
        {
            P.Rect(At.X-23,Head+3,46,6,SpireRgb(InkHex,.85f));
            P.Rect(At.X-22,Head+4,44*E.Drain,4,SpireRgb(0xffe3b0));
            P.Rect(At.X-22,Head+4,44.f*FMath::Max(0,E.HP)/E.Max,4,E.Stun?SpireRgb(MintHex):SpireRgb(RedHex));
        }
    }
    for(const FSpireAlly& G:A.Allies)
    {
        const FVector2f At=G.Old+(G.Pos-G.Old)*T+FVector2f(0,FMath::Sin(Time*4+G.Life*.02f)*3);
        if(G.bRaised) { DrawRisen(P,A,G,G.Old+(G.Pos-G.Old)*T+FVector2f(0,2),Time); continue; }
        const float K=FMath::Min(1.f,G.Life/60.f);
        const ESpireClip Do=G.Swing?ESpireClip::Strike:ESpireClip::Run;
        P.Soft(Art.Glow,At+FVector2f(0,-28),FVector2f(120,130),SpireRgb(0xff7020,.4f*K));
        for(int32 I=0;I<2;I++) P.Sprite(Art.Actor(ESpireSkin::Thrall,Do,G.Swing?1-G.Swing/18.f:FMath::Frac(Time*1.3f)),At,FLinearColor(1.7f,.75f,.2f,(I?.45f:.85f)*K),G.Face<0,I?Tx*1.06f:Tx,0,I>0);
    }
    if(A.Well)
    {
        const FVector2f W=A.WellAt;
        P.Soft(Art.Glow,W,FVector2f(420,230),SpireRgb(0x3050d0,.35f));
        for(int32 I=0;I<3;I++) P.Arc(W,30.f+I*26,8,Time*(500-I*90)+I*120,Time*(500-I*90)+I*120+210,1,SpireRgb(I%2?0x6aa0ff:0xf4cc6c,.7f),SpireRgb(0xffffff,.6f),.5f);
        P.Soft(Art.Puff,W,FVector2f(70,70),SpireRgb(0x04040c),Time*3,false); P.Soft(Art.Ring,W,FVector2f(90,90),SpireRgb(0xffe6b0));
    }
    DrawHaunts(P,A,Time);
    DrawPlants(P,A,Time);
    const int32 Who=A.Hero();
    if(Who==SpireHero::Fashion) for(const FSpireFlock& G:A.Flocks)
        if(const FSpireFrame* Wing=Art.Flock(false,(G.Time+T)/float(A.FlockLength)))
        {
            const FLinearColor Q=SpireRgb(A.FlockTone());
            P.Sprite(*Wing,G.Pos+FVector2f(0,20),FLinearColor(Q.R*2.2f,Q.G*2.2f,Q.B*2.2f,FMath::Clamp((A.FlockLength-G.Time)/14.f,0.f,1.f)),G.Face<0);
        }
    const int32 Look=A.WornSkin(Who);
    const bool bPainted=Art.bLoaded[FSpireArt::LookSheet(Who,0)];
    const FSpireHeroInfo& Me=SpireHeroInfo(Who);
    const FLinearColor Tone=SpireRgb(Me.Tone), Edge=SpireRgb(Me.Edge);
    for(const FSpireTrail& G:A.Trails)
    {
        if(A.Devil||(Who==SpireHero::Fashion&&G.Clip==ESpireClip::Roll)||(Who==SpireHero::Organist&&G.Clip==ESpireClip::Roll)) continue;
        const float K=G.Life/16.f;
        P.Sprite(Art.Hero(Who,Look,G.Clip,G.Alpha),G.Pos+FVector2f(0,2),FLinearColor(Tone.R*1.6f,Tone.G*1.6f,Tone.B*1.6f,K*.5f),G.Face<0,Tx,0,true);
    }
    ESpireClip Clip; float Alpha;
    A.Pose(Clip,Alpha);
    if(A.Phase==ESpirePhase::Fallen) { if(!bPainted) return; Clip=ESpireClip::Death; Alpha=FMath::Min(.999f,A.Ending/54.f); }
    if(A.Phase==ESpirePhase::Won) { Clip=ESpireClip::Select; Alpha=FMath::Min(.999f,A.Ending/54.f); }
    // Tearing out of one body into the next, or running off as wax.
    const FSpireFrame* Turned=nullptr;
    if(Who==SpireHero::Saw&&A.Phase==ESpirePhase::Run)
    {
        const int32 Whole=A.SawTo==1?A.CutLength2:A.CutLength3;
        if(A.Melt) Turned=Art.SawAdd(Look,A.MeltFrom==1?FSpireArt::AddMelt2:FSpireArt::AddMelt3,1-(A.Melt-T)/(A.MeltFrom==1?A.MeltLength2:A.MeltLength3));
        else if(A.SawCut) Turned=Art.SawAdd(Look,A.SawTo==1?FSpireArt::AddRip2:FSpireArt::AddRip3,FMath::Min(1.f,(Whole-A.SawCut+T)/A.CutLead)*.5f);
        else if(A.Rip&&A.SawForm&&!A.Swing&&!A.Roll) Turned=Art.SawAdd(Look,A.SawForm==1?FSpireArt::AddRip2:FSpireArt::AddRip3,1-.5f*(A.Rip-T)/A.RipLength);
    }
    const FSpireFrame& F=Turned?*Turned:Art.Hero(Who,Look,Clip,Alpha);
    const float Face=float(A.Face);
    const FVector2f At(FMath::Lerp(A.OldX,A.X,T),FMath::Lerp(A.OldY,A.Y,T)+2);
    if(A.Leaving||A.Emerge)
    {
        const bool bWalk=A.Leaving>A.EnterLength;
        const float K=A.Leaving?1-(A.Leaving-T)/A.EnterLength:1-(A.Emerge-T)/A.EmergeLength;
        P.Sprite(Art.Hero(Who,Look,bWalk?ESpireClip::Run:A.Leaving?ESpireClip::Enter:ESpireClip::Emerge,bWalk?FMath::Frac(A.Walk/118.f):K),At,FLinearColor(1,1,1,1),false,Tx);
        return;
    }
    if(A.Shade)
    {
        // The stolen shadow stands at the hero's back until it is used.
        const float Sway=FMath::Sin(Time*3)*3;
        P.Sprite(F,At+FVector2f(-15*Face+Sway,-3),SpireRgb(0x9a5aff,.55f),A.Face<0,Tx*1.14f,0,true); P.Sprite(F,At+FVector2f(-13*Face+Sway,-2),SpireRgb(0x120a22,.85f),A.Face<0,Tx*1.1f);
    }
    auto On=[&](FVector2f Q){ return At+FVector2f(Q.X*Face,Q.Y)*Tx; };
    if(A.bGround) P.Soft(Art.Glow,FVector2f(At.X,A.Y+3),FVector2f(74,16),SpireRgb(0x000000,.6f),0,false);
    P.Soft(Art.Glow,At+FVector2f(0,-30),FVector2f(210,210),SpireRgb(0x3fd8d0,.2f));

    // Scarf: anchored to this frame's collar, the rest follows the rope.
    if(A.Scarf.Num()>1&&!bPainted&&(Who==SpireHero::Ren||Who==SpireHero::Juno))
    {
        const FVector2f Neck=On(F.Neck), Shift=Neck-A.Scarf[0];
        for(int32 I=1;I<A.Scarf.Num();I++)
        {
            const float K=float(I)/A.Scarf.Num();
            const FVector2f Q0=A.Scarf[I-1]+Shift, Q1=A.Scarf[I]+Shift;
            P.Line(Q0,Q1,10.5f-K*3,10.5f-K*3.6f,SpireRgb(0x140c14),SpireRgb(0x140c14));
            P.Line(Q0,Q1,7.5f-K*3,7.5f-K*3.6f,SpireRgb(Me.Tone),SpireRgb(I%2?Me.Edge:Me.Tone));
        }
    }
    DrawOrganBehind(P,A,At,Time);
    DrawGuest(P,A,At,1,Time);
    const bool bBlink=A.Safe&&!A.Roll&&!A.Dash&&A.Phase==ESpirePhase::Run&&(A.Ticks/4)%2;
    if(Who==SpireHero::Jay&&Look==5) if(const FSpireFrame* G=Art.Giant(Clip,Alpha)) P.Sprite(*G,At,FLinearColor(1,1,1,.5f),A.Face<0);
    const FSpireFrame* Crow=Who==SpireHero::Fashion&&A.Roll&&A.Phase==ESpirePhase::Run?Art.Flock(true,FMath::Frac(1-(A.Roll-T)/14.f)):nullptr;
    if(Who==SpireHero::Organist&&A.Roll&&A.Phase==ESpirePhase::Run&&!Art.Organ(Look,4,0)) {} // Only bats, drawn below.
    else if(Crow)
    {
        const FLinearColor Q=SpireRgb(A.FlockTone());
        P.Soft(Art.Puff,At+FVector2f(-16*Face,-34),FVector2f(120,90),SpireRgb(0x100c1c,.8f),Time*4,false);
        P.Sprite(*Crow,At,FLinearColor(Q.R*2.2f,Q.G*2.2f,Q.B*2.2f,1),A.Face<0);
    }
    else if(!DrawDevil(P,A,At,Clip,Alpha,A.Hurting>9?FLinearColor(9,5,5,1):FLinearColor(1.08f,1.08f,1.08f,bBlink?.45f:1),Time)) P.Sprite(F,At,A.Hurting>9?FLinearColor(9,5,5,1):A.Dash?FLinearColor(2.4f,3,3,1):FLinearColor(1.12f,1.12f,1.12f,bBlink?.45f:1),A.Face<0);
    if(Who==SpireHero::Juno)
    {
        const float K=A.Charge/7.f;
        P.Soft(Art.Glow,On(F.Hand),FVector2f(1,1)*(34+80*K),SpireRgb(0x5cd0ff,.35f+.6f*K));
        if(A.Charge>3) P.Soft(Art.Star,On(F.Hand),FVector2f(1,1)*(40+90*K),SpireRgb(0xd0f8ff),Time*9);
    }
    if(Who==SpireHero::Ren) P.Soft(Art.Glow,At+FVector2f(-8*Face,-24),FVector2f(76,76),SpireRgb(0xff8a30,.28f+.05f*FMath::Sin(Time*9)));
    DrawFour(P,A,At,Time); DrawSaw(P,A,At,F,Time); DrawOrgan(P,A,At,T,Time); DrawNine(P,A,At,Time); DrawGuestThings(P,A,At,Time);
    if(A.Focus)
    {
        // The line of the shot, narrowing onto it.
        const float K=float(A.Focus)/A.FocusLength;
        const FVector2f From=At+FVector2f(30*Face,-36), To=From+FVector2f(1200*Face,0);
        for(const float S:{-1.f,1.f}) P.Line(From,To+FVector2f(0,S*110*K),1.6f,1.6f,SpireRgb(A.MarkTone(S>0),.9f),SpireRgb(A.MarkTone(S>0),.5f));
        P.Line(From,To,2.2f,2.2f,SpireRgb(0xffffff,1-K*.7f),SpireRgb(0xffffff,.4f));
        P.Arc(From+FVector2f(60*Face,0),18+26*K,2.5f,Time*120,Time*120+300,1,SpireRgb(0xffffff,.8f),SpireRgb(0xffffff,.8f));
    }
    if(A.Root)
    {
        // Lines of light climb around whoever owns the room.
        for(int32 I=0;I<14;I++)
        {
            const float K=FMath::Frac(Time*(.7f+.09f*(I%5))+I*.31f), QX=At.X+(I-6.5f)*9;
            P.Rect(QX,At.Y-10-90*K,2.5f,5+I%3*5,SpireRgb(I%3?0x5ff0c0:0xffffff,.8f*(1-K)));
        }
        P.Soft(Art.Hoop,At-FVector2f(0,30),FVector2f(1,1)*(120+8*FMath::Sin(Time*6)),SpireRgb(0x5ff0c0,.5f));
    }
    if(A.Guard)
        P.Arc(At+FVector2f(0,-30),46,16,-80,80,A.Face,SpireRgb(MintHex,.75f),SpireRgb(0xffffff,.9f),1);
    if(A.bDive) for(int32 I=0;I<2;I++)
        P.Arc(At+FVector2f(0,-24),44,22,Time*1500+I*180,Time*1500+I*180+150,1,SpireRgb(0xffc24a,.85f),SpireRgb(0xfff6d0),1);

    if(A.Swing)
    {
        // The blade's path: snaps open, then thins out and fades.
        const float K=1-float(A.Swing)/A.SwingMax;
        const float Open=FMath::Min(1.f,K*4.5f+.35f), Fade=FMath::Clamp(1.25f-K*1.9f,0.f,1.f);
        const bool bLast=A.Combo==2;
        const float R=(Who==SpireHero::Juno?56.f:FMath::Min(Me.Reach*.92f,108.f))*(bLast?1.14f:1.f);
        const float Thick=(Who==SpireHero::Tessho?58.f:Who==SpireHero::Sable?46.f:28.f)*(1-K*.7f)*(bLast?1.25f:1.f);
        const float S0=A.Combo==1?100.f:bLast?-150.f:-112.f, S1=A.Combo==1?-98.f:bLast?78.f:70.f;
        const FVector2f C=At+FVector2f(8*Face,-30);
        auto Fine=[&](FLinearColor Q,float Q1){ Q.A=Fade*Q1; return Q; };
        P.Soft(Art.Glow,C+FVector2f(R*.5f*Face,0),FVector2f(R*2.4f,R*1.9f),Fine(Tone,.38f));
        switch(Who)
        {
        case SpireHero::Ione:
            // The rings fly out and come home.
            for(int32 I=0;I<2;I++)
            {
                const float Q=FMath::Sin(FMath::Clamp(K*1.15f-I*.12f,0.f,1.f)*PI);
                const FVector2f W=C+FVector2f((18+Me.Reach*Q)*Face,(I?-14.f:12.f)*(1-Q));
                P.Soft(Art.Streak,W-FVector2f(22*Face,0),FVector2f(130*Q,26),Fine(Tone,.8f));
                P.Arc(W,24,7,Time*1400+I*90,Time*1400+I*90+340,1,Tone,Edge,.9f);
                P.Soft(Art.Star,W,FVector2f(60,60),Fine(Edge,.8f),Time*8);
            }
            break;
        case SpireHero::Verrine:
        {
            // A golden wire cracks out from the baton.
            const float Reach=Me.Reach*FMath::Sin(FMath::Min(1.f,K*2.2f)*PI*.5f), Bend=(A.Combo==1?-1.f:1.f)*(bLast?64.f:42.f)*(1-K);
            FVector2f Last=On(F.Tip);
            for(int32 I=1;I<=10;I++)
            {
                const float Q=I/10.f;
                const FVector2f Next=C+FVector2f((22+Reach*Q)*Face,-FMath::Sin(Q*PI*1.5f)*Bend);
                P.Line(Last,Next,5,5,Fine(Tone,.5f),Fine(Tone,.5f),true); P.Line(Last,Next,2.2f,2.2f,Fine(SpireRgb(0xffd870),1),Fine(Edge,1));
                Last=Next;
            }
            P.Soft(Art.Star,Last,FVector2f(1,1)*110.f*(1-K),Fine(Edge,1),Time*6);
            break;
        }
        case SpireHero::Juno:
            if(!bPainted) for(int32 I=0;I<4;I++)
            {
                const float Y0=-24+I*14+(A.Combo-1)*5;
                P.Line(C+FVector2f(6*Face,Y0*.4f),C+FVector2f((R+18-I%2*16)*Face,Y0),1,(bLast?11.f:7.f)*(1-K),Fine(Tone,.2f),Fine(I%2?Edge:Tone,1));
            }
            P.Soft(Art.Star,C+FVector2f((R+8)*Face,-4),FVector2f(1,1)*(bLast?150.f:96.f)*(1-K*.7f),Fine(Edge,.9f),A.Combo*.5f);
            break;
        default:
            if(bPainted) break; // the painted sheets carry their own arcs
            P.Arc(C,R,Thick,S0,FMath::Lerp(S0,S1,Open),A.Face,Fine(Tone,.88f),Fine(Who==SpireHero::Sable?SpireRgb(0x140c30):Edge,1));
            P.Arc(C,R+8,3,S0+20,FMath::Lerp(S0,S1,Open),A.Face,Fine(Tone,.9f),Fine(Tone,.9f));
            if(Who==SpireHero::Ren) P.Arc(C+FVector2f(4*Face,8),R*.72f,Thick*.8f,S0+40,FMath::Lerp(S0+40,S1+24,Open),A.Face,Fine(SpireRgb(0xff6020),.7f),Fine(Edge,.8f));
            break;
        }
    }
    const int32 Held=A.Held();
    if(Held>=0) P.Sprite(Art.Props[A.Props[Held].Type%3],At+FVector2f(-2*Face,-78+FMath::Sin(Time*6)*1.5f),FLinearColor(1.15f,1.15f,1.15f,1),A.Face<0);
}

void ASpireHUD::DrawEffects(FSpirePainter& P,const ASpireController& A)
{
    const float T=A.Between();
    DrawFlair(P,A,GetWorld()->GetTimeSeconds());
    for(const FSpireDecal& D:A.Fx.Decals)
        if(D.bFloor) P.Rect(D.Pos.X-D.Size*.5f,D.Pos.Y,D.Size,3,SpireRgb(0x7a1026,.8f));
    for(const FSpireShot& S:A.Shots)
    {
        const FVector2f At(S.Pos-S.Vel*(1-T));
        const float Angle=FMath::Atan2(float(S.Vel.Y),float(S.Vel.X));
        const FVector2f Back=FVector2f(S.Vel).GetSafeNormal();
        const int32 Way=S.Vel.X<0?-1:1;
        if(S.Kind==ESpireShot::Gust)
        {
            const float K=FMath::Min(1.f,S.Life/12.f);
            P.Soft(Art.Glow,At,FVector2f(230,210),SpireRgb(0x6cd860,.4f*K));
            P.Arc(At-FVector2f(30.f*Way,0),70,30,-74,74,Way,SpireRgb(0x8cec7a,.85f*K),SpireRgb(0xffffff,K),1);
            P.Arc(At-FVector2f(58.f*Way,0),58,14,-60,60,Way,SpireRgb(0x8cec7a,.5f*K),SpireRgb(0xeaffdc,.6f*K),1);
            continue;
        }
        if(S.Kind==ESpireShot::Beast)
        {
            // A horned boar in loose brush strokes, legs swinging as it runs.
            const float Step=S.Life*.7f;
            const FVector2f O=At+FVector2f(0,-8+FMath::Sin(Step)*4);
            auto Q=[&](float QX,float QY){ return O+FVector2f(QX*Way,QY); };
            auto Ink=[&](FVector2f U,FVector2f W,float W0,float W1){ P.Line(U,W,W0+5,W1+5,SpireRgb(0x9070ff,.5f),SpireRgb(0x9070ff,.5f),true); P.Line(U,W,W0,W1,SpireRgb(0x140e2c),SpireRgb(0x2a1f58)); };
            P.Soft(Art.Glow,O,FVector2f(190,120),SpireRgb(0x7a50ff,.4f));
            for(int32 K=0;K<4;K++) { const float L=FMath::Sin(Step+K*1.7f)*15; Ink(Q(-22.f+K*15,6),Q(-22.f+K*15+L,27),8,3); }
            Ink(Q(-34,-2),Q(20,-6),24,34); Ink(Q(14,-6),Q(42,4),28,12); Ink(Q(-34,-4),Q(-56,-16+FMath::Sin(Step)*6),7,1);
            for(int32 K=0;K<4;K++) Ink(Q(-20.f+K*11,-18),Q(-32.f+K*11,-32),6,0);
            P.Line(Q(36,6),Q(56,-10),6,0,SpireRgb(0xffffff),SpireRgb(0xffffff)); P.Line(Q(30,4),Q(46,-14),5,0,SpireRgb(0xe0d8ff),SpireRgb(0xffffff));
            P.Rect(Q(28,-6).X-2,Q(28,-6).Y-2,4,4,SpireRgb(0xffd0e0));
            continue;
        }
        if(DrawRealmShot(P,A,S,At)) continue;
        const uint32 Hue=S.Friendly?0x35f0b8:0x9a40ff;
        P.Soft(Art.Glow,At,FVector2f(110,110),SpireRgb(Hue,.6f));
        P.Soft(Art.Streak,At-Back*24.f,FVector2f(110,40),SpireRgb(Hue,.9f),Angle);
        P.Soft(Art.Glow,At,FVector2f(34,34),SpireRgb(0xffffff));
        P.Soft(Art.Star,At,FVector2f(70,70),SpireRgb(Hue),A.Ticks*.2f);
    }
    // Smoke goes underneath so it never muddies the flashes.
    for(int32 Pass=0;Pass<2;Pass++) for(const FSpireBit& B:A.Fx.Bits)
    {
        if((B.Kind==ESpireBit::Smoke)!=(Pass==0)) continue;
        const float K=float(B.Life)/B.Max;
        const FVector2f At=B.Pos-B.Vel*(1-T);
        FLinearColor C=B.Color;
        switch(B.Kind)
        {
        case ESpireBit::Spark:
            C.A*=FMath::Min(1.f,K*2);
            P.Line(At-B.Vel*2.f,At,0,B.Size,FLinearColor(C.R,C.G*.6f,C.B*.4f,0),C,true);
            P.Rect(At.X-1,At.Y-1,2.4f,2.4f,FLinearColor(1,1,.9f,C.A));
            break;
        case ESpireBit::Drop:
            P.Line(At-B.Vel*.9f,At+B.Vel*.1f,B.Size*.5f,B.Size,C,C);
            break;
        case ESpireBit::Shard:
        {
            const FVector2f D(FMath::Cos(B.Angle)*B.Size,FMath::Sin(B.Angle)*B.Size);
            C.A=FMath::Min(1.f,K*3);
            P.Line(At-D,At+D,B.Size*1.2f,1,C,FLinearColor(1,1,1,C.A));
            break;
        }
        case ESpireBit::Gib:
            C.A=FMath::Min(1.f,K*5);
            P.Sprite(Art.Gibs[B.Art],At-FVector2f(0,4),C,false,Tx,B.Angle);
            break;
        case ESpireBit::Smoke:
            C.A*=K;
            P.Soft(Art.Puff,At,FVector2f(B.Size,B.Size),C,B.Angle,false);
            break;
        case ESpireBit::Glow:
            C.A*=K*K;
            P.Soft(Art.Glow,At,FVector2f(B.Size,B.Size),C);
            break;
        case ESpireBit::Star:
            C.A*=FMath::Min(1.f,K*1.6f);
            P.Soft(Art.Star,At,FVector2f(1,1)*FMath::Max(4.f,B.Size),C,B.Angle);
            break;
        case ESpireBit::Spike:
        {
            const FVector2f D(FMath::Cos(B.Angle),FMath::Sin(B.Angle));
            const float Out=(1-K)*B.Size*.9f;
            P.Line(At+D*(8+Out),At+D*(8+Out+B.Size*K),8*K+1,0,C,C);
            break;
        }
        case ESpireBit::Ring:
            C.A*=K;
            P.Soft(Art.Ring,At,FVector2f(B.Size,B.Size),C);
            break;
        }
    }
    for(const FSpireBeam& B:A.Fx.Beams)
    {
        const float K=float(B.Life)/B.Max;
        const FVector2f Mid=(B.A+B.B)*.5f, D=B.B-B.A;
        const float L=D.Size(), Angle=FMath::Atan2(D.Y,D.X);
        FLinearColor C=B.Color; C.A=FMath::Min(1.f,K*1.4f);
        P.Soft(Art.Streak,Mid,FVector2f(L*1.7f,B.Width*11*K),C,Angle);
        P.Line(B.A,B.B,0,B.Width*K,C,C);
        P.Line(B.A,B.B,0,B.Width*.5f*K,SpireRgb(0xffffff,C.A),SpireRgb(0xffffff,C.A));
        P.Soft(Art.Star,B.B,FVector2f(1,1)*190.f*K,SpireRgb(0xffd0f4));
    }
    for(const FSpireText& L:A.Labels)
    {
        const TCHAR First=L.Message[0];
        if(!A.Options.bNumbers&&(First==TEXT('-')||(First>=TEXT('0')&&First<=TEXT('9')))) continue;
        const float Pop=1+FMath::Max(0,L.Life-33)*.11f;
        FLinearColor C=L.Color; C.A=FMath::Min(1.f,L.Life/10.f);
        P.Text(L.Message,L.X,L.Y,C,L.Scale*Pop,.5f);
    }
}

void ASpireHUD::DrawRock(FSpirePainter& P,const ASpireController& A,float Cam,int32 Tier)
{
    // Floor, ceiling and rockfalls of one storey, in world coordinates, cut open at the shafts.
    constexpr float Slice=48;
    const float Floor=ASpireController::FloorOf(Tier);
    const bool bOutside=A.Painted(), bGrown=bOutside&&Tier<1;
    if(Tier&&A.Phase!=ESpirePhase::Hub&&!(A.Layers&(Tier<0?1:2))) return;
    if(bGrown&&!A.bHills) DrawRealmGround(P,A,Cam,Tier);
    else if(bGrown)
    {
        if(!(A.Layers&2)&&!Tier) P.Rect(Cam-170,Floor+100,1300,120,SpireRgb(0x20304a));
        if(!Art.bLoaded[FSpireArt::HillSheet]) P.Fade(Cam-170,Floor,1300,110,SpireRgb(0x6a8058),SpireRgb(0x20304a));
        else for(int32 I=FMath::FloorToInt((Cam-180)/Slice);I<=FMath::FloorToInt((Cam+1140)/Slice);I++)
        {
            const float U=float((I%8+8)%8)*32;
            if(A.ShaftAt(I*Slice+Slice*.5f,Tier,0)) continue;
            if(Tier) P.Rect(I*Slice,Floor+100,Slice+.5f,30,SpireRgb(0x20304a));
            P.Tile(Art.Hill(FSpireArt::HillGround),FVector2f(I*Slice,Floor-18),U,U+32);
        }
    }
    const bool bHub=A.Phase==ESpirePhase::Hub&&!A.Shafts.Num();
    const FLinearColor Dark=SpireRgb(0x070e17), Tint=Tier>0?SpireRgb(0x8c8ce0):Tier<0?SpireRgb(0xf0c0b8):FLinearColor(1,1,1,1);
    for(int32 I=FMath::FloorToInt((Cam-180)/Slice);I<=FMath::FloorToInt((Cam+1140)/Slice);I++)
    {
        const float X=I*Slice, U=float((I%8+8)%8)*32;
        if(!bGrown&&(bHub||!A.ShaftAt(X+Slice*.5f,Tier,0)))
        {
            P.Tile(Art.Ground,FVector2f(X,Floor),U,U+32,Tint);
            P.Rect(X,Floor+106,Slice+.5f,60,Dark);
        }
        if(Tier<0||(Tier==0&&bOutside&&A.bOpen)||(!bHub&&A.ShaftAt(X+Slice*.5f,Tier-1,0))) continue;
        P.Tile(Art.Ceiling,FVector2f(X,Floor-ASpireController::Floor0-18),U,U+32,Tint);
        P.Rect(X,Floor-ASpireController::Floor0-60,Slice+.5f,44,Dark);
    }
    if(bHub) return;
    for(const FSpireShaft& S:A.Shafts)
        if(S.Tier==Tier) for(int32 K=0;K<2;K++)
        {
            const float X=K?S.B:S.A;
            P.Fade(X-(K?0:9),Floor-2,9,150,SpireRgb(0x3c5a62),SpireRgb(0x0c1822)); P.Rect(X-(K?0:9),Floor-6,9,5,SpireRgb(0x7fb8a0));
        }
    for(const FSpireBlock& B:A.Blocks)
    {
        if(B.Tier!=Tier||B.B<Cam-160||B.A>Cam+1120) continue;
        const float Top=Tier<0?Floor-330:Floor-ASpireController::Floor0;
        P.Rect(B.A+16,Top,B.B-B.A-32,Floor-Top+10,Dark);
        // Stacked boulders down both sides, drawn in slices: each bulges out, lit on top and dark underneath.
        for(int32 Side=0;Side<2;Side++)
        {
            const float In=Side?B.B-24:B.A+24, Way=Side?1.f:-1.f;
            const int32 Seed=int32(B.A)+Side*7;
            int32 Row=0;
            for(float Y0=Top;Y0<Floor;Row++)
            {
                const float Tall=FMath::Min(33.f+3*FMath::FloorToInt(Noise01(Row,Seed)*9),Floor+3-Y0), Reach=14+3*FMath::FloorToInt(Noise01(Row,Seed+3)*8);
                for(float D=0;D<Tall;D+=3)
                {
                    const float Q=(D+1.5f)/Tall, Bulge=FMath::Sqrt(FMath::Max(0.f,1-FMath::Square(Q*2-1)));
                    const float Out=3*FMath::RoundToInt((Reach+Bulge*14)/3), Y=Y0+D, H=FMath::Min(3.f,Tall-D);
                    auto Strip=[&](float From,float To,uint32 Hue) { const FLinearColor C=SpireRgb(Hue); P.Rect(FMath::Min(In+From*Way,In+To*Way),Y,FMath::Abs(To-From),H+.2f,FLinearColor(C.R*Tint.R,C.G*Tint.G,C.B*Tint.B,1)); };
                    const float Shade=3*FMath::FloorToInt((2+Bulge*4)*(1.15f-Q)+Noise01(Row*17+int32(D),Seed)*1.4f);
                    Strip(0,Out,Q>.9f?0x050b13:0x0a141d);
                    if(Q<.9f&&Shade>0) { Strip(Out-Shade*2,Out,0x15242e); Strip(Out-Shade,Out,Q<.4f?0x2c424c:0x1e303a); }
                    if(Q<.35f&&Noise01(Row*31+int32(D),Seed+9)>.3f) Strip(Out-3,Out,0x24685a);
                }
                Y0+=Tall;
            }
        }
        if(B.B-B.A<400)
        {
            // Loose boulders at the foot say this is a fall, not a wall.
            for(int32 K=0;K<7;K++)
            {
                const float R=13+Noise01(K,int32(B.A))*17, X=FMath::Lerp(B.A-22,B.B+22,K/6.f);
                P.Soft(Art.Puff,FVector2f(X,Floor-R*.5f),FVector2f(R*3,R*2.4f),SpireRgb(0x0b141d),K,false);
                P.Line(FVector2f(X-R,Floor-R*.4f),FVector2f(X+R*.8f,Floor-R*.6f),R*1.3f,R*.9f,SpireRgb(0x2c424c),SpireRgb(0x16242e));
                P.Line(FVector2f(X-R*.8f,Floor-R*.95f),FVector2f(X+R*.6f,Floor-R),2.4f,1.6f,SpireRgb(0x7fa8a0),SpireRgb(0x4a7070));
            }
        }
    }
}

void ASpireHUD::DrawFront(FSpirePainter& P,const ASpireController& A,float Cam,float Time)
{
    // Low mist, drifting embers and falling petals, all on slightly different planes.
    const bool bFine=A.Options.bFine;
    if(A.Scened()) { DrawRealmFront(P,A,Cam,Time); return; }
    if(A.bHills)
    {
        // Loose pages on the wind, and grass close to the eye.
        for(int32 I=0;I<(bFine?26:9);I++)
        {
            const float Near=.7f+Noise01(I,20)*.8f, X=FMath::Fmod(Noise01(I,22)*1280-Cam*Near-Time*(46+Noise01(I,21)*70)+128000,1280.f)-160;
            const FVector2f At(Cam+X,60+Noise01(I,23)*420+FMath::Sin(Time*1.6f+I)*22);
            const float Q=Time*2.4f+I*1.7f;
            const FVector2f D(FMath::Cos(Q)*7*Near,FMath::Sin(Q*.8f)*4*Near);
            P.Line(At-D,At+D,7*Near,6*Near,SpireRgb(I%4?0xf4eeda:0xa8c4e8,.9f),SpireRgb(I%4?0xd8d2bc:0x7ea0cc,.9f));
            if(I%5==0) P.Rect(At.X-1.5f,At.Y-1.5f,3,3,SpireRgb(0x1fa070));
        }
        if(!Art.bLoaded[FSpireArt::HillSheet]) return;
        constexpr float Wide=768*Tx;
        const float Shift=Cam*1.35f;
        for(int32 I=FMath::FloorToInt((Shift-180)/Wide);I<=FMath::FloorToInt((Shift+1140)/Wide);I++) P.Sprite(Art.Hill(FSpireArt::HillFront),FVector2f(Cam-Shift+I*Wide,38));
        return;
    }
    if(bFine) for(int32 L=0;L<2;L++) for(int32 I=0;I<4;I++)
    {
        const float X=FMath::Fmod(I*430-Cam*(1.05f+L*.12f)+Time*(9+L*8)+86000,1720.f)-380;
        P.Soft(Art.Fog,FVector2f(Cam+X,Ground-8+L*34),FVector2f(620,150),SpireRgb(L?0x2f8f8a:0xc9624a,L?.22f:.13f));
    }
    for(int32 I=0;I<(bFine?56:16);I++)
    {
        const float Depth=.7f+Noise01(I,20)*.75f, Speed=14+Noise01(I,21)*30;
        const float X=FMath::Fmod(Noise01(I,22)*1280-Cam*Depth-Time*Speed*.8f+128000,1280.f)-160;
        const float Y=FMath::Fmod(Noise01(I,23)*600+Time*Speed*(I%3?.55f:-.5f)+60000,600.f)-30;
        const FVector2f At(Cam+X+FMath::Sin(Time*1.3f+I)*10,Y);
        if(I%3)
        {
            const float Q=Time*2.2f+I;
            const FVector2f D(FMath::Cos(Q)*4*Depth,FMath::Sin(Q*.7f)*2.6f*Depth);
            P.Line(At-D,At+D,3.4f*Depth,1.2f*Depth,SpireRgb(0xd8483e,.8f),SpireRgb(0xff8a5a,.8f));
        }
        else P.Soft(Art.Glow,At,FVector2f(11,11)*Depth,SpireRgb(0x8effd8,.5f+.4f*FMath::Sin(Time*2+I)));
    }
    const float Fore=Cam*1.45f;
    for(int32 I=FMath::FloorToInt(Fore/330)-1;I<FMath::FloorToInt(Fore/330)+5;I++)
        P.Sprite(Art.Leaves[((I%4)+4)%4],FVector2f(Cam+I*330-Fore+Noise01(I,30)*150,556+Noise01(I,31)*16),FLinearColor(1,1,1,1),I%2==0,2.4f);
}
void ASpireHUD::DrawPain(FSpirePainter& P,const ASpireController& A,float Cam,float Time)
{
    // Vignette, and a red pulse when hurt.
    P.Screen();
    const float Out=FSpirePainter::Bleed(Canvas->SizeX,Canvas->SizeY);
    if(!A.Painted())
    {
        P.Fade(-130,0,1220,90,SpireRgb(0x03060c,.72f),SpireRgb(0x03060c,0));
        P.Fade(-130,470,1220,70,SpireRgb(0x03060c,0),SpireRgb(0x03060c,.75f));
        P.Soft(Art.Glow,FVector2f(-Out,270),FVector2f(330,1000),SpireRgb(0x03060c,.6f),0,false);
        P.Soft(Art.Glow,FVector2f(960+Out,270),FVector2f(330,1000),SpireRgb(0x03060c,.6f),0,false);
    }
    else P.Fade(-130,474,1220,66,SpireRgb(0x03060c,0),SpireRgb(0x03060c,.62f));
    const bool bLow=A.Phase==ESpirePhase::Run&&A.HP<=30;
    const float Pain=FMath::Max(A.Hurting/14.f,bLow?.35f+.15f*FMath::Sin(Time*5):0.f);
    if(Pain>0)
    {
        P.Soft(Art.Glow,FVector2f(-Out,270),FVector2f(420,1100),SpireRgb(0xb01028,.42f*Pain),0,false);
        P.Soft(Art.Glow,FVector2f(960+Out,270),FVector2f(420,1100),SpireRgb(0xb01028,.42f*Pain),0,false);
    }
}

void ASpireHUD::DrawPower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float Size,uint32 Tint,float Alpha)
{
    if(Who<SpireHero::First) { DrawSign(P,FSpireArt::UiAction,(bUltimate?FSpireArt::UltimateOf:FSpireArt::SkillOf)+Who,At,Size,Tint,Alpha); return; }
    const uint32 Tone=Tint==0xffffff?SpireHeroInfo(Who).Tone:Tint;
    auto Cut=[&](float X0,float Y0,float X1,float Y1,float Wide,uint32 C){ P.Line(At+FVector2f(X0,Y0)*Size,At+FVector2f(X1,Y1)*Size,Wide*Size,Wide*Size,SpireRgb(C,Alpha),SpireRgb(C,Alpha)); };
    if(DrawOrganPower(P,Who,bUltimate,At,Size,Tint,Alpha)||DrawSawPower(P,Who,bUltimate,At,Size,Tint,Alpha)||DrawFourPower(P,Who,bUltimate,At,Size,Tint,Alpha)||DrawNinePower(P,Who,bUltimate,At,Size,Tint,Alpha)||DrawGuestPower(P,Who,bUltimate,At,Size,Tint,Alpha)) return;
    if(Who==SpireHero::Fashion)
    {
        if(bUltimate)
        {
            // Crosshair with a cut through it.
            P.Arc(At,.27f*Size,.07f*Size,0,360,1,SpireRgb(Tone,Alpha),SpireRgb(Tone,Alpha));
            for(const float S:{-1.f,1.f}) { Cut(S*.2f,0,S*.42f,0,.07f,Tint); Cut(0,S*.2f,0,S*.42f,.07f,Tint); }
            Cut(-.12f,.12f,.12f,-.12f,.07f,Tint);
            return;
        }
        // A small pistol and what leaves it.
        Cut(-.28f,-.1f,.2f,-.1f,.16f,Tint); Cut(-.2f,-.06f,-.26f,.28f,.15f,Tint); Cut(-.06f,.02f,-.04f,.12f,.06f,Tone); Cut(.28f,-.1f,.42f,-.1f,.06f,Tone);
        return;
    }
    if(bUltimate)
    {
        // A prompt, waiting for its one word.
        for(const float S:{-.32f,.32f}) Cut(-.36f,S,.36f,S,.06f,Tone);
        for(const float S:{-.36f,.36f}) Cut(S,-.34f,S,.34f,.06f,Tone);
        Cut(-.22f,-.14f,-.05f,0,.08f,Tint); Cut(-.05f,0,-.22f,.14f,.08f,Tint); Cut(.04f,.15f,.23f,.15f,.08f,Tint);
        return;
    }
    // Brackets closing on a weak spot.
    for(const float S:{-1.f,1.f}) { Cut(S*.2f,-.32f,S*.36f,-.32f,.07f,Tone); Cut(S*.36f,-.34f,S*.36f,.34f,.07f,Tone); Cut(S*.2f,.32f,S*.36f,.32f,.07f,Tone); }
    Cut(-.14f,-.14f,.14f,.14f,.09f,Tint); Cut(.14f,-.14f,-.14f,.14f,.09f,Tint);
}
void ASpireHUD::DrawSlots(FSpirePainter& P,const ASpireController& A)
{
    using FA=FSpireArt;
    const int32 Who=A.Hero();
    const FSpireHeroInfo& Me=SpireHeroInfo(Who);
    auto Slot=[&](int32 I,float X,float S,int32 Sign,const TCHAR* Key,const FKey& Button,int32 Wait,int32 Whole)
    {
        if(Cooling[I]&&!Wait) Burst[I]=1;
        Cooling[I]=Wait>0;
        Burst[I]=FMath::Max(0.f,Burst[I]-.04f);
        Press[I]+=((A.KeyDown(Button)?1.f:0.f)-Press[I])*.4f;
        const float Y=526-S+2*Press[I];
        if(Burst[I]>0) P.Soft(Art.Glow,FVector2f(X+S*.5f,Y+S*.5f),FVector2f(S,S)*3,SpireRgb(Me.Tone,Burst[I]));
        DrawKit(P,Wait?FA::Slot:FA::SlotOn,X,Y,S,S);
        if(I&&Sign!=FA::ShadowSign) DrawPower(P,Who,I==2,FVector2f(X+S*.5f,Y+S*.5f),S*.78f,Wait?0x66727e:0xffffff);
        else if(I||!DrawSawIcon(P,A,A.SawForm*3,FVector2f(X+S*.5f,Y+S*.5f),S*.78f,Wait>0,1)) DrawSign(P,FA::UiAction,Sign,FVector2f(X+S*.5f,Y+S*.5f),S*.78f,Wait?0x66727e:0xffffff);
        if(Wait)
        {
            const float H=(S-6)*Wait/Whole;
            P.Rect(X+3,Y+S-3-H,S-6,H,SpireRgb(0x05080f,.66f));
            P.Text(FString::FromInt((Wait+59)/60),X+S*.5f,Y+S*.5f-7,SpireRgb(0xffffff),2,.5f);
        }
        const float W=P.TextWidth(Key,1.3f)+8;
        P.Rect(X+S*.5f-W*.5f,Y-9,W,14,SpireRgb(0x0a121e,.95f)); P.Text(Key,X+S*.5f,Y-6,SpireRgb(PaleHex),1.3f,.5f);
    };
    const int32 Blade=Who==SpireHero::Juno||Who==SpireHero::Tamsin||Who==SpireHero::Jay?int32(FA::Blunt):Who==SpireHero::Sable?int32(FA::Brush):int32(FA::Blade);
    Slot(0,22,46,Blade,A.bPad?TEXT("SQ"):TEXT("J"),EKeys::J,0,1);
    Slot(1,74,46,A.Shade?int32(FA::ShadowSign):FA::SkillOf+Who,A.bPad?TEXT("TR"):TEXT("K"),EKeys::K,A.Bolt,Me.SkillWait);
    Slot(2,126,56,FA::UltimateOf+Who,A.bPad?TEXT("R2"):TEXT("Q"),EKeys::Q,A.Nova,Me.UltimateWait);
}

void ASpireHUD::DrawStatus(FSpirePainter& P,const ASpireController& A,float Time)
{
    const USpireSave& Data=*A.Profile;
    auto Bar=[&](float X,float Y,float W,float H,float Fill,float Late,uint32 Top,uint32 Low)
    {
        P.Rect(X-4,Y-4,W+8,H+8,SpireRgb(0x05080f,.55f)); P.Rect(X-2,Y-2,W+4,H+4,SpireRgb(0x5a4a34)); P.Rect(X-1,Y-1,W+2,H+2,SpireRgb(InkHex));
        P.Rect(X,Y,W*FMath::Clamp(Late,0.f,1.f),H,SpireRgb(0xffe3b0));
        P.Fade(X,Y,W*FMath::Clamp(Fill,0.f,1.f),H,SpireRgb(Top),SpireRgb(Low));
        P.Rect(X,Y,W*FMath::Clamp(Fill,0.f,1.f),H*.22f,SpireRgb(0xffffff,.28f));
    };
    const int32 MaxHP=A.MaxHealth();
    const float Wide=FMath::Min(300.f,170.f+Data.Health*12);
    // Low health beats like a pulse.
    if(A.HP<MaxHP*.3f) P.Soft(Art.Glow,FVector2f(26+Wide*.5f,33),FVector2f(Wide*1.4f,90),SpireRgb(0xff3030,.25f+.2f*FMath::Sin(Time*7)));
    Bar(26,24,Wide,18,float(A.HP)/MaxHP,A.Drain,0xff5a52,0x9c1430);
    P.Text(FString::Printf(TEXT("%d/%d"),FMath::Max(0,A.HP),MaxHP),26+Wide*.5f,27,SpireRgb(0xffffff),1.7f,.5f);
    Bar(26,51,Wide*.72f,7,A.Energy/100,0,0x9dffe8,0x1c9f86);

    // Weapon and skills, bottom left; the touch buttons carry them instead on a phone.
    if(!A.bTouch||A.bPad) DrawSlots(P,A);
    if(A.Root)
    {
        const float K=float(A.Root)/A.RootLength;
        P.Text(TEXT("ROOT ACCESS"),480,124,SpireRgb(0x5ff0c0,.75f+.25f*FMath::Sin(Time*8)),2.2f,.5f);
        P.Rect(390,144,180,5,SpireRgb(InkHex,.8f)); P.Rect(390,144,180*K,5,SpireRgb(0x5ff0c0));
    }
    if(A.Hero()==SpireHero::Fashion)
    {
        for(int32 I=0;I<A.RoundsFull;I++) P.Rect(27+I*11,65,7,11,I<A.Rounds?SpireRgb(0xffd98a):SpireRgb(0x2a3640,.9f));
        P.Text(TEXT("STYLE"),104,64,SpireRgb(A.Style?0xffffff:0x7a8890),1.4f);
        for(int32 I=0;I<A.StyleFull;I++) P.Rect(150+I*13,66,10,8,I<A.Style?SpireRgb(A.MarkTone(I%2>0)):SpireRgb(0x2a3640,.9f));
        if(A.Focus) P.Text(TEXT("AIM"),480,124,SpireRgb(0xffffff),2.4f,.5f);
    }
    DrawFourStatus(P,A,Time); DrawSawStatus(P,A,Time); DrawOrganStatus(P,A,Time); DrawNineStatus(P,A,Time); DrawGuestStatus(P,A,Time);
    if(A.Hero()==SpireHero::Jay&&A.Patches()) P.Text(FString::Printf(TEXT("PATCHES %d"),A.Patches()),26,62,SpireRgb(0x5ff0c0),1.4f);
    if(A.Hero()==SpireHero::Bastian)
    {
        const float Ready=1-float(A.Quilt)/A.QuiltLength;
        P.Text(TEXT("QUILT"),26,62,SpireRgb(A.Quilt?0x7a8890:0x8fd4ec),1.4f);
        P.Rect(78,64,70,5,SpireRgb(InkHex,.8f)); P.Rect(78,64,70*Ready,5,SpireRgb(A.Quilt?0x4a7486:0x8fd4ec));
    }
    if(A.Hero()==SpireHero::Tamsin)
    {
        int32 Held=0;
        for(const FSpireEnemy& E:A.Enemies) Held+=E.HP>0&&E.bBid;
        P.Text(TEXT("MARKS"),26,62,SpireRgb(Held?0xffcf4a:0x7a8890),1.4f);
        for(int32 I=0;I<3;I++) P.Sprite(Art.Icons[5],FVector2f(80.f+I*16,67),I<Held?FLinearColor(1,1,1,1):SpireRgb(0x2a3640),false,.8f);
    }
    DrawBuild(P,A,Time); DrawPerksHeld(P,A);
    DrawCarried(P,A,Time);
    P.Sprite(Art.Icons[5],FVector2f(926,32),FLinearColor(1,1,1,1),false,1.2f);
    P.Text(FString::FromInt(A.Loot),908,26,SpireRgb(GoldHex),2.2f,1);
    if(A.Options.bMap) DrawMap(P,A,Time);

    for(const FSpireEnemy& E:A.Enemies)
        if(A.Facing(E))
        {
            P.Text(E.Look?SpireRealmInfo(E.Look).Boss:TEXT("WARDEN OF THE GATE"),480,36,SpireRgb(PaleHex),1.9f,.5f);
            Bar(290,58,380,10,float(E.HP)/E.Max,E.Drain,SpireRealmInfo(E.Look).Tone,SpireRealmInfo(E.Look).Edge);
            if(E.Look==2)
            {
                // One mark for every life she can still spend.
                const int32 Left=A.Bound();
                for(int32 I=0;I<Left;I++) { const FVector2f Q(480+(I-(Left-1)*.5f)*20,82); P.Soft(Art.Disc,Q,FVector2f(14,14),SpireRgb(0x0e3a30),0,false); P.Soft(Art.Disc,Q,FVector2f(9,9),SpireRgb(0x5cf0b0),0,false); }
                if(!Left) P.Text(TEXT("NO ONE LEFT TO PAY"),480,76,SpireRgb(0xffd870),1.4f,.5f);
            }
        }

    // Controls fade once the player has had a moment with them.
    const float Hint=!A.Options.bTips?0.f:A.Phase==ESpirePhase::Run?FMath::Clamp((720-A.RunTicks)/120.f,0.f,1.f):0;
    if(Hint>0)
    {
        if(A.bPad)
        {
            P.Text(TEXT("CROSS JUMP  SQUARE ATTACK  CIRCLE ROLL  R1 PARRY  TRIANGLE SKILL  R2 ULTIMATE  L1 THROW"),680,492,SpireRgb(PaleHex,Hint),1.05f,.5f);
            P.Text(TEXT("CIRCLE THEN SQUARE  DASH CUT      IN THE AIR  DOWN + SQUARE  DIVE"),680,508,SpireRgb(MintHex,Hint),1.25f,.5f);
            return;
        }
        if(A.bTouch)
        {
            P.Text(TEXT("ROLL AS YOU LAND: SKIP LIKE A STONE"),480,80,SpireRgb(PaleHex,Hint),1.6f,.5f);
            P.Text(TEXT("IN THE AIR, STICK DOWN AND ATTACK: DIVE"),480,98,SpireRgb(MintHex,Hint),1.6f,.5f);
            return;
        }
        P.Text(TEXT("A/D MOVE   W W JUMP   SHIFT ROLL   J ATTACK   E PARRY   F USE   R BOMB"),690,492,SpireRgb(PaleHex,Hint),1.2f,.5f);
        P.Text(TEXT("AIR S+J  DIVE    ROLL AS YOU LAND  SKIP    JUMP AT A WALL  KICK"),690,508,SpireRgb(MintHex,Hint),1.15f,.5f);
    }
}

void ASpireHUD::DrawMap(FSpirePainter& P,const ASpireController& A,float Time)
{
    // The storeys this map has, filled in as they are walked.
    if(A.RoomA>0) return;
    const float W=170, X0=932-W, Y0=58, Scale=W/(A.Gate+200), Row=13;
    P.Rect(X0-6,Y0-5,W+12,Row*3+7,SpireRgb(InkHex,.6f));
    for(int32 T=0;T<3;T++) if(T==1||A.Layers&(T?2:1))
        for(int32 I=0;I<A.Seen[T].Num();I++)
        {
            if(!A.Seen[T][I]) continue;
            const float X=I*A.SeenStep, Mid=X+A.SeenStep*.5f, Y=Y0+T*Row;
            bool bRock=false;
            for(const FSpireBlock& B:A.Blocks) if(B.Tier==T-1&&Mid>B.A&&Mid<B.B) bRock=true;
            if(bRock) { P.Rect(X0+X*Scale,Y,A.SeenStep*Scale+.3f,Row-3,SpireRgb(0x54606a,.8f)); continue; }
            P.Rect(X0+X*Scale,Y,A.SeenStep*Scale+.3f,Row-3,SpireRgb(T==0?0xb0604c:T==1?0x2f8f88:0x5a4cb0,.75f));
            if(A.ShaftAt(Mid,T-1,0)) P.Rect(X0+X*Scale,Y+Row-3,A.SeenStep*Scale+.3f,3,SpireRgb(PaleHex,.8f));
        }
    for(const FSpireChest& C:A.Chests)
    {
        const int32 T=A.TierAt(C.Pos.Y)+1, I=FMath::FloorToInt(C.Pos.X/A.SeenStep);
        if(!C.Open&&C.Pos.X<A.Gate&&A.Seen[T].IsValidIndex(I)&&(A.Seen[T][I]||A.Has(SpireItem::Map)||A.Perk(SpirePerk::OldMap))) P.Rect(X0+C.Pos.X*Scale-2,Y0+T*Row+3,4,4,SpireRgb(GoldHex));
    }
    auto Sign=[&](float X,uint32 Tone){ const int32 I=FMath::FloorToInt(X/A.SeenStep); if(X>0&&A.Seen[1].IsValidIndex(I)&&A.Seen[1][I]) P.Rect(X0+X*Scale-2,Y0+Row+2,5,6,SpireRgb(Tone)); };
    if(A.Perk(SpirePerk::OldMap)) for(const FSpireDoor& D:A.Doors) if((D.Kind==1||D.Kind==2)&&!D.bUsed&&D.Pos.X<A.Gate) { P.Rect(X0+D.Pos.X*Scale-3,Y0+Row+1,7,8,SpireRgb(InkHex)); P.Rect(X0+D.Pos.X*Scale-2,Y0+Row+2,5,6,SpireRgb(GoldHex)); }
    Sign(A.Stall,0xffffff); Sign(A.Fountain,0xff9ac0);
    for(const FSpireFight& F:A.Fights) if(F.Kind<2&&F.State<2) Sign((F.A+F.B)*.5f,0xff6a4a);
    P.Rect(X0+A.Gate*Scale-1,Y0+Row,3,Row-3,SpireRgb(A.Locked()?RedHex:MintHex));
    const float Beat=3+FMath::Sin(Time*6);
    P.Rect(X0+A.X*Scale-Beat,Y0+(A.TierAt(A.Y)+1)*Row+5-Beat,Beat*2,Beat*2,SpireRgb(0xffffff));
}

void ASpireHUD::DrawHeroes(FSpirePainter& P,const ASpireController& A,float Time)
{
    const USpireSave& Data=*A.Profile;
    const int32 Who=A.Hero();
    const FSpireHeroInfo& Me=SpireHeroInfo(Who);
    // The chosen hero, large, going through their moves.
    const FVector2f Stand(172,398);
    P.Soft(Art.Glow,Stand+FVector2f(0,-120),FVector2f(480,520),SpireRgb(Me.Tone,.34f));
    P.Soft(Art.Streak,Stand+FVector2f(0,4),FVector2f(420,40),SpireRgb(Me.Tone,.8f));
    P.Soft(Art.Glow,Stand+FVector2f(0,6),FVector2f(260,34),SpireRgb(0x000000,.8f),0,false);
    const float Loop=FMath::Fmod(Time,6.f);
    const ESpireClip Act=Loop<.9f?ESpireClip::Select:Loop<2.6f?ESpireClip::Idle:Loop<3.05f?ESpireClip::SlashA:Loop<3.5f?ESpireClip::SlashB:Loop<4.05f?ESpireClip::SlashC:ESpireClip::Run;
    const float Alpha=Loop<.9f?Loop/.9f:Loop<2.6f?FMath::Frac(Loop/1.f):Loop<3.05f?(Loop-2.6f)/.45f:Loop<3.5f?(Loop-3.05f)/.45f:Loop<4.05f?(Loop-3.5f)/.55f:FMath::Frac((Loop-4.05f)/.65f);
    P.Sprite(Art.Hero(Who,A.WornSkin(Who),Act,Alpha),Stand,FLinearColor(1.1f,1.1f,1.1f,1),false,3.6f);

    P.Rect(330,84,600,222,SpireRgb(InkHex,.72f)); P.Rect(330,84,4,222,SpireRgb(Me.Tone));
    P.Text(Me.Name,350,98,SpireRgb(Me.Tone),4.4f);
    P.Text(SpireLookName(Who,A.WornSkin(Who)),350,136,SpireRgb(PaleHex),1.9f);
    P.Text(A.ArmOf(Who)<0?Me.Weapon:SpireArmName(Who,A.ArmOf(Who)),350,155,SpireRgb(0x9fb4b4),1.6f);
    P.Text(TEXT("SPECIALITY"),350,182,SpireRgb(GoldHex),1.5f);
    for(int32 I=0;I<2;I++) P.Text(Me.Passive[I],350,197.f+I*15,SpireRgb(PaleHex),1.6f);
    P.Text(FString::Printf(TEXT("%s%s"),A.bTouch?TEXT(""):A.bPad?TEXT("TRIANGLE  "):TEXT("K  "),Me.Skill),350,236,SpireRgb(MintHex),1.8f);
    P.Text(Me.SkillText,350,252,SpireRgb(PaleHex),1.4f);
    P.Text(FString::Printf(TEXT("%s%s"),A.bTouch?TEXT(""):A.bPad?TEXT("R2  "):TEXT("Q  "),Me.Ultimate),350,270,SpireRgb(MintHex),1.8f);
    P.Text(Me.UltimateText,350,286,SpireRgb(PaleHex),1.4f);
    const TCHAR* Stats[]={TEXT("POWER"),TEXT("REACH"),TEXT("SPEED"),TEXT("HEALTH")};
    for(int32 I=0;I<4;I++)
    {
        P.Text(Stats[I],778,104.f+I*19,SpireRgb(0x9fb4b4),1.4f,1);
        for(int32 K=0;K<5;K++) P.Rect(788.f+K*25,103.f+I*19,21,10,K<Me.Bars[I]?SpireRgb(Me.Tone):SpireRgb(0x2a3640));
    }
    auto Upgrade=[&](float X,const TCHAR* Key,const TCHAR* What,int32 Level)
    {
        const int32 Cost=A.UpgradeCost(Level);
        const bool bCan=Data.Bank>=Cost;
        P.Rect(X-1.5f,310.5f,193,43,SpireRgb(bCan?0x3f7a78:0x2a3640)); P.Fade(X,312,190,40,SpireRgb(0x16283a),SpireRgb(0x0a121e)); P.Rect(X,312,4,40,SpireRgb(bCan?MintHex:0x4a5a66));
        if(!A.bTouch) P.Text(Key,X+11,326,SpireRgb(bCan?MintHex:0x7a8a94),2);
        P.Text(What,X+(A.bPad?39:31),327,SpireRgb(bCan?PaleHex:0x8a949c),1.5f);
        P.Sprite(Art.Icons[5],FVector2f(X+176,333),FLinearColor(1,1,1,bCan?1:.5f),false,.8f);
        P.Text(FString::FromInt(Cost),X+165,327,SpireRgb(bCan?GoldHex:0x8a7a5a),1.6f,1);
    };
    Upgrade(330,A.bPad?TEXT("SQ"):TEXT("H"),TEXT("+15 HEALTH"),Data.Health);
    Upgrade(535,A.bPad?TEXT("R1"):TEXT("G"),TEXT("+3 DAMAGE"),Data.Power);
    DrawButton(P,{835,332},{95,20},TEXT(""),0xff5ad0,true,true);
    P.Text(A.bTouch?TEXT("SHOP"):A.bPad?TEXT("TR   SHOP"):TEXT("E   SHOP"),835,326,SpireRgb(0xffb0e8),2,.5f);

    DrawRoster(P,A,414,Time);
    if(Who==SpireHero::Fashion) DrawButton(P,A.StyleAt,A.StyleHalf,A.bTouch?TEXT("STYLE"):A.bPad?TEXT("L1  STYLE"):TEXT("R  STYLE"),MintHex,A.Hover==EKeys::R,true,1.9f);
    DrawClassTabs(P,A);
}

void ASpireHUD::DrawTrails(FSpirePainter& P,const ASpireController& A,float Time)
{
    P.Text(TEXT("A NEW LOOK FOR EVERY BOMB YOU THROW. IT NEVER CHANGES THE DAMAGE."),480,92,SpireRgb(0x9fb4b4),1.5f,.5f);
    for(int32 I=0;I<SpireTrailCount;I++)
    {
        const FSpireBombLook& T=SpireTrailInfo(I);
        const FVector2f At=A.TrailAt(I);
        const bool bOwned=A.Profile->Trails>>I&1, bUsed=A.Profile->Trail==I+1, bCan=A.Profile->Bank>=T.Price, bLit=A.bPad?A.Pick==I:A.Hover==A.TrailKey(I);
        P.Soft(Art.Glow,At,FVector2f(230,220),SpireRgb(T.Tone,I==8?.3f+.08f*FMath::Sin(Time*3):.14f));
        P.Rect(At.X-77,At.Y-71,154,142,SpireRgb(bLit?0xffffff:T.Tone)); P.Fade(At.X-75,At.Y-69,150,138,SpireRgb(0x1a2838),SpireRgb(0x080e18));
        // Thrown across the card, then its blast.
        const float K=FMath::Fmod(Time*.55f+I*.23f,1.f);
        if(K<.45f)
        {
            const float Q=K/.45f;
            const FVector2f B=At+FVector2f(-52+Q*56,-14-26*FMath::Sin(Q*3.1416f));
            if(const FSpireFrame* S=Art.Bomb(FSpireArt::ShopTrail,I,FMath::Frac(Time*1.75f))) P.Sprite(*S,B,FLinearColor(1,1,1,1),false,1.1f,FMath::Atan2(-26*3.1416f*FMath::Cos(Q*3.1416f),56.f));
            if(const FSpireFrame* S=Art.Bomb(FSpireArt::BombFlight,0,FMath::Frac(Q*2))) P.Sprite(*S,B,FLinearColor(1,1,1,1),false,1.1f);
        }
        else if(const FSpireFrame* S=Art.Bomb(FSpireArt::ShopBlast,I,(K-.45f)/.55f)) P.Sprite(*S,At+FVector2f(4,I==6?-40.f:I==8?-32.f:-24.f),FLinearColor(1,1,1,1),false,.68f);
        P.Text(T.Tier,At.X-66,At.Y-62,SpireRgb(T.Tone),1.2f);
        P.Text(T.Name,At.X,At.Y+24,SpireRgb(PaleHex),1.4f,.5f);
        if(!A.bTouch&&!A.bPad) P.Text(FString::FromInt(I+1),At.X+66,At.Y-62,SpireRgb(0x9fb4b4),1.3f,1);
        if(bUsed||bOwned) P.Text(bUsed?TEXT("IN USE"):TEXT("OWNED, USE IT"),At.X,At.Y+46,SpireRgb(bUsed?MintHex:PaleHex),1.4f,.5f);
        else { P.Sprite(Art.Icons[5],FVector2f(At.X-30,At.Y+52),FLinearColor(1,1,1,1),false,.8f); P.Text(FString::FromInt(T.Price),At.X-16,At.Y+45,SpireRgb(bCan?GoldHex:0xa08a5a),1.9f); }
    }
}
void ASpireHUD::DrawShop(FSpirePainter& P,const ASpireController& A,float Time)
{
    const TCHAR* Pages[]={TEXT("SKINS"),TEXT("BOMBS"),TEXT("WEAPONS")};
    for(int32 I=0;I<A.ShopPages;I++)
    {
        const FVector2f At=A.ShopTab(I);
        DrawKit(P,I==A.ShopPage?FSpireArt::TabOn:FSpireArt::Tab,At.X-60,At.Y-24,120,48,I==A.ShopPage||A.Hover==A.ShopKey(I)?0xffffff:0xa8b4bc);
        P.Text(Pages[I],At.X,At.Y-8,SpireRgb(I==A.ShopPage?0xffffff:0x9fb4b4),2,.5f);
    }
    if(!A.bTouch||A.bPad) P.Text(A.bPad?TEXT("L2 / R2  PAGE"):TEXT("Q  PAGE"),A.PlayAt.X-190,A.PlayAt.Y+38,SpireRgb(0x9fb4b4),1.4f,.5f);
    if(A.ShopPage==A.ShopArms) { DrawArms(P,A,Time); return; }
    if(A.ShopPage) { DrawTrails(P,A,Time); return; }
    const int32 Who=A.Hero();
    const FSpireHeroInfo& Me=SpireHeroInfo(Who);
    const FString Title=FString::Printf(TEXT("SKINS FOR %s"),Me.Name);
    P.Text(Title,510,96,SpireRgb(Me.Tone),3,.5f);
    const FString How(A.bTouch?TEXT("WON WITH GOLD FROM YOUR RUNS"):A.bPad?TEXT("L1 / R1   CHANGE HERO      CROSS   BUY OR WEAR"):SpireLooks(Who)>4?TEXT("A / D   CHANGE HERO      1 - 5   BUY OR WEAR"):TEXT("A / D   CHANGE HERO      1 - 4   BUY OR WEAR"));
    P.Text(How,510,126,SpireRgb(0x9fb4b4),1.5f,.5f);
    const float Left=510-FMath::Max(P.TextWidth(Title,3),P.TextWidth(How,1.5f))*.5f-44;
    P.Soft(Art.Glow,FVector2f(Left,108),FVector2f(130,120),SpireRgb(Me.Tone,.3f));
    DrawKit(P,FSpireArt::SlotOn,Left-34,76,68,66);
    DrawFace(P,Who,A.WornSkin(Who),FVector2f(Left,138),FVector2f(60,58),.85f,FLinearColor(1,1,1,1));
    for(int32 I=0;I<SpireLooks(Who);I++)
    {
        const FSpireTier& Tier=SpireTierInfo(I);
        const float Mid=A.SkinX(I), Half=A.SkinHalf(), X=Mid-Half, Y=152;
        const bool bOwned=A.OwnsSkin(Who,I), bWorn=A.WornSkin(Who)==I+1, bCan=A.Profile->Bank>=Tier.Price;
        P.Soft(Art.Glow,FVector2f(Mid,Y+110),FVector2f(300,330),SpireRgb(Tier.Tone,.12f+.07f*I));
        if(A.bPad&&A.Pick==I) P.Rect(X-7,Y-7,Half*2+14,240,SpireRgb(0xffffff));
        P.Rect(X-3,Y-3,Half*2+6,232,SpireRgb(Tier.Tone)); P.Fade(X,Y,Half*2,226,SpireRgb(0x1a2838),SpireRgb(0x080e18));
        P.Text(Tier.Name,Mid,Y+12,SpireRgb(Tier.Tone),2.1f,.5f);
        P.Soft(Art.Glow,FVector2f(Mid,Y+108),FVector2f(200,190),SpireRgb(Tier.Tone,.35f));
        if(I==4&&Who==SpireHero::Jay) if(const FSpireFrame* G=Art.Giant(FMath::Fmod(Time+I*.7f,5.f)<.9f?ESpireClip::Select:ESpireClip::Idle,FMath::Fmod(Time+I*.7f,5.f)<.9f?FMath::Fmod(Time+I*.7f,5.f)/.9f:FMath::Frac(Time))) P.Sprite(*G,FVector2f(Mid-5,Y+162),FLinearColor(1,1,1,.55f),false,1.7f);
        P.Sprite(Art.Hero(Who,I+1,FMath::Fmod(Time+I*.7f,5.f)<.9f?ESpireClip::Select:ESpireClip::Idle,FMath::Fmod(Time+I*.7f,5.f)<.9f?FMath::Fmod(Time+I*.7f,5.f)/.9f:FMath::Frac(Time)),FVector2f(Mid-5,Y+162),FLinearColor(1.08f,1.08f,1.08f,1),false,2.4f);
        P.Text(SpireLookName(Who,I+1),Mid,Y+30,SpireRgb(PaleHex),1.3f,.5f);
        P.Sprite(Art.Icons[5],FVector2f(Mid-37,Y+190),FLinearColor(1,1,1,1),false,1);
        P.Text(FString::FromInt(Tier.Price),Mid-21,Y+182,SpireRgb(bCan?GoldHex:0xa08a5a),2.2f);
        P.Text(bWorn?TEXT("WEARING"):bOwned?TEXT("OWNED, WEAR IT"):bCan?TEXT("BUY"):TEXT("NOT ENOUGH GOLD"),Mid,Y+206,SpireRgb(bWorn?MintHex:PaleHex),1.5f,.5f);
    }
    DrawButton(P,FVector2f(330,466),FVector2f(94,28),A.bTouch?TEXT("< HERO"):TEXT("A  < HERO"),0xffb0e8,A.Hover==EKeys::A,true,2);
    DrawButton(P,FVector2f(530,466),FVector2f(94,28),A.bTouch?TEXT("HERO >"):TEXT("HERO >  D"),0xffb0e8,A.Hover==EKeys::D,true,2);
}

void ASpireHUD::DrawMenu(FSpirePainter& P,const ASpireController& A,float Time)
{
    if(!A.bShop&&A.Screen==ASpireController::FrontPage) { DrawFrontPage(P,A,Time); return; }
    if(!A.bShop&&A.Screen==ASpireController::StylePage) { DrawWardrobe(P,A,Time); return; }
    if(!A.bShop&&A.Screen==ASpireController::GalleryPage) { DrawGallery(P,A,Time); return; }
    const float Pulse=.8f+.2f*FMath::Sin(Time*4);
    P.Rect(-130,0,1220,540,SpireRgb(0x05080f,.5f));
    DrawBack(P,A,A.bShop?TEXT("ITEM SHOP"):TEXT("CHOOSE YOUR HERO"),A.Hover==(A.bShop?EKeys::E:EKeys::P));
    P.Sprite(Art.Icons[5],FVector2f(918,42),FLinearColor(1,1,1,1),false,1.4f);
    P.Text(FString::FromInt(A.Profile->Bank),898,34,SpireRgb(GoldHex),2.6f,1);
    if(A.bShop) DrawShop(P,A,Time);
    else DrawHeroes(P,A,Time);
    const FVector2f At=A.bShop?FVector2f(A.PlayAt.X+142,A.PlayAt.Y):FVector2f(172,466);
    P.Soft(Art.Glow,At,FVector2f(400,100),SpireRgb(MintHex,.3f*Pulse));
    DrawButton(P,At,A.MenuHalf,A.bPad?(A.bShop?TEXT("OPTIONS   START"):TEXT("CROSS   START")):A.bTouch?TEXT("START"):TEXT("ENTER   START"),MintHex,true,true,2.8f);
}

void ASpireHUD::DrawHUD()
{
    Super::DrawHUD();
    const ASpireController* Player=Cast<ASpireController>(PlayerOwner);
    if(!Player||!Player->Profile||!Canvas||!Prepare()) return;
    const ASpireController& A=*Player;
    const float Time=GetWorld()->GetTimeSeconds();
    const bool bHub=A.Phase==ESpirePhase::Hub;
    const bool bRush=A.Loading>0&&A.Phase==ESpirePhase::Run;
    // The scene behind the menus runs with the hero on the front page and drifts behind the others.
    const bool bFront=bHub&&!A.bShop&&A.Screen==ASpireController::FrontPage;
    const float Passed=FMath::Clamp(Time-HubTime,0.f,.1f);
    HubTime=Time; HubCam+=Passed*(bFront&&A.SetTab<0?150:16);
    if(Passed>0) Rate=FMath::Lerp(Rate,1/Passed,.05f);
    const int32 Now0=A.SetTab>=0?100:A.bPerks?90:bHub?10+A.Screen*2+A.bShop:int32(A.Phase);
    if(Now0!=LastPage) { if(Now0>=10||LastPage>=100) Swap=1; LastPage=Now0; TabSlide=float(FMath::Max(0,A.SetTab)); }
    const float Cam=bRush?4000+Time*430:bHub?HubCam:FMath::Lerp(A.OldCam,A.Cam,A.Between());

    // Fetch what this frame can show: everyone's look on the menus, the shop's four, or just the hero and the foes.
    // The gallery needs only faces and one big picture, and a figure to show the moves with.
    const bool bGallery=bHub&&!A.bShop&&A.Screen==ASpireController::GalleryPage;
    if(bGallery||(bHub&&(A.bShop||A.Screen==ASpireController::SelectPage))) Want(FSpireArt::FaceSheet);
    if(bGallery) Hang(A.Hero(),FMath::Clamp(A.Look,0,SpireLooks(A.Hero())),Time);
    if(!bGallery||A.bMoves) for(int32 I=0;I<SpireHero::Count;I++) if(I==A.Hero()||(bHub&&A.Screen!=ASpireController::GalleryPage&&!A.bShop&&A.Screen!=ASpireController::FrontPage&&SpireClassOf(I)==SpireClassOf(A.Hero()))) { if(I==A.Hero()) Want(FSpireArt::LookSheet(I,0)); Want(FSpireArt::LookSheet(I,A.WornSkin(I))); }
    if(bGallery&&A.bMoves) Want(FSpireArt::LookSheet(A.Hero(),FMath::Clamp(A.Look,0,SpireLooks(A.Hero()))));
    if(A.Hero()==SpireHero::Jay&&(A.WornSkin(A.Hero())==5||(bHub&&(A.bShop||A.Look==5)))) Want(FSpireArt::GiantSheet);
    if(A.Hero()==SpireHero::Fashion&&!bHub) Want(FSpireArt::FlockSheet);
    Art.SawForm=A.Hero()==SpireHero::Saw&&!bHub?A.SawForm:0;
    if(A.Hero()==SpireHero::Saw&&!bHub)
    {
        // All of his bodies from the start: nobody should wait for a file in the middle of a transformation.
        const int32 Mine=FSpireArt::LookSheet(SpireHero::Saw,A.WornSkin(A.Hero()));
        for(int32 I=0;I<4;I++) Want(Mine+I);
        if(Art.bLoaded[Mine]) for(int32 I=4;I<10;I++) Want(Mine+I);
        Want(FSpireArt::PetSheet);
    }
    if(A.Hero()==SpireHero::Saw&&bHub) Want(FSpireArt::PetSheet);
    if(A.Hero()==SpireHero::Organist&&(!bHub||(bGallery&&A.bMoves))) Want(FSpireArt::LookSheet(SpireHero::Organist,A.WornSkin(A.Hero()))+1);
    if(ASpireController::Turns(A.Hero())&&!bHub) Want(FSpireArt::DevilOf(A.Hero(),A.WornSkin(A.Hero())));
    if(A.Hero()==SpireHero::Wren&&!bHub) Want(FSpireArt::GraveSheet);
    if(ASpireController::Hosts(A.Hero())&&!bHub) Want(FSpireArt::GuestOf(A.Hero(),A.WornSkin(A.Hero())));
    if(!bHub&&A.Swamps.Num()) Want(FSpireArt::PoolSheet);
    if(!bHub) for(const FSpireChest& C:A.Chests) if(C.Tier>=0&&FMath::Abs(C.Pos.X-A.X)<2200) Want(FSpireArt::CofferSheet+C.Tier);
    Want(FSpireArt::UiSheet);
    if(A.bPerks||(!bHub&&A.PerkMask)||(bHub&&A.Screen!=ASpireController::FrontPage)) Want(FSpireArt::PerkSheet);
    if(SpireClassOf(A.Hero())==SpireClassOf(SpireHero::Fashion)) DressUp(A);
    if(bHub&&A.Screen==ASpireController::StylePage) Want(FSpireArt::GarbSheet);
    if(!bHub) { Want(FSpireArt::RoomSheet); if(A.Depth>1||A.Belt.Num()) Want(FSpireArt::LampSheet); if(A.Depth>1) Want(FSpireArt::SpecialSheet); }
    if(A.bShop&&A.ShopPage!=A.ShopArms) { if(A.ShopPage) { Want(FSpireArt::TrailSheet); Want(FSpireArt::BombSheet); } else for(int32 I=1;I<=SpireLooks(A.Hero());I++) Want(FSpireArt::LookSheet(A.Hero(),I)); }
    bool bBuffed=A.Belt.Num()>0||A.Fuses.Num()>0;
    for(const int32 T:A.Buff) bBuffed|=T>0;
    for(const FSpireFind& F:A.Finds) bBuffed|=F.Item>=SpireItem::Buff0;
    if(!bHub&&bBuffed) { Want(FSpireArt::BombSheet); if(A.Profile->Trail) Want(FSpireArt::TrailSheet); }
    if(!bHub&&A.Realm()==1) Want(FSpireArt::DollSheet);
    // Scenery and gates come a floor early, foes with the floor; hers are heavy and come early too.
    const int32 Now=A.Realm(), Then=bHub?A.RealmAt(0):A.RealmAt(A.Depth+A.Start);
    if(!bHub) { int32 From=0,To=0; FSpireArt::GuardSheets(Now,From,To); for(int32 I=From;I<To;I++) Want(I); }
    if(Now==SpireRealm::Hills) Want(FSpireArt::HillSheet);
    if(!bHub) for(const int32 R:{Now,Then})
    {
        Want(FSpireArt::GateSheetOf(R));
        if(R==SpireRealm::Hills) { Want(FSpireArt::ProxySheet); Want(FSpireArt::HillSheet); }
        if(FSpireArt::SceneOf(R)>=0) Want(FSpireArt::SceneSheetOf(FSpireArt::SceneOf(R)));
        if(R>=SpireRealm::Station&&R<SpireRealm::Saltworks) Want(FSpireArt::FoeSheet+R-SpireRealm::Station);
        else if(R>=SpireRealm::Saltworks&&R<SpireRealm::Throne) Want(FSpireArt::WildSheet+R-SpireRealm::Saltworks);
    }
    else if(FSpireArt::SceneOf(Now)>=0) Want(FSpireArt::SceneSheetOf(FSpireArt::SceneOf(Now)));
    if(!bHub&&A.Lifts.Num()) Want(FSpireArt::LiftSheet+Now);
    // The last place borrows its foes from all the others, as they turn up.
    if(!bHub&&Now==SpireRealm::Throne) for(const FSpireEnemy& E:A.Enemies) if(E.Kind<3&&E.Look>=SpireRealm::Saltworks&&E.Look<SpireRealm::Throne&&FMath::Abs(E.X-A.X)<2600) Want(FSpireArt::WildSheet+E.Look-SpireRealm::Saltworks);
    if(A.Phase==ESpirePhase::Run&&A.Hero()==SpireHero::Bastian) Want(FSpireArt::HillSheet);
    DressArm(A);
    Forget();
    for(int32 I=0;I<FSpireArt::SheetCount;I++) if(Art.bLoaded[I]) SheetResources[I]=SheetTextures[I]->GetResource();
    if(A.Loading)
    {
        // The hero, the interface, the rooms and the gates: enough to start on.
        const int32 Needed[]={FSpireArt::LookSheet(A.Hero(),A.WornSkin(A.Hero())),FSpireArt::UiSheet,FSpireArt::RoomSheet,FSpireArt::GateSheet,FSpireArt::GateSheetOf(Now)};
        int32 Have=0;
        for(const int32 I:Needed) Have+=Art.bLoaded[I];
        A.Loaded=Have/5.f;
    }

    FSpirePainter P(Canvas,PixelTexture->GetResource(),SoftTexture->GetResource(),SoftAddTexture->GetResource(),SheetResources,Art);
    DrawSky(P,Cam,Time);
    Jolt=A.ShakeAt*A.Options.Shake+FVector2f(FMath::FRandRange(-1.f,1.f),FMath::FRandRange(-1.f,1.f))*(A.Shake*A.Options.Shake);
    // A slight constant zoom leaves room at the edges for camera shake.
    Closeness=1.04f+A.Punch;
    const float CamY=bHub||bRush?0:FMath::Lerp(A.OldCamY,A.CamY,A.Between());
    auto View=[&](float At){ P.Camera(FVector2f(Cam,At)+Jolt,Closeness); };
    auto Shown=[&](int32 T){ return bHub||bRush?T==0:FMath::Abs(CamY-T*A.Storey)<A.Storey+30; };
    for(int32 T=-1;T<=1;T++) if(Shown(T)) { View(CamY-T*A.Storey); DrawHall(P,A,Cam,Time,T); }
    View(CamY);
    if(!bHub&&!bRush)
    {
        if(A.Options.bCalm) { P.Screen(); P.Rect(-130,0,1220,540,SpireRgb(0x05080f,.45f)); View(CamY); }
        DrawWorld(P,A,Cam,Time);
        if(A.Ulting)
        {
            // Everything but the hero falls into shadow.
            const float K=FMath::Min(1.f,FMath::Min(A.UltLength-A.Ulting,A.Ulting)/9.f);
            P.Screen(); P.Rect(-130,0,1220,540,SpireRgb(0x04040c,.72f*K)); View(CamY);
        }
        if(A.Stopped)
        {
            // Color leaves the room, but not the hero.
            const float K=FMath::Min(1.f,FMath::Min(A.StopLength-A.Stopped,A.Stopped)/10.f);
            P.Screen(); P.Rect(-130,0,1220,540,SpireRgb(0x8e98a8,.42f*K)); P.Rect(-130,0,1220,540,SpireRgb(0x10141e,.4f*K)); View(CamY);
        }
        DrawActors(P,A,Time);
        for(const FSpireLift& L:A.Lifts) if(L.B>Cam-160&&L.A<Cam+1120) DrawCage(P,A,L,true,Time);
        DrawEffects(P,A);
    }
    for(int32 T=-1;T<=1;T++) if(Shown(T)) DrawRock(P,A,Cam,T);
    if(!bHub&&!bRush) { View(CamY); DrawMires(P,A,Cam,Time); DrawOmens(P,A,Time); DrawRoomFronts(P,A,Cam,Time); }
    if(A.Phase==ESpirePhase::Run&&A.Options.bTips&&!A.OnChain&&!A.Ulting)
    {
        // Show the way up when a chain hangs overhead.
        const float C=A.ChainAt(A.X,A.Y-8,46);
        if(C>0&&A.ShaftAt(C,A.TierAt(A.Y-8)-1,0))
        {
            View(CamY);
            P.Soft(Art.Glow,FVector2f(C,A.Y-90),FVector2f(90,90),SpireRgb(GoldHex,.35f));
            P.Text(TEXT("HOLD UP"),C,A.Y-96,SpireRgb(PaleHex),1.7f,.5f);
        }
    }
    View(0);
    DrawFront(P,A,Cam,Time);
    DrawPain(P,A,Cam,Time);
    P.Screen();
    DrawSawFront(P,A,Time);
    // Letterbox for ultimates, the Warden's entrance and the Warden's fall.
    const float Bars=A.Phase!=ESpirePhase::Run?0.f:A.Ulting?FMath::Min(1.f,FMath::Min(A.UltLength-A.Ulting,A.Ulting)/9.f):A.Intro?FMath::Min(1.f,FMath::Min(A.IntroLength-A.Intro,A.Intro)/14.f):FMath::Min(1.f,A.Slow/16.f);
    const bool bAway=bRush||A.Stair>0;
    if(!bHub&&!bAway&&Bars<.5f&&!A.SawCut) DrawStatus(P,A,Time);
    if(Bars>0)
    {
        const float H=58*Bars;
        P.Rect(-130,0,1220,H,SpireRgb(0x000000)); P.Rect(-130,540-H,1220,H,SpireRgb(0x000000));
        if(A.Ulting)
        {
            const FSpireHeroInfo& Me=SpireHeroInfo(A.Hero());
            const float Slide=(1-Bars)*300;
            P.Soft(Art.Streak,FVector2f(480,474),FVector2f(1100,90),SpireRgb(Me.Tone,.45f*Bars));
            P.Text(A.Hero()==SpireHero::Saw?SpireSawForm(A.SawForm).Ultimate:Me.Ultimate,900+Slide,452,SpireRgb(Me.Tone,Bars),5,1);
            P.Text(Me.Name,60-Slide,22,SpireRgb(Me.Edge,Bars),2.4f);
        }
        if(A.Intro&&A.Intro<70)
        {
            const FSpireRealmInfo& Here=SpireRealmInfo(A.Realm());
            const bool bDark=A.Painted();
            const float K=FMath::Min(1.f,(70-A.Intro)/8.f)*Bars;
            if(bDark) P.Soft(Art.Glow,FVector2f(480,140),FVector2f(1000,190),SpireRgb(A.bHills?0x0c3a34:0x140c24,.85f*K),0,false);
            P.Soft(Art.Streak,FVector2f(480,138),FVector2f(1200,130),SpireRgb(bDark?Here.Tone:0xff3a2a,.4f*K));
            P.Text(Here.Boss,480,108,SpireRgb(0xffd0a0,K),6,.5f);
            P.Text(Here.Line,480,162,SpireRgb(bDark?Here.Tone:0xff8a6a,K),2,.5f);
        }
    }
    if(A.SetTab>=0) DrawSettings(P,A,Time);
    else if(A.bPerks) DrawPerks(P,A,Time);
    else if(A.Phase==ESpirePhase::Pause) DrawPause(P,A,Time);
    else if(A.Phase==ESpirePhase::Choice) DrawCards(P,A,Time);
    else if(A.Phase==ESpirePhase::Trade) DrawTrade(P,A,Time);
    else if(A.Phase==ESpirePhase::Fallen) DrawFallen(P,A,Time);
    else if(A.Phase!=ESpirePhase::Run) DrawMenu(P,A,Time);
    Swap=FMath::Max(0.f,Swap-Passed*6);
    if(Swap>0) P.Rect(-130,0,1220,540,SpireRgb(0x05080f,Swap*.9f));
    if(bRush) DrawLoading(P,A,Time);
    DrawPassage(P,A,Time);
    const float Dark=A.Fading/24.f;
    if(Dark>0&&A.Phase==ESpirePhase::Run) P.Rect(-130,0,1220,540,SpireRgb(0x000000,Dark));
    if(A.Hover.IsValid()) for(const FSpireButton& B:A.TouchButtons(0)) if(B.Key==A.Hover&&!B.Half.X)
        P.Soft(Art.Glow,B.At,FVector2f(B.Radius*(B.Radius<36?9.f:4.f),B.Radius*3),SpireRgb(0xffffff,.3f));
    if(A.bTouch&&!A.bPad&&A.Phase==ESpirePhase::Run&&!bAway&&!A.Leaving&&!A.SawCut&&Bars<.5f) DrawTouch(P,A);

    if(A.Arrive&&!A.Emerge&&!bAway&&A.Phase==ESpirePhase::Run)
    {
        // Out of the dark onto a new floor.
        const float K=float(A.Arrive)/A.ArriveLength;
        const float Seen=FMath::Min(1.f,FMath::Min(1-K,K)*6);
        P.Soft(Art.Streak,FVector2f(480,250),FVector2f(1000,120),SpireRgb(GoldHex,.4f*Seen));
        P.Text(FString::Printf(TEXT("FLOOR %d"),A.Depth),480,216,SpireRgb(GoldHex,Seen),6,.5f);
        P.Text(SpireRealmInfo(A.Realm()).Name,480,272,SpireRgb(PaleHex,Seen),2.2f,.5f);
        P.Text(SpireRealmInfo(A.Realm()).Rule,480,300,SpireRgb(MintHex,Seen),1.5f,.5f);
    }

    if(A.Options.bRate) P.Text(FString::Printf(TEXT("%d FPS"),FMath::RoundToInt(Rate)),480,4,SpireRgb(MintHex),1.5f,.5f);
    // Bars when the window is not 16:9.
    P.Flush();
    const float Unit=FMath::Min(Canvas->SizeX/960.f,Canvas->SizeY/540.f);
    const float Side=(Canvas->SizeX-960*Unit)/2-FSpirePainter::MaxBleed*Unit, Over=(Canvas->SizeY-540*Unit)/2;
    if(Side>1) { DrawRect(FLinearColor::Black,0,0,Side,Canvas->SizeY); DrawRect(FLinearColor::Black,Canvas->SizeX-Side,0,Side,Canvas->SizeY); }
    if(Over>1) { DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Over); DrawRect(FLinearColor::Black,0,Canvas->SizeY-Over,Canvas->SizeX,Over); }
}
