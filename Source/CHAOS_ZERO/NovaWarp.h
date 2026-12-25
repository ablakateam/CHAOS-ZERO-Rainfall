#pragma once

#if WITH_EDITOR
class UAnimBlueprint;
class UEdGraph;
class UEdGraphNode;
class USkeletalMesh;

namespace NovaWarp
{
// Both endpoints use local-space poses. The action slot stays downstream so
// a full-body performance can take over without a second foot solve.
bool Connect(UEdGraph& Graph, USkeletalMesh& Target, UEdGraphNode* Input, UEdGraphNode* Output);
bool Validate(const UAnimBlueprint& Blueprint);
}
#endif
