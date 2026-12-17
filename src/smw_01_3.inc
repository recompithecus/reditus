void SprXXX_BuoyantPlatformsAndMine_Init_HorizontalTurnBlockBridgeEntry(uint8 k) {  // 01b267
  ;
}

void Spr058_VerticalRockPlatform(uint8 k) {  // 01b26c
  NormalSpritePlatformDraw(k);
  if (!flag_sprites_locked) {
    if (!spr_decrementing_table1540[k] && (++spr_table00c2[k] & 3) == 0) {
      uint8 v1 = spr_table151c[k] & 1;
      uint8 v2 = kSpr055_HorizontalCheckerboardPlatform_DATA_01B268[v1] + spr_yspeed[k];
      spr_yspeed[k] = v2;
      spr_xspeed[k] = v2;
      if (v2 == kSpr055_HorizontalCheckerboardPlatform_DATA_01B26A[v1]) {
        ++spr_table151c[k];
        spr_decrementing_table1540[k] = (spr_spriteid[k] == 85) ? 8 : 24;
      }
    }
    if (spr_spriteid[k] >= 0x57) {
      UpdateNormalSpritePosition_Y(k);
      sprites_position_disp = 0;
    } else {
      UpdateNormalSpritePosition_X(k);
    }
    spr_table1528[k] = sprites_position_disp;
    SolidSpriteBlock(k);
    SubOffscreen_Bank01_Entry2(k);
  }
}

void NormalSpritePlatformDraw(uint8 k) {  // 01b2d1
  GetDrawInfoRes drt;

  if (kNormalSpritePlatformGFXRt_DATA_01B2C3[(uint8)(spr_spriteid[k] - 85)]) {
    if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
      return;
    uint8 r0 = spr_spriteid[k] == 94;
    uint8 v1 = drt.idx;
    int8 v2 = spr_ypos_lo[k] - mirror_current_layer1_ypos;
    OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
    oam[64].ypos = v2;
    oam[66].ypos = v2;
    oam[68].ypos = v2;
    if (r0) {
      oam[70].ypos = v2;
      oam[72].ypos = v2;
    }
    int8 v4 = v2 + 16;
    oam[65].ypos = v4;
    oam[67].ypos = v4;
    if (r0) {
      oam[69].ypos = v4;
      oam[71].ypos = v4;
    }
    uint8 v5 = 8;
    if (!r0)
      v5 = 4;
    uint8 r1 = v5;
    uint8 r2 = v5 - 1;
    uint8 r3 = spr_table15f6[spr_current_slotid];
    int8 v6 = 0;
    if (spr_spriteid[spr_current_slotid] < 0x5B)
      v6 = 9;
    int8 v17 = v6;
    int8 v7 = spr_xpos_lo[spr_current_slotid] - mirror_current_layer1_xpos;
    uint8 v8 = v17;
    do {
      OamEnt *v9 = get_OamEnt(oam_buf, v1);
      v9[64].xpos = v7;
      int8 v18 = v7 + 8;
      v9[64].charnum = kNormalSpritePlatformGFXRt_DiagPlatTiles[v8];
      int8 v10 = r3 | sprites_tile_priority;
      if (r1 < r2)
        v10 |= 0x40;
      v9[64].flags = v10;
      v7 = v18;
      v1 += 4;
      ++v8;
    } while ((--r1 & 0x80) == 0);
    uint8 v11 = spr_current_slotid;
    uint8 v12 = spr_oamindex[spr_current_slotid];
    if (!r0) {
      if (spr_spriteid[spr_current_slotid] >= 0x5B) {
        OamEnt *v14 = get_OamEnt(oam_buf, v12);
        v14[68].charnum = -53;
        v14[67].charnum = -28;
      } else {
        OamEnt *v13 = get_OamEnt(oam_buf, v12);
        v13[68].charnum = -123;
        v13[67].charnum = -120;
      }
    }
    uint8 v15 = 8;
    if (!r0)
      v15 = 4;
    NormalSpritePlatformGFXRt_01B37E(v11, v15);
  } else {
    NormalSpritePlatformGFXRt_DrawFlatPlatform(k);
  }
}

void NormalSpritePlatformGFXRt_DrawFlatPlatform(uint8 k) {  // 01b2df
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  uint8 r1 = spr_table1602[k];
  int8 v2 = spr_ypos_lo[k] - mirror_current_layer1_ypos;
  OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
  oam[64].ypos = v2;
  oam[65].ypos = v2;
  oam[66].ypos = v2;
  if (r1) {
    oam[67].ypos = v2;
    oam[68].ypos = v2;
  }
  int8 v4 = spr_xpos_lo[spr_current_slotid] - mirror_current_layer1_xpos;
  oam[64].xpos = v4;
  v4 += 16;
  oam[65].xpos = v4;
  int8 v5 = v4 + 16;
  oam[66].xpos = v5;
  if (r1) {
    int8 v6 = v5 + 16;
    oam[67].xpos = v6;
    oam[68].xpos = v6 + 16;
  }
  uint8 v7 = spr_current_slotid;
  if (r1) {
    oam[64].charnum = -22;
    oam[65].charnum = -21;
    oam[66].charnum = -21;
    oam[67].charnum = -21;
    oam[68].charnum = -20;
  } else {
    oam[64].charnum = 96;
    oam[65].charnum = 97;
    oam[66].charnum = 97;
    oam[67].charnum = 97;
    oam[68].charnum = 98;
  }
  int8 v8 = spr_table15f6[v7] | sprites_tile_priority;
  oam[64].flags = v8;
  oam[65].flags = v8;
  oam[66].flags = v8;
  oam[67].flags = v8;
  oam[68].flags = v8;
  if (!r1)
    oam[66].charnum = 98;
  if (r1)
    NormalSpritePlatformGFXRt_01B37E(v7, 4);
  else
    NormalSpritePlatformGFXRt_01B37E(v7, 2);
}

void NormalSpritePlatformGFXRt_01B37E(uint8 k, uint8 a) {  // 01b37e
  FinishOAMWrite(k, 2, a);
}

uint8 SolidSpriteBlock(uint8 k) {  // 01b457
  uint8 r = CheckPlayerToNormalSpriteColl_ProcessInteract(k);
  if (!r)
    return 0;
  
  uint8 r0 = spr_ypos_lo[k] - mirror_current_layer1_ypos;
  if (sign8(player_on_screen_pos_y + 24 - r0)) {
    if ((player_yspeed & 0x80) == 0 && (player_blocked_flags & 8) == 0) {
      player_yspeed = 16;
      misc_player_on_solid_sprite = 1;
      uint8 r1 = player_riding_yoshi_flag ? 47 : 31;
      player_ypos = GetSprYPos(k) - r1;
      if ((player_blocked_flags & 3) == 0)
        player_xpos += (int8)spr_table1528[k];
      return 1;
    }
    return 0;
  }
  if (spr_property_bits190f[k] & 1)
    return 0;
  uint8 v7 = 0;
  if (player_ducking_flag || !player_current_power_up)
    v7 = 8;
  if (player_riding_yoshi_flag)
    v7 += 8;
  if ((uint8)(player_on_screen_pos_y + v7) < r0)
    return sub_1B505(k);
  if ((player_yspeed & 0x80) == 0)
    return 0;
  player_yspeed = 16;
  if (spr_spriteid[k] >= 0x83)
    return SolidSpriteBlock_Entry2(k);
  io_sound_ch1 = 1;
  return 0;
}

