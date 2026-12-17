#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef NETPLAY
struct ScreenShape;
extern bool net_active, net_guest;
extern uint8_t net_apu;
int Net_Arg(int argc, char **argv);
void Net_Config(void);
void Net_Assets(const void *data, size_t size);
void Net_Start(struct ScreenShape *s, const void *rom, size_t size, bool (*present)(unsigned));
extern int net_extra_x, net_extra_y;
bool Net_CanCatchUp(void);
// Whether the next logic step can run without waiting for the peer (never blocks).
bool Net_StepReady(void);
bool Net_Slow(void);
unsigned Net_Link(void);
unsigned Net_Progress(void);
const char *Net_Message(void);
unsigned Net_Delay(void);
bool Net_Command(unsigned cmd);
uint32_t Net_Input(uint32_t inputs, uint8_t apu);
void Net_AfterFrame(void);
void Net_Close(void);
void Coop_State(void (*visit)(void *, size_t));
bool Net_Playing(void);
#else
#define net_active false
#define net_guest false
#define net_apu 0
#define Net_Arg(argc, argv) 0
#define Net_Config() ((void)0)
#define Net_Assets(data, size) ((void)0)
#define Net_Start(s, rom, size, present) ((void)0)
#define net_extra_x 0
#define net_extra_y 0
#define Net_Playing() false
#define Net_CanCatchUp() true
#define Net_StepReady() true
#define Net_Slow() false
#define Net_Command(cmd) true
#define Net_Input(inputs, apu) (inputs)
#define Net_AfterFrame() ((void)0)
#define Net_Close() ((void)0)
#endif
