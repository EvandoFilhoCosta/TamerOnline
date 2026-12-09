// Copyright TamerOnline. All Rights Reserved.

#include "PTOnlineSubsystem.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTCharacterCreation.h"
#include "JsonObjectConverter.h"
#include "PTOnline.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include <dpapi.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace PTOnlinePrivate
{
	FString ToJson(const TSharedRef<FJsonObject>& Object)
	{
		FString Text;
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
		FJsonSerializer::Serialize(Object, Writer);
		return Text;
	}
}

namespace PTOnlinePrivate
{
	FString SessionFile()
	{
		return FPaths::ProjectSavedDir() / TEXT("PTOnline") / TEXT("Session.bin");
	}

	// The refresh token is as good as the password until it is used: it only leaves memory encrypted for this Windows
	// user (DPAPI). Other platforms keep the session in memory until they get their own keystore (Android: M11).
	bool Protect(const FString& Plain, TArray<uint8>& Out)
	{
#if PLATFORM_WINDOWS
		const FTCHARToUTF8 Utf8(*Plain);
		DATA_BLOB In;
		In.pbData = reinterpret_cast<BYTE*>(const_cast<ANSICHAR*>(Utf8.Get()));
		In.cbData = static_cast<DWORD>(Utf8.Length());
		DATA_BLOB Sealed = {};
		if (!::CryptProtectData(&In, L"TamerOnline session", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &Sealed))
		{
			return false;
		}
		Out.Append(Sealed.pbData, static_cast<int32>(Sealed.cbData));
		::LocalFree(Sealed.pbData);
		return true;
#else
		return false;
#endif
	}

	bool Unprotect(const TArray<uint8>& Sealed, FString& Out)
	{
#if PLATFORM_WINDOWS
		DATA_BLOB In;
		In.pbData = const_cast<BYTE*>(Sealed.GetData());
		In.cbData = static_cast<DWORD>(Sealed.Num());
		DATA_BLOB Plain = {};
		if (Sealed.IsEmpty() || !::CryptUnprotectData(&In, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &Plain))
		{
			return false;
		}
		Out = FString(FUTF8ToTCHAR(reinterpret_cast<const ANSICHAR*>(Plain.pbData), static_cast<int32>(Plain.cbData)));
		::LocalFree(Plain.pbData);
		return true;
#else
		return false;
#endif
	}
}

FString UPTOnlineSubsystem::MakeTravelUrl(const FString& Address, const FString& Ticket)
{
	FGuid Parsed;
	// Only what a server address and a ticket look like goes into a travel URL: no '?' and no spaces from an answer.
	if (Address.IsEmpty() || Address.Contains(TEXT("?")) || Address.Contains(TEXT(" ")) || !FGuid::Parse(Ticket, Parsed))
	{
		return FString();
	}
	return FString::Printf(TEXT("%s?ticket=%s"), *Address, *Parsed.ToString(EGuidFormats::DigitsWithHyphensLower));
}

bool UPTOnlineSubsystem::TravelToServer(APlayerController* Player)
{
	const FString Url = MakeTravelUrl(LastAddress, LastTicket);
	if (!Player || Url.IsEmpty())
	{
		return false;
	}
	UE_LOG(LogPTOnline, Log, TEXT("Going to the server at %s"), *LastAddress);
	LastTicket.Reset(); // single use
	Player->ClientTravel(Url, TRAVEL_Absolute);
	return true;
}

void UPTOnlineSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (IsRunningDedicatedServer() || !IsConfigured())
	{
		return;
	}
	if (!FApp::IsUnattended() && GetDefault<UPTOnlineSettings>()->bRememberSession)
	{
		RestoreSession();
	}
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("PTAutoLogin")))
	{
		FString Commands;
		if (FParse::Value(FCommandLine::Get(), TEXT("PTJoinCmds="), Commands, /*bShouldStopOnSeparator*/ false))
		{
			Commands.ParseIntoArray(JoinCommands, TEXT(","));
		}
		GetGameInstance()->GetTimerManager().SetTimer(AutoLoginTimer, FTimerDelegate::CreateUObject(this, &ThisClass::StepAutoLogin), 1.f, true, 3.f);
	}