uint8 SolidSpriteBlock_Entry2(uint8 k) {  // 01b4e2
  spr_decrementing_table1564[k] = 15;
  if (!spr_table00c2[k]) {
    ++spr_table00c2[k];
    spr_decrementing_table1558[k] = 16;
  }
  io_sound_ch1 = 1;
  return 0;
}

uint8 sub_1B505(uint8 k) {  // 01b505
  uint8 v1 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
  uint8 v2 = spr_spriteid[k];
  if (v2 == 0xA9)
    goto LABEL_7;
  if (v2 == 0x9C || v2 == 0xBB || v2 == 96 || v2 == 73) {
    v1 += 2;
LABEL_7:
    v1 += 2;
  }
  player_xpos = GetSprXPos(k) + PAIR16(kSolidSpriteBlock_DATA_01B4FF[v1], kSolidSpriteBlock_DATA_01B4F9[v1]);
  player_xspeed = 0;
  return 0;
}

void SprXXX_BuoyantPlatformsAndMine_FloatingOrangePlatformEntry(uint8 k) {  // 01b536
  if (spr_table00c2[k]) {
    NormalSpritePlatformDraw(k);
    if (!flag_sprites_locked) {
      UpdateNormalSpritePosition_X(k);
      spr_table1528[k] = sprites_position_disp;
      if (SolidSpriteBlock(k)) {
        flag_active_fast_background_scroll_generator = 1;
        spr_xspeed[k] = 8;
      }
    }
  } else {
    SprXXX_BuoyantPlatformsAndMine_01B563(k);
  }
}

void SprXXX_BuoyantPlatformsAndMine_SpikeBallEntry(uint8 k) {  // 01b559
  if (spr_current_status[k] == 8)
    SprXXX_BuoyantPlatformsAndMine_01B563(k);
  else
    SprXXX_BuoyantPlatformsAndMine_SpikeBallDraw(k);
}

void SprXXX_BuoyantPlatformsAndMine_01B563(uint8 k) {  // 01b563
  if (!flag_sprites_locked) {
    if ((spr_table1588[k] & 0xC) == 0)
      UpdateNormalSpritePosition_Y(k);
    sprites_position_disp = 0;
    if (spr_spriteid[k] == 0xA4)
      UpdateNormalSpritePosition_X(k);
    if (sign8(spr_yspeed[k] - 64))
      ++spr_yspeed[k];
    if (spr_table164a[k]) {
      uint8 r0 = (spr_spriteid[k] >= 0x5D) ? -4 : -8;
      uint8 v2 = spr_yspeed[k];
      if ((v2 & 0x80) == 0 || v2 >= r0)
        spr_yspeed[k] = v2 - 2;
    }
    uint8 v10 = player_yspeed;
    int8 v3;
    if (spr_spriteid[k] == 0xA4) {
      CheckPlayerToNormalSpriteCollision(k);
      v3 = 0;
    } else {
      v3 = SolidSpriteBlock(k);
    }
    uint8 r0 = v10;
    misc_scratch7e185e = 0;
    if (v3) {
      if (spr_spriteid[k] >= 0x5D) {
        r0 = player_current_power_up ? 3 : 2;
        if (sign8(spr_yspeed[k] - r0))
          spr_yspeed[k] += 2;
      }
      ++misc_scratch7e185e;
      if (r0 >= 0x20)
        spr_yspeed[k] = r0 >> 2;
    }
    bool v5 = misc_scratch7e185e == spr_table151c[k];
    spr_table151c[k] = misc_scratch7e185e;
    if (!v5 && !misc_scratch7e185e && (player_yspeed & 0x80) != 0) {
      r0 = player_current_power_up ? 8 : 6;
      if (sign8(spr_yspeed[k] - 32))
        spr_yspeed[k] += r0;
    }
    if ((counter_global_frames & 1) == 0) {
      int8 v7 = spr_yspeed[k];
      if (v7)
        spr_yspeed[k] = v7 + (v7 < 0 ? 2 : 0) - 1;
      uint8 v8 = misc_scratch7e185e;
      if (misc_scratch7e185e) {
        v8 = player_current_power_up ? 5 : 2;
      }
      uint16 old_y = GetSprYPos(k);
      SetSprYPos(k, old_y - v8);
      HandleNormalSpriteLevelCollision(k);
      SetSprYPos(k, old_y);
    }
  }
  SubOffscreen_Bank01_Entry1(k);
  if (spr_spriteid[k] == 0xA4)
    SprXXX_BuoyantPlatformsAndMine_SpikeBallDraw(k);
  else
    NormalSpritePlatformDraw(k);
}

void SprXXX_BuoyantPlatformsAndMine_SpikeBallDraw(uint8 k) {  // 01b666
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  for (uint8 i = 3; (i & 0x80) == 0; --i) {
    OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
    oam[64].xpos = kSprXXX_BuoyantPlatformsAndMine_SpikeBallXDisp[i] + drt.x;
    oam[64].ypos = kSprXXX_BuoyantPlatformsAndMine_SpikeBallYDisp[i] + drt.y;
    oam[64].charnum = ((uint8)((counter_local_frames >> 2) & 4) >> 1) - 86;
    oam[64].flags = kSprXXX_BuoyantPlatformsAndMine_SpikeBallProp[i];
    drt.idx += 4;
  }
  FinishOAMWrite(k, 2, 3);
}

void SprXXX_TurnBlockBridge_HorizontalAndVerticalTurnBlockBridgeEntry(uint8 k) {  // 01b6a5
  SubOffscreen_Bank01_Entry1(k);
  uint16 t = SprXXX_TurnBlockBridge_Draw(k);
  SprXXX_TurnBlockBridge_01B852(k, t);
  SprXXX_TurnBlockBridge_01B6B2(k);
}

void SprXXX_TurnBlockBridge_01B6B2(uint8 k) {  // 01b6b2
  uint8 v1 = spr_table00c2[k] & 1;
  if (spr_table151c[k] == kSprXXX_TurnBlockBridge_BlkBridgeLength[v1]) {
    spr_decrementing_table1540[k] = kSprXXX_TurnBlockBridge_BlkBridgeTiming[v1];
    ++spr_table00c2[k];
  } else if (!(flag_sprites_locked | spr_decrementing_table1540[k])) {
    spr_table151c[k] += kSprXXX_TurnBlockBridge_TurnBlkBridgeSpeed[v1];
  }
}

void SprXXX_TurnBlockBridge_HorizontalTurnBlockBridgeEntry(uint8 k) {  // 01b6da
  SubOffscreen_Bank01_Entry1(k);
  uint16 t = SprXXX_TurnBlockBridge_Draw(k);
  SprXXX_TurnBlockBridge_01B852(k, t);
  SprXXX_TurnBlockBridge_01B6E7(k);
}

void SprXXX_TurnBlockBridge_01B6E7(uint8 k) {  // 01b6e7
  uint8 v1 = spr_table00c2[k];
  if (spr_table151c[k] == kSprXXX_TurnBlockBridge_BlkBridgeLength[v1]) {
    spr_decrementing_table1540[k] = kSprXXX_TurnBlockBridge_BlkBridgeTiming[v1];
    spr_table00c2[k] ^= 1;
  } else if (!(flag_sprites_locked | spr_decrementing_table1540[k])) {
    spr_table151c[k] += kSprXXX_TurnBlockBridge_TurnBlkBridgeSpeed[v1];
  }
}

