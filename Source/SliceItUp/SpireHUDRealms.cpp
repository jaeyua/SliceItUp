#include "Spire.h"
#include "SpirePaint.h"

// How the newer places look: scenery from their painted sheets, and everything their rules put in the world.

namespace
{
    constexpr float RealmGround=ASpireController::Floor0, RealmTx=FSpireArt::Texel;
    float Hash(int32 I,int32 S) { uint32 H=uint32(I)*374761393u+uint32(S)*668265263u; H=(H^(H>>13))*1274126177u; return float((H^(H>>16))&0xffff)/65535.f; }
    int32 PlaceOf(const ASpireController& A) { return FMath::Max(0,FSpireArt::SceneOf(A.Realm())); }
    // Sky top and bottom, ground, and post colours, for before the paintings arrive and for what the code draws itself.
    struct FTones { uint32 Top, Low, Soil, Post, Lit; };
    const FTones PlaceTones[15]={{0x2a1f5a,0xff9a5a,0x3a2a50,0x54406e,0xffc070},{0x8fb4d8,0xe8f0f8,0x5a78a0,0x86a4c8,0xf4fbff},{0x3a6a7a,0xffd08a,0x5a4a2a,0x7a5a34,0xffd890},{0x5a4a8a,0xe8d8f0,0x4a3a6a,0x8a78b0,0xf4ecff},
        {0x3f4c70,0xfbdfd3,0x3c4a5c,0x8a7484,0xffe4d8},{0x5f3471,0xf1d3bf,0x5a3c4c,0xa47684,0xffe8d8},{0x2d1625,0xcf955a,0x3a1c24,0x764342,0xffb060},
        {0x266278,0xeaeed0,0x2c5054,0x7da296,0xe8fff0},{0x1c183e,0x905358,0x2a1a30,0x6a4050,0xffa8a0},{0x7c4767,0xfce59f,0x5a3828,0xb77840,0xffe890},
        {0x282d4c,0xded1b8,0x3a323a,0x837264,0xf0e4c8},{0x16133c,0xc16cab,0x241c44,0x5a4c8c,0xf0a8e8},{0x363b74,0xfadce0,0x3a3650,0x83749c,0xe8f0ff},
        {0x354755,0xe7dab7,0x3a3438,0x7a6e6a,0xe8f0b8},{0x161842,0xe2988a,0x242048,0x5a4a78,0xffc8a8}};
}

void ASpireHUD::DrawRealm(FSpirePainter& P,const ASpireController& A,float Cam,float Time,bool bDistant)
{
    const int32 Place=PlaceOf(A);
    const FTones& Tone=PlaceTones[Place];
    if(const FSpireFrame* Sky=Art.Scene(Place,FSpireArt::SceneSky))
    {
        // The sky barely moves, and every other copy is mirrored so the edges always meet.
        const float Drift=Cam*.03f+Time*1.2f, Wide=960;
        P.Fade(Cam-170,-40,1300,41,SpireRgb(Tone.Top),SpireRgb(Tone.Top));
        for(int32 I=FMath::FloorToInt((Drift-180)/Wide);I<=FMath::FloorToInt((Drift+1140)/Wide);I++)
        {
            const bool bBack=(I&1)!=0;
            P.Sprite(*Sky,FVector2f(Cam-Drift+(bBack?I+1:I)*Wide,0),FLinearColor(1,1,1,1),bBack);
        }
    }
    else P.Fade(Cam-170,-40,1300,520,SpireRgb(Tone.Top),SpireRgb(Tone.Low));
    constexpr float Tile=768*RealmTx;
    for(int32 L=0;L<(bDistant?1:2);L++)
    {
        const float Shift=Cam*(L?.42f:.16f);
        const FSpireFrame* Layer=Art.Scene(Place,L?FSpireArt::SceneMid:FSpireArt::SceneFar);
        const FSpireFrame* Glow=L?Art.Scene(Place,FSpireArt::SceneMidGlow):nullptr;
        const float Wide=Place<4?RealmTx:RealmTx*2;
        for(int32 I=FMath::FloorToInt((Shift-180)/Tile);I<=FMath::FloorToInt((Shift+1140)/Tile);I++)
        {
            if(Layer) P.Sprite(*Layer,FVector2f(Cam-Shift+I*Tile,0));
            if(Glow) P.Sprite(*Glow,FVector2f(Cam-Shift+I*Tile,0),FLinearColor(1,1,1,.7f+.12f*FMath::Sin(Time*1.7f+I)),false,Wide,0,true);
        }
    }
    // A veil keeps fighters the clearest thing on screen.
    P.Rect(Cam-170,-40,1300,RealmGround+44,SpireRgb(Place==1?0x3a5a86:0x120c28,.2f));
    P.Fade(Cam-170,RealmGround-150,1300,154,SpireRgb(Tone.Soil,0),SpireRgb(Tone.Soil,.55f));
}

