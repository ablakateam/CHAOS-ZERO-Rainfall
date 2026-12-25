#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstanceProxy.h"

struct FDrive8;

// One frame of intent for the upper body, in the component space of the body
// being posed. Written on the game thread, read by the pose evaluation.
struct FAim8
{
 bool Live=false;            // A character is posed by the action layer.
 bool First=false;           // Arms are framed by the eye lens.
 int32 Item=INDEX_NONE;      // 1 bow, 2 slingshot, 3 boomerang. The stone has no stance.
 float Raise=0.f;            // 0 authored carry, 1 full stance.
 float Draw=0.f;             // String travel, 0 nocked, 1 anchored.
 float Loose=0.f;            // 0 holding, 1 the string has left the fingers.
 float Key=0.f;              // Pose sheet time for the boomerang swing.
 float Step=0.f;             // Weight of a full-body clip under the arms.
 float Pitch=0.f;            // Eye pitch, degrees up.
 float Hand=1.f;             // Finger length relative to Nova.
 float Low=0.f;              // First person carry, 1 lowered between shots.
 FVector Sway=FVector::ZeroVector; // Gait and look lag, in the frame of the aim.
 FVector Was=FVector::ZeroVector;
 FRotator LookWas=FRotator::ZeroRotator;
 double Phase=0.,Breath=0.,Pace=0.,DragYaw=0.,DragPitch=0.;
 int32 Shown=INDEX_NONE;     // Item the authored layer posed last.
 int32 Turnover=0;           // Counts changes of item that need a handover.
 float Fade=0.f;             // What is left of the outgoing arm pose.
 float Past=0.f;             // Pose sheet time of the previous update.
 float Dip=0.f;              // Eye view: hands below the frame while the tool changes.
 double Clock=0.;            // Animation time of this record, seconds.
 FVector Target=FVector(0.,3500.,150.);
 FVector Lens=FVector(0.,10.5,163.6),Level=FVector(0.,10.5,163.6);
 FTransform Mount=FTransform::Identity;
};

namespace Aim8
{
// Held secondaries sit at the fingers, not at the wrist. Slot 17 is the arrow
// and slot 18 the pellet. Scale is the mounted scale of the piece.
FTransform Carry(int32 Slot,const FVector& Scale,double Hand);
// Offset of the string from rest after a shot, along the draw, in cm.
double Twang(double Age);
// Advance the state of one character. Drive is the shared record.
void Advance(FAim8& State,const FDrive8& Drive,const USkeletalMeshComponent& Body,float Step,float Dt);
}

// How far each elbow gives way for its wrist, right then left. The best swing
// can change sides between two frames. The elbow cannot, so it is led there.
struct FElbow8
{
 double Turn[2]={0.,0.},Reach=360.;
 bool Known[2]={false,false};
};

// The authored graph runs first and supplies legs, breathing, free fingers and
// the stone throw. This pass then builds the aimed stance from the skeleton,
// frames the arms for the eye lens and spreads wrist roll along the forearm.
struct FAimProxy8 : public FAnimInstanceProxy
{
 FAimProxy8()=default;
 explicit FAimProxy8(UAnimInstance* Instance):FAnimInstanceProxy(Instance){}
 FAim8 Aim;
private:
 // The authored sheet changes tool between two frames. The arms start from
 // where they were and travel to the new hold instead.
 void Handover(FCompactPose& Pose);
 TArray<FCompactPoseBoneIndex> Links;
 TArray<FQuat> Last,Shift;
 FElbow8 Elbow;
 double Was=-1.;
 int32 Seen=0;
 uint16 Bound=0;
protected:
 virtual bool Evaluate_WithRoot(FPoseContext& Output,FAnimNode_Base* Root) override;
};
