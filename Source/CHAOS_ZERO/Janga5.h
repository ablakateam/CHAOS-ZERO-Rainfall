#pragma once

#include "CoreMinimal.h"

class AZeroRunner;
struct FFireSite;
struct FJangaRuntime5;

// Per-runner lifetime. Inactive until the complete asset library checks
// out. Do not keep pooled components or fire attachments across worlds.
struct FJanga5
{
 void Init(AZeroRunner& G);
 void Tick(AZeroRunner& G,float Dt);
 void Clear();
 void Shutdown();
 bool Ready() const {return State.IsValid();}
 bool Save(const AZeroRunner& G) const;

 // The caller still owns the eight blast cues, their clocks and the
 // delayed second flash of Blast_03_Double. No second copy plays here.
 bool Blast(AZeroRunner& G,const FString& Cue,FVector P,float Scale,bool Tower=false);
 bool Wave(AZeroRunner& G,FVector P,float Scale);
 bool Fracture(AZeroRunner& G,FVector P,float Scale,const FString& Cue);
 void Landing(AZeroRunner& G,FVector Contact,float Mass,float Gain,const FString& Cue);
 void Crack(AZeroRunner& G,FVector P,FVector Normal,float Energy);
 void Glass(AZeroRunner& G,FVector P,FVector Normal,float Energy);
 bool Fire(AZeroRunner& G,const FFireSite& Site,float Scale,bool Spill);
 // R10. Fire or smoke in the hole of a hit. It hangs on Site and moves with the wall.
 bool Breach10(AZeroRunner& G,AActor* Site,FVector P,float Scale,bool Hot);
 void Shift10(AActor* Site,FVector Step);
 // Dust pressed out of the seam where one storey lands on the next, and the cloud that rises from the foot.
 bool Storey10(AZeroRunner& G,FVector P,FVector Normal,float Scale,int32 Step);
 void Rise10(AZeroRunner& G,FVector Foot,float Width);
 bool Knockout(AZeroRunner& G,FVector Contact);
 bool BodyWater(AZeroRunner& G,FVector Hip);
private:
 TSharedPtr<FJangaRuntime5> State;
};
