/*
 * Scene facade: the gm_graph of the scene and its accumulation buffers.
 */

#ifndef ASAP_SCENEFACADE_H
#define ASAP_SCENEFACADE_H

class gm_graph;

void SceneInit(gm_graph &graph);
void SceneRun(gm_graph &graph);
void SceneTerminate(gm_graph &graph);
void *SceneGetDefaultPltmFontID();
/* The handles of the four color buffers: 320x224, 256x256, 128x128 and 64x64. */
int *SceneGetAccumlationBuffer();
gm_graph *SceneGetGraph();

#endif