uint16 SprXXX_TurnBlockBridge_Draw(uint8 k) {  // 01b710
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return 0;
  uint8 arr[4] = { 0 };
  uint8 v1 = spr_table00c2[k] & 2;
  uint8 v2 = spr_table151c[k];
  arr[v1] = v2;
  arr[v1 + 1] = v2 >> 1;
  int8 v3 = spr_ypos_lo[k] - mirror_current_layer1_ypos;
  OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
  oam[68].ypos = v3;
  oam[66].ypos = v3 - arr[2];
  oam[67].ypos = v3 - arr[3];
  oam[64].ypos = arr[2] + v3;
  oam[65].ypos = arr[3] + v3;
  int8 v5 = spr_xpos_lo[k] - mirror_current_layer1_xpos;
  oam[68].xpos = v5;
  oam[66].xpos = v5 - arr[0];
  oam[67].xpos = v5 - arr[1];
  oam[64].xpos = arr[0] + v5;
  oam[65].xpos = arr[1] + v5;
  oam[65].charnum = 64;
  oam[67].charnum = 64;
  oam[68].charnum = 64;
  oam[66].charnum = 64;
  oam[64].charnum = 64;
  uint8 v6 = sprites_tile_priority;
  oam[67].flags = v6;
  oam[65].flags = v6;
  oam[66].flags = v6;
  oam[68].flags = v6;
  oam[64].flags = v6 | 0x60;
  NormalSpritePlatformGFXRt_01B37E(k, 4);
  return arr[0] | arr[2] << 8;
}

void FinishOAMWrite(uint8 k, uint8 j, uint8 a) {  // 01b7bb
  uint8 r11 = j;
  uint8 r8 = a;
  uint8 v3 = spr_oamindex[k];
  uint16 r0w = GetSprYPos(k);
  uint8 r6 = r0w - mirror_current_layer1_ypos;
  uint16 r2w = GetSprXPos(k);
  uint8 r7 = r2w - mirror_current_layer1_xpos;
  do {
    uint8 v4 = v3 >> 2;
    uint8 v5 = r11;
    if ((r11 & 0x80) != 0)
      v5 = sprites_oamtile_size_buffer[v4 + 64] & 2;
    sprites_oamtile_size_buffer[v4 + 64] = v5;
    OamEnt *oam = get_OamEnt(oam_buf, v3);
    uint16 r4w = r2w + (int8)(oam[64].xpos - r7);
    if (FinishOAMWrite_01B844(r4w))
      sprites_oamtile_size_buffer[(v3 >> 2) + 64] |= 1;
    if (Spr05F_BrownChainedPlatform_01C9BF(r0w + (int8)(oam[64].ypos - r6)))
      oam[64].ypos = -16;
    v3 += 4;
  } while ((--r8 & 0x80) == 0);
}

uint8 FinishOAMWrite_01B844(uint16 r4w) {  // 01b844
  return (uint16)(r4w - mirror_current_layer1_xpos) >= 0x100;
}

void SprXXX_TurnBlockBridge_01B852(uint8 k, uint16 t) {  // 01b852
  uint8 R0 = t;
  uint8 r2 = t >> 8;
  uint8 r14 = R0;
  uint8 r13 = r2;

  if (!spr_table15c4[k] && !player_current_state && SprXXX_TurnBlockBridge_01B8FF(k, R0, r2)) {
    r2 = spr_ypos_lo[k] - mirror_current_layer1_ypos;
    if ((uint8)(player_on_screen_pos_y + 24) >= (uint8)(r2 - r13)) {
      r2 += r13;
      int8 v5 = -1;
      if (player_ducking_flag || !player_current_power_up)
        v5 = 8;
      if ((uint8)(player_on_screen_pos_y + v5) < r2) {
        uint8 r0 = r14 + 16;
        if ((uint8)(spr_xpos_lo[k] - mirror_current_layer1_xpos) >= (uint8)player_on_screen_pos_x)
          r0 = -r0;
        player_xpos = GetSprXPos(k) + (int8)r0;
        player_xspeed = 0;
      } else if ((player_yspeed & 0x80) != 0) {
        player_yspeed = 16;
      }
    } else if ((player_yspeed & 0x80) == 0) {
      player_yspeed = 0;
      misc_player_on_solid_sprite = 1;
      uint8 r0 = r13 + (player_riding_yoshi_flag ? 47 : 31);
      player_ypos = GetSprYPos(k) - r0;
      player_xpos += (int8)sprites_position_disp;
    }
  }
}

uint8 SprXXX_TurnBlockBridge_01B8FF(uint8 k, uint16 R0, uint16 r2) {  // 01b8ff
//  r14 = r0;
//  r13 = r2;
  CollInfo ci;
  SetHiLo(&ci.r10, &ci.r4, GetSprXPos(k) - R0);
  ci.r6 = 2 * R0 + 16;
  SetHiLo(&ci.r11, &ci.r5, GetSprYPos(k) - r2);
  ci.r7 = 2 * r2 + 16;
  StandardSpriteToSpriteCollisionChecks_GetMarioClipping(&ci);
  return StandardSpriteToSpriteCollisionChecks_CheckContact(&ci);
}

void SprXXX_NetKoopas_Init_HorizontalNetKoopaEntry(uint8 k) {  // 01b93e
  spr_xspeed[k] = kSprXXX_NetKoopas_Init_InitXSpeed[CheckPlayerPositionRelativeToSprite_Bank01_X(k)];
  SprXXX_NetKoopas_Init_01B950(k);
}

void SprXXX_NetKoopas_Init_VerticalNetKoopaEntry(uint8 k) {  // 01b948
  ++spr_table00c2[k];
  ++spr_xspeed[k];
  spr_yspeed[k] = -8;
  SprXXX_NetKoopas_Init_01B950(k);
}

void SprXXX_NetKoopas_Init_01B950(uint8 k) {  // 01b950
  spr_table1632[k] = (spr_xpos_lo[k] & 0x10) == 0;
  if ((spr_table15f6[k] & 2) == 0) {
    spr_xspeed[k] *= 2;
    spr_yspeed[k] *= 2;
  }
}