void ASpireHUD::DrawRealmGround(FSpirePainter& P,const ASpireController& A,float Cam,int32 Tier)
{
    const float Floor=ASpireController::FloorOf(Tier);
    const int32 Place=PlaceOf(A);
    const FTones& Tone=PlaceTones[Place];
    if(!(A.Layers&2)&&!Tier) P.Rect(Cam-170,Floor+100,1300,120,SpireRgb(Tone.Soil));
    const FSpireFrame* Ground=Art.Scene(Place,FSpireArt::SceneGround);
    const FSpireFrame* Glow=Art.Scene(Place,FSpireArt::SceneGroundGlow);
    if(!Ground) { P.Fade(Cam-170,Floor,1300,110,SpireRgb(Tone.Post),SpireRgb(Tone.Soil)); P.Rect(Cam-170,Floor,1300,3,SpireRgb(Tone.Lit,.6f)); return; }
    for(int32 I=FMath::FloorToInt((Cam-180)/48);I<=FMath::FloorToInt((Cam+1140)/48);I++)
    {
        // In slices, left out where a shaft goes down.
        const float X=I*48.f, U=float((I%8+8)%8)*32;
        if(A.ShaftAt(X+24,Tier,0)) continue;
        if(Tier) P.Rect(X,Floor+100,48.5f,30,SpireRgb(Tone.Soil));
        P.Tile(*Ground,FVector2f(X,Floor-18),U,U+32);
        if(Glow) P.Tile(*Glow,FVector2f(X,Floor-18),U,U+32,FLinearColor(1,1,1,1),true);
    }
}

void ASpireHUD::DrawRealmFront(FSpirePainter& P,const ASpireController& A,float Cam,float Time)
{
    const int32 Place=PlaceOf(A);
    const int32 Count=A.Options.bFine?34:11;
    for(int32 I=0;I<Count;I++)
    {
        const float Near=.7f+Hash(I,20)*.8f, Speed=12+Hash(I,21)*40;
        const float X=FMath::Fmod(Hash(I,22)*1280-Cam*Near-Time*Speed*(Place==0?1.8f:.7f)+128000,1280.f)-160;
        const float Fall=Place==0?-.7f:Place==3?-.25f:.6f;
        const FVector2f At(Cam+X+FMath::Sin(Time*1.2f+I)*12,FMath::Fmod(Hash(I,23)*600+Time*Speed*Fall+60000,600.f)-30);
        const float Q=Time*2.1f+I*1.3f;
        const FVector2f D(FMath::Cos(Q)*5*Near,FMath::Sin(Q*.7f)*3*Near);
        // Sparks off the engines, snow, blossom, and soap.
        if(Place==0) P.Soft(Art.Glow,At,FVector2f(10,10)*Near,SpireRgb(I%3?0xffb45a:0x8ae8ff,.7f));
        else if(Place==1) P.Soft(Art.Glow,At,FVector2f(9,9)*Near,SpireRgb(0xffffff,.9f),0,false);
        else if(Place==2) P.Line(At-D,At+D,4.4f*Near,1.6f*Near,SpireRgb(I%2?0xffd0b0:0xfff0c8,.85f),SpireRgb(0xff9a7a,.85f));
        else if(Place>3)
        {
            // Motes in the colour of the place.
            const FLinearColor Own=SpireRgb(SpireRealmInfo(A.Realm()).Tone,.35f+.3f*FMath::Sin(Time*2+I));
            P.Soft(Art.Glow,At,FVector2f(11,11)*Near,Own); if(I%4==0) P.Soft(Art.Glow,At,FVector2f(4,4)*Near,SpireRgb(0xffffff,.7f));
        }
        else { P.Soft(Art.Hoop,At,FVector2f(16,16)*Near,SpireRgb(0xf0e4ff,.55f),0,false); P.Soft(Art.Glow,At+FVector2f(-2,-2)*Near,FVector2f(5,5),SpireRgb(0xffffff,.8f)); }
    }
    const FSpireFrame* Front=Art.Scene(Place,FSpireArt::SceneFront);
    if(!Front) return;
    constexpr float Wide=768*RealmTx;
    const float Shift=Cam*1.4f;
    for(int32 I=FMath::FloorToInt((Shift-180)/Wide);I<=FMath::FloorToInt((Shift+1140)/Wide);I++) P.Sprite(*Front,FVector2f(Cam-Shift+I*Wide,44));
}