#endif
}

void UPTOnlineSubsystem::RestoreSession()
{
	TArray<uint8> Sealed;
	FString Plain;
	FString Email;
	FString Token;
	if (!FFileHelper::LoadFileToArray(Sealed, *PTOnlinePrivate::SessionFile(), FILEREAD_Silent) || !PTOnlinePrivate::Unprotect(Sealed, Plain)
		|| !Plain.Split(TEXT("\n"), &Email, &Token) || Token.IsEmpty())
	{
		return;
	}
	Session = FPTOnlineSession();
	Session.Email = Email;
	Session.RefreshToken = Token;
	bRestoring = true;
	RefreshSession([this](bool bOk, const FString&)
	{
		bRestoring = false;
		if (!bOk)
		{
			SignOut(); // the kept token is no longer good: the player logs in again
		}
		UE_LOG(LogPTOnline, Log, TEXT("The session kept from the last run %s"), bOk ? TEXT("is back") : TEXT("has ended"));
		const TArray<TFunction<void()>> Waiting = MoveTemp(AfterRestore);
		AfterRestore.Reset();
		for (const TFunction<void()>& Then : Waiting)
		{
			Then();
		}
	});
}

void UPTOnlineSubsystem::WhenSessionRestored(TFunction<void()> Then)
{
	if (bRestoring)
	{
		AfterRestore.Add(MoveTemp(Then));
		return;
	}
	Then();
}

void UPTOnlineSubsystem::StoreSession() const
{
	if (FApp::IsUnattended() || !GetDefault<UPTOnlineSettings>()->bRememberSession || Session.RefreshToken.IsEmpty())
	{
		return;
	}
	TArray<uint8> Sealed;
	if (PTOnlinePrivate::Protect(Session.Email + TEXT("\n") + Session.RefreshToken, Sealed))
	{
		FFileHelper::SaveArrayToFile(Sealed, *PTOnlinePrivate::SessionFile());
	}
}

void UPTOnlineSubsystem::StepAutoLogin()
{
#if !UE_BUILD_SHIPPING
	APlayerController* Player = GetGameInstance()->GetFirstLocalPlayerController();
	const UWorld* World = Player ? Player->GetWorld() : nullptr;
	if (!World || bAutoLoginBusy)
	{
		return;
	}
	if (World->GetNetMode() == NM_Client)
	{
		RunJoinCommands();
		return;
	}
	if (bAutoLoginDone)
	{
		return;
	}
	const FString Email = FPlatformMisc::GetEnvironmentVariable(TEXT("PT_LOGIN_EMAIL"));
	const FString Password = FPlatformMisc::GetEnvironmentVariable(TEXT("PT_LOGIN_PASSWORD"));
	const FString Wanted = FPlatformMisc::GetEnvironmentVariable(TEXT("PT_LOGIN_CHARACTER"));
	const int32 WorldId = GetDefault<UPTOnlineSettings>()->DefaultWorldId;
	const auto Fail = [this](const TCHAR* Step, const FString& Error)
	{
		bAutoLoginBusy = false;
		bAutoLoginDone = true;
		UE_LOG(LogPTOnline, Error, TEXT("AutoLogin failed at %s: %s"), Step, *Error);
	};
	const auto Play = [this, Fail, Wanted]()
	{
		const FPTOnlineCharacter* Found = Characters.FindByPredicate([&Wanted](const FPTOnlineCharacter& Character) { return Character.Name.Equals(Wanted, ESearchCase::IgnoreCase); });
		if (!Found)
		{
			Fail(TEXT("the character"), Wanted);
			return;
		}
		RequestPlay(Found->Id, [this, Fail](bool bOk, const FString& Error)
		{
			bAutoLoginBusy = false;
			bAutoLoginDone = true;
			if (!bOk || !TravelToServer(GetGameInstance()->GetFirstLocalPlayerController()))
			{
				Fail(TEXT("play"), Error);
			}
		});
	};
	bAutoLoginBusy = true;
	SignIn(Email, Password, [this, Fail, Play, Wanted, WorldId](bool bOk, const FString& Error)
	{
		if (!bOk)
		{
			Fail(TEXT("sign in"), Error);
			return;
		}
		FetchCharacters(WorldId, [this, Fail, Play, Wanted, WorldId](bool bListed, const FString& ListError)
		{
			if (!bListed)
			{
				Fail(TEXT("the list"), ListError);
				return;
			}
			if (Characters.ContainsByPredicate([&Wanted](const FPTOnlineCharacter& Character) { return Character.Name.Equals(Wanted, ESearchCase::IgnoreCase); }))
			{
				Play();
				return;
			}
			CreateCharacter(WorldId, Wanted, 0, [this, Fail, Play, WorldId](bool bCreated, const FString& CreateError)
			{
				if (!bCreated)
				{
					Fail(TEXT("create"), CreateError);
					return;
				}
				FetchCharacters(WorldId, [Fail, Play](bool bAgain, const FString& AgainError)
				{
					if (bAgain) { Play(); } else { Fail(TEXT("the list"), AgainError); }
				});
			});
		});
	});
#endif
}

