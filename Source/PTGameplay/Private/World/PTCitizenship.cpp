// Copyright TamerOnline. All Rights Reserved.

#include "World/PTCitizenship.h"

EPTCitizenshipCheck PTCitizenship::Check(const FPTCitizenshipCity* City, bool bHasCenter, int64 Balance)
{
	if (!City || !bHasCenter)
	{
		return EPTCitizenshipCheck::UnknownCity;
	}
	return Balance >= City->Price ? EPTCitizenshipCheck::Ok : EPTCitizenshipCheck::NotEnoughMoney;
}
