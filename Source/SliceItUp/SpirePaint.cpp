#include "SpirePaint.h"
#include "Engine/Canvas.h"
#include "TextureResource.h"

FSpirePainter::FSpirePainter(UCanvas* InCanvas,const FTexture* InPixel,const FTexture* InSoft,const FTexture* InSoftAdd,const FTexture* const* InSheets,const FSpireArt& InArt)
	: Canvas(InCanvas), Pixel(InPixel), SoftTex(InSoft), SoftAddTex(InSoftAdd), Sheets(InSheets), Art(InArt)
{
	Unit=FMath::Min(Canvas->SizeX/960.f,Canvas->SizeY/540.f);
	Origin=FVector2f((Canvas->SizeX-960*Unit)/2,(Canvas->SizeY-540*Unit)/2);
	Side=Bleed(Canvas->SizeX,Canvas->SizeY)*Unit;
	Tris.Reserve(4096);
}

FVector2D FSpirePainter::Map(FVector2f P) const
{
	const FVector2f Mid(480,300);
	P=(P-Offset-Mid)*Zoom+Mid;
	return FVector2D(Origin.X+P.X*Unit,Origin.Y+P.Y*Unit);
}

void FSpirePainter::Flush()
{
	if(!Tris.Num()) return;
	FCanvasTriangleItem Item(Tris,bBatchSoft?(bBatchAdd?SoftAddTex:SoftTex):BatchSheet>=0?Sheets[BatchSheet]:Pixel);
	Item.BlendMode=bBatchAdd?SE_BLEND_Additive:SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
	Tris.Reset();
}

void FSpirePainter::Quad(bool bSoft,bool bAdd,const FVector2f (&P)[4],const FVector2f (&UV)[4],const FLinearColor (&C)[4],int32 Sheet)
{
	const FVector2D M[4]={Map(P[0]),Map(P[1]),Map(P[2]),Map(P[3])};
	const double X0=FMath::Min(FMath::Min(M[0].X,M[1].X),FMath::Min(M[2].X,M[3].X)), X1=FMath::Max(FMath::Max(M[0].X,M[1].X),FMath::Max(M[2].X,M[3].X));
	const double Y0=FMath::Min(FMath::Min(M[0].Y,M[1].Y),FMath::Min(M[2].Y,M[3].Y)), Y1=FMath::Max(FMath::Max(M[0].Y,M[1].Y),FMath::Max(M[2].Y,M[3].Y));
	if(X1<Origin.X-Side||X0>Origin.X+960*Unit+Side||Y1<Origin.Y||Y0>Origin.Y+540*Unit) return;
	if(bSoft!=bBatchSoft||bAdd!=bBatchAdd||Sheet!=BatchSheet) { Flush(); bBatchSoft=bSoft; bBatchAdd=bAdd; BatchSheet=Sheet; }

	// The canvas applies display gamma to its output, so hand it linear values.
	// Additive blending ignores alpha, so fold it into the colour.
	auto Linear=[bAdd](FLinearColor K){ if(bAdd) { K.R*=K.A; K.G*=K.A; K.B*=K.A; } return FLinearColor(FMath::Pow(K.R,2.2f),FMath::Pow(K.G,2.2f),FMath::Pow(K.B,2.2f),K.A); };
	FLinearColor L[4];
	L[0]=Linear(C[0]);
	for(int32 I=1;I<4;I++) L[I]=C[I]==C[I-1]?L[I-1]:Linear(C[I]);
	const float Wide=bSoft?FSpireArt::SoftSize:Sheet>=0?FSpireArt::SheetW:FSpireArt::PixelSize, High=Sheet>=0?float(FSpireArt::SheetH):Wide;
	auto Push=[&](int32 A,int32 B,int32 D)
	{
		FCanvasUVTri T;
		T.V0_Pos=M[A]; T.V0_UV=FVector2D(UV[A].X/Wide,UV[A].Y/High); T.V0_Color=L[A];
		T.V1_Pos=M[B]; T.V1_UV=FVector2D(UV[B].X/Wide,UV[B].Y/High); T.V1_Color=L[B];
		T.V2_Pos=M[D]; T.V2_UV=FVector2D(UV[D].X/Wide,UV[D].Y/High); T.V2_Color=L[D];
		Tris.Add(T);
	};
	Push(0,1,2);
	Push(0,2,3);
}

