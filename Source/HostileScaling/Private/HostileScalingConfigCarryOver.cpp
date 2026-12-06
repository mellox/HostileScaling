#include "HostileScalingConfigCarryOver.h"

#include "HostileScaling.h"
#include "Configuration/ConfigManager.h"
#include "Configuration/Properties/ConfigPropertySection.h"
#include "Configuration/Properties/ConfigPropertyFloat.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    // Index i pairs RespawnKeys[i] (destination) with SpawnKeys[i] (source).
    const TCHAR* const RespawnKeys[HostileScalingConfigCarryOver::NumPairs] = {
        TEXT("RespawnBase"), TEXT("RespawnPerTier"), TEXT("RespawnMax")};
    const TCHAR* const SpawnKeys[HostileScalingConfigCarryOver::NumPairs] = {
        TEXT("SpawnBase"), TEXT("SpawnPerTier"), TEXT("SpawnMax")};

    const TCHAR* YesNo(bool b) { return b ? TEXT("yes") : TEXT("no"); }

    // Same formula as SML's private UConfigManager::GetConfigurationFilePath
    // (ConfigManager.cpp:313-321), built on its PUBLIC folder function so the
    // folder itself is never re-derived here.
    FString CarryOverFilePath(const FConfigId& ConfigId)
    {
        const FString Folder = UConfigManager::GetConfigurationFolderPath();
        if (ConfigId.ConfigCategory.IsEmpty())
        {
            return Folder + ConfigId.ModReference + TEXT(".cfg");
        }
        return Folder + ConfigId.ModReference + TEXT("/") + ConfigId.ConfigCategory + TEXT(".cfg");
    }

    // Parses with the same calls SML's loader uses (ConfigManager.cpp:82-90),
    // so "parsed" here means what SML's own load concluded.
    bool ReadJsonObject(const FString& Path, bool& bOutReadOk, TSharedPtr<FJsonObject>& OutObject)
    {
        FString Text;
        bOutReadOk = FFileHelper::LoadFileToString(Text, *Path);
        if (!bOutReadOk)
        {
            return false;
        }
        const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
        return FJsonSerializer::Deserialize(Reader, OutObject) && OutObject.IsValid();
    }

    UConfigPropertyFloat* FindFloat(UConfigPropertySection* Root, const TCHAR* Key, const TCHAR* Role)
    {
        const TObjectPtr<UConfigProperty>* Found = Root->SectionProperties.Find(FString(Key));
        if (Found == nullptr || *Found == nullptr)
        {
            UE_LOG(LogHostileScaling, Warning,
                TEXT("[ConfigCarryOver] Warning: the live root section has no entry for key %s (%s); that pair was not assigned"),
                Key, Role);
            return nullptr;
        }
        UConfigPropertyFloat* AsFloat = Cast<UConfigPropertyFloat>(Found->Get());
        if (AsFloat == nullptr)
        {
            UE_LOG(LogHostileScaling, Warning,
                TEXT("[ConfigCarryOver] Warning: the entry for key %s (%s) is not a UConfigPropertyFloat (class %s); that pair was not assigned"),
                Key, Role, *Found->Get()->GetClass()->GetName());
        }
        return AsFloat;
    }
}

HostileScalingConfigCarryOver::FSnapshot HostileScalingConfigCarryOver::TakeSnapshot(const FConfigId& ConfigId)
{
    FSnapshot Snap;
    Snap.Path = CarryOverFilePath(ConfigId);
    Snap.bFileExisted = IFileManager::Get().FileExists(*Snap.Path);
    if (!Snap.bFileExisted)
    {
        return Snap;
    }
    TSharedPtr<FJsonObject> Object;
    Snap.bParsedObject = ReadJsonObject(Snap.Path, Snap.bReadOk, Object);
    if (Snap.bParsedObject)
    {
        for (int32 i = 0; i < NumPairs; ++i)
        {
            Snap.bRespawnPresent[i] = Object->HasField(RespawnKeys[i]);
        }
    }
    return Snap;
}

