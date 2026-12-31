/*
 * Scene facade: free functions that create and give access to the shared buffers of the scene.
 */

#include "programs/bn_asap/gfx/gm_graph.h"
#include "programs/bn_asap/scene/scenefacade.h"

static int g_accumBuffer[4]; /* see SceneGetAccumlationBuffer */
static gm_graph *s_graph;
static void *s_pltmFontID = 0;

void SceneInit(gm_graph &graph)
{
	g_accumBuffer[0] = graph.CreateColorBuffer(320, 224);
	g_accumBuffer[1] = graph.CreateColorBuffer(256, 256);
	g_accumBuffer[2] = graph.CreateColorBuffer(128, 128);
	g_accumBuffer[3] = graph.CreateColorBuffer(64, 64);
	gmInitSinTable();
	s_graph = &graph;
}

/* Empty: the caller draws the scene itself. */
void SceneRun(gm_graph &graph)
{}

/* NOTE: bug: frees only three of the four buffers, g_accumBuffer[3] stays until tmShutdown */
void SceneTerminate(gm_graph &graph)
{
	graph.DeleteColorBuffer(g_accumBuffer[0]);
	graph.DeleteColorBuffer(g_accumBuffer[1]);
	graph.DeleteColorBuffer(g_accumBuffer[2]);
}

void *SceneGetDefaultPltmFontID()
{
	return s_pltmFontID;
}

int *SceneGetAccumlationBuffer()
{
	return g_accumBuffer;
}

gm_graph *SceneGetGraph()
{
	return s_graph;
}