void SprXXX_NetKoopas(uint8 k) {  // 01b97f
  uint8 v1 = spr_decrementing_table1540[k];
  if (!v1) {
    if (flag_sprites_locked) {
LABEL_30:;
      uint8 v10 = spr_table157c[k];
      spr_table157c[k] = (uint8)(spr_table1570[k] & 8) >> 3;
      uint8 v8 = sprites_tile_priority;
      spr_table1602[k] = spr_table1632[k];
      if (spr_table1632[k])
        sprites_tile_priority = 16;
      GenericGFXRtDraw2Tiles16x16sStacked_Sub(k);
      sprites_tile_priority = v8;
      spr_table157c[k] = v10;
      return;
    }
    HandleNormalSpriteLevelCollision(k);
    if ((kSprXXX_NetKoopas_DATA_01B97D[spr_table00c2[k]] & spr_table1588[k]) != 0)
      goto LABEL_16;
    uint8 v4 = sprites_map16_tile_touched_vert_lo;
    int8 v5 = spr_yspeed[k];
    if (v5) {
      if (v5 < 0) {
LABEL_22:
        if (v4 < 7 || v4 >= 0x1D)
          spr_decrementing_table1540[k] = 80;
        goto LABEL_25;
      }
      if (sprites_map16_tile_touched_vert_lo < 7 || sprites_map16_tile_touched_vert_lo >= 0x1D) {
LABEL_16:
        ChangeNormalSpriteDirection(k);
        SprXXX_NetKoopas_01BA7F(k);
        goto LABEL_25;
      }
    }
    v4 = sprites_map16_tile_touched_horiz_lo;
    goto LABEL_22;
  }
  if (v1 < 0x30) {
LABEL_25:
    if (!flag_sprites_locked) {
      ++spr_table1570[k];
      SetFacingDirectionBasedOnSpeed(k);
      if (spr_table00c2[k])
        UpdateNormalSpritePosition_Y(k);
      else
        UpdateNormalSpritePosition_X(k);
      CheckPlayerToNormalSpriteCollision(k);
      SubOffscreen_Bank01_Entry1(k);
    }
    goto LABEL_30;
  }
  if (v1 >= 0x40) {
    if (v1 == 64 && !flag_sprites_locked) {
      spr_table1632[k] ^= 1;
      ChangeNormalSpriteDirection(k);
      SprXXX_NetKoopas_01BA7F(k);
    }
    goto LABEL_25;
  }
  uint16 old_y = GetSprYPos(k);
  uint8 v2 = v1 >= 0x38;
  if (spr_table00c2[k]) {
    v2 += 2;
    AddSprYPos(k, -12);
    if (spr_table1632[k])
      ++v2;
  }
  if ((ow_level_tile_settings[73] & 0x80) != 0)
    v2 += 5;
  spr_table1602[k] = kSprXXX_NetKoopas_DATA_01B969[v2];
  uint8 v6 = spr_table15f6[k];
  spr_table15f6[k] = kSprXXX_NetKoopas_DATA_01B973[v2] | v6 & 0xFE;
  GenericGFXRtDraw2Tiles16x16sStacked_Sub(k);
  spr_table15f6[k] = v6;
  SetSprYPos(k, old_y);
}

void SprXXX_NetKoopas_01BA7F(uint8 k) {  // 01ba7f
  spr_yspeed[k] = -spr_yspeed[k];
}

void Spr054_ClimbingNetDoor_Init(uint8 k) {  // 01ba87
  AddHiLo(&spr_ypos_lo[k], &spr_xpos_lo[k], 0x708);  // wtf?
}

void Spr054_ClimbingNetDoor(uint8 k) {  // 01bacd
  SubOffscreen_Bank01_Entry1(k);
  if (spr_decrementing_table154c[k] == 1) {
    io_sound_ch1 = 15;
    Spr054_ClimbingNetDoor_UpdateClimbingNetDoorTiles(k, 0x19);
    spr_decrementing_table1540[k] = 31;
    timer_on_swinging_climbing_net_door = 31;
    sprites_player_xspeed_on_swinging_net_door = player_xpos - 16 - spr_xpos_lo[k];
  }
  if (!(spr_decrementing_table154c[k] | spr_decrementing_table1540[k])) {
    CollInfo ci;
    StandardSpriteToSpriteCollisionChecks_GetSpriteClippingA(k, &ci);
    Spr054_ClimbingNetDoor_01BC1D(&ci);
    if (StandardSpriteToSpriteCollisionChecks_CheckContact(&ci)) {
      if (timer_display_player_net_punch_pose == 1)
        spr_decrementing_table154c[k] = 6;
    }
  }
  uint8 v1 = spr_decrementing_table1540[k];
  if (v1) {
    if (v1 == 1) {
      Spr054_ClimbingNetDoor_UpdateClimbingNetDoorTiles(k, 0x1A);
      v1 = 1;
    }
    if (v1 == 16)
      player_current_layer_priority ^= 1;
    spr_oamindex[k] = 48;
    uint8 r3 = 48;
    uint8 v2 = 48;
    uint8 r0 = spr_xpos_lo[k] - mirror_current_layer1_xpos;
    uint8 r1 = spr_ypos_lo[k] - mirror_current_layer1_ypos;
    uint8 r2 = spr_decrementing_table1540[k] >> 1;
    uint8 v3 = r2;
    uint8 r6 = kSpr054_ClimbingNetDoor_AnimationFrame[r2];
    int8 v4 = kSpr054_ClimbingNetDoor_XDisp[r2] + r0;
    OamEnt *oam = get_OamEnt(oam_buf, 0x30);
    oam[64].xpos = v4;
    oam[65].xpos = v4;
    oam[66].xpos = v4;
    if (r6 != 2) {
      int8 v6 = r0 + 32 - kSpr054_ClimbingNetDoor_XDisp[v3];
      oam[67].xpos = v6;
      oam[68].xpos = v6;
      oam[69].xpos = v6;
      if (!r6) {
        int8 v7 = r0 + 16;
        oam[70].xpos = r0 + 16;
        oam[71].xpos = v7;
        oam[72].xpos = v7;
      }
    }
    uint8 v8 = r1;
    oam[64].ypos = r1;
    oam[67].ypos = v8;
    oam[70].ypos = v8;
    v8 += 16;
    oam[65].ypos = v8;
    oam[68].ypos = v8;
    oam[71].ypos = v8;
    v8 += 16;
    oam[66].ypos = v8;
    oam[69].ypos = v8;
    oam[72].ypos = v8;
    uint8 n = 8;
    uint8 v9 = 9 * r6;
    do {
      get_OamEnt(oam_buf, v2)[64].charnum = kSpr054_ClimbingNetDoor_Tiles[v9];
      v2 += 4;
      ++v9;
    } while ((--n & 0x80) == 0);
    uint8 v10 = r3;
    for (int8 i = 8; i >= 0; --i) {
      int8 v12 = sprites_tile_priority | 9;
      if ((uint8)i < 6)
        v12 = sprites_tile_priority | 0x49;
      if (!i || i == 3 || i == 6)
        v12 |= 0x80;
      get_OamEnt(oam_buf, v10)[64].flags = v12;
      v10 += 4;
    }
    uint8 v13 = r6;
    NormalSpritePlatformGFXRt_01B37E(spr_current_slotid, 8);
    if (v13) {
      if (v13 == 2) {
        sprites_oamtile_size_buffer[79] = 3;
        sprites_oamtile_size_buffer[80] = 3;
        sprites_oamtile_size_buffer[81] = 3;
      }
      sprites_oamtile_size_buffer[82] = 3;
      sprites_oamtile_size_buffer[83] = 3;
      sprites_oamtile_size_buffer[84] = 3;
    }
  }
}

void Spr054_ClimbingNetDoor_01BC1D(CollInfo *ci) {  // 01bc1d
  SetHiLo(&ci->r8, &ci->r0, player_xpos);
  SetHiLo(&ci->r9, &ci->r1, player_ypos);
  ci->r2 = 16;
  ci->r3 = 16;
}