void ASpireHUD::DrawRealmThings(FSpirePainter& P,const ASpireController& A,float Cam,float Time)
{
    const int32 Place=PlaceOf(A);
    const float T=A.Between();
    DrawPosts(P,A);
    // Laundry: lines that sag and hum.
    for(const FVector& L:A.Lines)
    {
        const float X0=L.X, X1=L.X+L.Z, Y=L.Y;
        for(int32 K=0;K<2;K++) { const float X=K?X1:X0; P.Rect(X-4,Y-14,8,RealmGround-Y+14,SpireRgb(0x1c1430)); P.Fade(X-2,Y-12,4,RealmGround-Y+12,SpireRgb(0xe0d0f4),SpireRgb(0x6a5890)); }
        const float Sag=9+FMath::Sin(Time*3+X0)*2+(A.X>X0&&A.X<X1&&A.V<-9&&A.Y>Y-140?-12.f*FMath::Sin(Time*40):0.f);
        FVector2f Last(X0,Y-3);
        for(int32 I=1;I<=10;I++) { const float Q=I/10.f; const FVector2f Next(FMath::Lerp(X0,X1,Q),Y-3+Sag*4*Q*(1-Q)); P.Line(Last,Next,3,3,SpireRgb(0xfff4ff),SpireRgb(0xfff4ff)); Last=Next; }
        const FSpireFrame* Sheet=Art.Scene(Place,FSpireArt::SceneProp);
        if(Sheet) P.Sprite(*Sheet,FVector2f((X0+X1)*.5f,Y+6));
        else for(int32 I=0;I<3;I++) P.Fade(X0+14+I*(X1-X0-28)/3,Y+4,(X1-X0-40)/3,52+I%2*8,SpireRgb(0xf4ecff,.92f),SpireRgb(0xb8a4d8,.92f));
        P.Text(TEXT("^"),(X0+X1)*.5f,Y-26+FMath::Sin(Time*5)*4,SpireRgb(0xf4ecff,.8f),2.2f,.5f);
    }

    // Orchard.
    for(const FSpireFruit& F:A.Fruits)
    {
        if(F.State==2)
        {
            const float Grow=float(F.Time)/A.FruitGrow;
            P.Line(FVector2f(F.Pos.X,-60),F.Pos-FVector2f(0,18),3,2,SpireRgb(0x3a2c18),SpireRgb(0x5a7a2a));
            P.Soft(Art.Disc,F.Pos,FVector2f(1,1)*(8+22*Grow),SpireRgb(0x6a8a3a,.9f),0,false);
            continue;
        }
        const bool bPull=F.State==1;
        const float Bob=bPull?FMath::Sin(F.Time*.3f)*3:FMath::Sin(Time*1.4f+F.Pos.X)*3;
        const FVector2f At=F.Pos+FVector2f(0,Bob);
        if(!bPull) { P.Line(FVector2f(F.Pos.X,-60),At-FVector2f(0,20),4,3,SpireRgb(0x3a2c18),SpireRgb(0x6a5a2a)); P.Soft(Art.Glow,At,FVector2f(130,130),SpireRgb(0xffa04a,.34f+.1f*FMath::Sin(Time*3+F.Pos.X))); }
        else
        {
            // Everything inside the ring falls inwards.
            const float Left=1-float(F.Time)/(F.bThrown?150:A.FruitLife), R=A.FruitPull;
            P.Soft(Art.Glow,At,FVector2f(R*2.2f,R*2.2f),SpireRgb(F.bThrown?0xff5a4a:0xffa04a,.3f));
            P.Soft(Art.Ring,At,FVector2f(R*2.3f,R*2.3f),SpireRgb(F.bThrown?0xff6a4a:0xffc87a,.5f+.3f*FMath::Sin(Time*9)));
            for(int32 I=0;I<12;I++)
            {
                const float Q=FMath::Frac(Hash(I,40)+Time*.9f), W=I*.5236f+Time*.7f, D0=R*(1-Q);
                const FVector2f Way(FMath::Cos(W),FMath::Sin(W));
                P.Line(At+Way*D0,At+Way*FMath::Max(12.f,D0-22),1,3.4f,SpireRgb(0xffe0a0,0),SpireRgb(0xffe0a0,.8f*Q),true);
            }
            P.Rect(At.X-22,At.Y+30,44,4,SpireRgb(0x2a1a10,.8f)); P.Rect(At.X-22,At.Y+30,44*Left,4,SpireRgb(0xffd070));
        }
        const FSpireFrame* S=Art.Scene(Place,FSpireArt::SceneProp+(bPull?2:0));
        if(S) P.Sprite(*S,At,FLinearColor(1.1f,1.1f,1.1f,1));
        else { P.Soft(Art.Disc,At,FVector2f(46,46),SpireRgb(0x7a2a14),0,false); P.Soft(Art.Disc,At-FVector2f(3,4),FVector2f(34,34),SpireRgb(bPull?0xffe08a:0xff8a3a),0,false); P.Soft(Art.Glow,At-FVector2f(8,9),FVector2f(18,18),SpireRgb(0xffffff,.8f)); }
    }

    // Hush.
    for(const FSpireCrystal& C:A.Crystals)
    {
        const float Rise=FMath::Min(1.f,(C.Time+T)/A.CrystalRise), Tall=C.Tall*Rise, Left=1-float(C.Time)/A.CrystalLife;
        const FVector2f At(C.X+(Left<.2f?FMath::Sin(Time*50)*1.6f:0.f),C.Base);
        P.Soft(Art.Glow,At-FVector2f(0,Tall*.5f),FVector2f(170,Tall*2.4f),SpireRgb(C.bFoe?0xff9ab0:0x8ad8ff,.4f));
        const FSpireFrame* S=Art.Scene(Place,FSpireArt::SceneProp+C.Art);
        if(S) for(float Up=0;Up<Tall;)
        {
            // Stack blocks until the column is as tall as it should be; the last one sits flush with the top.
            const float H=S->H*RealmTx;
            P.Sprite(*S,FVector2f(At.X,C.Base-FMath::Max(0.f,FMath::Min(Up,Tall-H))),C.bFoe?FLinearColor(1.25f,.85f,.95f,1):FLinearColor(1,1,1,1),(C.Art&1)!=0);
            Up+=H;
        }
        else for(int32 K=-2;K<=2;K++)
        {
            const float X=At.X+K*14, H=Tall-(K%2?0:4), W=15;
            P.Fade(X-W*.5f,C.Base-H,W,H,SpireRgb(C.bFoe?0xffd0dc:0xe8fbff,.95f),SpireRgb(C.bFoe?0x9a4a6a:0x4a90c8,.9f)); P.Rect(X-W*.5f,C.Base-H,3,H,SpireRgb(0xffffff,.55f));
        }
        P.Rect(At.X-A.CrystalHalf,C.Base-Tall-2,A.CrystalHalf*2,3,SpireRgb(0xffffff,.9f*Left+.1f));
    }

    // Station.
    DrawLates(P,A);
    if(A.Train)
    {
        const float X0=Cam-180, W=1320;
        if(A.Train>=90)
        {
            const bool bOn=A.Train%16>7;
            P.Fade(X0,RealmGround-64,W,66,SpireRgb(0xff3a2a,0),SpireRgb(0xff3a2a,bOn?.42f:.16f));
            const float X=A.TrainWay>0?Cam+40:Cam+920;
            for(int32 K=0;K<3;K++) { const FVector2f Q(X+K*26*A.TrainWay,RealmGround-110); P.Line(Q+FVector2f(-9.f*A.TrainWay,-14),Q+FVector2f(6.f*A.TrainWay,0),7,7,SpireRgb(0xffd070,bOn?1.f:.4f),SpireRgb(0xffd070,bOn?1.f:.4f)); P.Line(Q+FVector2f(6.f*A.TrainWay,0),Q+FVector2f(-9.f*A.TrainWay,14),7,7,SpireRgb(0xffd070,bOn?1.f:.4f),SpireRgb(0xffd070,bOn?1.f:.4f)); }
        }
        else
        {
            // A low, wide goods engine: jump it, or stand on your own echo.
            const float Nose=A.TrainX-A.TrainWay*31.f*(1-T), Way=float(A.TrainWay), Top=RealmGround-60;
            auto Box=[&](float From,float To,float Y,float H,FLinearColor U,FLinearColor V){ const float A0=Nose-From*Way, B0=Nose-To*Way; P.Fade(FMath::Min(A0,B0),Y,FMath::Abs(B0-A0),H,U,V); };
            for(int32 K=0;K<4;K++)
            {
                const float F=K*142.f;
                Box(F,F+134,Top-(K?0:10),52+(K?0:10),SpireRgb(0x140c20),SpireRgb(0x140c20)); Box(F+4,F+130,Top+4-(K?0:10),42+(K?0:10),SpireRgb(K?0x9a3a48:0x2f8a8a),SpireRgb(K?0x4a1c34:0x163c50));
                Box(F+4,F+130,Top+12,4,SpireRgb(0xffd070),SpireRgb(0xffd070));
                for(int32 J=0;J<3;J++) if(K) Box(F+20+J*36,F+42+J*36,Top+19,14,SpireRgb(0xffe8a0),SpireRgb(0xffb050));
                for(int32 J=0;J<3;J++) { const FVector2f Q(Nose-(F+26+J*41)*Way,RealmGround-8); P.Soft(Art.Disc,Q,FVector2f(28,28),SpireRgb(0x140c20),0,false); P.Soft(Art.Disc,Q,FVector2f(18,18),SpireRgb(0x8a7aa8),0,false); const float R=A.TrainX*.1f; P.Line(Q-FVector2f(FMath::Cos(R),FMath::Sin(R))*8,Q+FVector2f(FMath::Cos(R),FMath::Sin(R))*8,3,3,SpireRgb(0x2a2038),SpireRgb(0x2a2038)); }
            }
            P.Soft(Art.Glow,FVector2f(Nose+20*Way,Top+16),FVector2f(210,150),SpireRgb(0xfff0b0,.9f));
            P.Line(FVector2f(Nose,Top+16),FVector2f(Nose+420*Way,Top+28),14,120,SpireRgb(0xfff0b0,.5f),SpireRgb(0xfff0b0,0),true);
            for(int32 K=0;K<7;K++) P.Soft(Art.Puff,FVector2f(Nose-(30+K*52)*Way,Top-26-K*9+FMath::Sin(Time*9+K)*5),FVector2f(1,1)*(44+K*15),SpireRgb(0xf0e0f0,.6f-K*.07f),K,false);
        }
    }
    if(const FSpirePast* E=A.Echo())
    {
        const FVector2f At(FMath::Lerp(A.EchoWas.X,E->Pos.X,T),FMath::Lerp(A.EchoWas.Y,E->Pos.Y,T)+2);
        const FSpireFrame& F=Art.Hero(A.Hero(),A.WornSkin(A.Hero()),E->Clip,E->Alpha);
        P.Soft(Art.Glow,At-FVector2f(0,28),FVector2f(120,140),SpireRgb(0x5ac8ff,.4f));
        P.Sprite(F,At,SpireRgb(0x5ac8ff,.55f),E->Face<0,RealmTx,0,false); P.Sprite(F,At,SpireRgb(0x3a90c0,.7f),E->Face<0,RealmTx,0,true);
        // The step on its head.
        if(const FSpireFrame* Step=Art.Scene(Place,FSpireArt::SceneProp+3)) P.Sprite(*Step,At-FVector2f(0,53),FLinearColor(1,1,1,.95f));
        else P.Soft(Art.Streak,At-FVector2f(0,56),FVector2f(74,12),SpireRgb(0xc8f4ff));
    }
    else if(Place==0&&A.Phase==ESpirePhase::Run&&A.Options.bTips)
        P.Text(FString::Printf(TEXT("ECHO IN %d"),1+(A.PastLength-A.Past.Num())/60),A.X,A.Y-92,SpireRgb(0x8ad8ff,.8f),1.4f,.5f);
}