void UPTOnlineSubsystem::RunJoinCommands()
{
#if !UE_BUILD_SHIPPING
	APlayerController* Player = GetGameInstance()->GetFirstLocalPlayerController();
	if (!Player || !Player->GetPawn() || !Player->PlayerState || !JoinCommands.IsValidIndex(JoinCommandIndex))
	{
		SecondsInWorld = 0;
		return;
	}
	// One a second, once the body has been in the server's world for a few seconds (not the one being left).
	if (++SecondsInWorld < 6)
	{
		return;
	}
	const FString Command = JoinCommands[JoinCommandIndex++].TrimStartAndEnd();
	UE_LOG(LogPTOnline, Log, TEXT("JoinCmd: %s"), *Command);
	Player->ConsoleCommand(Command);
#endif
}

UPTOnlineSubsystem* UPTOnlineSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UPTOnlineSubsystem>() : nullptr;
}

bool UPTOnlineSubsystem::IsConfigured() const
{
	return GetDefault<UPTOnlineSettings>()->IsConfigured();
}

void UPTOnlineSubsystem::Deinitialize()
{
	if (const UGameInstance* Instance = GetGameInstance())
	{
		Instance->GetTimerManager().ClearTimer(RefreshTimer);
		Instance->GetTimerManager().ClearTimer(AutoLoginTimer);
	}
	Super::Deinitialize();
}

void UPTOnlineSubsystem::Send(const FString& Verb, const FString& Path, const FString& Body, bool bUser, TFunction<void(int32, const FString&)> OnAnswer)
{
	const UPTOnlineSettings* Settings = GetDefault<UPTOnlineSettings>();
	if (!Settings->IsConfigured())
	{
		OnAnswer(0, FString());
		return;
	}
	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetVerb(Verb);
	Request->SetURL(PTOnline::MakeUrl(Settings->ProjectUrl, Path));
	Request->SetHeader(TEXT("apikey"), Settings->PublishableKey);
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	if (bUser && Session.IsValid())
	{
		Request->SetHeader(TEXT("Authorization"), TEXT("Bearer ") + Session.AccessToken);
	}
	if (!Body.IsEmpty())
	{
		Request->SetContentAsString(Body);
	}
	Request->SetTimeout(15.f);
	// The answer comes back on the game thread; the subsystem may be gone by then (the game closed).
	Request->OnProcessRequestComplete().BindWeakLambda(this, [OnAnswer = MoveTemp(OnAnswer)](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnected)
	{
		OnAnswer(bConnected && Response.IsValid() ? Response->GetResponseCode() : 0, Response.IsValid() ? Response->GetContentAsString() : FString());
	});
	Request->ProcessRequest();
}

