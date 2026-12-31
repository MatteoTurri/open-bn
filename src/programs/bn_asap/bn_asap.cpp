/*
 * bn_asap: the animation shown while PSBBN starts. A child process draws a 12-hour clock of photons until
 * a signal ends it, or for RUN_FRAMES, then fades it out; the parent returns when the child has started.
 * If TRANSITION_FILE appears meanwhile, the picture of the message whose number it holds is shown until the
 * user dismisses it; nothing in PSBBN writes that file.
 */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <iostream.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/resource.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#include "fw/dmem.h"
#include "programs/bn_asap/fw/fw.h"
#include "programs/bn_asap/fw/fw_ev.h"
#include "programs/bn_asap/fw/fw_gsdev.h"
#include "programs/bn_asap/fw/fw_pk.h"
#include "fw/gsbuf.h"
#include "programs/bn_asap/gfx/tm.h"
#include "programs/bn_asap/lib/mymalloc.h"
#include "programs/bn_asap/bn_asap.h"
#include "programs/bn_asap/input/mypad.h"
#include "programs/bn_asap/options.h"
#include "programs/bn_asap/readtim2.h"
#include "programs/bn_asap/scene/optid_asap.h"
#include "programs/bn_asap/gfx/gm_graph.h"
#include "programs/bn_asap/scene/camera.h"
#include "programs/bn_asap/scene/defocus.h"
#include "programs/bn_asap/scene/photon2.h"
#include "programs/bn_asap/scene/plane.h"
#include "programs/bn_asap/scene/scene.h"
#include "programs/bn_asap/scene/scenefacade.h"

#define PID_FILE "/var/run/bn_asap.pid"
#define SYSCONF_DIR "/opt0/bn/sysconf"
/* The number of the message to show, a binary int. */
#define TRANSITION_FILE SYSCONF_DIR "/transitionxga.dat"

#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 448

#define PHOTON_TEXTURE_SIZE 64
#define PHOTON_TRAIL_LENGTH 59

#define PACKET_BUFFER_SIZE 0x8000
#define PACKET_HEAP_SIZE 0x20000

/* Pauses of the loops that wait for something. */
#define POLL_USEC 10000
#define FILE_POLL_USEC 500000

#define MAIN_PRIORITY 98 /* SCHED_FIFO */
#define MIN_THREAD_STACK 8192

/* The GS memory in blocks of 256 bytes; the textures go after the room of three screens of 32 bits. */
#define GS_MEMORY_BLOCKS 16384
#define SCREEN_BLOCKS (SCREEN_WIDTH * SCREEN_HEIGHT * 4 / 256)

/* Buttons that dismiss the message, both held. */
#define DISMISS_BUTTONS (PAD_START | PAD_R2)

/* Phases of MainLoop. */
enum {
	PHASE_FADE_IN,
	PHASE_FADED_IN,
	PHASE_RUN,      /* until quitRequested, or for RUN_FRAMES */
	PHASE_QUIT,
	PHASE_LEAVE,    /* the first photon starts to leave the clock */
	PHASE_FADE_OUT, /* until the photons are transparent */
	PHASE_END
};

#define RUN_FRAMES (180 * 60)
#define LEAVE_FRAMES 60

/* Change of the opacity of the photons in a frame. */
#define FADE_IN_STEP 0.01f
#define FADE_OUT_STEP 0.0119

/* Distance of the photons from the center of the clock, see Photon2::SetSpeed. */
#define PHOTON_SPEED 0.25f
#define PHOTON_SPEED_QUIT 3.0f

#define CAMERA_Z 1.5f

/* The message is under the center; it moves away from the camera when it appears and when it leaves. */
#define MESSAGE_Y -0.22f
#define MESSAGE_Z_HIDDEN 0.8f
#define MESSAGE_Z_SHOWN 0.7f
#define MESSAGE_Z_GONE 0.6f