void HostileScalingConfigCarryOver::ApplyAfterLoad(UGameInstance* GameInstance, const FConfigId& ConfigId, const FSnapshot& Snap)
{
    FString Presence;
    if (Snap.bParsedObject)
    {
        for (int32 i = 0; i < NumPairs; ++i)
        {
            Presence += FString::Printf(TEXT("%s%s %s"), i ? TEXT(", ") : TEXT(""),
                RespawnKeys[i], Snap.bRespawnPresent[i] ? TEXT("present") : TEXT("absent"));
        }
    }
    else
    {
        Presence = TEXT("not inspected");
    }

    FString Assignments;
    int32 NumAssigned = 0;
    bool bAssigned[NumPairs] = {false, false, false};
    float AssignedValue[NumPairs] = {0.0f, 0.0f, 0.0f};
    bool bAnyAbsent = false;
    for (int32 i = 0; i < NumPairs; ++i)
    {
        bAnyAbsent |= Snap.bParsedObject && !Snap.bRespawnPresent[i];
    }

    UConfigManager* ConfigManager = nullptr;
    if (bAnyAbsent)
    {
        ConfigManager = GameInstance ? GameInstance->GetSubsystem<UConfigManager>() : nullptr;
        UConfigPropertySection* Root = ConfigManager ? ConfigManager->GetConfigurationRootSection(ConfigId) : nullptr;
        if (ConfigManager == nullptr)
        {
            UE_LOG(LogHostileScaling, Warning,
                TEXT("[ConfigCarryOver] Warning: no UConfigManager on the game instance (game instance valid: %s); no Respawn key was assigned"),
                YesNo(GameInstance != nullptr));
        }
        else if (Root == nullptr)
        {
            UE_LOG(LogHostileScaling, Warning,
                TEXT("[ConfigCarryOver] Warning: GetConfigurationRootSection returned null for mod %s; no Respawn key was assigned"),
                *ConfigId.ModReference);
        }
        else
        {
            for (int32 i = 0; i < NumPairs; ++i)
            {
                if (Snap.bRespawnPresent[i])
                {
                    continue; // present in the file: never overwritten
                }
                UConfigPropertyFloat* Source = FindFloat(Root, SpawnKeys[i], TEXT("source"));
                UConfigPropertyFloat* Dest = FindFloat(Root, RespawnKeys[i], TEXT("destination"));
                if (Source == nullptr || Dest == nullptr)
                {
                    Assignments += FString::Printf(TEXT("%s%s not assigned (see warning)"),
                        Assignments.IsEmpty() ? TEXT("") : TEXT("; "), RespawnKeys[i]);
                    continue;
                }
                const float Before = Dest->Value;
                Dest->Value = Source->Value;
                bAssigned[i] = true;
                AssignedValue[i] = Dest->Value;
                ++NumAssigned;
                Assignments += FString::Printf(TEXT("%s%s %.4g -> %s (held %.4g before)"),
                    Assignments.IsEmpty() ? TEXT("") : TEXT("; "),
                    SpawnKeys[i], Source->Value, RespawnKeys[i], Before);
            }
        }
    }
    if (Assignments.IsEmpty())
    {
        Assignments = TEXT("none");
    }

    // "Copied" means ASSIGNED because the key was absent, not "value changed":
    // a Spawn value equal to the Respawn default is still assigned and saved,
    // so the file gains the key and the next launch sees it present.
    const bool bSaveRequested = NumAssigned > 0 && ConfigManager != nullptr;
    FString AfterFlush = TEXT("not checked");
    if (bSaveRequested)
    {
        ConfigManager->MarkConfigurationDirty(ConfigId); // also re-fills SML's cached structs
        ConfigManager->FlushPendingSaves();              // synchronous write (returns void)

        // Measure the result on disk rather than assume it. Compares VALUES, not
        // key presence: when the file's version stamp differed, SML's re-save
        // during load already wrote every Respawn key at its default, so
        // presence alone would prove nothing.
        bool bReadOk = false;
        TSharedPtr<FJsonObject> Object;
        if (ReadJsonObject(Snap.Path, bReadOk, Object))
        {
            int32 Matched = 0;
            FString OnDiskValues;
            for (int32 i = 0; i < NumPairs; ++i)
            {
                if (!bAssigned[i]) { continue; }
                double OnDisk = 0.0;
                const bool bNum = Object->TryGetNumberField(RespawnKeys[i], OnDisk);
                if (bNum && static_cast<float>(OnDisk) == AssignedValue[i]) { ++Matched; }
                OnDiskValues += FString::Printf(TEXT("%s%s %s"), OnDiskValues.IsEmpty() ? TEXT("") : TEXT(", "), RespawnKeys[i], bNum ? *FString::Printf(TEXT("%.4g"), OnDisk) : TEXT("missing or not a number"));
            }
            AfterFlush = FString::Printf(TEXT("%d of %d (on disk: %s)"), Matched, NumAssigned, *OnDiskValues);
        }
        else
        {
            AfterFlush = FString::Printf(TEXT("file not re-read (read ok: %s)"), YesNo(bReadOk));
        }
    }

    const TCHAR* ReadState = Snap.bFileExisted ? YesNo(Snap.bReadOk) : TEXT("not attempted");
    const TCHAR* ParseState = (Snap.bFileExisted && Snap.bReadOk) ? YesNo(Snap.bParsedObject) : TEXT("not attempted");
    UE_LOG(LogHostileScaling, Display,
        TEXT("[ConfigCarryOver] Settings file %s | file existed: %s | read: %s | parsed as JSON object: %s | Respawn keys in the file before load: %s | assignments: %s | save requested: %s | assigned values read back from the file after the flush: %s"),
        *Snap.Path, YesNo(Snap.bFileExisted), ReadState, ParseState,
        *Presence, *Assignments, YesNo(bSaveRequested), *AfterFlush);
}
