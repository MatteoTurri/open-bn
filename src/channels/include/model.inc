/*
 * The models.
 */

native modelLoadStart(const url[], option);
native modelLoadSync();
// what is 0: the handle of the loaded model
native modelGetInfo(what, value[], maxlength);
native modelKeep(model);

native CreateMesh(parent);

// Waits for the model
/* @line 8:32 */
stock wait_model_load()
{
	for(;;) {
		new status = modelLoadSync();
		if(0 != status) { return status; }
		sleep;
	}
	return 0;
}

// Handle of the loaded model
/* @line 8:42 */
stock get_model()
{
	new info[2];
	modelGetInfo(0, info, 2);
	return info[0];
}
