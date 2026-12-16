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
struct SDL_Renderer;
void Net_MapWindow(struct SDL_Renderer *renderer);
void Net_Start(struct ScreenShape *s, const void *rom, size_t size);
void Net_Place(struct ScreenShape *s, int w, int h);
bool Net_CanCatchUp(void);
bool Net_Command(unsigned cmd);
uint32_t Net_Input(uint32_t inputs, uint8_t apu);
void Net_AfterFrame(void);
void Net_Close(void);
void Coop_Digest(void (*add)(const void *, size_t));
#else
#define net_active false
#define net_guest false
#define net_apu 0
#define Net_Arg(argc, argv) 0
#define Net_Config() ((void)0)
#define Net_Assets(data, size) ((void)0)
#define Net_MapWindow(renderer) ((void)0)
#define Net_Start(s, rom, size) ((void)0)
#define Net_Place(s, w, h) ((void)0)
#define Net_CanCatchUp() true
#define Net_Command(cmd) true
#define Net_Input(inputs, apu) (inputs)
#define Net_AfterFrame() ((void)0)
#define Net_Close() ((void)0)
#endif
