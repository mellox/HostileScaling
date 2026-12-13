#include "HostileScalingSubsystem.h"
#include "HostileScaling.h"
#include "HostileScalingGlobals.h"
#include "HostileScalingForeignSpawner.h"

#include "UObject/ObjectKey.h"
#include "FGHealthComponent.h"
#include "Creature/FGCreature.h"
#include "Creature/FGCreatureSpawner.h"

// AHostileScalingSubsystem::ApplyCreatureHealthScale, moved verbatim from
// HostileScalingSubsystem.cpp (v1.1.2 lines 91-136) in v1.2.0 to keep that file
// under 500 lines. Move only: no logic change.

void AHostileScalingSubsystem::ApplyCreatureHealthScale(AFGCreature* Creature)
{
    if (!IsValid(Creature) || Creature->IsPassiveCreature() || Creature->IsTamed())
    {
        return;
    }

    UFGHealthComponent* Health = Creature->GetHealthComponent();
    if (!Health)
    {
        return;
    }

    // Vanilla health comes from the class default object, NOT the instance:
    // instance health is savegame-persisted, so deriving from it would
    // compound the multiplier across sessions.
    const AFGCreature* DefaultCreature = Creature->GetClass()->GetDefaultObject<AFGCreature>();
    const UFGHealthComponent* DefaultHealth = DefaultCreature ? DefaultCreature->GetHealthComponent() : nullptr;
    if (!DefaultHealth)
    {
        return;
    }

    // Direct member access granted via AccessTransformers.ini (Friend).
    const float VanillaMax = DefaultHealth->mMaxHealth;
    const float NewMax = VanillaMax * FMath::Max(0.1f, HostileScaling::GCreatureHealthMultiplier);
    const float OldMax = Health->mMaxHealth;

    // v1.2.0-dev3 measurement only (verbose): health scaling is unchanged for
    // creatures of hands-off spawners; this records what HS sees and writes for
    // them (print rule below). Placed BEFORE the no-change return because the
    // spawner may be unset at BeginPlay (when the write happens) and only known
    // on a later sweep, when the values already match. Lines bounded.
    if (HostileScaling::GVerboseRespawnLogging)
    {
        const AFGCreatureSpawner* OwningSpawner = Creature->GetSpawner();
        if (OwningSpawner && HostileScaling::IsForeignSpawner(OwningSpawner))
        {
            // Every writing call prints, so a write that follows another mod's change
            // to this creature is not hidden behind an earlier printed call; a
            // non-writing call prints once per creature. Lines bounded per process.
            static TSet<FObjectKey> NoWriteLoggedCreatures;
            static int32 LinesPrinted = 0;
            static bool bCapNoticeLogged = false;
            constexpr int32 MaxLoggedLines = 256;
            const bool bWritesNow = VanillaMax > KINDA_SMALL_NUMBER && !FMath::IsNearlyEqual(NewMax, OldMax);
            const FObjectKey CreatureKey(Creature);
            if (bWritesNow || !NoWriteLoggedCreatures.Contains(CreatureKey))
            {
                if (LinesPrinted < MaxLoggedLines)
                {
                    ++LinesPrinted;
                    if (!bWritesNow)
                    {
                        NoWriteLoggedCreatures.Add(CreatureKey);
                    }
                    UE_LOG(LogHostileScaling, Display,
                        TEXT("[Health] Creature of a hands-off spawner, %s (spawner %s): instance max health before this call %.1f, class-default max %.1f, HostileScaling target %.1f, written on this call %s"),
                        *GetNameSafe(Creature), *GetNameSafe(OwningSpawner), OldMax, VanillaMax, NewMax,
                        bWritesNow ? TEXT("yes") : TEXT("no (already at that value or class default is zero)"));
                }
                else if (!bCapNoticeLogged)
                {
                    bCapNoticeLogged = true;
                    UE_LOG(LogHostileScaling, Display,
                        TEXT("[Health] Creature-of-hands-off-spawner lines reached %d this process; further ones are not printed"),
                        MaxLoggedLines);
                }
            }
        }
    }

    if (VanillaMax <= KINDA_SMALL_NUMBER || FMath::IsNearlyEqual(NewMax, OldMax))
    {
        return;
    }

    const float HealthFraction = OldMax > KINDA_SMALL_NUMBER
        ? FMath::Clamp(Health->mCurrentHealth / OldMax, 0.0f, 1.0f)
        : 1.0f;
    Health->mMaxHealth = NewMax;
    Health->mCurrentHealth = NewMax * HealthFraction;

    static bool bLoggedFirstScale = false;
    if (!bLoggedFirstScale)
    {
        UE_LOG(LogHostileScaling, Display, TEXT("Health scaling active: %s %.0f -> %.0f max health"),
            *GetNameSafe(Creature), VanillaMax, NewMax);
        bLoggedFirstScale = true;
    }
}