/* Fractions of the distance to the target that the message covers in a frame. */
#define MESSAGE_MOVE_RATE 0.1f
#define MESSAGE_FADE_RATE 0.05f

/* Change of fadeLevel in a frame. */
#define FADE_LEVEL_STEP 0.03f

static int Init(void);
static int InitSystem(void);
static int InitGraph(void);
static void InitScene(void);
static void MainLoop(void);
static void Terminate(void);
static void WaitVSync(void);
static void DrawFrame(void);
static int RemoveTransitionFile(void);
static void SetSignalHandlers(void);
static void *SignalThread(void *arg);
static void *PidFileThread(void *arg);
static void *TransitionWatchThread(void *arg);
static void *MessageLoadThread(void *arg);
static void TrimRight(char *str);

static int pidFileCreated = 0;
static int quitRequested = 0;
static int transitionRequested = 0;
static int dismissRequested = 0;
static int messageLoaded = 0;
static void *messageData = NULL;
static int mainPid = 0;
static int signalThreadPid = 0;
static int terminating = 0;
static int messageNo = -1;
static int messageTexture = -1;
static int leaveCount = 0;
static unsigned int photonImage[PHOTON_TEXTURE_SIZE * PHOTON_TEXTURE_SIZE] = {
#include "../../../assets/programs/bn_asap/photon_disc.inc"
};
static unsigned int photonBlurImage[PHOTON_TEXTURE_SIZE * PHOTON_TEXTURE_SIZE] = {
#include "../../../assets/programs/bn_asap/photon_glow.inc"
};
int autoIncInterval = 1000000;
int autoIncValue = 10;
int overRunCount = 0;
static int unusedCount = 0; /* unused, but part of the layout */
int overRunLimitValue = 0;
char *tableFilename = NULL;
static int *childStarted = NULL; /* in the shared memory `shmId` */
static int shmId = -1;
static int signalThreadStarted = 0;
int helpFlag = 0;
int VerboseFlag = 0;
static int unusedFlag = 0; /* unused, but part of the layout */
int DebugFlag = 0;
int versionFlag = 0;
char *outFilename = NULL;
char *pSrcFilename = NULL;
char *tmpFilename = NULL;
int showDefaultFlag = 0;
static float fadeLevel = 0.0f; /* follows transitionRequested; nothing reads it */
static float photonAlpha = 0.0f;
static float defaultPhotonSpeed = PHOTON_SPEED;

static gm_graph graph;
int texman;
static pthread_t signalThread;
static pthread_t pidFileThread;
static pthread_t transitionWatchThread;
static pthread_t messageLoadThread;
static pthread_cond_t terminateCond;
static pthread_cond_t transitionCond;
static pthread_mutex_t terminateMutex;
static pthread_mutex_t transitionMutex;
static myPad *pad;
static void *packetBuffer;
static void *packetHeap;
static int frameCount; /* unused, but part of the layout */
static Scene *scene;
static Camera *cameras[1];
static Plane *messagePlane;
static Photon2 *photon;
static Defocus *defocus;
static float messageZTarget;
static float messageZ;
static float messageAlphaTarget;
static float messageAlpha;
static int photonTextures[2];

