// Inside Wreck43. A small orthographic BaseColor capture follows the web
// of an actual bridge truss. Read the rendered material, not a CPU copy of
// the UV formula. Keep the uncompressed patches for independent inspection.
constexpr int RustFrames=135,Pixels43=128;
constexpr const TCHAR* RustHeader=TEXT("frame,web,stage,point,x_cm,y_cm,z_cm,rotation_deg,dx_px,dy_px,drift_cm,ncc,ref_sd\n");
struct FWeb
{
 TWeakObjectPtr<AActor> Truss;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Settled;
 int Item=INDEX_NONE;
 TArray<FColor> Reference;
 FQuat Initial=FQuat::Identity;
 FVector P=FVector::ZeroVector;
 int Frames[3]={};
 double Rotation=0.,Drift=0.,MinCorr=1.;
 bool Complete=true;
};
static UInstancedStaticMeshComponent* Surface(AZeroRunner& G,FWeb& Web,FTransform& Pose)
{
 if(Web.Item!=INDEX_NONE){
  auto* C=Web.Settled.Get();
  return C&&C->GetInstanceTransform(Web.Item,Pose,true)?C:nullptr;
 }
 UInstancedStaticMeshComponent* Found=nullptr;
 int Item=INDEX_NONE;
 double Best=FMath::Square(130.);
 auto Consider=[&](USceneComponent* Ref){
  auto* C=Cast<UInstancedStaticMeshComponent>(Ref);
  if(!C||C->GetStaticMesh()!=G.MeshFor("Flake33")||C->GetMaterial(0)!=G.Mat("Rust"))return;
  for(int I=0;I<C->GetInstanceCount();++I){
   FTransform T;
   if(!C->GetInstanceTransform(I,T,true))continue;
   const auto Bounds=C->GetStaticMesh()->GetBounds();
   const double D=FVector::DistSquared(T.TransformPosition(Bounds.Origin),Web.P);
   if(D<Best){Best=D;Found=C;Pose=T;Item=I;}
  }
 };
 if(auto* C=Root(Web.Truss.Get()))for(USceneComponent* Child:C->GetAttachChildren())Consider(Child);
 else{
  for(auto Ref:G.Ruins)Consider(Root(Ref.Get()));
  if(Found){Web.Settled=Found;Web.Item=Item;}
 }
 return Found;
}
static bool ReadSurface(USceneCaptureComponent2D* Sensor,UInstancedStaticMeshComponent* C,
 const FTransform& Pose,FVector P,TArray<FColor>& Image)
{
 const FQuat Face=FRotationMatrix::MakeFromXZ(FVector::DownVector,FVector::RightVector).ToQuat();
 Sensor->SetWorldLocationAndRotation(P+Pose.GetRotation().GetAxisZ()*54.,Pose.GetRotation()*Face);
 Sensor->ClearShowOnlyComponents();
 Sensor->ShowOnlyComponent(C);
 Sensor->CaptureScene();
 auto* Resource=Sensor->TextureTarget->GameThread_GetRenderTargetResource();
 return Resource&&Resource->ReadPixels(Image)&&Image.Num()==Pixels43*Pixels43;
}
static void RegisterPatch(FWeb& Web,const TArray<FColor>& Image,int Frame,int WebId,int Stage,int Point,FString& Csv)
{
 // Normalized cross-correlation of two 31 x 31 patches against their
 // respective first exposure. A featureless pass must fail, even at zero shift.
 const int Centre=Point?91:37;
 double Peak=-2.,Contrast=0.;
 int Dx=0,Dy=0;
 for(int V=-5;V<=5;++V)for(int U=-5;U<=5;++U){
  double A=0.,B=0.,AA=0.,BB=0.,AB=0.;
  for(int Y=49;Y<=79;++Y)for(int X=Centre-15;X<=Centre+15;++X){
   const double L=Web.Reference[X+Pixels43*Y].R;
   const double R=Image[X+U+Pixels43*(Y+V)].R;
   A+=L;B+=R;AA+=L*L;BB+=R*R;AB+=L*R;
  }
  constexpr double Samples=31.*31.;
  const double VA=FMath::Max(0.,AA-A*A/Samples),VB=FMath::Max(0.,BB-B*B/Samples);
  const double Corr=(AB-A*B/Samples)/FMath::Max(1.,FMath::Sqrt(VA*VB));
  if(Corr>Peak){Peak=Corr;Dx=U;Dy=V;Contrast=FMath::Sqrt(VA/Samples);}
 }
 const double Cm=FMath::Sqrt(double(Dx*Dx+Dy*Dy))*32./Pixels43;
 Web.Drift=FMath::Max(Web.Drift,Cm);Web.MinCorr=FMath::Min(Web.MinCorr,Peak);
 Web.Complete&=Contrast>.5;
 Csv+=FString::Printf(TEXT("%d,%d,%s,%d,%.3f,%.3f,%.3f,%.3f,%d,%d,%.4f,%.6f,%.3f\n"),
  Frame,WebId,Stage==0?TEXT("chaos"):Stage==1?TEXT("runout"):TEXT("ism"),Point,
  Web.P.X,Web.P.Y,Web.P.Z,Web.Rotation,Dx,Dy,Cm,Peak,Contrast);
}
template<class Test>
static void RustTest(AZeroRunner& G,int N,bool Side,Test& Check,FString& Csv)
{
 static FWeb Webs[2];
 static TWeakObjectPtr<USceneCaptureComponent2D> Capture;
 constexpr int BreakFrame=30;
 const FVector Span(-1100,0,930);
 if(!N){
  Place(G,{-2100.,0.,96.},FVector::ForwardVector);
  G.Look.Pitch=40.;
  auto* Sensor=NewObject<USceneCaptureComponent2D>(&G);
  Sensor->bCaptureEveryFrame=false;Sensor->bCaptureOnMovement=false;
  Sensor->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
  Sensor->ProjectionType=ECameraProjectionMode::Orthographic;
  Sensor->OrthoWidth=32.f;Sensor->CaptureSource=SCS_BaseColor;
  Sensor->ShowFlags.SetAntiAliasing(false);
  Sensor->TextureTarget=NewObject<UTextureRenderTarget2D>(Sensor);
  Sensor->TextureTarget->InitCustomFormat(Pixels43,Pixels43,PF_FloatRGBA,false);
  Sensor->TextureTarget->UpdateResourceImmediate(true);
  Sensor->RegisterComponent();
  Capture=Sensor;
  G.ReviewFocus=Span+FVector(0,0,152);
 }
 if(N==BreakFrame){
  const int Section=G.City.IndexOfByPredicate([&](const auto& B){return B.Type==EBlockType::Span&&B.P.Equals(Span);});
  if(Section!=INDEX_NONE)G.Collapse(Section);
  int Found=0;
  for(const auto& F:G.Masonry){
   auto* C=Root(F.Model.Get());
   if(!C||!C->ComponentHasTag("RoomProxy33")||C->GetMaterial(0)!=G.Mat("Rust")||
      C->Bounds.Origin.Y< -1.||C->Bounds.Origin.Y>247.)continue;
   FWeb& Web=Webs[Found++];Web=FWeb();Web.Truss=F.Model;Web.P=C->Bounds.Origin;
   if(Found==2)break;
  }
  Check(Found==2,TEXT("Two independent rust webs released by transit span collapse"));
 }
 if(N>=BreakFrame&&N<RustFrames-1&&Capture.IsValid()){
  for(int I=0;I<2;++I){
   auto& Web=Webs[I];
   if(Web.Frames[2]>=8)continue;
   if(N==BreakFrame+9+I*4){
    const int K=G.Masonry.IndexOfByPredicate([&](const auto& F){return F.Model==Web.Truss;});
    if(K!=INDEX_NONE){G.HandOff(Web.Truss.Get(),G.Masonry[K].Large);G.Masonry.RemoveAtSwap(K);}
   }
   FTransform Pose;
   auto* C=Surface(G,Web,Pose);
   if(!C){Web.Complete=false;continue;}
   Web.P=Pose.TransformPosition(C->GetStaticMesh()->GetBounds().Origin);
   const int Stage=!Web.Truss.IsValid()?2:Root(Web.Truss.Get())->IsSimulatingPhysics()?0:1;
   // Let the new primitive reach the render scene before taking the reference.
   if(N==BreakFrame)continue;
   TArray<FColor> Image;
   if(!ReadSurface(Capture.Get(),C,Pose,Web.P,Image)){Web.Complete=false;continue;}
   if(Web.Reference.IsEmpty()){Web.Reference=Image;Web.Initial=Pose.GetRotation();}
   Web.Rotation=FMath::Max(Web.Rotation,FMath::RadiansToDegrees(Web.Initial.AngularDistance(Pose.GetRotation())));
   ++Web.Frames[Stage];
   for(int J=0;J<2;++J)RegisterPatch(Web,Image,N,I,Stage,J,Csv);
   const FString File=G.Folder/FString::Printf(TEXT("albedo_%d_%03d.png"),I,N);
   Web.Complete&=FImageUtils::SaveImageByExtension(*File,FImageView(Image.GetData(),Pixels43,Pixels43),-1);
  }
  // Follow the outward-moving web from the open side. The other one
  // descends behind the collapsing deck and disappears from this lens.
  G.ReviewFocus=Webs[1].P;
  G.Look=(G.ReviewFocus-G.GetActorLocation()).Rotation();
 }
 G.ReviewImpact=Side;
 G.ReviewEye=G.ReviewFocus+(N<BreakFrame?FVector(-1160.,-350.,-290.):FVector(-231.,-105.,152.));
 if(N==RustFrames-1){
  if(Capture.IsValid())Capture->DestroyComponent();
  Check(Webs[0].Settled.IsValid()&&Webs[0].Settled==Webs[1].Settled&&Webs[0].Item!=Webs[1].Item,
   FString::Printf(TEXT("Distinct rust webs in a shared settled batch, instances %d and %d"),Webs[0].Item,Webs[1].Item));
  for(int I=0;I<2;++I){
   const auto& W=Webs[I];
   Check(W.Complete&&W.Frames[0]>=4&&W.Frames[1]>=4&&W.Frames[2]>=4&&W.Rotation>8.&&W.MinCorr>.75&&W.Drift==0.,
    FString::Printf(TEXT("Rust web %d, 2 rendered patches, Chaos/runout/ISM %d/%d/%d, rotation %.2f deg, max drift %.3f cm at 0.25 cm/px, min NCC %.4f"),
    I,W.Frames[0],W.Frames[1],W.Frames[2],W.Rotation,W.Drift,W.MinCorr));
  }
 }
}
