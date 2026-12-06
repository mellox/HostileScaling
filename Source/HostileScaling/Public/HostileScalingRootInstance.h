#pragma once

#include "CoreMinimal.h"
#include "Module/GameInstanceModule.h"
#include "HostileScalingRootInstance.generated.h"

// Root game instance module. SML discovers it automatically because
// bRootModule is true. Registers the mod configuration.
UCLASS()
class HOSTILESCALING_API URootInstance_HostileScaling : public UGameInstanceModule
{
    GENERATED_BODY()

public:
    URootInstance_HostileScaling();

    // v1.2.0: at INITIALIZATION, snapshots which Respawn* keys the settings
    // file lacks BEFORE SML loads it (Super), then carries the Spawn* values
    // into those keys after the load. See HostileScalingConfigCarryOver.h.
    // Plain C++ virtual (no UFUNCTION). Super is called for every phase.
    virtual void DispatchLifecycleEvent(ELifecyclePhase Phase) override;
};