int main(int argc, char **argv)
{
	int hasLimit = 1;
	char *progName;
	struct rlimit limit;
	unsigned int i;

	cout.setf(ios::fixed);
	if (!Option(argc, argv))
		helpFlag = 1;
	if ((progName = strrchr(argv[0], DIR_SEPARATOR)) != NULL)
		progName++;
	else
		progName = argv[0];
	if (showDefaultFlag)
		ShowDefault(progName);
	if (helpFlag)
		Usage(progName);
	if (pSrcFilename != NULL)
		TrimRight(pSrcFilename);
	if (outFilename != NULL)
		TrimRight(outFilename);
	if (getrlimit(RLIMIT_NOFILE, &limit) < 0)
		hasLimit = 0;

	shmId = shmget(IPC_PRIVATE, sizeof(int), 0666);
	if (shmId == -1)
		exit(-1);
	childStarted = (int *)shmat(shmId, NULL, 0);
	if (childStarted == (int *)-1)
		exit(-1);
	*childStarted = 0;

	if (fork() == 0) {
		setsid();
		if (!hasLimit)
			limit.rlim_max = 3;
		if (limit.rlim_max == RLIM_INFINITY)
			limit.rlim_max = 1024;
		for (i = 0; i < limit.rlim_max; i++)
			close(i);
		errno = 0;
		open("/dev/null", O_RDWR);
		dup(0);
		dup(0);
		if (!Init()) {
			Terminate();
			*childStarted = 1;
			return 1;
		}
		while (!signalThreadStarted)
			usleep(POLL_USEC);
		*childStarted = 1;
		MainLoop();
		Terminate();
		return 0;
	} else {
		while (*childStarted == 0)
			usleep(POLL_USEC);
	}
	return 0;
}

static void CameraCallback(Object *object, void *callData, void *userData)
{}

static void InitScene(void)
{
	vec4 target(0.0f, 0.0f, 0.0f, 1.0f);

	scene = new Scene();
	cameras[0] = new Camera(scene);
	cameras[0]->SetPos(0.0f, 0.0f, CAMERA_Z, NULL);
	cameras[0]->LookAt(target, vec4(0.0f, 0.0f, 0.0f, LOOKAT_GLOBAL_Y));
	cameras[0]->SetCallback(Object::CALLBACK_DELETE, CameraCallback, NULL);

	{
		struct timeval tv;
		int minutes;

		struct timezone tz;
		struct timezone tz2;

		gettimeofday(&tv, &tz);
		srand(tv.tv_sec);
		photon = new Photon2(scene, PHOTON_MAX, PHOTON_TRAIL_LENGTH);
		photon->SetPos(0.0f, 0.0f, 0.0f, NULL);
		photon->SetColor(1.0f, 1.0f, 1.0f, 0.0f);
		photon->SetOption(OPT_TEX, photonTextures[0]);
		photon->SetOption(OPT_BTEX, photonTextures[1]);
		gettimeofday(&tv, &tz2);
		/* The time in Japan, 9 hours after UTC */
		minutes = tv.tv_sec / 60;
		photon->SetTime((minutes + 9 * 60) / 60 % 12, (minutes - 60) % 60 /* redundant as written */,
		    tv.tv_sec % 60, tv.tv_usec);
	}

	defocus = new Defocus(cameras[0]);
	defocus->SetPos(0.0f, 0.0f, 0.7f, NULL);
	defocus->SetColor(vec4(1.08f, 1.08f, 1.08f, 0.4f));
	defocus->LookAt(cameras[0], vec4(0.0f, 0.0f, 0.0f, 0.0f), NULL, vec4(0.0f, 0.0f, 0.0f, 0.0f));
	defocus->SetOption(OPT_LEVL, DEFOCUS_MAX_LEVEL);

	messageAlpha = 0.0f;
	messageAlphaTarget = 0.0f;
	messageZ = MESSAGE_Z_HIDDEN;
	messageZTarget = MESSAGE_Z_HIDDEN;
	messagePlane = new Plane(scene);
	messagePlane->SetScale(1.0f, 0.25f, 1.0f);
	messagePlane->SetPos(0.0f, MESSAGE_Y, messageZ, NULL);
	messagePlane->SetColor(1.0f, 1.0f, 1.0f, messageAlpha);
	messagePlane->SetOption(OPT_ALPH, GM_BLEND_ALPHA);
	messagePlane->SetOption(OPT_ZSRT, ZSORT_OVERLAY);
	messagePlane->SetOption(OPT_FDEG, 0);
	messagePlane->SetOption(OPT_LIGT, 1);
}