void Spr020_Magic(uint8 k) {  // 01bc38
  uint8 v3;
  if (flag_sprites_locked ||
      (SpawnSparklesSpriteEntry(k), UpdateNormalSpritePosition_Y(k), UpdateNormalSpritePosition_X(k),
       v3 = spr_yspeed[k], spr_yspeed[k] = -1, HandleNormalSpriteLevelCollision(k), spr_yspeed[k] = v3,
       !CheckNormalSpriteLevelColl_Ceiling(k)) ||
      spr_xoffscreen_flag[k]) {
    CheckPlayerAndNormalSpriteCollisions(k);
    spr_table15f6[k] = kSpr020_Magic_Palettes[(counter_global_frames >> 2) & 3];
    Spr020_Magic_Draw(k);
    SubOffscreen_Bank01_Entry1(k);
    if ((uint8)(spr_ypos_lo[k] - mirror_current_layer1_ypos) >= 0xE0)
      spr_current_status[k] = 0;
  } else {
    io_sound_ch1 = 1;
    spr_current_status[k] = 0;
    if ((uint8)(sprites_map16_tile_touched_vert_lo - 17) < 0x1D) {
      uint8 tt = GetRand();
      uint8 v1 = counter_global_frames + player_xspeed + misc_random_byte2 + tt;
      uint8 v2 = 120;
      if (v1 != 53) {
        v2 = 33;
        if (v1 >= 8) {
          v2 = 39;
          if (v1 < 0xF7)
            v2 = 7;
        }
      }
      spr_spriteid[k] = v2;
      spr_current_status[k] = 8;
      InitializeNormalSpriteRAMTables(k);
      SetSprXPos(k, blocks_xpos & ~0xf);
      SetSprYPos(k, blocks_ypos & ~0xf);
      blocks_map16_to_generate = 2;
      GenerateTile();
    }
    Spr020_Magic_01BD98(k);
  }
}

void Spr020_Magic_Draw(uint8 k) {  // 01bcf0
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  uint8 r3 = (counter_local_frames >> 1) & 0xF;
  uint8 r2 = (r3 + 12) & 0xF;
  drt.y -= 4;
  drt.x -= 4;
  OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
  oam[64].ypos = kSpr020_Magic_Disp[(r3 + 12) & 0xF] + drt.y;
  oam[64].xpos = kSpr020_Magic_Disp[r3] + drt.x;
  r2 = (r2 + 5) & 0xF;
  oam[65].ypos = kSpr020_Magic_Disp[r2] + drt.y;
  r3 = (r3 + 5) & 0xF;
  oam[65].xpos = kSpr020_Magic_Disp[r3] + drt.x;
  r2 = (r2 + 5) & 0xF;
  oam[66].ypos = kSpr020_Magic_Disp[r2] + drt.y;
  r3 = (r3 + 5) & 0xF;
  oam[66].xpos = kSpr020_Magic_Disp[r3] + drt.x;
  uint8 v3 = spr_current_slotid;
  int8 v4 = sprites_tile_priority | spr_table15f6[spr_current_slotid];
  oam[64].flags = v4;
  oam[65].flags = v4;
  oam[66].flags = v4;
  oam[64].charnum = -120;
  oam[65].charnum = -119;
  oam[66].charnum = -104;
  FinishOAMWrite(v3, 0, 2);
}

void Spr020_Magic_01BD98(uint8 k) {  // 01bd98
  uint8 v1 = 3;
  while (smoke_spr_spriteid[v1]) {
    if ((--v1 & 0x80) != 0)
      return;
  }
  smoke_spr_spriteid[v1] = 1;
  smoke_spr_xpos_lo[v1] = spr_xpos_lo[k];
  smoke_spr_ypos_lo[v1] = spr_ypos_lo[k];
  smoke_spr_timer[v1] = 27;
}

void Spr01F_MagiKoopa_Init(uint8 k) {  // 01bdb8
  for (uint8 i = 9; (i & 0x80) == 0; --i) {
    if (i != spr_current_slotid && spr_current_status[i] && spr_spriteid[i] == 31) {
      spr_current_status[k] = 0;
      return;
    }
  }
  timer_disappearing_sprite = 0;
}

void Spr01F_MagiKoopa(uint8 k) {  // 01bdd6
  spr_table15d0[k] = 1;
  if (spr_xoffscreen_flag[k])
    spr_table00c2[k] = 0;
  kSpr01F_MagiKoopa_MagiKoopaPtrs[spr_table00c2[k] & 3](k);
}

void Spr01F_MagiKoopa_State00_FindOpenSpace(uint8 k) {  // 01bdf2
  if (timer_disappearing_sprite) {
    spr_current_status[k] = 0;
  } else if (!flag_sprites_locked) {
    mirror_color_math_select_and_enable = 36;
    if (!spr_decrementing_table1540[k]) {
      uint8 r = GetRand();
      if (r < 0xD1) {
        SetSprYPos(k, (mirror_current_layer1_ypos + r) & ~0xf);
        SetSprXPos(k, (mirror_current_layer1_xpos + GetRand()) & ~0xf);
        if ((uint8)(player_current_xpos - GetSprXPos(k) + 32) >= 0x40) {
          spr_yspeed[k] = 0;
          spr_xspeed[k] = 1;
          HandleNormalSpriteLevelCollision(k);
          if (CheckNormalSpriteLevelColl_Floor(k)) {
            uint8 v2 = sprites_map16_tile_touched_horiz_hi;
            if (!sprites_map16_tile_touched_horiz_hi) {
              ++spr_table00c2[k];
              spr_table1570[k] = 0;
              Spr01F_MagiKoopa_BE82(k, v2);
              spr_table157c[k] = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
            }
          }
        }
      }
    }
  }
}

void Spr01F_MagiKoopa_State01_FadeIn(uint8 k) {  // 01be5f
  Spr01F_MagiKoopa_01C004(k);
  spr_table1602[k] = 0;
  GenericGFXRtDraw2Tiles16x16sStacked_Sub(k);
}

void Spr01F_MagiKoopa_State02_Shoot(uint8 k) {  // 01be6e
  spr_table15d0[k] = 0;
  CheckPlayerAndNormalSpriteCollisions(k);
  spr_table157c[k] = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
  uint8 v1 = spr_decrementing_table1540[k];
  if (v1) {
    Spr01F_MagiKoopa_BE86(k, v1);
  } else {
    ++spr_table00c2[k];
    Spr01F_MagiKoopa_BE82(k, 0);
  }
}

void Spr01F_MagiKoopa_BE82(uint8 k, uint8 a) {  // 01be82
  mirror_color_math_select_and_enable = 52;
  Spr01F_MagiKoopa_BE86(k, a);
}

void Spr01F_MagiKoopa_BE86(uint8 k, uint8 a) {  // 01be86
  if (a == 64) {
    if (!(spr_xoffscreen_flag[k] | flag_sprites_locked))
      Spr01F_MagiKoopa_01BF1D(k);
    a = 64;
  }
  int8 v6 = a >> 6;
  spr_table1602[k] = kSpr01F_MagiKoopa_DATA_01BE69[a >> 6] | ((spr_decrementing_table1540[k] & 8) != 0);
  GenericGFXRtDraw2Tiles16x16sStacked_Sub(k);
  if ((uint8)(spr_table1602[k] - 2) >= 2 && (spr_table1602[k] - 2) & 1) {
    OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
    ++oam[64].ypos;
    k = spr_current_slotid;
  }
  if (v6 == 1)
    SpawnSparklesSpriteEntry(k);
  if (spr_table1602[k] >= 4) {
    uint8 v3 = spr_oamindex[k];
    OamEnt *v4 = get_OamEnt(oam_buf, v3);
    v4[66].xpos = kSpr01F_MagiKoopa_WandXDisp[spr_table157c[k]] + spr_xpos_lo[k] - mirror_current_layer1_xpos;
    v4[66].ypos = spr_ypos_lo[k] - mirror_current_layer1_ypos + 16;
    int8 v5 = 0;
    if (!(spr_table157c[k] & 1))
      v5 = 64;
    v4[66].flags = spr_table15f6[k] | sprites_tile_priority | v5;
    v4[66].charnum = -103;
    sprites_oamtile_size_buffer[(v3 >> 2) + 66] = spr_xoffscreen_flag[k];
  }
}