void ASpireHUD::DrawPosts(FSpirePainter& P,const ASpireController& A)
{
    static const FTones Old[3]={{0,0,0,0x5a4a58,0xffb080},{0,0,0,0x7a5a50,0xffd0a0},{0,0,0,0x7a8a80,0xf0f8d8}};
    const FTones& Tone=A.Realm()<SpireRealm::Station?Old[A.Realm()]:PlaceTones[PlaceOf(A)];
    for(const FSpirePost& K:A.Posts)
    {
        // Dressed stone in courses, lit from the left, with a cap to stand on.
        P.Rect(K.A-3,K.Top,K.B-K.A+6,RealmGround-K.Top+6,SpireRgb(0x140e20));
        int32 Row=0;
        for(float Y=K.Top+10;Y<RealmGround+4;Y+=18,Row++)
        {
            const float H=FMath::Min(16.f,RealmGround+4-Y), Cut=K.A+(Row%2?.36f:.62f)*(K.B-K.A);
            for(int32 S=0;S<2;S++)
            {
                const float U=S?Cut+1:K.A, W=S?K.B-Cut-1:Cut-K.A-1, Dim=.78f+Hash(Row*2+S,int32(K.A))*.3f;
                const FLinearColor C=SpireRgb(Tone.Post);
                P.Rect(U,Y,W,H,FLinearColor(C.R*Dim,C.G*Dim,C.B*Dim,1)); P.Rect(U,Y,W,3,SpireRgb(Tone.Lit,.28f));
                if(!S) P.Rect(U,Y,3,H,SpireRgb(Tone.Lit,.3f));
            }
        }
        P.Rect(K.A-10,K.Top-2,K.B-K.A+20,14,SpireRgb(0x140e20)); P.Fade(K.A-8,K.Top,K.B-K.A+16,10,SpireRgb(Tone.Lit),SpireRgb(Tone.Post));
    }
}
void ASpireHUD::DrawLates(FSpirePainter& P,const ASpireController& A)
{
    // Where a foe is about to land.
    for(const FSpireEnemy& E:A.Enemies)
    {
        if(!E.Leap||E.HP<=0||E.ToY>=E.FromY) continue;
        const float K=1-float(E.Leap)/ASpireController::LeapLength;
        P.Soft(Art.Ring,{E.ToX,E.ToY-5},FVector2f(1,.3f)*(120-50*K),SpireRgb(0xff6a3a,.35f+.6f*K));
    }
    for(const FSpireLate& L:A.Lates)
    {
        const float K=1-float(L.Time)/L.Wait;
        const uint32 Hue=L.bFriendly?0x8ad8ff:0xff6a3a;
        P.Fade(L.Pos.X-L.Reach,L.Pos.Y-26,L.Reach*2,30,SpireRgb(Hue,0),SpireRgb(Hue,.12f+.4f*K*K));
        P.Soft(Art.Ring,L.Pos-FVector2f(0,6),FVector2f(1,.3f)*L.Reach*(2.6f-.6f*K),SpireRgb(Hue,.3f+.7f*K));
        // A small clock counts it in.
        const FVector2f Dial=L.Pos-FVector2f(0,44);
        P.Soft(Art.Disc,Dial,FVector2f(26,26),SpireRgb(0x1a1228),0,false); P.Soft(Art.Hoop,Dial,FVector2f(28,28),SpireRgb(Hue),0,false);
        const float W=K*2*PI-PI*.5f;
        P.Line(Dial,Dial+FVector2f(FMath::Cos(W),FMath::Sin(W))*10,3,2,SpireRgb(0xffffff),SpireRgb(0xffffff));
    }
}