static int Init(void)
{
	if (!InitSystem())
		return 0;
	return InitGraph() != 0;
}

static int InitSystem(void)
{
	static struct sched_param schedParam;
	struct TmInitInfo initInfo;
	pthread_attr_t attr;
	size_t stackSize;
	struct sched_param param;
	int priority;

	mainPid = getpid();
	schedParam.sched_priority = MAIN_PRIORITY;
	sched_setscheduler(mainPid, SCHED_FIFO, &schedParam);

	DMemInit();
	packetBuffer = DMemAlloc(PACKET_BUFFER_SIZE);
	fwPkInitChainBuf(packetBuffer, PACKET_BUFFER_SIZE, 1);
	fwEvStartThread();
	fwEvRegistHandle(PS2EV_N_VBSTART, 0, 0);
	fwEvRegistHandle(PS2EV_N_FINISH, 0, 0);
	fwGsInitAll(FW_GS_NTSC_FIELD);
	GsBufInit(GSBUF_640x448);
	fwEvRegistCbfunc(PS2EV_N_VBSTART, (int)fwGsFlipRegDBuf_cb);
	fwGsStartDisplay(fbuf0, fbuf1, 1);

	packetHeap = DMemAlloc(PACKET_HEAP_SIZE);
	memset(packetHeap, 0, PACKET_HEAP_SIZE);
	myMalloc_InitHeap(packetHeap, PACKET_HEAP_SIZE);
	initInfo.allocFn = myMalloc_Malloc;
	initInfo.freeFn = myMalloc_Free;
	tmInitialize(&initInfo);
	texman = tmCreateManager(3 * SCREEN_BLOCKS, GS_MEMORY_BLOCKS);

	pthread_attr_init(&attr);
	priority = sched_get_priority_min(SCHED_RR);
	pthread_attr_getstacksize(&attr, &stackSize);
	param.sched_priority = priority;
	pthread_attr_setschedparam(&attr, &param);
	if (stackSize < MIN_THREAD_STACK)
		pthread_attr_setstacksize(&attr, MIN_THREAD_STACK);
	pthread_mutex_init(&terminateMutex, NULL);
	pthread_mutex_init(&transitionMutex, NULL);
	pthread_cond_init(&transitionCond, NULL);
	pthread_cond_init(&terminateCond, NULL);
	pthread_create(&signalThread, &attr, SignalThread, NULL);
	pthread_create(&pidFileThread, &attr, PidFileThread, NULL);
	pthread_create(&transitionWatchThread, &attr, TransitionWatchThread, NULL);
	pthread_create(&messageLoadThread, &attr, MessageLoadThread, NULL);

	myPad::Init();
	pad = new myPad(0, 0);
	return 1;
}

static int InitGraph(void)
{
	myMalloc_Malloc(0x100000); /* redundant as written */
	if (!graph.Init(0, 0))
		return 0;
	graph.SetWindow(FW_GS_ORIGIN - SCREEN_WIDTH / 2, FW_GS_ORIGIN - SCREEN_HEIGHT / 2, SCREEN_WIDTH, SCREEN_HEIGHT,
	    GM_DEPTH_MAX, 0.0f);
	graph.SetTextureManager(texman);
	SceneInit(graph);
	frameCount = 0;
	photonTextures[0] = tmCreateTexture(texman, PHOTON_TEXTURE_SIZE, PHOTON_TEXTURE_SIZE, PS2_GS_PSMCT32);
	tmUpdateTexture(photonTextures[0], PHOTON_TEXTURE_SIZE, PHOTON_TEXTURE_SIZE, PS2_GS_PSMCT32, photonImage);
	photonTextures[1] = tmCreateTexture(texman, PHOTON_TEXTURE_SIZE, PHOTON_TEXTURE_SIZE, PS2_GS_PSMCT32);
	tmUpdateTexture(photonTextures[1], PHOTON_TEXTURE_SIZE, PHOTON_TEXTURE_SIZE, PS2_GS_PSMCT32, photonBlurImage);
	InitScene();
	return 1;
}