void Spr01F_MagiKoopa_State03_FadeOut(uint8 k) {  // 01bf16
  if (Spr01F_MagiKoopa_01BFE3_ReturnsTwice(k))
    return;
  GenericGFXRtDraw2Tiles16x16sStacked_Sub(k);
}

void Spr01F_MagiKoopa_01BF1D(uint8 k) {  // 01bf1d
  uint8 j = 9;
  while (spr_current_status[j]) {
    if ((--j & 0x80) != 0)
      return;
  }
  io_sound_ch1 = 16;
  spr_current_status[j] = 8;
  spr_spriteid[j] = 32;
  SetSprXPos(j, GetSprXPos(k));
  SetSprYPos(j, GetSprYPos(k) + 10);
  InitializeNormalSpriteRAMTables(j);
  PointU8 pt = AimTowardsPlayer_Bank01(j, 0x20);
  spr_yspeed[j] = pt.y;
  spr_xspeed[j] = pt.x;
}

PointU8 AimTowardsPlayer_Bank01(uint8 k, uint8 a) {  // 01bf6a
  uint8 r1 = a;
  uint8 r2 = CheckPlayerPositionRelativeToSprite_Bank01_Y(k);
  uint8 v2 = player_current_ypos - GetSprYPos(k);
  if ((v2 & 0x80) != 0)
    v2 = -v2;
  uint8 r12 = v2;
  uint8 r3 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
  uint8 v3 = player_current_xpos - GetSprXPos(k);
  if ((v3 & 0x80) != 0)
    v3 = -v3;
  uint8 r13 = v3;
  int8 v4 = 0;
  uint8 v5 = r13;
  if (r13 < r12) {
    v4 = 1;
    r13 = r12;
    r12 = v5;
  }
  uint8 r11 = 0;
  uint8 r0 = 0;
  uint8 v6 = r1;
  do {
    uint8 v7 = r12 + r11;
    if ((uint8)(r12 + r11) >= r13) {
      v7 -= ((uint8)(r12 + r11) < r13) + r13;
      ++r0;
    }
    r11 = v7;
    --v6;
  } while (v6);
  if (v4) {
    uint8 v8 = r0;
    r0 = r1;
    r1 = v8;
  }
  if (r2)
    r0 = -r0;
  if (r3)
    r1 = -r1;
  return (PointU8) {.x = r1, .y = r0 };
}

bool Spr01F_MagiKoopa_01BFE3_ReturnsTwice(uint8 k) {  // 01bfe3
  if (!spr_decrementing_table1540[k]) {
    spr_decrementing_table1540[k] = 2;
    if (--spr_table1570[k]) {
      Spr01F_MagiKoopa_01C028(k);
    } else {
      ++spr_table00c2[k];
      spr_decrementing_table1540[k] = 16;
      return true;
    }
  }
  return false;
}

void Spr01F_MagiKoopa_01C004(uint8 k) {  // 01c004
  if (!spr_decrementing_table1540[k]) {
    spr_decrementing_table1540[k] = 4;
    uint8 v1 = ++spr_table1570[k];
    if (v1 == 9)
      mirror_color_math_select_and_enable = 36;
    if (v1 == 9) {
      ++spr_table00c2[k];
      spr_decrementing_table1540[k] = 112;
    } else {
      Spr01F_MagiKoopa_01C028(k);
    }
  }
}

void Spr01F_MagiKoopa_01C028(uint8 k) {  // 01c028
  unsigned int v4;

  uint8 v1 = 16 * (spr_table1570[k] - 1);
  uint8 r0 = 0;
  uint8 v2 = palettes_dynamic_palette_upload_index;
  do {
    palettes_dynamic_palette_colors[v2++] = *((uint8 *)kSpr01F_MagiKoopa_MagiKoopaFadePalettes + v1++);
    ++r0;
  } while (r0 != 16);
  uint8 v3 = palettes_dynamic_palette_upload_index;
  v4 = palettes_dynamic_palette_upload_index;
  *(&palettes_dynamic_palette_bytes_to_upload + palettes_dynamic_palette_upload_index) = 16;
  *(&palettes_dynamic_palette_cgramaddress + v4) = -16;
  palettes_dynamic_palette_colors[v3 + 16] = 0;
  palettes_dynamic_palette_upload_index = v3 + 18;
}

void Spr07B_GoalTape_Init_01C062(uint8 k) {  // 01c062
  Spr07B_GoalTape_Init(k);
  AddSprYPos(k, -76);
}

void Spr07B_GoalTape_Init(uint8 k) {  // 01c075
  SetHiLo(&spr_table151c[k], &spr_table00c2[k], GetSprXPos(k) - 8);
  spr_table1528[k] = spr_ypos_lo[k];
  uint8 v2 = spr_ypos_hi[k];
  if (!g_lunar_magic) {
    spr_table187b[k] = v2;
    v2 &= 1;
    spr_ypos_hi[k] = v2;
  }
  spr_table1534[k] = v2;
}

void Spr07B_GoalTape(uint8 k) {  // 01c098
  Spr07B_GoalTape_Draw(k);
  if (!flag_sprites_locked && !spr_table1602[k]) {
    if (!spr_decrementing_table1540[k]) {
      spr_decrementing_table1540[k] = 124;
      ++spr_table1588[k];
    }
    spr_yspeed[k] = kSpr07B_GoalTape_YSpeed[spr_table1588[k] & 1];
    UpdateNormalSpritePosition_Y(k);
    uint16 r0w = spr_table00c2[k] | spr_table151c[k] << 8;
    if ((uint16)(player_xpos - r0w) < 0x10 &&
        (uint8)(spr_table1534[k] & 1) >= (HIBYTE(player_ypos) + (spr_table1528[k] < LOBYTE(player_ypos)))) {
      flag_secret_goal_sprite = spr_table187b[k] >> 2;
      io_music_ch1 = 12;
      misc_music_register_backup = -1;
      timer_end_level = -1;
      timer_star_power = 0;
      ++spr_table1602[k];
      if (CheckPlayerToNormalSpriteCollision(k)) {
        io_sound_ch3 = 9;
        ++spr_table160e[k];
        spr_table1594[k] = spr_table1528[k] - spr_ypos_lo[k];
        spr_decrementing_table1540[k] = 0x80;
        Spr07B_GoalTape_GiveBonusStars(k);
      } else {
        spr_property_bits1686[k] = 0;
      }
      Spr07B_GoalTape_TriggerGoalTape();
    }
  }
}

