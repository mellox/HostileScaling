#include "HostileScalingConfig.h"

#include "Configuration/Properties/ConfigPropertySection.h"
#include "Configuration/Properties/ConfigPropertyBool.h"
#include "Configuration/Properties/ConfigPropertyFloat.h"
#include "Configuration/Properties/WidgetExtension/CP_Float.h"
#include "Configuration/Properties/WidgetExtension/CP_Section.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

FHostileScalingConfigStruct FHostileScalingConfigStruct::GetActiveConfig(UObject* WorldContext)
{
    FHostileScalingConfigStruct ConfigStruct{};
    const FConfigId ConfigId{"HostileScaling", ""};
    if (const UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull))
    {
        UConfigManager* ConfigManager = World->GetGameInstance()->GetSubsystem<UConfigManager>();
        ConfigManager->FillConfigurationStruct(ConfigId, FDynamicStructInfo{FHostileScalingConfigStruct::StaticStruct(), &ConfigStruct});
    }
    return ConfigStruct;
}

UHostileScalingConfig::UHostileScalingConfig()
{
    ConfigId = FConfigId{"HostileScaling", ""};
    DisplayName = FText::FromString(TEXT("Hostile Scaling"));
    Description = FText::FromString(TEXT("Scale hostile creature health, damage and spawn frequency by milestone tier."));
}

