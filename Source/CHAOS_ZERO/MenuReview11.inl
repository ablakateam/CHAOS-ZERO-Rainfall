// R11 film of the menu: the sign, the blueprint, the six pages of the help. Development only.
{
 // Every page of the help stays until its film has gone round once, in Russian or, with -ZeroEnglish12, in English.
 // The other language follows with a short look at each page.
 constexpr int32 MapAt=130,HelpAt=340,Quick=36,Leaf[7]={0,500,1540,1660,2110,2920,3010},OtherAt=HelpAt+Leaf[6];
 static bool English12=false;
 if(!N){Pages11->Russian=false;English12=FParse::Param(FCommandLine::Get(),TEXT("ZeroEnglish12"));}
 if(N==40){
  Check(Rows()==StopRow(Stops11)&&Row==0&&TitlePanel&&TitlePanel->IsVisible(),FString::Printf(TEXT("The sign has %d stops"),Rows()));
  for(int32 I=0;TitlePanel&&I<Rows();++I){
   const FVector2D Cell=TitleCell(I),Board=TitlePanel->GetCurrentDrawSize()*.5;
   FVector2D Cursor;
   const bool Seen=PC->ProjectWorldLocationToScreen(TitlePanel->GetComponentTransform().TransformPosition(FVector(0,Board.X-Cell.X,Board.Y-Cell.Y)),Cursor);
   Check(Seen&&HitTitle(Cursor.X,Cursor.Y)==I,FString::Printf(TEXT("Pointer finds stop %d at %.0f %.0f"),I,Cursor.X,Cursor.Y));
  }
 }
 for(int32 At11:{55,72,89})if(N==At11){++Row;Sound("Navigate",{},.5f,4);}
 if(N==MapAt){
  Check(Row==StopRow(StopMap),"The hand is on MAP");Change(1);
  Check(Screen==EScreen::Map&&Pages11->Towers.Num()==TowerCount&&TowerCount>20,FString::Printf(TEXT("The blueprint shows all %d buildings"),Pages11->Towers.Num()));
 }
 if(N>MapAt&&N<HelpAt-20&&(N-MapAt)%48==0)Row=(Row+7)%Rows();
 if(N==HelpAt-20)Pages11->Russian=true;
 if(N==HelpAt){
  Pages11->Russian=!English12;
  Enter(Parent);Check(Screen==EScreen::Title&&Row==StopRow(StopMap),"Back on the stop it was left from");
  Row=StopRow(StopHelp);Change(1);Check(Screen==EScreen::Help&&Rows()==FPages11::Chapters,"The help is open");
 }
 for(int32 I=1;I<6;++I)if(N==HelpAt+Leaf[I])Row=I;
 if(N>=OtherAt&&(N-OtherAt)%Quick==0&&(N-OtherAt)/Quick<6){Pages11->Russian=English12;Row=(N-OtherAt)/Quick;}
 if(N==OtherAt+6*Quick){Enter(Parent);Check(Screen==EScreen::Title&&Row==StopRow(StopHelp),"The help returns to the sign");}
}
