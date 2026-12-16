#ifndef COOP_H_
#define COOP_H_
#include "types.h"
struct Ppu;
extern bool g_coop_enabled;
bool Coop_Frame(void);
void Coop_Camera(void);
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
int Coop_Puff(void);
#endif
