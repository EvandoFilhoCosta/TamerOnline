// Copyright TamerOnline. All Rights Reserved.

#include "PTTestCorrectionCounter.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/ScopeLock.h"

namespace
{
	const FName CorrectionCategory(TEXT("LogNetPlayerMovement"));
	const TCHAR* const Prefixes[] = { TEXT("*** Server: Error for "), TEXT("*** Client: Error for ") };
	/** At or below this (cm, the log prints 3 decimals), a correction line is an echo, not a real correction. */
	constexpr float EchoError = 0.001f;
}

void FPTTestCorrectionCounter::Start()
{
	if (bRegistered)
	{
		return;
	}
	if (IConsoleVariable* ShowCorrections = IConsoleManager::Get().FindConsoleVariable(TEXT("p.NetShowCorrections")))
	{
		ShowCorrections->Set(1, ECVF_SetByCode);
	}
	GLog->AddOutputDevice(this);
	bRegistered = true;
}

void FPTTestCorrectionCounter::Stop()
{
	if (bRegistered && GLog)
	{
		GLog->RemoveOutputDevice(this);
	}
	bRegistered = false;
}

FPTTestCorrectionCounter::~FPTTestCorrectionCounter()
{
	Stop();
}

int32 FPTTestCorrectionCounter::GetLineCount(const FString& BodyName) const
{
	FScopeLock ScopeLock(&Lock);
	const FBodyCorrections* Found = Bodies.Find(BodyName);
	return Found ? Found->Lines : 0;
}

TArray<float> FPTTestCorrectionCounter::GetRealErrors(const FString& BodyName) const
{
	FScopeLock ScopeLock(&Lock);
	const FBodyCorrections* Found = Bodies.Find(BodyName);
	return Found ? Found->RealErrors : TArray<float>();
}

void FPTTestCorrectionCounter::Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category)
{
	if (Category != CorrectionCategory || !V)
	{
		return;
	}
	for (const TCHAR* Prefix : Prefixes)
	{
		const int32 PrefixLen = FCString::Strlen(Prefix);
		if (FCString::Strncmp(V, Prefix, PrefixLen) == 0)
		{
			const TCHAR* NameStart = V + PrefixLen;
			const TCHAR* NameEnd = FCString::Strstr(NameStart, TEXT(" at Time="));
			if (NameEnd)
			{
				// "... at Time=12.345 is 6.583 LocDiff(...)": the error in cm. The engine prints echoes as 0.000.
				float Error = 0.f;
				if (const TCHAR* ErrorStart = FCString::Strstr(NameEnd, TEXT(" is ")))
				{
					Error = FCString::Atof(ErrorStart + 4);
				}
				FScopeLock ScopeLock(&Lock);
				FBodyCorrections& Body = Bodies.FindOrAdd(FString::ConstructFromPtrSize(NameStart, UE_PTRDIFF_TO_INT32(NameEnd - NameStart)));
				++Body.Lines;
				if (Error > EchoError)
				{
					Body.RealErrors.Add(Error);
					// The frame rate at that moment: a starved bot (a few fps) is corrected for its own hitches (PTTestSettings).
					const double Delta = FApp::GetDeltaTime();
					Body.RealFps.Add(Delta > 0.0 ? static_cast<float>(1.0 / Delta) : 0.f);
				}
			}
			return;
		}
	}
}

TArray<float> FPTTestCorrectionCounter::GetRealFps(const FString& BodyName) const
{
	FScopeLock ScopeLock(&Lock);
	const FBodyCorrections* Found = Bodies.Find(BodyName);
	return Found ? Found->RealFps : TArray<float>();
}
