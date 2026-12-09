// Copyright TamerOnline. All Rights Reserved.

#include "Net/PTNetRelevancy.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

namespace PTNetRelevancy
{
	FVector GetViewerLocation(const AActor* RealViewer, const AActor* ViewTarget, const FVector& ViewPoint)
	{
		if (const AController* Controller = Cast<AController>(RealViewer))
		{
			if (const APawn* Body = Controller->GetPawn())
			{
				return Body->GetActorLocation();
			}
		}
		if (ViewTarget && ViewTarget != RealViewer)
		{
			return ViewTarget->GetActorLocation();
		}
		return ViewPoint;
	}
}
