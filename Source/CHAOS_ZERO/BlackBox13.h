#pragma once
#include "CoreMinimal.h"

class AZeroRunner;

// R13. The black box. One line a second goes straight to the disk, written by a thread of its own, so that the last
// seconds are there after a crash, a freeze of the game and a freeze of the whole computer. The files stay in
// Saved/BlackBox on the player's computer. The game never sends them. No names, no folders, no addresses in them.
namespace BlackBox13
{
 void Open(AZeroRunner& G);
 void Tick(AZeroRunner& G);
 void Note(const TCHAR* Event,const FString& What=FString()); // Anything worth a line at once.
 bool Broken();  // The last session has no last line, and nobody has answered to that yet.
 void Show();    // Opens the folder with the file marked. Only on a key press.
 void Hide();
#if !UE_BUILD_SHIPPING
 void Pretend(); // For the film of the message.
#endif
}
