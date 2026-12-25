#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "FileMediaSource.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

class AZeroRunner;

// R12. The help shows the game itself. One silent film for each page, cut from recordings of the
// real game by Scripts/Help12.py, played in a circle. Content/Help12/Help12.txt says at which second
// each step of a page begins, so that the words beside the picture light up with it.
// If a film cannot be played, its first frame stands in and the words go on by themselves.
struct FFootage12
{
 static constexpr int32 Films=5; // Goal, controls, weapons, debris, ECHO.
 int32 Step=0;                   // What the picture shows right now,
 float Part=0.f;                 // and how far into it, 0..1.
 double Now=0.;
 bool Live=false,Failed=false;
 void Tick(AZeroRunner& G,int32 Wanted,float D);
 void Close();
 int32 Steps() const {return Reel.IsValidIndex(Open)?FMath::Max(0,Reel[Open].Cuts.Num()-1):0;}
 int32 Shown() const {return Open;}
 // Tile 0..3 is a quarter of the picture, for the four weapons. Without one it is the whole.
 const FSlateBrush& Frame(int32 Tile=INDEX_NONE) const {return (Live?Moving:Still)[Tile+1];}
private:
 struct FFilm {TStrongObjectPtr<UFileMediaSource> Source;TStrongObjectPtr<UTexture2D> First;TArray<double> Cuts;};
 TArray<FFilm> Reel;
 TStrongObjectPtr<UMediaPlayer> Player;
 TStrongObjectPtr<UMediaTexture> Surface;
 FSlateBrush Moving[5],Still[5];
 int32 Open=INDEX_NONE;
 float Waited=0.f;
 void Load(AZeroRunner& G);
};
