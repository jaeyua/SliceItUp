#include "SpireSew.h"
#include "Spire.h"

// Outfits from the wardrobe, stacked from their pieces: at each point the piece with the greatest depth shows.
// The browser does the same in its page, so none of this is in that build.

#ifndef SPIRE_WEB
#include "Async/Async.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "HAL/CriticalSection.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "SpireDyes.inl"

namespace
{
    constexpr int32 SewW=2048, SewH=1024;
    struct FSewing
    {
        FCriticalSection Lock;
        FString Sheet;
        TArray<FColor> Cloth;
        bool bDone=false;
    };
    /** The outfit asked for last. One that is still being sewn when the next is asked for finishes unseen. */
    TSharedPtr<FSewing,ESPMode::ThreadSafe> Bench;

    bool Fetch(const FString& Name,TArray<FColor>& Into)
    {
        const FString File=FPaths::ProjectContentDir()/TEXT("Art")/Name+TEXT(".png");
        if(!FPaths::FileExists(File)) return false;
        FImage Picture;
        if(!FImageUtils::LoadImage(*File,Picture)) return false;
        Picture.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        if(Picture.SizeX!=SewW||Picture.SizeY!=SewH) return false;
        Into.SetNumUninitialized(SewW*SewH);
        FMemory::Memcpy(Into.GetData(),Picture.AsBGRA8().GetData(),SewW*SewH*sizeof(FColor));
        return true;
    }
    /** Cuts a line at every mark. Empty parts stay, so that places keep their meaning. */
    TArray<FString> Cut(const FString& Line,TCHAR Mark)
    {
        TArray<FString> Out;
        FString Part;
        for(int32 I=0;I<Line.Len();I++)
        {
            if(Line[I]==Mark) { Out.Add(Part); Part=FString(); }
            else Part.AppendChar(Line[I]);
        }
        Out.Add(Part);
        return Out;
    }
    const FSpireDye* DyeFor(const TArray<FString>& Piece)
    {
        if(Piece.Num()<3) return nullptr;
        for(const FSpireDye& D:SpireDyes) if(Piece[1]==D.Kind&&Piece[2]==D.Name) return &D;
        return nullptr;
    }
    /** Painted light goes over what is there and under what comes later. */
    void Over(FColor& Under,const FColor& Top)
    {
        if(!Top.A) return;
        if(Top.A==255||!Under.A) { Under=Top; return; }
        const int32 Left=Under.A*(255-Top.A), All=Top.A*255+Left;
        auto Mix=[&](uint8 New,uint8 Old){ return uint8((New*Top.A*255+Old*Left+All/2)/All); };
        Under=FColor(Mix(Top.R,Under.R),Mix(Top.G,Under.G),Mix(Top.B,Under.B),uint8((All+127)/255));
    }
}

bool SpireSew(const FString& Spec,TArray<FColor>& Out)
{
    TArray<FColor> Body, Colour, Depth;
    TArray<uint8> Deep;
    Out.Init(FColor(0,0,0,0),SewW*SewH); Body.Init(FColor(0,0,0,0),SewW*SewH); Deep.Init(0,SewW*SewH);
    const TArray<FString> Pieces=Cut(Spec,TEXT('|'));
    for(const FString& Line:Pieces)
    {
        const TArray<FString> Piece=Cut(Line,TEXT(':'));
        FString Name=TEXT("wear_");
        Name+=Piece[0];
        if(!Fetch(Name,Colour)||!Fetch(Name+TEXT("_z"),Depth)) return false;
        const FSpireDye* Dye=DyeFor(Piece);
        const FColor* From=Colour.GetData();
        const FColor* Far=Depth.GetData();
        FColor* To=Body.GetData();
        uint8* Top=Deep.GetData();
        for(int32 I=0;I<SewW*SewH;I++)
        {
            if(!From[I].A||Far[I].R<=Top[I]) continue;
            Top[I]=Far[I].R; To[I]=From[I];
            if(!Dye||From[I].A!=255) continue;
            const uint32 Tone=uint32(From[I].R)<<16|uint32(From[I].G)<<8|From[I].B;
            for(int32 K=0;K<8;K++) if(DyeFrom[K]==Tone)
            {
                const uint32 New=Dye->To[K];
                To[I]=FColor(uint8(New>>16),uint8(New>>8),uint8(New));
                break;
            }
        }
        // Only some pieces shine. Their light lies behind the figure, as on the painted sheets.
        if(Fetch(Name+TEXT("_fx"),Colour)) for(int32 I=0;I<SewW*SewH;I++) Over(Out.GetData()[I],Colour.GetData()[I]);
    }
    for(int32 I=0;I<SewW*SewH;I++) Over(Out.GetData()[I],Body.GetData()[I]);
    return true;
}
void SpireStack(const FString& Sheet,const FString& Spec)
{
    TSharedPtr<FSewing,ESPMode::ThreadSafe> Job=MakeShared<FSewing,ESPMode::ThreadSafe>();
    Job->Sheet=Sheet;
    Bench=Job;
    Async(EAsyncExecution::Thread,[Job,Spec]
    {
        TArray<FColor> Cloth;
        if(!SpireSew(Spec,Cloth)) return; // A piece is missing: the usual look stays on.
        FScopeLock Guard(&Job->Lock);
        Job->Cloth=MoveTemp(Cloth); Job->bDone=true;
    });
}
UTexture2D* SpireSewn(const FString& Sheet)
{
    if(!Bench||Bench->Sheet!=Sheet) return nullptr;
    const TSharedPtr<FSewing,ESPMode::ThreadSafe> Job=Bench;
    FScopeLock Guard(&Job->Lock);
    if(!Job->bDone) return nullptr;
    Bench=nullptr;
    UTexture2D* T=UTexture2D::CreateTransient(SewW,SewH,PF_B8G8R8A8);
    if(!T) return nullptr;
    T->SRGB=true;
    FTexture2DMipMap& Mip=T->GetPlatformData()->Mips[0];
    void* To=Mip.BulkData.Lock(LOCK_READ_WRITE);
    FMemory::Memcpy(To,Job->Cloth.GetData(),Job->Cloth.Num()*sizeof(FColor));
    Mip.BulkData.Unlock();
    return T;
}
#endif
