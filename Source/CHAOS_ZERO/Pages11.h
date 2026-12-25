#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Footage12.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

class AZeroRunner;
class FSlateWindowElementList;
struct FGeometry;

// R11. Two sheets of the main menu, drawn in the viewport like the settings:
//  the blueprint of the district, made from the very data the street is built of,
//  and the help, six pages with films of the game itself (R12). English and Russian, L switches.
struct FPages11
{
 static constexpr int32 Chapters=6;
 static constexpr int32 Language=1000,Leave=1001; // Places on the sheet that are no rows.
 bool Russian=false,Ready=false;
 float Age=0.f,Total=0.f; // Real seconds since the row was chosen and since the sheet was opened.
 TArray<int32> Towers;    // Rows of the map, indices into City.
 FFootage12 Footage;      // The film of the open page.
 void Open(AZeroRunner& G);
 void Tick(AZeroRunner& G);
 void Input(AZeroRunner& G);
 void Paint(const AZeroRunner& G,const FGeometry& Geo,FSlateWindowElementList& Out,int32& Layer) const;
 int32 Rows(const AZeroRunner& G) const;
 int32 Hit(const AZeroRunner& G,float X,float Y) const;
private:
 int32 Last=0;
 FSlateBrush Marks[2];
 TArray<TStrongObjectPtr<UTexture2D>> Keep;
 void Ready11(AZeroRunner& G);
 void Speak(AZeroRunner& G);
};
