#ifndef COOP_H_
#define COOP_H_
#include "types.h"
struct Ppu;
extern bool g_coop_enabled, g_coop_warp, g_coop_markers;
bool Coop_InsidePipe(int x, int y);
bool Coop_Falling(void);
void Coop_World(void);
void Coop_Score(uint8 k, uint8 amount);
bool Coop_Frame(void);
void Coop_Camera(void);
void Coop_DropIn(bool join);
typedef struct { int x, y; } CoopView;
CoopView Coop_View(int seat);
bool Coop_WideBoundary(void);
void Coop_PrepareDraw(void);
bool Coop_Waiting(void);
bool Coop_PartnerWaiting(void);
void Coop_PlayerTurns(void);
void Coop_Sprite(uint8 k);
bool Coop_Down(void);
void Coop_Capture(void);
bool Coop_PartnerRiding(void);
void Coop_Probe(unsigned tick, int x, int y, int power, int reserve, int riding);
void Coop_Render(struct Ppu *ppu, uint8 *buf, int pitch, int w, int h, int x, int y);
bool Coop_Active(void);
int Coop_Reserve(void);
int Coop_Bubble(void);
int Coop_Power(int seat);
int Coop_FirstX(void);
int Coop_FirstY(void);
int Coop_Puff(int seat);
#endif