static void Terminate(void)
{
	void *result;

	pthread_mutex_lock(&terminateMutex);
	terminating = 1;
	pthread_cond_signal(&terminateCond);
	pthread_mutex_unlock(&terminateMutex);
	pthread_join(signalThread, &result);
	pthread_join(pidFileThread, &result);
	pthread_join(transitionWatchThread, &result);
	pthread_cond_signal(&transitionCond);
	pthread_mutex_unlock(
	    &transitionMutex); /* locked by TransitionWatchThread, which leaves it locked when it quits */
	pthread_join(messageLoadThread, &result);

	fwGsRegistDBuf(-1, -1, 1);
	fwPkSyncV();
	fwEvReleaseCbfunc(PS2EV_N_VBSTART, (int)fwGsFlipRegDBuf_cb);
	fwEvReleaseHandle(PS2EV_N_VBSTART);
	fwEvReleaseHandle(PS2EV_N_FINISH);

	delete scene;
	scene = NULL;
	SceneTerminate(graph);
	graph.Term();
	tmShutdown();
	fwEvFinishThread();
	fwGsReleaseAll2();
	DMemFree(packetHeap);
	DMemFree(packetBuffer);
	DMemFinish();

	if (messageData != NULL) {
		free(messageData);
		messageData = NULL;
	}
	if (pidFileCreated)
		unlink(PID_FILE);
	if (childStarted != NULL)
		shmdt(childStarted);
	if (shmId >= 0)
		shmctl(shmId, IPC_RMID, NULL);
}

static inline void DrawCamera(Camera *camera, const vec4 &background, int x, int y, int width, int height)
{
	if (graph.IsInitialized()) {
		camera->SetBGColor(background);
		camera->SetViewport(x, y, width, height);
		scene->RefCamera(camera);
		scene->DrawScene(graph);
	}
}

