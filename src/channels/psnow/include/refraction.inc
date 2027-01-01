// A crystal whose refraction changes little by little

#if defined _refraction_included
	#endinput
#endif
#define _refraction_included

public Float:flCrystalRff0; // the last values
public Float:flCrystalRff1;
public Float:flCrystalTime; // in ms
public Float:flCrystalDelay;

// The refraction of a crystal goes from 0.0 to rff0 and rff1
/* @line 36 */
stock anim_refraction(obj, rff0, rff1, Float:time, delay)
{
	AttachScript(obj, "AnimRefractionMain");
	SetPubVar(obj, "flCrystalRff0", rff0);
	SetPubVar(obj, "flCrystalRff1", rff1);
	SetPubVar(obj, "flCrystalTime", time);
	SetPubVar(obj, "flCrystalDelay", delay);
	SendMessage(obj, TAG("ACTV"), 0, 0, 0, 0);
}

// The script of that animation: it stays on the crystal
/* @line 53 */
public AnimRefractionMain()
{
	new msg;
	while(!RecvMessage(msg)) { // "ACTV"
		sleep;
	}
	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, flCrystalTime, flCrystalDelay, ANIM_FUNC_LINEAR);

	new Float:t;
	while(AnimDoTimer(timer, ANIM_TIMER) < 0.97)
	{
		t = AnimDoTimer(timer, ANIM_TIMER);
		SetOptionF(Self(), TAG("RFF0"), flCrystalRff0 * t);
		SetOptionF(Self(), TAG("RFF1"), flCrystalRff1 * t);
		sleep;
	}
	SetOptionF(Self(), TAG("RFF0"), flCrystalRff0);
	SetOptionF(Self(), TAG("RFF1"), flCrystalRff1);
	Destroy(timer);
}
