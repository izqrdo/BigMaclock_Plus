#ifndef TEST_CLASSIC_MAC_STUBS_H
#define TEST_CLASSIC_MAC_STUBS_H

#include <stddef.h>

typedef int OSErr;
typedef int OSStatus;
typedef long OTResult;
typedef unsigned OTFlags;
typedef char **Handle;
typedef void *EndpointRef;
typedef int ProcessSerialNumber;
typedef struct { short vRefNum; long parID; } FSSpec;
typedef struct { long processInfoLength; FSSpec *processAppSpec; } ProcessInfoRec;
typedef struct { char name[256]; } DNSAddress;
typedef struct { struct { unsigned char *buf; size_t len, maxlen; } addr; } TCall;

#define kTCPName "tcp"
enum { noErr = 0, fnfErr = -43, eofErr = -39, fsRdPerm = 1,
       kOTNoDataErr = -3162, kOTFlowErr = -3160, kOTLookErr = -3158,
       T_GODATA = 64, T_ORDREL = 128 };

unsigned long TickCount(void);
OSErr GetCurrentProcess(ProcessSerialNumber *p);
OSErr GetProcessInformation(const ProcessSerialNumber *p, ProcessInfoRec *i);
OSErr FSMakeFSSpec(short v, long id, const unsigned char *name, FSSpec *out);
OSErr FSpOpenDF(const FSSpec *spec, char mode, short *ref);
OSErr FSRead(short ref, long *count, void *out);
OSErr FSClose(short ref);
Handle Get1Resource(unsigned kind, short id);
long GetHandleSize(Handle resource);
void ReleaseResource(Handle resource);
OSStatus InitOpenTransport(void);
void CloseOpenTransport(void);
OSStatus OTCloseProvider(EndpointRef ep);
void *OTCreateConfiguration(const char *name);
EndpointRef OTOpenEndpoint(void *conf, unsigned flags, void *info, OSStatus *err);
OSStatus OTBind(EndpointRef ep, void *snd, void *rcv);
OSStatus OTSetNonBlocking(EndpointRef ep);
size_t OTInitDNSAddress(DNSAddress *addr, const char *text);
OSStatus OTConnect(EndpointRef ep, TCall *snd, TCall *rcv);
OSStatus OTRcvConnect(EndpointRef ep, TCall *call);
OTResult OTSnd(EndpointRef ep, const void *buf, size_t count, OTFlags flags);
OTResult OTRcv(EndpointRef ep, void *buf, size_t count, OTFlags *flags);
OTResult OTLook(EndpointRef ep);
OSStatus OTRcvOrderlyDisconnect(EndpointRef ep);
OSStatus OTSndOrderlyDisconnect(EndpointRef ep);

#endif