void Spr07B_GoalTape_Draw(uint8 k) {  // 01c12d
  GetDrawInfoRes drt;

  if (spr_table160e[k]) {
    if (spr_decrementing_table1540[k])
      Spr07B_GoalTape_BonusStarNumbersDraw(k);
    else
      spr_current_status[k] = 0;
  } else {
    if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
      return;
    int8 v2 = drt.x - 8;
    OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
    oam[64].xpos = drt.x - 8;
    v2 += 8;
    oam[65].xpos = v2;
    oam[66].xpos = v2 + 8;
    int8 v4 = drt.y + 8;
    oam[64].ypos = drt.y + 8;
    oam[65].ypos = v4;
    oam[66].ypos = v4;
    oam[64].charnum = -44;
    oam[65].charnum = -43;
    oam[66].charnum = -43;
    oam[64].flags = 50;
    oam[65].flags = 50;
    oam[66].flags = 50;
    FinishOAMWrite(k, 0, 2);
  }
}

void Spr079_VineHead(uint8 k) {  // 01c183
  uint8 v2 = sprites_tile_priority;
  if (spr_decrementing_table1540[k] >= 0x20)
    sprites_tile_priority = 16;
  GenericGFXRtDraw1Tile16x16(k);
  int8 v1 = -84;
  if ((counter_local_frames & 8) != 0)
    v1 = -82;
  get_OamEnt(oam_buf, spr_oamindex[k])[64].charnum = v1;
  sprites_tile_priority = v2;
  if (!flag_sprites_locked) {
    spr_yspeed[k] = -16;
    UpdateNormalSpritePosition_Y(k);
    if (spr_decrementing_table1540[k] < 0x20 &&
        ((HandleNormalSpriteLevelCollision(k), spr_table1588[k]) || (spr_ypos_hi[k] & 0x80) != 0)) {
      SubOffscreen_Bank01_EraseSprite(k);
    } else if ((spr_ypos_lo[k] & 0xF) == 0) {
      blocks_xpos = GetSprXPos(k);
      blocks_ypos = GetSprYPos(k);
      blocks_map16_to_generate = 3;
      GenerateTile();
    }
  }
}

void Spr080_Key(uint8 k) {  // 01c1f2
  if (spr_current_status[k] != 12 && !flag_sprites_locked) {
    if (spr_spriteid[k] == 125 && spr_decrementing_table1540[k]) {
      uint8 v6 = sprites_tile_priority;
      sprites_tile_priority = 16;
      PowerUpAndItemDraw(k);
      sprites_tile_priority = v6;
      spr_yspeed[k] = -8;
      UpdateNormalSpritePosition_Y(k);
      return;
    }
    if ((counter_global_frames & 1) == 0) {
      uint8 v1 = spr_table151c[k] & 1;
      uint8 v2 = kSprXXX_FlyingItems_YAcceleration[v1] + spr_yspeed[k];
      spr_yspeed[k] = v2;
      if (v2 == kSprXXX_FlyingItems_MaxYSpeed[v1])
        ++spr_table151c[k];
    }
    spr_xspeed[k] = 12;
    UpdateNormalSpritePosition_X(k);
    uint8 v7 = spr_yspeed[k];
    spr_yspeed[k] = v7 - 2;
    UpdateNormalSpritePosition_Y(k);
    spr_yspeed[k] = v7;
    SubOffscreen_Bank01_Entry1(k);
    ++spr_table1570[k];
  }
  if (spr_spriteid[k] == 125) {
    spr_table157c[k] = 1;
  } else {
    if (spr_table00c2[k] == 2) {
      if ((counter_global_frames & 3) == 0)
        SpawnSparklesSpriteEntry(k);
      spr_table15f6[k] ^= (counter_local_frames >> 1) & 0xE;
    }
    DrawWingTiles(k);
  }
  if (spr_table00c2[k]) {
    GetDrawInfo_Bank01_ReturnsTwice(k);
    return;
  }
  PowerUpAndItemDraw(k);
  if (CheckPlayerToNormalSpriteCollision(k) & 1) {
    uint8 v3 = spr_spriteid[k];
    switch (v3) {
    case 0x7E:
      SprXXX_PowerUps_01C4F0(k);
      GiveCoins_MultipleCoins(5);
      GivePoints(k, 3);
LABEL_37:
      spr_current_status[k] = 0;
      return;
    case 0x7F: SprXXX_PowerUps_GiveMario1Up(k); goto LABEL_37;
    case 0x80:
      if ((player_yspeed & 0x80) == 0) {
        spr_current_status[k] = 9;
        player_yspeed = -48;
        spr_yspeed[k] = 0;
        spr_decrementing_table1540[k] = 0;
        spr_property_bits167a[k] &= ~0x80;
      }
      break;
    case 0x7D:
      for (uint8 i = 11; (i & 0x80) == 0; --i) {
        if (spr_current_status[i] == 11 && spr_spriteid[i] != 125)
          spr_current_status[i] = 9;
      }
      uint8 v5 = 0;
      if (!timer_inflate_from_pballoon)
        v5 = 11;
      spr_current_status[k] = v5;
      spr_yspeed[k] = player_yspeed;
      spr_xspeed[k] = player_xspeed;
      timer_inflate_from_pballoon = 9;
      timer_player_has_pballoon = -1;
      io_sound_ch1 = 30;
      break;
    }
  }
}

void SprXXX_PowerUps_ChangingItemEntry(uint8 k) {  // 01c317
  spr_table151c[k] = 1;
  if (!spr_table15d0[k])
    ++spr_table187b[k];
  spr_spriteid[k] = kSprXXX_PowerUps_ChangingItemSprite[(spr_table187b[k] >> 6) & 3];
  InitializeNormalSpriteRAMTables_YXPPCCCTAndPropertyTables(k);
  SprXXX_PowerUps_StarEntry(k);
  spr_spriteid[k] = -127;
  InitializeNormalSpriteRAMTables_YXPPCCCTAndPropertyTables(k);
}

void SprXXX_PowerUps_FireFlowerEntry(uint8 k) {  // 01c349
  spr_table157c[k] = (uint8)(counter_local_frames & 8) >> 3;
  SprXXX_PowerUps_StarEntry(k);
}

