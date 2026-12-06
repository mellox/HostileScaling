#pragma once

#include "CoreMinimal.h"
#include "Configuration/ModConfiguration.h"

class UGameInstance;

// v1.2.0 settings carry-over (dev2). v1.1.2 had one Spawn* slider set driving
// both pack size and respawn wait; v1.2.0 adds Respawn* keys. A settings file
// written before v1.2.0 has no Respawn* keys, so SML would leave them at their
// defaults. This carries each ABSENT Respawn key over from its Spawn twin.
//
// Mechanism: key ABSENCE is recorded from the file on disk BEFORE SML loads
// it (SML may re-save the file during load, writing the Respawn keys at their
// defaults), then the copy is applied to SML's live property tree AFTER the
// load. No marker key is used: SML's reset-all would reset a marker and re-arm
// the copy. A key present in the file is never overwritten.
namespace HostileScalingConfigCarryOver
{
    // Number of Respawn/Spawn key pairs handled.
    constexpr int32 NumPairs = 3;

    struct FSnapshot
    {
        FString Path;                     // file path tried (SML's folder + ModReference + .cfg)
        bool bFileExisted = false;        // IFileManager::FileExists
        bool bReadOk = false;             // FFileHelper::LoadFileToString succeeded
        bool bParsedObject = false;       // FJsonSerializer::Deserialize into an object succeeded
        bool bRespawnPresent[NumPairs] = {false, false, false}; // HasField, any JSON type
    };

    // Reads the settings file directly. Records presence only; never values.
    FSnapshot TakeSnapshot(const FConfigId& ConfigId);

    // After SML has registered and loaded the config: for each Respawn key the
    // snapshot recorded absent (and only if the file existed and parsed),
    // assign the loaded Spawn twin's value; if anything was assigned, mark the
    // config dirty and flush to disk synchronously. Emits one Display line.
    void ApplyAfterLoad(UGameInstance* GameInstance, const FConfigId& ConfigId, const FSnapshot& Snapshot);
}