void UPTOnlineSubsystem::TakeSession(const FPTOnlineSession& NewSession)
{
	const FString KnownEmail = Session.Email;
	Session = NewSession;
	if (Session.Email.IsEmpty())
	{
		Session.Email = KnownEmail;
	}
	StoreSession();
	UE_LOG(LogPTOnline, Log, TEXT("Session of %s (token good for %d s)"), *Session.Email, Session.ExpiresIn);
	// Renewed by itself a minute before it ends.
	if (const UGameInstance* Instance = GetGameInstance(); Instance && Session.ExpiresIn > 120 && !Session.RefreshToken.IsEmpty())
	{
		Instance->GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			RefreshSession([](bool, const FString&) {});
		}), static_cast<float>(Session.ExpiresIn - 60), false);
	}
}

void UPTOnlineSubsystem::SignUp(const FString& Email, const FString& Password, FPTOnlineDone Done)
{
	if (!PTOnline::IsPasswordAcceptable(Password))
	{
		Done(false, TEXT("Login.Error.WeakPassword"));
		return;
	}
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("email"), Email);
	Body->SetStringField(TEXT("password"), Password);
	Send(TEXT("POST"), TEXT("auth/v1/signup"), PTOnlinePrivate::ToJson(Body), false, [this, Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		if (Status < 200 || Status >= 300)
		{
			Done(false, PTOnline::ErrorKey(Answer, Status));
			return;
		}
		// With e-mail confirmation off the answer is already a session.
		const FPTOnlineSession NewSession = PTOnline::ParseSession(Answer);
		if (NewSession.IsValid())
		{
			TakeSession(NewSession);
		}
		Done(true, FString());
	});
}

int32 UPTOnlineSubsystem::GetSignInWaitSeconds() const
{
	return FMath::Max(FMath::CeilToInt32(SignInLockedUntil - FPlatformTime::Seconds()), 0);
}

void UPTOnlineSubsystem::ResetPassword(const FString& Email, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("email"), Email);
	Send(TEXT("POST"), TEXT("auth/v1/recover"), PTOnlinePrivate::ToJson(Body), false, [Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const bool bOk = Status >= 200 && Status < 300;
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}

void UPTOnlineSubsystem::ResendConfirmation(const FString& Email, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("type"), TEXT("signup"));
	Body->SetStringField(TEXT("email"), Email);
	Send(TEXT("POST"), TEXT("auth/v1/resend"), PTOnlinePrivate::ToJson(Body), false, [Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const bool bOk = Status >= 200 && Status < 300;
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}

void UPTOnlineSubsystem::SignIn(const FString& Email, const FString& Password, FPTOnlineDone Done)
{
	// A few wrong passwords in a row and the game itself waits (the backend has its own, stricter limit per address).
	if (GetSignInWaitSeconds() > 0)
	{
		Done(false, TEXT("Login.Error.TooManyAttempts"));
		return;
	}
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("email"), Email);
	Body->SetStringField(TEXT("password"), Password);
	Send(TEXT("POST"), TEXT("auth/v1/token?grant_type=password"), PTOnlinePrivate::ToJson(Body), false, [this, Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const FPTOnlineSession NewSession = Status >= 200 && Status < 300 ? PTOnline::ParseSession(Answer) : FPTOnlineSession();
		if (!NewSession.IsValid())
		{
			const FString Key = PTOnline::ErrorKey(Answer, Status);
			if (Key == TEXT("Login.Error.BadCredentials"))
			{
				SignInLockedUntil = FPlatformTime::Seconds() + PTOnline::LoginLockSeconds(++FailedSignIns);
			}
			Done(false, Key);
			return;
		}
		FailedSignIns = 0;
		TakeSession(NewSession);
		Done(true, FString());
	});
}

void UPTOnlineSubsystem::RefreshSession(FPTOnlineDone Done)
{
	if (Session.RefreshToken.IsEmpty())
	{
		Done(false, TEXT("Login.Error.NotLoggedIn"));
		return;
	}
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("refresh_token"), Session.RefreshToken);
	Send(TEXT("POST"), TEXT("auth/v1/token?grant_type=refresh_token"), PTOnlinePrivate::ToJson(Body), false, [this, Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const FPTOnlineSession NewSession = Status >= 200 && Status < 300 ? PTOnline::ParseSession(Answer) : FPTOnlineSession();
		if (!NewSession.IsValid())
		{
			Done(false, PTOnline::ErrorKey(Answer, Status));
			return;
		}
		TakeSession(NewSession);
		Done(true, FString());
	});
}

