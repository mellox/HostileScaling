#pragma once

#include "CoreMinimal.h"
#include "Configuration/ModConfiguration.h"
#include "Configuration/ConfigManager.h"
#include "HostileScalingConfig.generated.h"

// Plain struct mirror of the configuration. Field names MUST match the
// section property keys registered in UHostileScalingConfig exactly —
// UConfigManager::FillConfigurationStruct maps them by name.
USTRUCT(BlueprintType)
struct HOSTILESCALING_API FHostileScalingConfigStruct
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    bool Enabled{true};

    // Final multiplier per stat = Base + PerTier * HighestUnlockedMilestoneTier,
    // clamped to [0.1, Max].
    UPROPERTY(BlueprintReadWrite)
    float HealthBase{1.0f};
    UPROPERTY(BlueprintReadWrite)
    float HealthPerTier{0.15f};
    UPROPERTY(BlueprintReadWrite)
    float HealthMax{5.0f};

    UPROPERTY(BlueprintReadWrite)
    float DamageBase{1.0f};
    UPROPERTY(BlueprintReadWrite)
    float DamagePerTier{0.15f};
    UPROPERTY(BlueprintReadWrite)
    float DamageMax{5.0f};

    // Pack-size multiplier inputs (v1.2.0: pack size ONLY; until v1.1.2 these
    // also drove the respawn wait). Key names kept so saved .cfg values carry.
    UPROPERTY(BlueprintReadWrite)
    float SpawnBase{1.0f};
    UPROPERTY(BlueprintReadWrite)
    float SpawnPerTier{0.10f};
    UPROPERTY(BlueprintReadWrite)
    float SpawnMax{4.0f};

    // Respawn-wait multiplier inputs (new in v1.2.0). When a settings file that
    // exists on disk and parses as a JSON object lacks one of these keys, the
    // root instance module copies the loaded value of its Spawn* twin into it
    // at startup and flushes the file (HostileScalingConfigCarryOver.cpp); with
    // no file they take these defaults.
    UPROPERTY(BlueprintReadWrite)
    float RespawnBase{1.0f};
    UPROPERTY(BlueprintReadWrite)
    float RespawnPerTier{0.10f};
    UPROPERTY(BlueprintReadWrite)
    float RespawnMax{4.0f};

    UPROPERTY(BlueprintReadWrite)
    bool ScaleDamageToBuildings{false};
    UPROPERTY(BlueprintReadWrite)
    bool IncreaseSpawnCounts{true};

    UPROPERTY(BlueprintReadWrite)
    bool KeepCreaturesRespawning{true};
    UPROPERTY(BlueprintReadWrite)
    bool VerboseRespawnLogging{false};

    // Retrieves the active configuration values for this mod.
    static FHostileScalingConfigStruct GetActiveConfig(UObject* WorldContext);
};

// C++-defined SML mod configuration. Registered by the root game instance
// module; SML generates the in-game settings UI and persists values to
// FactoryGame/Configs/HostileScaling.cfg.
UCLASS()
class HOSTILESCALING_API UHostileScalingConfig : public UModConfiguration
{
    GENERATED_BODY()

public:
    UHostileScalingConfig();

    // The property tree is built here rather than in the constructor so each
    // property can be outer'd to the root section. SML's dirty/save chain
    // walks property Outers, so the chain must be property -> section ->
    // (duplicated into) root value holder -> config manager. Properties
    // created as constructor subobjects are outer'd to the config object,
    // which silently breaks saving of user edits.
    virtual void PostInitProperties() override;
};
