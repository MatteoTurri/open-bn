/*
 * Command line options of bn_asap (options.c). The variables they set are in bn_asap.cpp.
 */

#ifndef BN_ASAP_OPTIONS_H
#define BN_ASAP_OPTIONS_H

#ifdef __cplusplus
extern "C" {
#endif

#define DIR_SEPARATOR '\\'

/* Only DebugFlag, helpFlag and showDefaultFlag have an effect. */
extern int VerboseFlag;
extern int DebugFlag;
extern char *pSrcFilename; /* -in, or the last argument that is not an option */
extern int versionFlag;
extern int helpFlag;
extern int showDefaultFlag;
extern char *tmpFilename;
extern char *outFilename;
extern char *tableFilename;
extern int autoIncInterval;
extern int autoIncValue;
extern int overRunCount;
extern int overRunLimitValue;

void Usage(const char *progName);
int Option(int argc, char **argv);
int ReadUserOptionFile(void);
void ShowDefault(const char *progName);

#ifdef __cplusplus
}
#endif

#endif
