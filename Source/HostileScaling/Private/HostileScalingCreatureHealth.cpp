#include "HostileScalingSubsystem.h"
#include "HostileScaling.h"
#include "HostileScalingGlobals.h"

#include "FGHealthComponent.h"
#include "Creature/FGCreature.h"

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
