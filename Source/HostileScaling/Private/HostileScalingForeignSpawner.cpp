#include "HostileScalingForeignSpawner.h"
#include "HostileScalingSubsystem.h"
#include "HostileScaling.h"

#include "UObject/ObjectKey.h"
#include "CoreGlobals.h"   // IsInGameThread
#include "Creature/FGCreatureSpawner.h"

// Hands-off rule for spawners whose class chain carries another mod's C++ class
// (v1.2.0-dev3, GitHub issue #1). See HostileScalingForeignSpawner.h for the rule.

namespace
{
    // Native classes between a spawner's class and AFGCreatureSpawner that HS
    // still scales. String literals on purpose: no module dependency on the
    // owning mod. A typo here reads in the log as an allowance count of 0 in the
    // hands-off census, with that mod's spawners listed as hands-off.
    const TCHAR* const AllowedNativeSpawnerClassPaths[] = {
        TEXT("/Script/PrimalFauna.PFANestSpawner"),
    };

    bool IsAllowedNativePath(const FString& Path)
    {
        for (const TCHAR* Allowed : AllowedNativeSpawnerClassPaths)
        {
            if (Path.Equals(Allowed, ESearchCase::CaseSensitive))
            {
                return true;
            }
        }
        return false;
    }

    // Per-UClass cache. Weak key: a class that is garbage collected cannot be
    // confused with a later class allocated at the same address. Game thread only
    // (the sweep timer, the TraceForNearbyBase post-hook, creature BeginPlay).
    TMap<FObjectKey, HostileScaling::FSpawnerOwnershipVerdict>& OwnershipCache()
    {
        static TMap<FObjectKey, HostileScaling::FSpawnerOwnershipVerdict> Cache;
        return Cache;
    }

    constexpr int32 MaxCachedClasses = 512;   // bound; a world has a handful of spawner classes
}

namespace HostileScaling
{
    FSpawnerOwnershipVerdict ClassifySpawnerOwnershipUncached(const UClass* SpawnerClass)
    {
        FSpawnerOwnershipVerdict Verdict;
        const UClass* GameBase = AFGCreatureSpawner::StaticClass();
        bool bAnyAllowedNative = false;
        for (const UClass* C = SpawnerClass; C && C != GameBase; C = C->GetSuperClass())
        {
            // CLASS_Native: set on C++ classes; cleared for Blueprint-generated
            // classes (CLASS_RecompilerClear in ObjectMacros.h includes it).
            if (!C->HasAnyClassFlags(CLASS_Native))
            {
                continue;
            }
            const FString Path = C->GetPathName();
            if (IsAllowedNativePath(Path))
            {
                bAnyAllowedNative = true;
                continue;
            }
            Verdict.Ownership = ESpawnerOwnership::Foreign;
            Verdict.ForeignNativeAncestor = Path;
            return Verdict;
        }
        Verdict.Ownership = bAnyAllowedNative ? ESpawnerOwnership::AllowanceKept : ESpawnerOwnership::GameOnly;
        return Verdict;
    }

    FSpawnerOwnershipVerdict GetSpawnerOwnership(const AFGCreatureSpawner* Spawner)
    {
        if (!IsValid(Spawner))
        {
            return FSpawnerOwnershipVerdict();
        }
        const UClass* Class = Spawner->GetClass();
        if (!IsInGameThread())
        {
            return ClassifySpawnerOwnershipUncached(Class);   // the cache is game-thread only
        }
        const FObjectKey ClassKey(Class);
        auto& Cache = OwnershipCache();
        if (const FSpawnerOwnershipVerdict* Found = Cache.Find(ClassKey))
        {
            return *Found;
        }
        if (Cache.Num() >= MaxCachedClasses)
        {
            // Drop entries whose class is gone; if still full, start over.
            for (auto It = Cache.CreateIterator(); It; ++It)
            {
                if (It.Key().ResolveObjectPtr() == nullptr)
                {
                    It.RemoveCurrent();
                }
            }
            if (Cache.Num() >= MaxCachedClasses)
            {
                Cache.Empty();
            }
        }
        return Cache.Add(ClassKey, ClassifySpawnerOwnershipUncached(Class));
    }

    bool IsForeignSpawner(const AFGCreatureSpawner* Spawner)
    {
        return GetSpawnerOwnership(Spawner).Ownership == ESpawnerOwnership::Foreign;
    }
}

bool AHostileScalingSubsystem::NoteSpawnerOwnership(const AFGCreatureSpawner* Spawner, const FString& Key,
    int32& InOutHandsOff, int32& InOutAllowanceKept)
{
    const HostileScaling::FSpawnerOwnershipVerdict Verdict = HostileScaling::GetSpawnerOwnership(Spawner);
    if (Verdict.Ownership == HostileScaling::ESpawnerOwnership::Foreign)
    {
        ++InOutHandsOff;
        LogHandsOffSpawner(Spawner, Key, Verdict.ForeignNativeAncestor);
        return true;
    }
    if (Verdict.Ownership == HostileScaling::ESpawnerOwnership::AllowanceKept)
    {
        ++InOutAllowanceKept;
    }
    return false;
}

void AHostileScalingSubsystem::LogHandsOffSpawner(const AFGCreatureSpawner* Spawner, const FString& Key,
    const FString& ForeignNativeAncestor)
{
    // Once per spawner path per world load (set reset in BeginPlay). Reads the
    // live fields only (friend grant covers mSpawnData / mRespawnTimeIndays).
    if (HandsOffLoggedPaths.Contains(Key))
    {
        return;
    }
    HandsOffLoggedPaths.Add(Key);
    UE_LOG(LogHostileScaling, Display,
        TEXT("[SpawnScale] Hands-off spawner %s (class %s, native class in its chain from its own class up to, not including, the game's spawner class that is not on the allowance list: %s): spawn list size now %d, respawn days now %d. HostileScaling makes no list, respawn, radius or near-base writes to it and does not read or record its saved bookkeeping."),
        *GetNameSafe(Spawner), *GetNameSafe(Spawner->GetClass()), *ForeignNativeAncestor,
        Spawner->mSpawnData.Num(), Spawner->mRespawnTimeIndays);
}

void AHostileScalingSubsystem::LogHandsOffCensus(int32 HandsOffLoaded, int32 AllowanceKeptLoaded)
{
    // High-water, like the classification census: the first sweep of a world prints
    // (both start at -1); afterwards only a count above its previous maximum prints,
    // so the line converges to silence while spawners stream in and out.
    if (HandsOffLoaded <= LastPrintedHandsOffCount && AllowanceKeptLoaded <= LastPrintedAllowanceKeptCount)
    {
        return;
    }
    LastPrintedHandsOffCount = FMath::Max(LastPrintedHandsOffCount, HandsOffLoaded);
    LastPrintedAllowanceKeptCount = FMath::Max(LastPrintedAllowanceKeptCount, AllowanceKeptLoaded);
    UE_LOG(LogHostileScaling, Display, TEXT("[SpawnScale] Hands-off census (loaded spawners this sweep): %d hands-off (their class chain below the game's spawner class holds a native class not on the allowance list); %d kept in scope (their chain below the game's spawner class holds native classes, all on the allowance list)"), HandsOffLoaded, AllowanceKeptLoaded);
}