void UHostileScalingConfig::PostInitProperties()
{
    Super::PostInitProperties();

    // Only the class default object's tree is used by SML (it acts as the
    // template the config manager duplicates into its live value holder).
    if (RootSection != nullptr || !HasAnyFlags(RF_ClassDefaultObject))
    {
        return;
    }

    // The raw C++ config property classes serialize fine but provide no
    // editor widget, which leaves the in-game Mods menu panel empty. SML's
    // Blueprint subclasses wire up the actual widgets, so instantiate those,
    // falling back to the native classes if they cannot be loaded.
    UClass* SectionClass = LoadClass<UConfigPropertySection>(nullptr,
        TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertySection.BP_ConfigPropertySection_C"));
    if (!SectionClass) { SectionClass = UConfigPropertySection::StaticClass(); }

    UClass* BoolClass = LoadClass<UConfigPropertyBool>(nullptr,
        TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertyBool.BP_ConfigPropertyBool_C"));
    if (!BoolClass) { BoolClass = UConfigPropertyBool::StaticClass(); }

    UClass* FloatClass = LoadClass<UConfigPropertyFloat>(nullptr,
        TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertyFloat.BP_ConfigPropertyFloat_C"));
    if (!FloatClass) { FloatClass = UConfigPropertyFloat::StaticClass(); }

    UConfigPropertySection* Root = NewObject<UConfigPropertySection>(this, SectionClass, TEXT("RootSection"));
    if (UCP_Section* RootWidget = Cast<UCP_Section>(Root))
    {
        RootWidget->WidgetType = ECP_SectionWidgetType::CPS_Vertical;
        RootWidget->HasHeader = false;
    }
    // SML's BP property classes default bRequiresWorldReload to true, which
    // greys the whole panel out in the pause menu. This mod applies config
    // changes live (the subsystem re-reads every 10s), so allow in-game edits.
    Root->bRequiresWorldReload = false;

    // Properties are outer'd to the section (NOT to this config object) so
    // that MarkDirty's Outer-chain walk reaches the save handler.
    const auto AddBool = [&](const TCHAR* Key, bool Default, const TCHAR* Display, const TCHAR* Tip)
    {
        UConfigPropertyBool* Prop = NewObject<UConfigPropertyBool>(Root, BoolClass, FName(Key));
        Prop->Value = Default;
        // The in-game Reset button does Value = DefaultValue, so DefaultValue
        // must be set explicitly or reset snaps to zero/minimum instead.
        Prop->DefaultValue = Default;
        Prop->DisplayName = FText::FromString(Display);
        Prop->Tooltip = FText::FromString(Tip);
        Prop->bRequiresWorldReload = false;
        Root->SectionProperties.Add(Key, Prop);
    };

    const auto AddFloat = [&](const TCHAR* Key, float Default, float Min, float Max, const TCHAR* Display, const TCHAR* Tip)
    {
        UConfigPropertyFloat* Prop = NewObject<UConfigPropertyFloat>(Root, FloatClass, FName(Key));
        Prop->Value = Default;
        // The in-game Reset button does Value = DefaultValue, so DefaultValue
        // must be set explicitly or reset snaps to zero/minimum instead.
        Prop->DefaultValue = Default;
        Prop->DisplayName = FText::FromString(Display);
        Prop->Tooltip = FText::FromString(Tip);
        Prop->bRequiresWorldReload = false;
        if (UCP_Float* FloatWidget = Cast<UCP_Float>(Prop))
        {
            FloatWidget->WidgetType = ECP_FloatWidgetType::CPF_Spinbox;
            FloatWidget->MinValue = Min;
            FloatWidget->MaxValue = Max;
        }
        Root->SectionProperties.Add(Key, Prop);
    };

    // Grouping note (v1.1.1, still true in v1.2.0): SML's schema DOES support
    // nested sections (UCP_Section carries HasHeader/HeaderText), but a nested
    // section changes a property's serialized PATH — UConfigPropertySection::
    // Serialize writes a child object under the section key, and FillConfigStruct
    // then wants a matching nested USTRUCT member. That would rename every
    // existing config key and reset users' saved settings. v1.2.0 keeps every
    // existing key (and only ADDS the three Respawn* keys), so grouping is still
    // expressed with DECLARATION ORDER (the panel lists properties in insertion
    // order) plus a group prefix on every label. Real sections stay deferred.

    AddBool(TEXT("Enabled"), true,
        TEXT("Enable Hostile Scaling"),
        TEXT("Master switch. When off, the mod stops scaling: within about 10 seconds damage from hostile creatures returns to vanilla, and hostile creatures that spawn or load in afterwards get vanilla health. What it already changed is not undone: creatures already alive keep their scaled health, hostile packs that grew keep their extra creatures, and respawn waits it changed are not restored by the mod. The one-time cleanup of passive packs an earlier version of the mod grew does not run either (that leftover stays until you turn this back on)."));

    AddFloat(TEXT("HealthBase"), 1.0f, 0.1f, 10.0f,
        TEXT("Health: Multiplier at Tier 0"),
        TEXT("Hostile creature max-health multiplier at tier 0. 1x = vanilla. Passive wildlife is never scaled."));
    AddFloat(TEXT("HealthPerTier"), 0.15f, 0.0f, 2.0f,
        TEXT("Health: Multiplier + Per Tier"),
        TEXT("Added to the health multiplier for each unlocked milestone tier. 0.15 means +15% of vanilla health per tier: at tier 9 the multiplier is 1.0 + 0.15 x 9 = 2.35x, capped by Health: Multiplier Cap."));
    AddFloat(TEXT("HealthMax"), 5.0f, 0.1f, 20.0f,
        TEXT("Health: Multiplier Cap"),
        TEXT("The health multiplier will never exceed this cap, at any tier."));

    AddFloat(TEXT("DamageBase"), 1.0f, 0.1f, 10.0f,
        TEXT("Damage: Multiplier at Tier 0"),
        TEXT("Multiplier on damage dealt BY hostile creatures, at tier 0. 1x = vanilla."));
    AddFloat(TEXT("DamagePerTier"), 0.15f, 0.0f, 2.0f,
        TEXT("Damage: Multiplier + Per Tier"),
        TEXT("Added to the damage multiplier for each unlocked milestone tier: at tier 9 the multiplier is 1.0 + 0.15 x 9 = 2.35x, capped by Damage: Multiplier Cap."));
    AddFloat(TEXT("DamageMax"), 5.0f, 0.1f, 20.0f,
        TEXT("Damage: Multiplier Cap"),
        TEXT("The damage multiplier will never exceed this cap, at any tier."));

    AddBool(TEXT("ScaleDamageToBuildings"), false,
        TEXT("Scaled Damage Also Hits Buildings"),
        TEXT("When on, scaled creature damage also applies to buildings and vehicles, not just players."));

    // Hostile population. Until v1.1.2 ONE multiplier (the Spawn* keys) drove
    // both respawn wait and pack size; v1.2.0 splits them: Spawn* (keys kept so
    // saved values carry over) drive PACK SIZE only, the new Respawn* keys drive
    // the RESPAWN WAIT only. See RefreshScaling in HostileScalingSubsystem.cpp.
    AddBool(TEXT("IncreaseSpawnCounts"), true,
        TEXT("Scale Hostile Pack Size"),
        TEXT("When on, hostile spawners gain extra creatures as the Pack Size multiplier grows, and added slots are trimmed back toward the recorded original size when it drops (only slots with no live creature are removed). With this off, the three Pack Size rows have no effect, and hostile packs that already grew stay at their current size (they are not shrunk) until you turn this back on with a lower multiplier. The Respawn rows work either way. Passive creatures (doggos, ambient fauna) never gain extra creatures. Separately - and regardless of this setting - passive packs that an earlier version of the mod grew are trimmed back toward their recorded original size; turn the Enable Hostile Scaling switch off to stop that too."));

    AddFloat(TEXT("SpawnBase"), 1.0f, 0.1f, 10.0f,
        TEXT("Pack Size: Multiplier at Tier 0"),
        TEXT("Hostile pack-size multiplier at tier 0: how many creatures each hostile spawner holds, relative to the original count the mod recorded for it. 1x = vanilla size; the count is rounded to whole creatures, and values below 1x never trim a pack below its recorded original. Only applies while Scale Hostile Pack Size is on. Hostile spawners only. Warning: high values produce very large packs."));
    AddFloat(TEXT("SpawnPerTier"), 0.10f, 0.0f, 2.0f,
        TEXT("Pack Size: Multiplier + Per Tier"),
        TEXT("Added to the pack-size multiplier (not a number of creatures) for each unlocked milestone tier. 0.10 means at tier 9 the multiplier is 1.0 + 0.10 x 9 = 1.9x, capped by Pack Size: Multiplier Cap. Only applies while Scale Hostile Pack Size is on. Warning: large values grow packs every tier and produce very large packs."));
    AddFloat(TEXT("SpawnMax"), 4.0f, 0.1f, 20.0f,
        TEXT("Pack Size: Multiplier Cap"),
        TEXT("The pack-size multiplier will never exceed this cap, at any tier. 4x means up to four times the recorded original creatures per hostile spawner, which produces very large packs. Only applies while Scale Hostile Pack Size is on."));

    AddFloat(TEXT("RespawnBase"), 1.0f, 0.1f, 10.0f,
        TEXT("Respawn: Multiplier at Tier 0"),
        TEXT("Hostile respawn-speed multiplier at tier 0: the vanilla respawn wait of each hostile spawner is divided by it. 1x = vanilla wait, 2x = half the wait, 0.5x = twice the wait. The wait is kept in whole in-game days, so results are rounded and nearby values can give the same wait. Hostile spawners only; spawners the map marks as never-respawn stay never-respawn. Works whether Scale Hostile Pack Size is on or off."));
    AddFloat(TEXT("RespawnPerTier"), 0.10f, 0.0f, 2.0f,
        TEXT("Respawn: Multiplier + Per Tier"),
        TEXT("Added to the respawn multiplier (not a number of days) for each unlocked milestone tier. 0.10 means at tier 9 the multiplier is 1.0 + 0.10 x 9 = 1.9x (it never goes above Respawn: Multiplier Cap), so the wait is the vanilla wait divided by 1.9, rounded to whole in-game days."));
    AddFloat(TEXT("RespawnMax"), 4.0f, 0.1f, 20.0f,
        TEXT("Respawn: Multiplier Cap"),
        TEXT("The respawn multiplier will never exceed this cap, at any tier. At 4x the wait is the vanilla wait divided by 4 and rounded to whole in-game days, so a short vanilla wait can round to 0 days."));

    AddBool(TEXT("KeepCreaturesRespawning"), true,
        TEXT("Keep Hostiles Respawning Near Factories"),
        TEXT("Keeps HOSTILE creature spawners working around your buildings: the mod clears the near-base flag vanilla sets on spawners close to a factory, cleared packs re-arm on the respawn wait the Respawn rows set, and a spawner left without a valid spawn spot slowly widens its search radius. Spawners the map marks as never-respawn are not altered, and passive spawners keep vanilla behavior. Turn off to restore vanilla behavior everywhere."));

    AddBool(TEXT("VerboseRespawnLogging"), false,
        TEXT("Troubleshooting: Detailed Spawner Log"),
        TEXT("Troubleshooting only. Writes detailed spawner diagnostics (hostile/passive classification, per-spawner re-arms, near-base pins, radius changes, water checks) to the game log. Leave off for clean logs and normal play."));

    RootSection = Root;
}
