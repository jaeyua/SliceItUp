#pragma once
#include "CoreMinimal.h"

class UTexture2D;

/** Starts stacking an outfit in the background, for the wardrobe sheet of that name. The browser's page has its own. */
void SpireStack(const FString& Sheet,const FString& Spec);
#ifndef SPIRE_WEB
/** The finished sheet, once: nothing until it is ready. */
UTexture2D* SpireSewn(const FString& Sheet);
/** The stacking itself. False when a piece is missing. */
bool SpireSew(const FString& Spec,TArray<FColor>& Out);
#endif
