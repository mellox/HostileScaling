#include "HostileScalingSubsystem.h"
#include "HostileScaling.h"

// Respawn-wait census (new in v1.2.0). Reports MEASURED counts only: how many
// loaded hostile spawners the sweep left at each (recorded vanilla days ->
// applied days) pair, read back from the live field after the write. It asserts
// no cause. Display level, printed only when the census differs from the last
// printed one. changes in applied days always print; all other changes print at
// most MaxCappedPrints times per session, then one notice.

namespace
{
    constexpr int32 MaxCappedPrints = 30;
    constexpr int32 MaxPairsPerLine = 12;

    bool SamePairSet(const TMap<FIntPoint, int32>& A, const TMap<FIntPoint, int32>& B)
    {
        if (A.Num() != B.Num())
        {
            return false;
        }
        for (const TPair<FIntPoint, int32>& P : A)
        {
            if (!B.Contains(P.Key))
            {
                return false;
            }
        }
        return true;
    }

    bool SameCensus(const TMap<FIntPoint, int32>& A, const TMap<FIntPoint, int32>& B)
    {
        if (A.Num() != B.Num())
        {
            return false;
        }
        for (const TPair<FIntPoint, int32>& P : A)
        {
            const int32* Other = B.Find(P.Key);
            if (!Other || *Other != P.Value)
            {
                return false;
            }
        }
        return true;
    }

    // Within one sweep every spawner with the same recorded vanilla days gets the
    // same applied days, so a vanilla-days value present in both tables with a
    // different applied value means the applied mapping changed. Streaming adds or
    // removes whole entries and does not trip this.
    bool AppliedDaysChanged(const TMap<FIntPoint, int32>& A, const TMap<FIntPoint, int32>& B)
    {
        for (const TPair<FIntPoint, int32>& PA : A)
        {
            for (const TPair<FIntPoint, int32>& PB : B)
            {
                if (PA.Key.X == PB.Key.X && PA.Key.Y != PB.Key.Y) { return true; }
            }
        }
        return false;
    }
}

void AHostileScalingSubsystem::LogRespawnWaitCensus(const TMap<FIntPoint, int32>& Census)
{
    if (SameCensus(Census, LastPrintedRespawnCensus))
    {
        return;
    }

    const bool bAppliedChanged = AppliedDaysChanged(Census, LastPrintedRespawnCensus);
    const bool bPairSetChanged = !SamePairSet(Census, LastPrintedRespawnCensus);
    if (!bAppliedChanged)
    {
        if (RespawnCensusCappedPrints >= MaxCappedPrints)
        {
            if (!bRespawnCensusCapNoticeLogged)
            {
                UE_LOG(LogHostileScaling, Display,
                    TEXT("[SpawnScale] Respawn wait census: %d prints with no change in applied days made this session; further ones are not printed (a change in applied days for a recorded vanilla-days value still prints)"),
                    MaxCappedPrints);
                bRespawnCensusCapNoticeLogged = true;
            }
            return;
        }
        ++RespawnCensusCappedPrints;
    }

    TArray<FIntPoint> Pairs;
    Census.GetKeys(Pairs);
    Pairs.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });

    int32 Total = 0;
    FString Entries;
    for (int32 Idx = 0; Idx < Pairs.Num(); ++Idx)
    {
        const int32 Count = Census[Pairs[Idx]];
        Total += Count;
        if (Idx < MaxPairsPerLine)
        {
            Entries += FString::Printf(TEXT("%s%d->%d x%d"), Idx > 0 ? TEXT(", ") : TEXT(""), Pairs[Idx].X, Pairs[Idx].Y, Count);
        }
    }
    if (Pairs.Num() > MaxPairsPerLine)
    {
        Entries += FString::Printf(TEXT(", +%d more pair(s)"), Pairs.Num() - MaxPairsPerLine);
    }
    if (Pairs.Num() == 0)
    {
        Entries = TEXT("(none)");
    }

    // Legend is prose: each entry is recorded vanilla days, an arrow, the days
    // applied this sweep, then x and the number of spawners; -1 is never-respawn.
    UE_LOG(LogHostileScaling, Display,
        TEXT("[SpawnScale] Respawn wait census (loaded hostile spawners this sweep: %d in %d pair(s); each entry is recorded vanilla days, arrow, applied days, then x and the spawner count; -1 means never-respawn; hands-off spawners are not counted; %s): %s"),
        Total, Pairs.Num(), bAppliedChanged ? TEXT("applied days changed") : (bPairSetChanged ? TEXT("pair set changed") : TEXT("counts changed")), *Entries);

    LastPrintedRespawnCensus = Census;
}