bool ASpireHUD::DrawRealmShot(FSpirePainter& P,const ASpireController& A,const FSpireShot& S,FVector2f At)
{
    const float Spin=A.Ticks*.16f*(S.Vel.X<0?-1:1);
    const int32 Way=S.Vel.X<0?-1:1;
    switch(S.Kind)
    {
    case ESpireShot::Lamp:
    {
        const uint32 Tones[]={0xff8a3a,0xbfeaff,0x9adf4a,0x7ac8ff};
        P.Soft(Art.Glow,At,FVector2f(120,120),SpireRgb(Tones[S.Turn%4],.7f)); P.Rect(At.X-7,At.Y-9,14,18,SpireRgb(0x1a1420)); P.Rect(At.X-5,At.Y-6,10,12,SpireRgb(Tones[S.Turn%4])); P.Rect(At.X-2,At.Y-3,4,6,SpireRgb(0xffffff)); P.Rect(At.X-9,At.Y-11,18,3,SpireRgb(0x8a8494));
        return true;
    }
    case ESpireShot::Case:
        P.Soft(Art.Glow,At,FVector2f(90,90),SpireRgb(0xffb04a,.4f));
        if(const FSpireFrame* F=Art.Scene(0,FSpireArt::SceneProp+1)) P.Sprite(*F,At+FVector2f(FMath::Sin(Spin)*-18,FMath::Cos(Spin)*18),FLinearColor(1.1f,1.1f,1.1f,1),Way<0,RealmTx,Spin);
        else P.Sprite(Art.Props[1],At,FLinearColor(1,1,1,1),false,RealmTx,Spin);
        return true;
    case ESpireShot::Fruit:
        P.Soft(Art.Glow,At,FVector2f(110,110),SpireRgb(0xff7a3a,.6f)); P.Soft(Art.Disc,At,FVector2f(38,38),SpireRgb(0x6a1a14),0,false); P.Soft(Art.Disc,At-FVector2f(2,3),FVector2f(28,28),SpireRgb(0xff7a4a),0,false);
        return true;
    case ESpireShot::Wave:
        // A standing hump of sound or cloth rolling along the floor.
        for(int32 K=0;K<4;K++)
        {
            const float H=(34-K*7)*(1+.12f*FMath::Sin(A.Ticks*.5f+K));
            const FVector2f Q(At.X-K*13*Way,At.Y+12);
            P.Line(Q,Q+FVector2f(9.f*Way,-H),15,3,SpireRgb(S.Friendly?0x35f0b8:A.Realm()==SpireRealm::Laundry?0x8a6ad0:0x7ac8ff,.75f-K*.15f),SpireRgb(0xffffff,.95f-K*.2f));
        }
        P.Soft(Art.Glow,At,FVector2f(120,80),SpireRgb(0x9ad8ff,.45f));
        return true;
    case ESpireShot::Shard:
    {
        const FVector2f D=FVector2f(S.Vel).GetSafeNormal();
        P.Soft(Art.Streak,At-D*26.f,FVector2f(110,22),SpireRgb(0x9ae0ff,.9f),FMath::Atan2(D.Y,D.X));
        P.Line(At-D*15.f,At+D*3.f,1,11,SpireRgb(0xbcecff),SpireRgb(0xe8fbff)); P.Line(At+D*3.f,At+D*17.f,11,0,SpireRgb(0xffffff),SpireRgb(0xffffff));
        return true;
    }
    default: return false;
    }
}

