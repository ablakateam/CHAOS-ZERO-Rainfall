// Development capture. UE 5.9 calls OnViewportRendered after canvas flush,
// immediately before ProcessScreenShots asks Slate for the composited view.
// Read this single scene once; a second run cannot reproduce Niagara pixels.
struct FHudPair5
{
 FDelegateHandle Handle;
 int32 Request=INDEX_NONE,Plate=INDEX_NONE,Paint=INDEX_NONE,Pairs=0;
 uint64 PlateEngine=0,PaintEngine=0;
 FIntPoint Size=FIntPoint::ZeroValue;
 float Dpi=0,Unit=0;
 FVector2f Local=FVector2f::ZeroVector;
 TArray<FColor> Pixels;
 FString Rows=TEXT("frame,scene_engine,slate_engine,width,height,dpi,local_w,local_h,unit,tool,first,charge,size_percent,opacity_percent,hit_age,niagara_active,niagara_ray_boxes,settings,row\n");
};

void AZeroRunner::RequestHudPair5(int32 Sample)
{
 if(!Capture||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
    FParse::Param(FCommandLine::Get(),TEXT("ZeroHudPlate")))return;
 if(!PairInk5){
  PairInk5=MakeShared<FHudPair5>();
  PairInk5->Handle=UGameViewportClient::OnViewportRendered().AddWeakLambda(this,[this](FViewport* Viewport){
   auto* Client=GetWorld()?GetWorld()->GetGameViewport():nullptr;
   if(!PairInk5||!Viewport||!Client||Viewport!=Client->Viewport)return;
   auto& P=*PairInk5;
   if(P.Request<0||Frame-1!=P.Request||P.Plate==P.Request)return;
   P.Size=Viewport->GetSizeXY();
   if(P.Size.X<=0||P.Size.Y<=0||!GetViewportScreenShot(Viewport,P.Pixels)||
      P.Pixels.Num()!=P.Size.X*P.Size.Y)return;
   P.Plate=P.Request;
   P.PlateEngine=GFrameCounter;
  });
 }
 auto& P=*PairInk5;
 P.Request=Sample;
 P.Paint=P.Plate=INDEX_NONE;
 P.Pixels.Reset();
}

bool AZeroRunner::WriteHudPair5(int32 Sample,int32 Width,int32 Height)
{
 if(!PairInk5)return false;
 auto& P=*PairInk5;
 if(P.Request!=Sample||P.Plate!=Sample||P.Paint!=Sample||P.PaintEngine!=P.PlateEngine||
    P.PlateEngine!=GFrameCounter||P.Size!=FIntPoint(Width,Height)||P.Dpi<=0.f||
    FMath::Abs(P.Local.X*P.Dpi-Width)>1.f||FMath::Abs(P.Local.Y*P.Dpi-Height)>1.f)return false;
 const FString File=Folder/FString::Printf(TEXT("HUD_Base_%05d.png"),Sample);
 // Readback alpha on the SDR backbuffer is not an opacity mask.
 for(auto& Color:P.Pixels)Color.A=255;
 if(!FImageUtils::SaveImageByExtension(*File,FImageView(P.Pixels.GetData(),Width,Height),-1))return false;
 int32 Active5=0,Ray5=0;
 FVector Cam;
 FRotator View;
 PC->GetPlayerViewPoint(Cam,View);
 const FVector Delta5=View.Vector()*50000.;
 for(auto& Weak:Plumes){
  auto* FX5=Cast<UNiagaraComponent>(Weak.Get());
  if(!FX5||!FX5->IsActive()||!FX5->IsVisible())continue;
  ++Active5;
  const FBox B=FX5->Bounds.GetBox();
  if(B.IsInsideOrOn(Cam)||FMath::LineBoxIntersection(B,Cam,Cam+Delta5,Delta5))++Ray5;
 }
 P.Rows+=FString::Printf(TEXT("%d,%llu,%llu,%d,%d,%.8f,%.6f,%.6f,%.8f,%d,%d,%.6f,%d,%d,%.6f,%d,%d,%d,%d\n"),
  Sample,(unsigned long long)P.PlateEngine,(unsigned long long)P.PaintEngine,Width,Height,
  double(P.Dpi),double(P.Local.X),double(P.Local.Y),double(P.Unit),int(Tool),int(InFirst()),
  double(Charging?Power:0.f),int(ReticleSize),int(ReticleOpacity),double(Clock-LastReticleHit),Active5,Ray5,
  int(Screen==EScreen::Options),int(Row));
 P.Request=INDEX_NONE;
 ++P.Pairs;
 return true;
}

bool AZeroRunner::FinishHudPairs5()
{
 if(!PairInk5)return false;
 UGameViewportClient::OnViewportRendered().Remove(PairInk5->Handle);
 const bool Saved5=FFileHelper::SaveStringToFile(PairInk5->Rows,*(Folder/TEXT("hudpair5.csv")),
     FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&PairInk5->Pairs==34;
 PairInk5.Reset();
 return Saved5;
}
