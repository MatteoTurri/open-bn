// chg_scale.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=7
// A cube of the ring grows when the cursor goes over it

#include <bn>

public Float:delay;
public flg_itm; // the cube of the item, that stays up

/* @line 14 */
public main()
{
	new Float:time = 200.0;
	new msg, a;


	AnimScale(Self(), 1.0, 4.0, 1.0, time, delay, ANIM_FUNC_LINEAR);

	// The others go back
	if(0 == flg_itm) {
		while(AnimGetState(Self(), ANIM_SCALE)) {
			if(RecvMessage(msg, a)) {
				if(msg == TAG("ONOF") && a == TAG("OFF")) { // never sent
					Abort(Self());
				}
			}
			sleep;
		}
		AnimScale(Self(), 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
	}

	Abort(Self());
}
