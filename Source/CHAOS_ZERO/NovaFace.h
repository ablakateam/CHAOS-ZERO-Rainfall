#pragma once
#include "CoreMinimal.h"

class USkeletalMeshComponent;
class USkeletalMesh;

// The rig is sampled offline in MetaHuman space. Interpolate adjacent lid
// poses only, since each displacement is relative to the same neutral mesh.
struct FNovaFace
{
 static bool Supports(const USkeletalMesh* Mesh);
 void Reset(USkeletalMeshComponent* Body, int32 Seed);
 float Update(USkeletalMeshComponent* Body,float Dt,FVector2D Target,bool Portrait=false);
 void Clear(USkeletalMeshComponent* Body);
 bool IsEnabled() const {return Enabled;}
private:
 FRandomStream Random;
 bool Enabled=false,Detail5=false;
 float Age=0,NextBlink=2,NextShift=0;
 FVector2D Offset=FVector2D::ZeroVector, Gaze=FVector2D::ZeroVector;
};
