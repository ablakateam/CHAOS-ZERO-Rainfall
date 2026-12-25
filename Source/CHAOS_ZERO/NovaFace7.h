#pragma once

class AZeroRunner;
class UGroomComponent;
class ULODSyncComponent;
class UPointLightComponent;

namespace NovaFace7
{
    bool Initialize(AZeroRunner& Game);
    bool UseStrands(const AZeroRunner& Game, bool Portrait);
    bool ChooseHair(AZeroRunner& Game, UGroomComponent* Groom, ULODSyncComponent* Sync, bool Portrait);
    void Glint(UPointLightComponent* Light, bool Broad, bool Title);
    void Observe(AZeroRunner& Game, int Exposure);
}
