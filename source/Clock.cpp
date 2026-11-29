#include "Clock.h"

#include <chrono>

namespace repousse
{
namespace
{
/// Frames that must agree before the host's clock unit is settled.
constexpr int kClockVotes = 4;

double wallSeconds()
{
	using namespace std::chrono;
	static const steady_clock::time_point start = steady_clock::now();
	return duration_cast< duration< double > >( steady_clock::now() - start ).count();
}
} // namespace

void Clock::Update( double hostTime )
{
	jumped             = false;
	const double wall  = wallOverride >= 0.0 ? wallOverride : wallSeconds();
	double scaled      = wall;

	//A repeat: the host drawing an instant it has already drawn (Resolume's
	//preview, output and thumbnails, SetTime repeating the same time). The
	//clock holds, and the vote's last readings stay where the instant's first
	//draw left them. Without this the clock ran on the wall between the
	//draws of one instant until the unit was voted, so the lamp's phase
	//depended on how many times Arena drew each frame. More than kMaxRepeats
	//in a row is a host clock that has stopped, and every call counts again
	//(on the host's clock that still advances nothing).
	if( started && hostTime >= 0.0 && lastRawTime >= 0.0 )
	{
		const double moved = ( hostTime - lastRawTime ) * ( clockScale > 0.0 ? clockScale : 1.0 );
		if( moved >= 0.0 && moved < kRepeatSeconds )
		{
			if( repeatRun < kMaxRepeats )
			{
				++repeatRun;
				return;
			}
		}
		else
			repeatRun = 0;
	}

	const bool voting = clockScale == 0.0;
	if( hostTime >= 0.0 )
	{
		//The voting: the ratio of the host's delta to a steady clock's names
		//the unit outright, and nothing plausible sits between ~1 and ~1000.
		if( clockScale == 0.0 && lastRawTime >= 0.0 && lastWallTime >= 0.0 )
		{
			const double hostDelta = hostTime - lastRawTime;
			const double wallDelta = wall - lastWallTime;
			if( hostDelta > 0.0 && wallDelta >= 0.0005 )
			{
				const double ratio = hostDelta / wallDelta;
				if( ratio > 0.1 && ratio < 10.0 )
					++secondsVotes;
				else if( ratio > 100.0 && ratio < 10000.0 )
					++millisVotes;
				if( secondsVotes >= kClockVotes || millisVotes >= kClockVotes )
					clockScale = millisVotes > secondsVotes ? 0.001 : 1.0;
			}
		}
		lastRawTime  = hostTime;
		lastWallTime = wall;

		//Until the unit is settled, run on the wall clock: wrong in origin,
		//right in rate. The frame the unit is settled on hands over, below.
		if( clockScale != 0.0 )
			scaled = useFloat ? static_cast< double >( static_cast< float >( hostTime ) * static_cast< float >( clockScale ) )
			                  : hostTime * clockScale;
	}

	if( !started )
	{
		started    = true;
		anchor     = scaled;
		offset     = 0.0;
		now        = 0.0;
		lastScaled = scaled;
		return;
	}

	if( voting && clockScale != 0.0 )
	{
		//The hand-over from the wall clock to the host's. This frame steps by
		//its own time on the clock that was running -- the wall's -- and the
		//host's clock is the origin from here. A step taken ACROSS the two
		//clocks (the host's reading minus the wall's last) is the difference
		//of two unrelated origins: believed whenever it fell inside half a
		//second, which threw a swinging lamp up to half a second on, and a
		//jump otherwise, which re-primed the detector and dropped a hit
		//landing on that frame. `rptest --handover`.
		const double step = wall - lastScaled;
		if( step < 0.0 || step > kMaxFrameSeconds )
		{
			jumped = true;
			now += kNominalFrameSeconds;
		}
		else
			now += step;
		offset     = now;
		anchor     = scaled;
		lastScaled = scaled;
		return;
	}

	const double delta = scaled - lastScaled;
	if( delta < 0.0 || delta > kMaxFrameSeconds )
	{
		//A scrub, a loop, a stall, or the unit being decided. Step on by one
		//nominal frame and measure from here.
		jumped = true;
		offset = now + kNominalFrameSeconds;
		anchor = scaled;
		now    = offset;
	}
	else if( useFloat )
		now = static_cast< double >( static_cast< float >( offset ) + ( static_cast< float >( scaled ) - static_cast< float >( anchor ) ) );
	else
		//Origin and offset rather than a running sum of deltas: the sum
		//would carry every delta's rounding forever, this carries one.
		now = offset + ( scaled - anchor );

	lastScaled = scaled;
}

void Clock::Reset()
{
	started    = false;
	lastScaled = -1.0;
	anchor     = 0.0;
	offset     = 0.0;
	now        = 0.0;
	jumped     = false;
	repeatRun  = 0;
	//clockScale survives: the host has not changed.
}

} // namespace repousse
