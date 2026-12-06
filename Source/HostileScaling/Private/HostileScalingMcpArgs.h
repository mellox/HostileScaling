#pragma once

#include "CoreMinimal.h"

// ParseFlatArgs, moved verbatim from HostileScalingMcp.cpp (v1.1.2 lines 101-168)
// in v1.2.0 to keep that file under 500 lines. Move only: no logic change. It
// stays in an anonymous namespace (internal linkage, as before), so this header
// is private to HostileScalingMcp.cpp and must not be included anywhere else.

namespace
{
    // Strict parser for a FLAT JSON object whose values are strings or integers.
    // Returns false with OutError on anything else.
    bool ParseFlatArgs(const FString& In, TMap<FString, FString>& OutStr, TMap<FString, int32>& OutInt, FString& OutError)
    {
        int32 i = 0;
        const int32 N = In.Len();
        auto SkipWs = [&]() { while (i < N && FChar::IsWhitespace(In[i])) { ++i; } };
        auto ReadString = [&](FString& Out) -> bool
        {
            if (i >= N || In[i] != TEXT('"')) { return false; }
            ++i;
            while (i < N && In[i] != TEXT('"'))
            {
                if (In[i] == TEXT('\\'))
                {
                    if (i + 1 >= N || In[i + 1] == TEXT('u')) { return false; }
                    ++i;
                }
                Out.AppendChar(In[i]);
                ++i;
            }
            if (i >= N) { return false; }
            ++i;
            return true;
        };

        SkipWs();
        if (i >= N || In[i] != TEXT('{')) { OutError = TEXT("args is not a JSON object"); return false; }
        ++i;
        SkipWs();
        if (i < N && In[i] == TEXT('}')) { ++i; }
        else
        {
            while (true)
            {
                FString Key;
                SkipWs();
                if (!ReadString(Key)) { OutError = TEXT("expected a quoted key"); return false; }
                SkipWs();
                if (i >= N || In[i] != TEXT(':')) { OutError = TEXT("expected a colon after a key"); return false; }
                ++i;
                SkipWs();
                if (i < N && In[i] == TEXT('"'))
                {
                    FString Value;
                    if (!ReadString(Value)) { OutError = TEXT("unterminated or unsupported string value"); return false; }
                    OutStr.Add(Key, Value);
                }
                else
                {
                    const int32 Start = i;
                    if (i < N && In[i] == TEXT('-')) { ++i; }
                    while (i < N && FChar::IsDigit(In[i])) { ++i; }
                    const int32 Digits = i - Start - ((Start < N && In[Start] == TEXT('-')) ? 1 : 0);
                    if (Digits < 1 || Digits > 9) { OutError = TEXT("values must be strings or integers of at most 9 digits"); return false; }
                    OutInt.Add(Key, FCString::Atoi(*In.Mid(Start, i - Start)));
                }
                SkipWs();
                if (i < N && In[i] == TEXT(',')) { ++i; continue; }
                if (i < N && In[i] == TEXT('}')) { ++i; break; }
                OutError = TEXT("expected a comma or closing brace");
                return false;
            }
        }
        SkipWs();
        if (i != N) { OutError = TEXT("trailing characters after the object"); return false; }
        return true;
    }
}