void FSpirePainter::Sprite(const FSpireFrame& F,FVector2f At,FLinearColor Color,bool bFlip,float Scale,float Angle,bool bAdd)
{
	if(F.Under) Sprite(*F.Under,At,Color,bFlip,Scale,Angle,bAdd);
	if(!F.W) return;
	const float X0=F.Offset.X*Scale, X1=X0+F.W*Scale, Y0=F.Offset.Y*Scale, Y1=Y0+F.H*Scale;
	FVector2f P[4]={FVector2f(X0,Y0),FVector2f(X1,Y0),FVector2f(X1,Y1),FVector2f(X0,Y1)};
	const float S=FMath::Sin(Angle), C=FMath::Cos(Angle);
	for(FVector2f& Q:P)
	{
		if(bFlip) Q.X=-Q.X;
		if(Angle!=0) Q=FVector2f(Q.X*C-Q.Y*S,Q.X*S+Q.Y*C);
		Q+=At;
	}
	const FVector2f UV[4]={FVector2f(F.U,F.V),FVector2f(F.U+F.W,F.V),FVector2f(F.U+F.W,F.V+F.H),FVector2f(F.U,F.V+F.H)};
	const FLinearColor K[4]={Color,Color,Color,Color};
	// Adding light ignores transparency, so only the scenery's glow layers, which carry it in their colour, may do that.
	const bool bGlow=F.Sheet<0||(F.Sheet>=FSpireArt::SceneSheet&&F.Sheet<FSpireArt::FoeSheet)||(F.Sheet>=FSpireArt::LandSheet&&F.Sheet<FSpireArt::WildSheet)||F.Sheet==FSpireArt::HillSheet||F.Sheet==FSpireArt::UiSheet||F.Sheet==FSpireArt::RoomSheet||F.Sheet==FSpireArt::BombSheet;
	Quad(false,bAdd&&bGlow,P,UV,K,F.Sheet);
	if(F.Over) Sprite(*F.Over,At,Color,bFlip,Scale,Angle,bAdd);
}

void FSpirePainter::Tile(const FSpireFrame& F,FVector2f TopLeft,float U0,float U1,FLinearColor Color,bool bAdd)
{
	const float T=FSpireArt::Texel, X0=TopLeft.X, X1=X0+(U1-U0)*T, Y0=TopLeft.Y+F.Offset.Y*T, Y1=Y0+F.H*T;
	const FVector2f P[4]={FVector2f(X0,Y0),FVector2f(X1,Y0),FVector2f(X1,Y1),FVector2f(X0,Y1)};
	const FVector2f UV[4]={FVector2f(F.U+U0,F.V),FVector2f(F.U+U1,F.V),FVector2f(F.U+U1,F.V+F.H),FVector2f(F.U+U0,F.V+F.H)};
	const FLinearColor K[4]={Color,Color,Color,Color};
	Quad(false,bAdd,P,UV,K,F.Sheet);
}

void FSpirePainter::Nine(const FSpireFrame& F,int32 Inset,float X,float Y,float W,float H,FLinearColor Color,float Scale)
{
	// Corners keep their size, edges and middle stretch.
	const float In=FMath::Min(Inset*Scale,FMath::Min(W,H)*.5f);
	const float PX[4]={X,X+In,X+W-In,X+W}, PY[4]={Y,Y+In,Y+H-In,Y+H};
	const float U[4]={float(F.U),float(F.U+Inset),float(F.U+F.W-Inset),float(F.U+F.W)}, V[4]={float(F.V),float(F.V+Inset),float(F.V+F.H-Inset),float(F.V+F.H)};
	const FLinearColor K[4]={Color,Color,Color,Color};
	for(int32 J=0;J<3;J++) for(int32 I=0;I<3;I++)
	{
		if(PX[I+1]-PX[I]<.01f||PY[J+1]-PY[J]<.01f) continue;
		const FVector2f P[4]={FVector2f(PX[I],PY[J]),FVector2f(PX[I+1],PY[J]),FVector2f(PX[I+1],PY[J+1]),FVector2f(PX[I],PY[J+1])};
		const FVector2f UV[4]={FVector2f(U[I],V[J]),FVector2f(U[I+1],V[J]),FVector2f(U[I+1],V[J+1]),FVector2f(U[I],V[J+1])};
		Quad(false,false,P,UV,K,F.Sheet);
	}
}