void UPTOnlineSubsystem::SignOut()
{
	if (Session.IsValid())
	{
		Send(TEXT("POST"), TEXT("auth/v1/logout"), TEXT("{}"), true, [](int32, const FString&) {});
	}
	Session = FPTOnlineSession();
	IFileManager::Get().Delete(*PTOnlinePrivate::SessionFile(), /*RequireExists*/ false, /*EvenReadOnly*/ true, /*Quiet*/ true);
	Worlds.Reset();
	Characters.Reset();
	LastTicket.Reset();
	LastAddress.Reset();
	if (const UGameInstance* Instance = GetGameInstance())
	{
		Instance->GetTimerManager().ClearTimer(RefreshTimer);
	}
}

void UPTOnlineSubsystem::FetchWorlds(FPTOnlineDone Done)
{
	Send(TEXT("GET"), TEXT("rest/v1/worlds?select=id,name,state,max_characters&order=id"), FString(), true, [this, Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		if (Status < 200 || Status >= 300)
		{
			Done(false, PTOnline::ErrorKey(Answer, Status));
			return;
		}
		Worlds = PTOnline::ParseWorlds(Answer);
		Done(true, FString());
	});
}

void UPTOnlineSubsystem::FetchCharacters(int32 WorldId, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetNumberField(TEXT("p_world"), WorldId);
	Send(TEXT("POST"), TEXT("rest/v1/rpc/characters_list"), PTOnlinePrivate::ToJson(Body), true, [this, Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		if (Status < 200 || Status >= 300)
		{
			Done(false, PTOnline::ErrorKey(Answer, Status));
			return;
		}
		Characters = PTOnline::ParseCharacters(Answer);
		Done(true, FString());
	});
}

