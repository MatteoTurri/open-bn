// 2003-04/bottombg.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=4
// The window behind the channel (konamibg.xml): dark blue, until the message "BG" "END"

#include <bn>

/* @line 9 */
main()
{
	new plane = CreatePlane(Disp2D(0));

	SetPos(plane, 320.0, 240.0, 0.0, 0);
	SetScale(plane, 640.0, 480.0, 0.0);
	SetColor(plane, 0.0, 0.0, 0.12, 1.0);

	SetOptionI(plane, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(plane, TAG("FDEG"), 0);
	SetOptionI(plane, TAG("ZSRT"), ZSORT_NONE);
	SetOptionF(plane, TAG("ZOFS"), -200.0);


	new answer;
	// From front, or from konami in 2003-09
	do {
		wait_message(TAG("BG"), answer);
	} while(answer != TAG("END"));

	Destroy(plane);

	return;
}