void FSpirePainter::Soft(const FSpireFrame& F,FVector2f At,FVector2f Size,FLinearColor Color,float Angle,bool bAdd)
{
	if(Color.A<=.004f) return;
	const float S=FMath::Sin(Angle), C=FMath::Cos(Angle);
	const FVector2f H=Size*.5f;
	FVector2f P[4]={FVector2f(-H.X,-H.Y),FVector2f(H.X,-H.Y),FVector2f(H.X,H.Y),FVector2f(-H.X,H.Y)};
	for(FVector2f& Q:P) Q=At+FVector2f(Q.X*C-Q.Y*S,Q.X*S+Q.Y*C);
	const FVector2f UV[4]={FVector2f(F.U+.5f,F.V+.5f),FVector2f(F.U+F.W-.5f,F.V+.5f),FVector2f(F.U+F.W-.5f,F.V+F.H-.5f),FVector2f(F.U+.5f,F.V+F.H-.5f)};
	const FLinearColor K[4]={Color,Color,Color,Color};
	Quad(true,bAdd,P,UV,K);
}

void FSpirePainter::Fade(float X,float Y,float W,float H,FLinearColor Top,FLinearColor Bottom)
{
	const FVector2f P[4]={FVector2f(X,Y),FVector2f(X+W,Y),FVector2f(X+W,Y+H),FVector2f(X,Y+H)};
	const FVector2f Q(Art.SoftWhite.U+2,Art.SoftWhite.V+2);
	const FVector2f UV[4]={Q,Q,Q,Q};
	const FLinearColor K[4]={Top,Top,Bottom,Bottom};
	Quad(true,false,P,UV,K);
}

void FSpirePainter::Line(FVector2f A,FVector2f B,float WidthA,float WidthB,FLinearColor ColorA,FLinearColor ColorB,bool bAdd)
{
	const FVector2f D=(B-A).GetSafeNormal(), N(-D.Y*.5f,D.X*.5f);
	const FVector2f P[4]={A+N*WidthA,B+N*WidthB,B-N*WidthB,A-N*WidthA};
	const FVector2f Q(Art.SoftWhite.U+2,Art.SoftWhite.V+2);
	const FVector2f UV[4]={Q,Q,Q,Q};
	const FLinearColor K[4]={ColorA,ColorB,ColorB,ColorA};
	Quad(true,bAdd,P,UV,K);
}

void FSpirePainter::Arc(FVector2f C,float Radius,float Thick,float From,float To,int32 Face,FLinearColor Color,FLinearColor Core,float Squash)
{
	constexpr int32 Steps=18;
	const FVector2f Q(Art.SoftWhite.U+2,Art.SoftWhite.V+2);
	const FVector2f UV[4]={Q,Q,Q,Q};
	auto Rim=[&](float K,float R)
	{
		const float A=FMath::DegreesToRadians(FMath::Lerp(From,To,K));
		return C+FVector2f(FMath::Cos(A)*R*Face,FMath::Sin(A)*R*Squash);
	};
	auto Band=[&](float Inner,FLinearColor Tint,float Out)
	{
		for(int32 I=0;I<Steps;I++)
		{
			const float K0=float(I)/Steps, K1=float(I+1)/Steps;
			const float T0=FMath::Sin(FMath::Pow(K0,1.7f)*PI*.86f+.02f), T1=FMath::Sin(FMath::Pow(K1,1.7f)*PI*.86f+.02f);
			const FVector2f P[4]={Rim(K0,Radius+Out),Rim(K1,Radius+Out),Rim(K1,Radius-Inner*T1),Rim(K0,Radius-Inner*T0)};
			FLinearColor A0=Tint, A1=Tint;
			A0.A*=FMath::Min(1.f,K0*1.6f); A1.A*=FMath::Min(1.f,K1*1.6f);
			const FLinearColor K[4]={A0,A1,A1,A0};
			Quad(true,false,P,UV,K);
		}
	};
	Band(Thick,Color,3);
	Band(Thick*.6f,Core,0);
}

void FSpirePainter::Text(const FString& S,float X,float Y,FLinearColor Color,float Scale,float Align)
{
	X-=TextWidth(S,Scale)*Align;
	for(int32 Pass=0;Pass<2;Pass++)
		for(int32 I=0;I<S.Len();I++)
		{
			const int32 G=int32(FChar::ToUpper(S[I]))-32;
			if(G<=0||G>=Art.Glyphs.Num()) continue;
			const float D=Pass?0:Scale;
			Sprite(Art.Glyphs[G],FVector2f(X+I*6*Scale+D,Y+D),Pass?Color:SpireRgb(0x05070f,Color.A*.85f),false,Scale);
		}
}