void SprXXX_PowerUps_StarEntry(uint8 k) {  // 01c353
  if (spr_table160e[k]) {
    GenericGFXRtDraw1Tile16x16(k);
    OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
    oam[64].charnum = 0x80;
    oam[64].flags = sprites_tile_priority | kSprXXX_PowerUps_EatenBerryGfxProp[yoshi_berry_being_eaten];
    return;
  }
  uint8 v7 = sprites_tile_priority;
  SprXXX_PowerUps_01C4AC(k);
  if (!spr_table1534[k]) {
    if (spr_decrementing_table1540[k]) {
      HandleNormalSpriteLevelCollision(k);
      if (!spr_table1528[k])
        sprites_tile_priority = 16;
      if (!flag_sprites_locked) {
        spr_yspeed[k] = -4;
        UpdateNormalSpritePosition_Y(k);
      }
    } else if (!flag_sprites_locked && spr_current_status[k] != 12) {
      ++spr_table1570[k];
      SetXSpeedBasedOnNormalSpriteFacingDirection(k);
      uint8 v2 = spr_spriteid[k];
      if (v2 == 117) {
        v2 = spr_table151c[k];
        if (!v2)
          spr_xspeed[k] = 0;
      }
      if (v2 != 118 && v2 != 33 && !spr_table151c[k])
        spr_xspeed[k] *= 2;
      int8 v3 = spr_table00c2[k];
      if (v3) {
        if (v3 >= 0) {
          HandleNormalSpriteLevelCollision(k);
          if (!spr_table1588[k])
            spr_table00c2[k] = 0;
        }
      } else {
        if (misc_nmito_use_flag == 0xC1 || (misc_nmito_use_flag & 0x40) == 0) {
          HandleNormalSpriteGravity(k);
        } else {
          spr_table1588[k] = 0;
          spr_xspeed[k] = 0;
          if (!spr_ypos_hi[k] && spr_ypos_lo[k] >= 0xA0) {
            spr_ypos_lo[k] &= 0xF0;
            spr_table1588[k] |= 4;
            SetXSpeedBasedOnNormalSpriteFacingDirection(k);
          }
          UpdateNormalSpritePosition_X(k);
          UpdateNormalSpritePosition_Y(k);
          spr_yspeed[k] += 3;
        }
        if ((counter_global_frames & 3) != 0)
          --spr_yspeed[k];
      }
      SubOffscreen_Bank01_Entry1(k);
      if (CheckNormalSpriteLevelColl_Ceiling(k))
        spr_yspeed[k] = 0;
      if (CheckNormalSpriteLevelColl_Floor(k)) {
        if (spr_spriteid[k] == 33) {
          SetXSpeedBasedOnNormalSpriteFacingDirection(k);
          uint8 v6 = spr_yspeed[k] + 1;
          SetNormalSpriteYSpeedBasedOnSlope(k);
          uint8 v4 = -(v6 >> 1);
          if (v4 < 0xFC && (spr_table1588[k] & 0x80) == 0)
            spr_yspeed[k] = v4;
        } else {
          SetNormalSpriteYSpeedBasedOnSlope(k);
          if (spr_table151c[k] || spr_spriteid[k] == 118)
            spr_yspeed[k] = -56;
        }
      }
      if (!(spr_table00c2[k] | spr_decrementing_table1558[k]) && CheckNormalSpriteLevelColl_Wall(k))
        ChangeNormalSpriteDirection(k);
    }
    goto LABEL_51;
  }
  if (!flag_sprites_locked) {
    spr_yspeed[k] = 16;
    UpdateNormalSpritePosition_Y(k);
  }
  if ((counter_local_frames & 0xC) != 0) {
LABEL_51:
    if (spr_decrementing_table1540[k] < 0x36) {
      uint8 v5 = spr_table00c2[k];
      if (v5 && v5 != 0xFF || spr_table1632[k])
        sprites_tile_priority = 16;
      PowerUpAndItemDraw(k);
    }
    sprites_tile_priority = v7;
  }
}

void SprXXX_PowerUps_01C4AC(uint8 k) {  // 01c4ac
  if (CheckPlayerToNormalSpriteColl_01A80F(k) & 1 && (!spr_table151c[k] || !spr_table00c2[k]) &&
      !spr_decrementing_table154c[k]) {
    SprXXX_PowerUps_01C4BF(k);
  }
}

void SprXXX_PowerUps_01C4BF(uint8 k) {  // 01c4bf
  if (spr_decrementing_table1540[k] < 0x18) {
    spr_current_status[k] = 0;
    if (spr_spriteid[k] == 33) {
      GiveCoins_OneCoin();
      uint8 v1;
      if ((spr_table15f6[k] & 0xE) == 2) {
        v1 = counter_current_silver_coins++;
        if (v1 >= 0xA)
          v1 = 10;
      } else {
        v1 = 1;
      }
      GivePoints(k, v1);
      SprXXX_PowerUps_01C4F0(k);
    } else {
      SprXXX_PowerUps_01C538(k, spr_spriteid[k]);
    }
  }
}

void SprXXX_PowerUps_01C4F0(uint8 k) {  // 01c4f0
  uint8 v1 = 3;
  while (smoke_spr_spriteid[v1]) {
    if ((--v1 & 0x80) != 0)
      return;
  }
  smoke_spr_spriteid[v1] = 5;
  smoke_spr_xpos_lo[v1] = spr_xpos_lo[k];
  smoke_spr_ypos_lo[v1] = spr_ypos_lo[k];
  smoke_spr_timer[v1] = 16;
}

void SprXXX_PowerUps_01C538(uint8 k, uint8 a) {  // 01c538
  uint8 v2 = player_current_power_up | (4 * (a - 116));
  if (kSprXXX_PowerUps_ItemBoxSprite[v2]) {
    player_current_item_box = kSprXXX_PowerUps_ItemBoxSprite[v2];
    io_sound_ch3 = 11;
  }
  kSprXXX_PowerUps_HandlePowerUpPtrs[kSprXXX_PowerUps_GivePowerPtrIndex[v2]](k);
}

void SprXXX_PowerUps_Return01C560() {  // 01c560
  ;
}

void SprXXX_PowerUps_GiveMarioMushroom(uint8 k) {  // 01c561
  player_current_state = 2;
  player_anim_timer = 47;  // bug fixed!
  flag_sprites_locked = 47;
  SprXXX_PowerUps_01C56F(k);
}

void SprXXX_PowerUps_01C56F(uint8 k) {  // 01c56f
  if (!spr_table1534[k])
    GivePoints(k, 4);
  io_sound_ch1 = 10;
}

void GivePlayerStarPower() {  // 01c580
  timer_star_power = -1;
  io_music_ch1 = 13;
  misc_music_register_backup |= 0x80;
}

void SprXXX_PowerUps_GiveMarioStar(uint8 k) {  // 01c592
  GivePlayerStarPower();
  SprXXX_PowerUps_01C56F(k);
}

void SprXXX_PowerUps_GiveMarioCape(uint8 k) {  // 01c598
  player_current_power_up = 2;
  io_sound_ch1 = 13;
  GivePoints(k, 4);
  SprXXX_PowerUps_01C5AE();
  ++flag_sprites_locked;
}

void SprXXX_PowerUps_01C5AE() {  // 01c5ae
  if (!(HIBYTE(player_on_screen_pos_x) | HIBYTE(player_on_screen_pos_y))) {
    player_current_state = 3;
    player_anim_timer = 24;
    uint8 v0 = 3;
    while (smoke_spr_spriteid[v0]) {
      if ((--v0 & 0x80) != 0) {
        if ((--smoke_spr_slot_to_overwrite_when_slots_full & 0x80) != 0)
          smoke_spr_slot_to_overwrite_when_slots_full = 3;
        v0 = smoke_spr_slot_to_overwrite_when_slots_full;
        break;
      }
    }
    smoke_spr_spriteid[v0] = -127;
    smoke_spr_timer[v0] = 27;
    smoke_spr_ypos_lo[v0] = player_ypos + 8;
    smoke_spr_xpos_lo[v0] = player_xpos;
  }
}

void SprXXX_PowerUps_GiveMarioFire(uint8 k) {  // 01c5ec
  timer_player_palette_cycle = 32;
  flag_sprites_locked = 32;
  player_current_state = 4;
  player_current_power_up = 3;
  SprXXX_PowerUps_01C56F(k);
}

void SprXXX_PowerUps_GiveMario1Up(uint8 k) {  // 01c5fe
  GivePoints(k, spr_table1594[k] + 8);
}