void UPTOnlineSubsystem::CreateCharacter(int32 WorldId, const FString& Name, int32 Body, FPTOnlineDone Done)
{
	if (PTOnline::CheckCharacterName(Name) != EPTNameCheck::Ok)
	{
		Done(false, TEXT("Login.Error.NameInvalid")); // the server would say the same: no need to ask
		return;
	}
	const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
	Json->SetNumberField(TEXT("p_world"), WorldId);
	Json->SetStringField(TEXT("p_name"), PTOnline::NormalizeName(Name));
	Json->SetNumberField(TEXT("p_body"), Body);
	Json->SetObjectField(TEXT("p_appearance"), MakeShared<FJsonObject>());
	Send(TEXT("POST"), TEXT("rest/v1/rpc/characters_create"), PTOnlinePrivate::ToJson(Json), true, [Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const bool bOk = Status >= 200 && Status < 300;
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}

void UPTOnlineSubsystem::CreateCharacterWithAppearance(int32 WorldId, const FString& Name, const FPTAppearance& Look, FPTOnlineDone Done)
{
	if (PTOnline::CheckCharacterName(Name) != EPTNameCheck::Ok)
	{
		Done(false, TEXT("Login.Error.NameInvalid"));
		return;
	}
	// Checked here so the player gets an answer at once; the game server checks the stored look again when it loads it.
	const UPTAppearanceSettings* Settings = GetDefault<UPTAppearanceSettings>();
	const UPTAppearanceCatalog* Catalog = Settings->GetCatalog();
	if (!Catalog || !PTCharacterCreation::IsCreationLook(*Catalog, Settings->GetBodyParts(), Look))
	{
		Done(false, TEXT("Studio.Invalid"));
		return;
	}
	const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
	Json->SetNumberField(TEXT("p_world"), WorldId);
	Json->SetStringField(TEXT("p_name"), PTOnline::NormalizeName(Name));
	Json->SetNumberField(TEXT("p_body"), Look.BodyId);
	Json->SetObjectField(TEXT("p_appearance"), FJsonObjectConverter::UStructToJsonObject(Look).ToSharedRef());
	Send(TEXT("POST"), TEXT("rest/v1/rpc/characters_create"), PTOnlinePrivate::ToJson(Json), true, [Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const bool bOk = Status >= 200 && Status < 300;
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}

void UPTOnlineSubsystem::DeleteCharacter(const FString& CharacterId, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
	Json->SetStringField(TEXT("p_character"), CharacterId);
	Send(TEXT("POST"), TEXT("rest/v1/rpc/characters_delete"), PTOnlinePrivate::ToJson(Json), true, [Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const bool bOk = Status >= 200 && Status < 300 && Answer.Contains(TEXT("true"));
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}

void UPTOnlineSubsystem::FetchFriends(FPTOnlineDone Done)
{
	if (!IsLoggedIn())
	{
		Done(false, TEXT("Social.Friends.NoLogin"));
		return;
	}
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetNumberField(TEXT("p_world"), GetDefault<UPTOnlineSettings>()->DefaultWorldId);
	const FString Json = PTOnlinePrivate::ToJson(Body);
	Send(TEXT("POST"), TEXT("rest/v1/rpc/friends_list"), Json, true, [this, Json, Done = MoveTemp(Done)](int32 Status, const FString& Answer) mutable
	{
		if (Status < 200 || Status >= 300)
		{
			Done(false, PTOnline::ErrorKey(Answer, Status));
			return;
		}
		Friends = PTOnline::ParseFriends(Answer);
		Send(TEXT("POST"), TEXT("rest/v1/rpc/friend_requests_list"), Json, true, [this, Done = MoveTemp(Done)](int32 InnerStatus, const FString& InnerAnswer)
		{
			const bool bOk = InnerStatus >= 200 && InnerStatus < 300;
			if (bOk)
			{
				FriendRequests = PTOnline::ParseFriendRequests(InnerAnswer);
			}
			Done(bOk, bOk ? FString() : PTOnline::ErrorKey(InnerAnswer, InnerStatus));
		});
	});
}

void UPTOnlineSubsystem::RequestFriend(const FString& Name, FPTOnlineDone Done)
{
	if (!IsLoggedIn())
	{
		Done(false, TEXT("Social.Friends.NoLogin"));
		return;
	}
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetNumberField(TEXT("p_world"), GetDefault<UPTOnlineSettings>()->DefaultWorldId);
	Body->SetStringField(TEXT("p_name"), Name.TrimStartAndEnd());
	Send(TEXT("POST"), TEXT("rest/v1/rpc/friends_request"), PTOnlinePrivate::ToJson(Body), true, [Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const bool bOk = Status >= 200 && Status < 300;
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}

void UPTOnlineSubsystem::AnswerFriend(const FString& RequestId, bool bAccept, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("p_request"), RequestId);
	Body->SetBoolField(TEXT("p_accept"), bAccept);
	Send(TEXT("POST"), TEXT("rest/v1/rpc/friends_answer"), PTOnlinePrivate::ToJson(Body), true, [Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const bool bOk = Status >= 200 && Status < 300;
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}

void UPTOnlineSubsystem::RemoveFriend(const FString& AccountId, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("p_account"), AccountId);
	Send(TEXT("POST"), TEXT("rest/v1/rpc/friends_remove"), PTOnlinePrivate::ToJson(Body), true, [Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const bool bOk = Status >= 200 && Status < 300;
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}

void UPTOnlineSubsystem::CallCharacterDoor(const FString& Path, const TSharedRef<FJsonObject>& Body, TFunction<void(const FString&)> Keep, FPTOnlineDone Done)
{
	if (!IsLoggedIn() || PlayingCharacterId.IsEmpty())
	{
		Done(false, TEXT("Social.Friends.NoLogin"));
		return;
	}
	Body->SetStringField(TEXT("p_character"), PlayingCharacterId);
	Send(TEXT("POST"), TEXT("rest/v1/rpc/") + Path, PTOnlinePrivate::ToJson(Body), true, [Keep = MoveTemp(Keep), Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const bool bOk = Status >= 200 && Status < 300;
		if (bOk && Keep)
		{
			Keep(Answer);
		}
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}

void UPTOnlineSubsystem::FetchGuild(FPTOnlineDone Done)
{
	CallCharacterDoor(TEXT("guild_mine"), MakeShared<FJsonObject>(), [this](const FString& Answer) { Guild = PTOnline::ParseGuild(Answer); }, MoveTemp(Done));
}

void UPTOnlineSubsystem::CreateGuild(const FString& Name, const FString& Tag, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("p_name"), Name.TrimStartAndEnd());
	Body->SetStringField(TEXT("p_tag"), Tag.TrimStartAndEnd());
	CallCharacterDoor(TEXT("guild_create"), Body, nullptr, MoveTemp(Done));
}

void UPTOnlineSubsystem::InviteToGuild(const FString& CharacterName, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("p_target_name"), CharacterName.TrimStartAndEnd());
	CallCharacterDoor(TEXT("guild_invite"), Body, nullptr, MoveTemp(Done));
}

void UPTOnlineSubsystem::AnswerGuild(const FString& InviteId, bool bAccept, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("p_invite"), InviteId);
	Body->SetBoolField(TEXT("p_accept"), bAccept);
	CallCharacterDoor(TEXT("guild_answer"), Body, nullptr, MoveTemp(Done));
}

void UPTOnlineSubsystem::LeaveGuild(FPTOnlineDone Done)
{
	CallCharacterDoor(TEXT("guild_leave"), MakeShared<FJsonObject>(), [this](const FString&) { Guild = FPTOnlineGuild(); }, MoveTemp(Done));
}

void UPTOnlineSubsystem::KickFromGuild(const FString& CharacterId, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("p_target"), CharacterId);
	CallCharacterDoor(TEXT("guild_kick"), Body, nullptr, MoveTemp(Done));
}

void UPTOnlineSubsystem::SetGuildRank(const FString& CharacterId, int32 Rank, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("p_target"), CharacterId);
	Body->SetNumberField(TEXT("p_rank"), Rank);
	CallCharacterDoor(TEXT("guild_set_rank"), Body, nullptr, MoveTemp(Done));
}

void UPTOnlineSubsystem::FetchRanking(int32 Limit, FPTOnlineDone Done)
{
	if (!IsLoggedIn())
	{
		Done(false, TEXT("Social.Friends.NoLogin"));
		return;
	}
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetNumberField(TEXT("p_world"), GetDefault<UPTOnlineSettings>()->DefaultWorldId);
	Body->SetNumberField(TEXT("p_limit"), FMath::Clamp(Limit, 1, 100));
	Send(TEXT("POST"), TEXT("rest/v1/rpc/ranking_levels"), PTOnlinePrivate::ToJson(Body), true, [this, Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		const bool bOk = Status >= 200 && Status < 300;
		if (bOk)
		{
			Ranking = PTOnline::ParseRanking(Answer);
		}
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}

void UPTOnlineSubsystem::FetchMail(FPTOnlineDone Done)
{
	CallCharacterDoor(TEXT("mail_inbox"), MakeShared<FJsonObject>(), [this](const FString& Answer) { Mail = PTOnline::ParseMail(Answer); }, MoveTemp(Done));
}

void UPTOnlineSubsystem::MarkMailRead(const FString& MailId, FPTOnlineDone Done)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("p_mail"), MailId);
	CallCharacterDoor(TEXT("mail_read"), Body, [this, MailId](const FString&)
	{
		if (FPTOnlineMail* Read = Mail.FindByPredicate([&MailId](const FPTOnlineMail& M) { return M.MailId == MailId; }))
		{
			Read->bRead = true;
		}
	}, MoveTemp(Done));
}

void UPTOnlineSubsystem::RequestPlay(const FString& CharacterId, FPTOnlineDone Done)
{
	PlayingCharacterId = CharacterId;
	const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
	Json->SetStringField(TEXT("p_character"), CharacterId);
	Send(TEXT("POST"), TEXT("rest/v1/rpc/play_request"), PTOnlinePrivate::ToJson(Json), true, [this, Done = MoveTemp(Done)](int32 Status, const FString& Answer)
	{
		LastTicket.Reset();
		LastAddress.Reset();
		const bool bOk = Status >= 200 && Status < 300 && PTOnline::ParsePlayTicket(Answer, LastTicket, LastAddress);
		Done(bOk, bOk ? FString() : PTOnline::ErrorKey(Answer, Status));
	});
}
