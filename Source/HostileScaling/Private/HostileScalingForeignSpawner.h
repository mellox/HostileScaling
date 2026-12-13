#pragma once

#include "CoreMinimal.h"

class UClass;
class AFGCreatureSpawner;

// Hands-off rule (v1.2.0-dev3, GitHub issue #1). A spawner is FOREIGN when its
// class chain, walked from its own class up to (not including)
// AFGCreatureSpawner, contains at least one NATIVE (C++) class whose path name
// is not on the allowance list. Blueprint children of the game class are not
// foreign; another mod's C++ subclass is, by default. HostileScaling makes no
// write to a foreign spawner and no read or insert on its saved bookkeeping.
//
// This is the ONE definition of the rule. Every site calls IsForeignSpawner
// (cached) or ClassifySpawnerOwnershipUncached (MCP, which may not write even a
// cache entry). Both functions are log-free.
namespace HostileScaling
{
    enum class ESpawnerOwnership : uint8
    {
        GameOnly,          // no native class between the spawner's class and AFGCreatureSpawner
        AllowanceKept,     // native ancestor(s) present, every one on the allowance list
        Foreign            // a native ancestor not on the allowance list
    };

    struct FSpawnerOwnershipVerdict
    {
        ESpawnerOwnership Ownership = ESpawnerOwnership::GameOnly;
        // Path name of the first native class (walking upward) that made the
        // spawner foreign; empty unless Ownership == Foreign.
        FString ForeignNativeAncestor;
    };

    // Pure class walk, no cache, no writes. Null class reads as GameOnly.
    FSpawnerOwnershipVerdict ClassifySpawnerOwnershipUncached(const UClass* SpawnerClass);

    // Cached per UClass (FObjectKey, game thread). Returns a copy of the cached verdict.
    FSpawnerOwnershipVerdict GetSpawnerOwnership(const AFGCreatureSpawner* Spawner);

    // True when GetSpawnerOwnership(Spawner) is Foreign. Null/invalid -> false.
    bool IsForeignSpawner(const AFGCreatureSpawner* Spawner);
}
