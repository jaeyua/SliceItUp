#pragma once
#include "CoreMinimal.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "SpireArt.h"

class UCanvas;
class FTexture;

/** Colour as it should appear on screen (sRGB), e.g. SpireRgb(0xff8040,.5f). */
inline FLinearColor SpireRgb(uint32 Hex,float Alpha=1.f)
{
	return FLinearColor(((Hex>>16)&255)/255.f,((Hex>>8)&255)/255.f,(Hex&255)/255.f,Alpha);
}

/**
 * Batches textured, vertex-coloured geometry onto the HUD canvas.
 * Positions are in the 960x540 layout; world drawing goes through a camera with zoom.
 */
class FSpirePainter
{
public:
	FSpirePainter(UCanvas* InCanvas,const FTexture* InPixel,const FTexture* InSoft,const FTexture* InSoftAdd,const FTexture* const* InSheets,const FSpireArt& InArt);
	~FSpirePainter() { Flush(); }

	void Camera(FVector2f InOffset,float InZoom) { Offset=InOffset; Zoom=InZoom; }
	void Screen() { Offset=FVector2f(0,0); Zoom=1; }

	/** Pixel-art sprite. Colour channels above 1 push it towards white. */
	void Sprite(const FSpireFrame& F,FVector2f At,FLinearColor Color=FLinearColor(1,1,1,1),bool bFlip=false,float Scale=FSpireArt::Texel,float Angle=0,bool bAdd=false);
	/** Part of a sprite, used to crop tiles. */
	void Tile(const FSpireFrame& F,FVector2f TopLeft,float U0,float U1,FLinearColor Color=FLinearColor(1,1,1,1),bool bAdd=false);
	/** A panel of any size from a small piece whose corners keep their shape. */
	void Nine(const FSpireFrame& F,int32 Inset,float X,float Y,float W,float H,FLinearColor Color=FLinearColor(1,1,1,1),float Scale=FSpireArt::Texel);
	/** Smooth shape stretched to Size and centred on At. */
	void Soft(const FSpireFrame& F,FVector2f At,FVector2f Size,FLinearColor Color,float Angle=0,bool bAdd=true);
	void Rect(float X,float Y,float W,float H,FLinearColor Color) { Fade(X,Y,W,H,Color,Color); }
	/** Vertical gradient. */
	void Fade(float X,float Y,float W,float H,FLinearColor Top,FLinearColor Bottom);
	void Line(FVector2f A,FVector2f B,float WidthA,float WidthB,FLinearColor ColorA,FLinearColor ColorB,bool bAdd=false);
	/** Swept blade trail: bright at the leading edge, tapering off behind it. Angles in degrees, 0 forward, 90 down. */
	void Arc(FVector2f C,float Radius,float Thick,float From,float To,int32 Face,FLinearColor Color,FLinearColor Core,float Squash=.8f);
	float TextWidth(const FString& S,float Scale) const { return S.Len()*6*Scale; }
	void Text(const FString& S,float X,float Y,FLinearColor Color,float Scale=1.5f,float Align=0);
	void Flush();
	/** Layout units shown past each side of the 960-wide picture on wider screens. */
	static constexpr float MaxBleed=120;
	static float Bleed(float Wide,float High) { return FMath::Clamp((Wide/FMath::Min(Wide/960.f,High/540.f)-960)*.5f,0.f,MaxBleed); }

private:
	void Quad(bool bSoft,bool bAdd,const FVector2f (&P)[4],const FVector2f (&UV)[4],const FLinearColor (&C)[4],int32 Sheet=-1);
	FVector2D Map(FVector2f P) const;

	UCanvas* Canvas;
	const FTexture* Pixel;
	const FTexture* SoftTex;
	const FTexture* SoftAddTex;
	const FTexture* const* Sheets;
	const FSpireArt& Art;
	TArray<FCanvasUVTri> Tris;
	bool bBatchSoft=false, bBatchAdd=false;
	int32 BatchSheet=-1;
	FVector2f Offset=FVector2f(0,0), Origin;
	float Zoom=1, Unit=1, Side=0;
};