void ASpireHUD::DrawRealmFoe(FSpirePainter& P,const ASpireController& A,const FSpireEnemy& E,FVector2f At,float Time)
{
    // Warnings and marks that belong to one place.
    const float K=E.Wind?1-float(E.Wind)/FMath::Max(1,E.Long):0.f;
    if(E.Look==SpireRealm::Station&&E.Kind==1&&E.Wind)
    {
        P.Fade(E.Aim-48,E.Y-30,96,32,SpireRgb(0xff5a3a,0),SpireRgb(0xff5a3a,.2f+.5f*K)); P.Soft(Art.Ring,FVector2f(E.Aim,E.Y-3),FVector2f(150-50*K,34),SpireRgb(0xffc870,.4f+.6f*K));
    }
    if(E.Kind==3&&E.Spell) P.Soft(Art.Star,At-FVector2f(0,130),FVector2f(1,1)*(60+30*FMath::Sin(Time*16)),SpireRgb(SpireRealmInfo(E.Look).Tone,.9f),Time*3);
    if(E.bBare&&A.Realm()==SpireRealm::Laundry) P.Soft(Art.Streak,FVector2f(At.X,E.Y+2),FVector2f(90,9),SpireRgb(0xf4ecff,.8f));
    if(E.bAloft&&E.Stun) for(int32 I=0;I<3;I++) { const float W=Time*4+I*2.09f; P.Soft(Art.Star,At+FVector2f(FMath::Cos(W)*24,-66+FMath::Sin(W)*7),FVector2f(18,18),SpireRgb(0xffe08a)); }
}
