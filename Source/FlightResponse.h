#pragma once

#include <cmath>

namespace FlightResponse
{
	// Integrate both angular rate and angle. Split reversals exactly at zero
	// so a fast braking response never amplifies the opposite input.
	inline double Step(double& Rate, double Target, double Dt, double Tau,
		double ReleaseScale, double ReverseScale)
	{
		auto Integrate = [&](double Duration, double TimeConstant)
		{
			const double Change = (Rate - Target) * std::expm1(-Duration / TimeConstant);
			Rate += Change;
			return Target * Duration - Change * TimeConstant;
		};
		if (Target == 0.0)
			return Integrate(Dt, Tau * ReleaseScale);
		if (Rate * Target >= 0.0)
			return Integrate(Dt, Tau);

		const double BrakeTau = Tau * ReverseScale;
		const double StopTime = BrakeTau * std::log1p(-Rate / Target);
		if (StopTime >= Dt)
			return Integrate(Dt, BrakeTau);
		const double BeforeStop = Integrate(StopTime, BrakeTau);
		Rate = 0.0;
		return BeforeStop + Integrate(Dt - StopTime, Tau);
	}
}