static void MainLoop(void)
{
	static float photonSpeed; /* NOTE: bug: read only in PHASE_FADE_IN, so PHOTON_SPEED_QUIT has no effect */
	int framesLeft = RUN_FRAMES;
	int phase = PHASE_FADE_IN;
	int done = 0;

	photonSpeed = defaultPhotonSpeed;
	do {
		framesLeft--;
		if (messageLoaded) {
			messageLoaded = 0;
			messageZTarget = MESSAGE_Z_SHOWN;
			messageAlphaTarget = 1.0f;
			messageTexture = Tim2_GetTexID(messageData);
			messagePlane->SetOption(OPT_TEX, messageTexture);
			free(messageData);
			messageData = NULL;
		}
		messageZ += (messageZTarget - messageZ) * MESSAGE_MOVE_RATE;
		messageAlpha += (messageAlphaTarget - messageAlpha) * MESSAGE_FADE_RATE;
		messagePlane->SetPos(0.0f, MESSAGE_Y, messageZ, NULL);
		messagePlane->SetColor(1.0f, 1.0f, 1.0f, messageAlpha);

		switch (phase) {
		case PHASE_FADE_IN:
			photon->SetColor(1.0f, 1.0f, 1.0f, photonAlpha);
			photon->SetSpeed(photonSpeed);
			photonAlpha += FADE_IN_STEP;
			if (photonAlpha >= 1.0f) {
				photonAlpha = 1.0f;
				phase++;
			}
			break;
		case PHASE_FADED_IN:
			photon->SetColor(1.0f, 1.0f, 1.0f, photonAlpha);
			phase++;
			break;
		case PHASE_RUN:
			if (quitRequested) {
				phase = PHASE_QUIT;
				messageAlphaTarget = 0.0f;
				photonSpeed = PHOTON_SPEED_QUIT;
				messageZTarget = MESSAGE_Z_GONE;
			} else if (framesLeft < 0) {
				phase = PHASE_QUIT;
				quitRequested = 1;
				messageAlphaTarget = 0.0f;
				photonSpeed = PHOTON_SPEED_QUIT;
				messageZTarget = MESSAGE_Z_GONE;
			}
			break;
		case PHASE_QUIT:
			leaveCount = LEAVE_FRAMES;
			phase++;
			break;
		case PHASE_LEAVE:
			photon->SetPhase(PHOTON_LEAVE, 1);
			if (--leaveCount < 0)
				phase++;
			break;
		case PHASE_FADE_OUT:
			photon->SetColor(1.0f, 1.0f, 1.0f, photonAlpha);
			photonAlpha -= FADE_OUT_STEP;
			if (photonAlpha <= 0.0f) {
				photonAlpha = 0.0f;
				if (photon->GetNumInAnimationPhoton() == 0)
					phase++;
			}
			break;
		case PHASE_END:
			done = 1;
			photon->SetColor(1.0f, 1.0f, 1.0f, photonAlpha);
			break;
		}

		WaitVSync();
		pad->GetData();
		if (!dismissRequested) {
			if ((pad->GetButtons() & DISMISS_BUTTONS) == DISMISS_BUTTONS)
				dismissRequested = 1;
		}
		if (dismissRequested && transitionRequested) {
			if (RemoveTransitionFile() == 0) {
				transitionRequested = 0;
				dismissRequested = 0;
				messageAlphaTarget = 0.0f;
				messageZTarget = MESSAGE_Z_GONE;
			}
		}
		if (transitionRequested)
			fadeLevel -= FADE_LEVEL_STEP;
		else
			fadeLevel += FADE_LEVEL_STEP;

		scene->UpdateScene(graph);
		vec4 background(0.0f, 0.0f, 0.1f, 1.0f);
		DrawCamera(cameras[0], background, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
		graph.SwapBuffers();
		DrawFrame();
	} while (!done);
}

static void WaitVSync(void)
{
	fwPkSyncV();
}

static void DrawFrame(void)
{
	fwPkWaitDma();
	SceneRun(graph);
}

static int RemoveTransitionFile(void)
{
	chmod(TRANSITION_FILE, 0222);
	return unlink(TRANSITION_FILE);
}

static void OnSigUsr1(int sig)
{
	signal(sig, SIG_IGN);
	signal(sig, OnSigUsr1);
}

static void OnSigUsr2(int sig)
{
	signal(sig, SIG_IGN);
	signal(sig, OnSigUsr2);
	quitRequested = 1;
}

static void OnSigQuit(int sig)
{
	signal(sig, SIG_IGN);
	signal(sig, OnSigQuit);
}

static void OnSigInt(int sig)
{
	signal(sig, SIG_IGN);
	signal(sig, OnSigInt);
}

static void OnSigAbrt(int sig)
{
	signal(sig, SIG_IGN);
	signal(sig, OnSigAbrt);
	quitRequested = 1;
}

static void OnSigAlrm(int sig)
{
	signal(sig, SIG_IGN);
	signal(sig, OnSigAlrm);
	quitRequested = 1;
}

static void OnSigTstp(int sig)
{
	signal(sig, SIG_IGN);
	signal(sig, OnSigTstp);
}

static void OnSigTerm(int sig)
{
	signal(sig, SIG_IGN);
	signal(sig, OnSigTerm);
	quitRequested = 1;
}

/* Signals that the parent ignored stay ignored. */
static void SetSignalHandlers(void)
{
	if (signal(SIGUSR1, SIG_IGN) != SIG_IGN)
		signal(SIGUSR1, OnSigUsr1);
	if (signal(SIGUSR2, SIG_IGN) != SIG_IGN)
		signal(SIGUSR2, OnSigUsr2);
	if (signal(SIGQUIT, SIG_IGN) != SIG_IGN)
		signal(SIGQUIT, OnSigQuit);
	if (signal(SIGINT, SIG_IGN) != SIG_IGN)
		signal(SIGINT, OnSigInt);
	if (signal(SIGABRT, SIG_IGN) != SIG_IGN)
		signal(SIGABRT, OnSigAbrt);
	if (signal(SIGALRM, SIG_IGN) != SIG_IGN)
		signal(SIGALRM, OnSigAlrm);
	if (signal(SIGTSTP, SIG_IGN) != SIG_IGN)
		signal(SIGTSTP, OnSigTstp);
	if (signal(SIGTERM, SIG_IGN) != SIG_IGN)
		signal(SIGTERM, OnSigTerm);
}

/* The thread that receives the signals sent to the pid in PID_FILE. */
static void *SignalThread(void *arg)
{
	signalThreadPid = getpid();
	SetSignalHandlers();
	signalThreadStarted = 1;
	pthread_mutex_lock(&terminateMutex);
	while (!terminating)
		pthread_cond_wait(&terminateCond, &terminateMutex);
	pthread_mutex_unlock(&terminateMutex);
	return NULL;
}

/* Writes PID_FILE, retrying until the file system can be written. */
static void *PidFileThread(void *arg)
{
	char text[128];
	FILE *fp;
	size_t length;

	while (signalThreadPid == 0)
		usleep(POLL_USEC);
	sprintf(text, "%d", signalThreadPid);
	length = strlen(text);
	while (!quitRequested) {
		chmod(PID_FILE, 0222);
		fp = fopen(PID_FILE, "w");
		if (fp != NULL) {
			if (fwrite(text, 1, length, fp) == length) {
				fclose(fp);
				pidFileCreated = 1;
				return NULL;
			}
			fclose(fp);
		}
		usleep(FILE_POLL_USEC);
	}
	return (void *)1;
}

/* Waits for TRANSITION_FILE and reads the message number. */
static void *TransitionWatchThread(void *arg)
{
	FILE *fp;

	pthread_mutex_lock(&transitionMutex);
	while (!quitRequested) {
		fp = fopen(TRANSITION_FILE, "r");
		if (fp != NULL) {
			if (fread(&messageNo, sizeof(messageNo), 1, fp) == 1) {
				fclose(fp);
				transitionRequested = 1;
				pthread_cond_signal(&transitionCond);
				pthread_mutex_unlock(&transitionMutex);
				return NULL;
			}
			fclose(fp);
		}
		usleep(FILE_POLL_USEC);
	}
	return (void *)1;
}

/* Loads the picture of message `messageNo`. */
static void *MessageLoadThread(void *arg)
{
	char path[256];
	FILE *fp;
	size_t size;

	while (!transitionRequested && !quitRequested) {
		pthread_cond_wait(&transitionCond,
		    &transitionMutex); /* NOTE: bug: waits without holding transitionMutex */
		pthread_mutex_unlock(&transitionMutex);
	}
	if (quitRequested)
		return NULL;
	sprintf(path, "%s/%s%4.4d%s", SYSCONF_DIR, "TransitionMsg.", messageNo, ".tm2");
	fp = fopen(path, "r");
	if (fp != NULL && fseek(fp, 0, SEEK_END) != -1) {
		size = ftell(fp);
		if (size != 0 && fseek(fp, 0, SEEK_SET) != -1) {
			messageData = malloc(size);
			if (messageData != NULL && size == fread(messageData, 1, size, fp)) {
				fclose(fp);
				messageLoaded = 1;
				return NULL;
			}
		}
	}
	if (fp != NULL)
		fclose(fp);
	return (void *)1;
}

static void TrimRight(char *str)
{
	int i;

	if (str == NULL)
		return;
	i = strlen(str);
	str += i;
	while (--i != -1 && isspace(str[-1]))
		str--;
	*str = '\0';
}
