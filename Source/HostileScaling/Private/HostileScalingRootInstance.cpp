#include "HostileScalingRootInstance.h"
#include "HostileScalingConfig.h"
#include "HostileScalingConfigCarryOver.h"

URootInstance_HostileScaling::URootInstance_HostileScaling()
{
    bRootModule = true;
    ModConfigurations.Add(UHostileScalingConfig::StaticClass());
}

void URootInstance_HostileScaling::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    if (Phase != ELifecyclePhase::INITIALIZATION)
    {
        Super::DispatchLifecycleEvent(Phase);
        return;
    }

    // Same ConfigId SML registers under (it reads the config CDO's ConfigId).
    const FConfigId ConfigId = GetDefault<UHostileScalingConfig>()->ConfigId;
    const HostileScalingConfigCarryOver::FSnapshot Snapshot = HostileScalingConfigCarryOver::TakeSnapshot(ConfigId);
    // Known window: if the process dies after SML's version re-save (inside Super) and before ApplyAfterLoad flushes, the file keeps the Respawn keys at their defaults and the next launch treats them as present (no copy).
    Super::DispatchLifecycleEvent(Phase); // SML registers + loads (and may re-save) the config here
    HostileScalingConfigCarryOver::ApplyAfterLoad(GetGameInstance(), ConfigId, Snapshot);
}
