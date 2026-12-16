void PowerUpAndItemDraw(uint8 k) {  // 01c61a
  GetDrawInfoRes drt;
  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  uint8 r10 = 0;
  if (!flag_reznor_room_oamindex_timer && misc_nmito_use_flag != 0xC1 && (misc_nmito_use_flag & 0x40) != 0) {
    spr_oamindex[k] = 0xD8;
    drt.idx = 0xD8;
  }
  if (spr_spriteid[k] == 33) {
    PowerUpAndItemGFXRt_DrawCoinSprite(k);
  } else {
    if (spr_spriteid[k] == 118)
      r10 = kPowerUpAndItemGFXRt_StarPalValues[(counter_global_frames >> 1) & 3];
    OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
    oam[64].xpos = drt.x;
    oam[64].ypos = drt.y - 1;
    int8 v3 = 0;
    if (!(spr_table157c[k] & 1))
      v3 = 64;
    oam[64].flags = r10 ^ (spr_table15f6[k] | sprites_tile_priority | v3);
    oam[64].charnum = kPowerUpAndItemGFXRt_PowerUpTiles[(uint8)(spr_spriteid[k] - 116)];
    NormalSpritePlatformGFXRt_01B37E(spr_current_slotid, 0);
  }
}

void PowerUpAndItemGFXRt_DrawCoinSprite(uint8 k) {  // 01c645
  GetDrawInfoRes drt;
  uint8 v3;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
  oam[64].xpos = drt.x;
  oam[64].ypos = drt.y;
  oam[64].charnum = -24;
  oam[64].flags = sprites_tile_priority | spr_table15f6[k];
  if ((((uint8)(counter_local_frames + k) >> 2) & 3) != 0) {
    uint8 ka = k;
    uint8 v4 = ((uint8)(counter_local_frames + k) >> 2) & 3;
    int8 v5 = drt.x + 4;
    OamEnt *v6 = get_OamEnt(oam_buf, drt.idx);
    v6[64].xpos = drt.x + 4;
    v6[65].xpos = v5;
    v6[65].ypos = drt.y + 8;
    uint8 v7 = kPowerUpAndItemGFXRt_DrawCoinSprite_Tiles[v4 - 1];
    v6[64].charnum = v7;
    v6[65].charnum = v7;
    v6[65].flags = v6[64].flags | 0x80;
    k = ka;
    v3 = 0;
  } else {
    v3 = 2;
  }
  FinishOAMWrite(k, v3, 1);
}

void Spr077_Feather(uint8 k) {  // 01c6ed
  if (!flag_sprites_locked) {
    if (spr_table00c2[k]) {
      HandleNormalSpriteLevelCollision(k);
      if (!spr_table1588[k])
        spr_table00c2[k] = 0;
LABEL_14:
      SetFacingDirectionBasedOnSpeed(k);
      goto LABEL_15;
    }
    if (spr_current_status[k] != 12) {
      if (spr_decrementing_table154c[k]) {
        UpdateNormalSpritePosition_Y(k);
        ++spr_yspeed[k];
      } else {
        uint8 v1 = spr_table1528[k] & 1;
        uint8 v2 = kSpr077_Feather_XAccelerarion[v1] + spr_xspeed[k];
        spr_xspeed[k] = v2;
        if (v2 == kSpr077_Feather_MaxXSpeed[v1])
          ++spr_table1528[k];
        if ((spr_xspeed[k] & 0x80) != 0)
          ++v1;
        spr_yspeed[k] = kSpr077_Feather_YSpeed[v1] + 6;
        SubOffscreen_Bank01_Entry1(k);
        UpdateNormalSpritePosition_X(k);
        UpdateNormalSpritePosition_Y(k);
      }
      goto LABEL_14;
    }
  }
LABEL_15:
  SprXXX_PowerUps_01C4AC(k);
  PowerUpAndItemDraw(k);
}

void Spr05F_BrownChainedPlatform_Init(uint8 k) {  // 01c74a
  spr_table151c[k] = 0x80;
  spr_table1528[k] = 1;
  AddSprXYPos(k, 120, 104);
}

void Spr05F_BrownChainedPlatform(uint8 k) {  // 01c773
  SubOffscreen_Bank01_Entry3(k);
  if (!flag_sprites_locked && !(spr_table1602[k] | counter_global_frames & 3)) {
    int8 v1 = 1;
    int8 v2 = spr_table1504[k];
    if (v2) {
      if (v2 >= 0)
        v1 = -1;
      spr_table1504[k] += v1;
    }
  }
  uint8 v24 = spr_table151c[k];
  uint8 v23 = spr_table1528[k];
  spr_table151c[k] = -v24;
  spr_table1528[k] = (2 - ((v24 != 0) + spr_table1528[k])) & 1;
  CalcTiltPlatformArgs ctpa = Spr05F_BrownChainedPlatform_01CACB(k);
  GetSineAndCosineOfTiltingPlatform();
  PointU16 pt = CalculateCircleCoordinatesForTiltingPlaform(ctpa);
  spr_table1528[k] = v23;
  spr_table151c[k] = v24;
  sprites_position_disp = pt.x - spr_table00c2[k];
  spr_table00c2[k] = pt.x;
  OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
  oam[64].ypos = pt.y - mirror_current_layer1_ypos - 8;
  oam[64].xpos = pt.x - mirror_current_layer1_xpos - 8;
  oam[64].charnum = -94;
  oam[64].flags = 49;
  uint8 v4 = 0;
  uint8 v5 = pt.y - ctpa.temp14b2;
  if ((int8)(pt.y - ctpa.temp14b2) < 0) {
    v5 = ctpa.temp14b2 - pt.y;
    v4 = 1;
  }
  uint8 r0 = v4;
  uint16 r2w = SnesDivide(v5 << 8, 5);
  uint16 r6 = r2w;
  uint8 v6 = 0;
  uint8 v7 = pt.x - ctpa.temp14b0;
  if ((int8)(pt.x - ctpa.temp14b0) < 0) {
    v7 = ctpa.temp14b0 - pt.x;
    v6 = 1;
  }
  uint8 r1 = v6;
  uint16 r4w = SnesDivide(v7 << 8, 5);
  uint16 r8w = r4w;
  uint8 v8 = spr_oamindex[k] + 4;
  uint8 r10 = ctpa.temp14b2 - mirror_current_layer1_ypos - 8;
  OamEnt *v9 = get_OamEnt(oam_buf, v8);
  v9[64].ypos = ctpa.temp14b2 - mirror_current_layer1_ypos - 8;
  uint8 r11 = ctpa.temp14b0 - mirror_current_layer1_xpos - 8;
  v9[64].xpos = r11;
  v9[64].charnum = -94;
  v9[64].flags = 49;
  for (int8 i = 3; i >= 0; --i) {
    v8 += 4;
    OamEnt *v12 = get_OamEnt(oam_buf, v8);
    if (r0)
      v12[64].ypos = r10 - (r6 >> 8);
    else
      v12[64].ypos = (r6 >> 8) + r10;
    r6 += r2w;
    if (r1)
      v12[64].xpos = r11 - (r8w >> 8);
    else
      v12[64].xpos = (r8w >> 8) + r11;
    r8w += r4w;
    v12[64].charnum = -94;
    v12[64].flags = 49;
  }
  for (uint8 j = 3; (j & 0x80) == 0; --j) {
//    r2 = j;
    v8 += 4;
    OamEnt *v14 = get_OamEnt(oam_buf, v8);
    v14[64].ypos = pt.y - mirror_current_layer1_ypos - 16;
    v14[64].xpos = kSpr05F_BrownChainedPlatform_PlatformXDisp[j] + pt.x - mirror_current_layer1_xpos;
    v14[64].charnum = kSpr05F_BrownChainedPlatform_PlatformTiles[j];
    v14[64].flags = 49;
  }
  uint8 R8 = 9;
  uint16 r0w = ctpa.temp14b2 - 8;
  r2w = ctpa.temp14b0 - 8;
  uint8 v15 = spr_oamindex[spr_current_slotid];
  OamEnt *v16 = get_OamEnt(oam_buf, v15);
  uint8 ypos = v16[65].ypos;
  uint8 xpos = v16[65].xpos;
  PointU16 pt2;
  do {
    sprites_oamtile_size_buffer[(v15 >> 2) + 64] = 2;
    int8 v17 = 0;
    OamEnt *v18 = get_OamEnt(oam_buf, v15);
    int8 v19 = v18[64].xpos - xpos;
    uint16 r4w = r2w + (int8)v19;
    if (FinishOAMWrite_01B844(r4w) & 1)
      sprites_oamtile_size_buffer[(v15 >> 2) + 64] = 3;
    int8 v21 = v18[64].ypos - ypos;
    uint16 r9 = r0w + (int8)v21;
    if (Spr05F_BrownChainedPlatform_01C9BF(r9) & 1)
      v18[64].ypos = -16;
    if (R8 == 9) {
      pt2.x = r4w;
      pt2.y = r9;
    }
    v15 += 4;
  } while ((--R8 & 0x80) == 0);
  uint8 v22 = spr_current_slotid;
  get_OamEnt(oam_buf, spr_oamindex[spr_current_slotid])[65].ypos = -16;
  if (!flag_sprites_locked) {
    Spr05F_BrownChainedPlatform_UpdateAngle(v22);
    sub_1C9EC(v22, pt2);
  }
}

uint8 Spr05F_BrownChainedPlatform_01C9BF(uint16 r9) {  // 01c9bf
  // Screen shape: a tile is vertically off the picture, not the native view (0 = upstream).
  int t = SmwSpriteMarginTop(), b = SmwSpriteMarginBottom();
  return (uint16)(r9 + 16 + t - mirror_current_layer1_ypos) >= 0x100 + t + b;
}

void sub_1C9DA(uint8 k) {  // 01c9da
  if (spr_table160e[k]) {
    spr_table160e[k] = 0;
    Spr05F_BrownChainedPlatform_01C9E2(k);
  }
}

void Spr05F_BrownChainedPlatform_01C9E2(uint8 k) {  // 01c9e2
  PlayerDraw();
  spr_current_slotid = k;
}

void sub_1C9EC(uint8 k, PointU16 pt) {  // 01c9ec
  uint16 t = pt.x - mirror_current_layer1_xpos + 16;
  uint8 v1 = flag_sprites_locked | (t >= 0x120);
  spr_table15c4[k] = v1;
  if (!v1) {
    uint8 v2 = Spr05F_BrownChainedPlatform_01CA9C(k, pt);
    spr_table1602[k] = 0;
    if (v2 & 1) {
      spr_table160e[k] = 1;
      uint8 r3 = pt.y - mirror_current_layer1_ypos;
      uint8 r14 = pt.y - mirror_current_layer1_ypos - 8;
      if ((uint8)(player_on_screen_pos_y + 24) < r14) {
        if ((player_yspeed & 0x80) == 0) {
          player_yspeed = 0;
          misc_player_on_solid_sprite = 3;
          spr_table1602[k] = 3;
          uint8 r15 = player_riding_yoshi_flag ? 56 : 40;
          player_ypos = pt.y - r15;
          if ((player_blocked_flags & 3) == 0)
            player_xpos += (int8)sprites_position_disp;
          Spr05F_BrownChainedPlatform_01C9E2(k);
          if ((io_controller_press1 & 0x80) == 0)
            player_hide_player_tile_flags = -1;
          if (counter_global_frames & 1) {
            uint8 v6 = (PAIR16(spr_table1528[k], spr_table151c[k]) + 0x80) >> 8 & 1;
            uint8 v7 = spr_table1504[k];
            if (v7 != kSpr05F_BrownChainedPlatform_DATA_01C9D8[v6])
              spr_table1504[k] = kSpr05F_BrownChainedPlatform_DATA_01C9D6[v6] + v7;
          }
        } else {
          Spr05F_BrownChainedPlatform_01C9E2(k);
        }
      }
    } else {
      sub_1C9DA(k);
    }
  }
}

uint8 Spr05F_BrownChainedPlatform_01CA9C(uint8 k, PointU16 pt) {  // 01ca9c
  CollInfo ci;
  SetHiLo(&ci.r10, &ci.r4, pt.x - 24);
  ci.r6 = 64;
  SetHiLo(&ci.r11, &ci.r5, pt.y - 12);
  ci.r7 = 19;
  StandardSpriteToSpriteCollisionChecks_GetMarioClipping(&ci);
  return StandardSpriteToSpriteCollisionChecks_CheckContact(&ci);
}

CalcTiltPlatformArgs Spr05F_BrownChainedPlatform_01CACB(uint8 k) {  // 01cacb
  CalcTiltPlatformArgs rv;
  rv.temp14bc = 80;
  rv.temp14bf = 0;
  misc_rotating_object_xradius_hi = 0;
  rv.temp14b0 = GetSprXPos(k) - 80;
  rv.temp14b2 = GetSprYPos(k);
  misc_m7_rotation = PAIR16(spr_table1528[k], spr_table151c[k]);
  return rv;
}

void GetSineAndCosineOfTiltingPlatform() {  // 01cb20
  sprites_brown_roating_platform_angle_sign1 = HIBYTE(misc_m7_rotation);
  sprites_brown_rotating_platform_sine = kCircleCoordinates[(uint16)((2 * misc_m7_rotation) & 0x1FF) >> 1];
  uint16 r0w = misc_m7_rotation + 128;
  sprites_brown_rotating_platform_cosine = kCircleCoordinates[(uint16)((2 * (misc_m7_rotation + 128)) & 0x1FF) >> 1];
  sprites_brown_roating_platform_angle_sign2 = r0w >> 8;
}

PointU16 CalculateCircleCoordinatesForTiltingPlaform(CalcTiltPlatformArgs inp) {  // 01cb53
  unsigned int v5;
  unsigned int v10;

  uint16 r2w = sprites_brown_rotating_platform_cosine;
  uint16 r0w = inp.temp14bc;
  uint32 out = CalculateCircleCoordinatesForTiltingPlaform_01CC28(r0w, r2w);
  bool sign = sprites_brown_roating_platform_angle_sign2 & 1;
  uint16 v0 = out;
  if (sign)
    v0 = -v0;
  uint16 r8w = v0;
  uint16 v1 = out >> 16;
  if (sign)
    v1 = -v1;
  uint16 r10w = v1;
  r2w = sprites_brown_rotating_platform_sine;
  r0w = inp.temp14bf;
  out = CalculateCircleCoordinatesForTiltingPlaform_01CC28(r0w, r2w);
  sign = sprites_brown_roating_platform_angle_sign1 & 1;
  uint16 v2 = out;
  if (sign)
    v2 = -v2;
  uint16 v3 = out >> 16;
  if (sign)
    v3 = -v3;
  v5 = __PAIR32__(r10w, r8w) + __PAIR32__(v3, v2);
  uint16 temp14b8_ = inp.temp14b0 + (v5 >> 8);
  r2w = sprites_brown_rotating_platform_cosine;
  r0w = inp.temp14bf;
  out = CalculateCircleCoordinatesForTiltingPlaform_01CC28(r0w, r2w);
  sign = sprites_brown_roating_platform_angle_sign2 & 1;
  uint16 v6 = out;
  if (sign)
    v6 = -v6;
  r8w = v6;
  uint16 v7 = out >> 16;
  if (sign)
    v7 = -v7;
  r10w = v7;
  r2w = sprites_brown_rotating_platform_sine;
  r0w = inp.temp14bc;
  out = CalculateCircleCoordinatesForTiltingPlaform_01CC28(r0w, r2w);
  sign = sprites_brown_roating_platform_angle_sign1 & 1;
  uint16 v8 = out;
  if (sign)
    v8 = -v8;
  uint16 v9 = out >> 16;
  if (sign)
    v9 = -v9;
  v10 = __PAIR32__(v9, v8) - __PAIR32__(r10w, r8w);
  uint16 temp14ba_ = inp.temp14b2 - (v10 >> 8);
  return (PointU16) { .x = temp14b8_, .y = temp14ba_ };
}

uint32 CalculateCircleCoordinatesForTiltingPlaform_01CC28(uint16 R0_W_, uint16 R2_W_) {  // 01cc28
  uint8 r4, r5, r6, r7;

  uint16 mult;
  
  mult = Mult8x8(R0_W_, R2_W_);
  r4 = mult;
  r5 = mult >> 8;

  mult = Mult8x8(R0_W_, R2_W_ >> 8);
  uint16 t = r5 + (mult & 0xff);
  r5 = t;
  r6 = (t >> 8) + (mult >> 8);

  mult = Mult8x8(R0_W_ >> 8, R2_W_);

  t = r5 + (mult & 0xff);
  r5 = t;
  r6 += (t >> 8) + (mult >> 8);

  mult = Mult8x8(R0_W_ >> 8, R2_W_ >> 8);

  t = r6 + (mult & 0xff);
  r6 = t;
  r7 = (t >> 8) + (mult >> 8);

  return r7 << 24 | r6 << 16 | r5 << 8 | r4;
}

CheckPlatformCollRet CheckTiltingPlatformCollision(uint16 temp14b4, uint16 temp14b6) {  // 01cc9d
  CheckPlatformCollRet rv = { 0 };
  if (temp14b4 >= 256 || temp14b6 >= 256) {
    rv.out_of_bounds = true;
    return rv;
  }
  CalcTiltPlatformArgs args = {
    .temp14b0 = mirror_m7_center_xpos,
    .temp14b2 = mirror_m7_center_ypos,
    .temp14bc = temp14b4 - mirror_m7_center_xpos,
    .temp14bf = temp14b6 - mirror_m7_center_ypos,
  };
  GetSineAndCosineOfTiltingPlatform();
  PointU16 pt = CalculateCircleCoordinatesForTiltingPlaform(args);
  rv.pt = pt;
  rv.retval = sprites_cutscene_sprite_table_0AF6[pt.y & 0xF0 | (pt.x >> 4) & 0xF] >= 0x15;
  return rv;
}

void Spr05F_BrownChainedPlatform_UpdateAngle(uint8 k) {  // 01ccf0
  uint16 t = spr_table1510[k] + (uint8)(16 * spr_table1504[k]);
  spr_table1510[k] = t;
  int8 spd = (int8)spr_table1504[k] >> 4;
  uint16 pos = PAIR16(spr_table1528[k], spr_table151c[k]) + spd + (t >> 8);
  spr_table151c[k] = pos;
  spr_table1528[k] = pos >> 8;
}

void Spr029_KoopaKids_Init(uint8 k) {  // 01cd2f
  uint8 v1 = spr_ypos_lo[k] >> 4;
  spr_table00c2[k] = v1;
  if (v1 < 5) {
    spr_ypos_lo[k] = -112;
    if (v1 < 3) {
      spr_table157c[k] = 1;
      misc_m7_angle = 0x2020;
      InitializeMode7TilemapsAndPalettes(k);
      uint8 v2 = kSpr029_KoopaKids_Init_DATA_01CD92[spr_table00c2[k]];
      spr_table187b[k] = v2;
      if (v2 == 1) {
        spr_table1534[k] = 38;
        spr_table160e[k] = -40;
      } else {
        if (!v2)
          spr_xpos_lo[k] = 112;
        spr_xpos_hi[k] = 1;
      }
    } else {
      Spr029_KoopaKids_Init_SetPosition(k);
      SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
    }
  } else {
    spr_xpos_lo[k] = 120;
    SetSprYPos(k, 0x140);
    spr_decrementing_table1540[k] = 0x80;
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_GetDrawInfo(uint8 k) {  // 01cda7
  GetDrawInfo_Bank01_ReturnsTwice(k);
}

void Spr029_KoopaKid_MortonRoyLudwig(uint8 k) {  // 01cdab
  player_freeze_player_flag = 0;
  uint8 v1 = spr_table1602[k];
  if (v1 < 0x1B) {
    uint8 v2 = kSpr029_KoopaKid_MortonRoyLudwig_DATA_01CDA5[spr_table157c[k]];
    if (spr_decrementing_table15ac[k] < 8)
      v2 ^= 0x80;
    v1 = v2 + kSpr029_KoopaKid_MortonRoyLudwig_DATA_01CD9C[spr_table1602[k]] +
         kSpr029_KoopaKid_MortonRoyLudwig_DATA_01CD99[spr_table00c2[k]];
  }
  misc_mode7_tilemap_index = v1;
  UpdateMode7SpriteAnimations(k);
  Spr029_KoopaKid_MortonRoyLudwig_GetDrawInfo(k);
  if (!flag_sprites_locked) {
    Spr029_KoopaKid_MortonRoyLudwig_01D2A8(k);
    Spr029_KoopaKid_MortonRoyLudwig_01D3B1(k);
    if (spr_table187b[k] != 1 && !spr_decrementing_table163e[k]) {
      uint8 v3 = spr_table157c[k];
      spr_table157c[k] = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
      if (v3 != spr_table157c[k])
        spr_decrementing_table15ac[k] = 16;
    }
    kSpr029_KoopaKid_MortonRoyLudwig_StatePtrs[spr_table151c[k]](k);
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_01CE1E(uint8 k) {  // 01ce1e
  if (spr_table187b[k] == 1) {
    flag_layer1_horiz_scroll_level_setting = 0;
    ++sprites_morton_and_roy_left_pillar_status;
    sprites_morton_and_roy_left_pillar_yposition = 0;
    ++flag_sprites_locked;
    ++spr_table151c[k];
  } else if ((uint8)mirror_current_layer1_xpos >= 0x7E) {
    ++spr_table151c[k];
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_01CE3E(uint8 k) {  // 01ce3e
  player_xspeed = 0;
  UpdateNormalSpritePosition_Y(k);
  uint8 v1 = spr_yspeed[k];
  if (sign8(v1 - 64))
    v1 += 3;
  spr_yspeed[k] = v1;
  if (Spr029_KoopaKid_MortonRoyLudwig_01D0C0(k) & 1) {
    ++spr_table151c[k];
    if (spr_table00c2[k] >= 2)
      spr_decrementing_table1540[k] = -1;
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_State02(uint8 k) {  // 01ce5f
  kSpr029_KoopaKid_MortonRoyLudwig_AttackRoutinePtrs[spr_table00c2[k]](k);
}

void Spr029_KoopaKid_MortonRoyLudwig_ProcessLudwigsAttacks(uint8 k) {  // 01ce6b
  uint8 v5;

  uint8 v1 = spr_table1528[k];
  if (v1) {
    if (v1 == 1) {
      if (spr_decrementing_table1540[k] || (v5 = CheckPlayerPositionRelativeToSprite_Bank01_X(k), v5 != spr_xpos_hi[k])) {
        uint8 v6 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
        if (spr_xspeed[k] != kSpr029_KoopaKid_MortonRoyLudwig_LudwigMaxXSpeed[v6])
          spr_xspeed[k] += kSprXXX_ParachutingEnemy_DATA_01D4E7[v6];
        UpdateNormalSpritePosition_X(k);
        spr_table1602[k] = kSpr029_KoopaKid_MortonRoyLudwig_DATA_01CEB0[(counter_local_frames >> 2) & 3];
      } else {
        ++spr_table1528[k];
        spr_table160e[k] = kSpr029_KoopaKid_MortonRoyLudwig_DATA_01CEB4[v5];
        spr_decrementing_table1540[k] = 48;
        spr_decrementing_table1558[k] = 96;
        spr_yspeed[k] = -40;
      }
    } else {
      if (v1 != 2) {
        Unreachable();
        return;
      }
      uint8 v8 = spr_decrementing_table1540[k];
      if (v8) {
        if (v8 == 1) {
          spr_xspeed[k] = spr_table160e[k];
          io_sound_ch3 = 8;
        }
        int8 v9 = spr_xspeed[k];
        if (v9) {
          spr_xspeed[k] += (v9 < 0) ? 1 : -1;
        }
        return;
      }
      if (Spr029_KoopaKid_MortonRoyLudwig_01D0C0(k) && (spr_yspeed[k] & 0x80) == 0) {
        spr_xspeed[k] = spr_yspeed[k] = 0;
        spr_table1528[k] = 0;
        goto LABEL_14;
      }
      UpdateNormalSpritePosition_X(k);
      UpdateNormalSpritePosition_Y(k);
      if (!(counter_global_frames & 1) && (int8)spr_yspeed[k] <= 111)
        ++spr_yspeed[k];
      if (spr_decrementing_table1558[k] || misc_m7_rotation) {
        int8 v10 = __CFSHL__(spr_xspeed[k], 1) ? -4 : 4;
        misc_m7_rotation = (misc_m7_rotation + v10) & 0x1ff;
      }
      uint8 v13 = 6;
      if ((int8)spr_yspeed[k] >= 8) {
        v13 = 5;
        if (spr_yspeed[k] >= 0x10)
          v13 = 2;
      }
      spr_table1602[k] = v13;
    }
  } else {
    misc_m7_rotation = 0;
    uint8 v2 = spr_decrementing_table1540[k];
    if (!v2) {
      ++spr_table1528[k];
LABEL_14:
      spr_decrementing_table1540[k] = -1;
      return;
    }
    int8 v3 = 3;
    if ((v2 & 0x30) == 0)
      v3 = 4;
    uint8 v4 = v3;
    if (spr_decrementing_table15ac[k])
      v4 = 5;
    spr_table1602[k] = v4;
    if ((spr_decrementing_table1540[k] & 0x3F) == 46) {
      spr_decrementing_table163e[k] = 48;
      Spr029_KoopaKid_MortonRoyLudwig_01D059(k);
    }
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_State03_Hurt(uint8 k) {  // 01cf7d
  UpdateNormalSpritePosition_Y(k);
  ++spr_yspeed[k];
  Spr029_KoopaKid_MortonRoyLudwig_01D0C0(k);
  uint8 v1 = spr_decrementing_table1540[k];
  if (v1) {
    if (v1 < 0x40) {
      if ((uint8)misc_m7_angle != 32)
        LOBYTE(misc_m7_angle) = misc_m7_angle + 1;
      if (HIBYTE(misc_m7_angle) != 32)
        --HIBYTE(misc_m7_angle);
      spr_table1602[k] = 7;
    } else if (v1 == 64) {
      if (++spr_table1626[k] >= 3)
        Spr029_KoopaKid_MortonRoyLudwig_01CFD0(k);
    } else {
      spr_table1602[k] = (counter_local_frames & 4) != 0 ? 7 : 6;
    }
  } else {
    spr_table151c[k] = 2;
    if (spr_table00c2[k])
      spr_table164a[k] = 32;
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_01CFD0(uint8 k) {  // 01cfd0
  io_sound_ch1 = 31;
  spr_table151c[k] = 4;
  spr_decrementing_table1540[k] = 19;
}

void Spr029_KoopaKid_MortonRoyLudwig_State04_Dying(uint8 k) {  // 01cfe0
  uint8 v1 = spr_decrementing_table1540[k];
  if (v1) {
    AddSprYPos(k, -1);
    --HIBYTE(misc_m7_angle);
    if ((v1 & 3) != 0)
      LOBYTE(misc_m7_angle) = misc_m7_angle - 1;
  } else {
    misc_m7_rotation = (misc_m7_rotation + 6) & 0x1ff;
    LOBYTE(misc_m7_angle) = misc_m7_angle + 1;
    ++HIBYTE(misc_m7_angle);
  }
  if (HIBYTE(misc_m7_angle) >= 0xA0) {
    if (!spr_xoffscreen_flag[k]) {
      smoke_spr_spriteid[0] = 1;
      smoke_spr_xpos_lo[0] = spr_xpos_lo[k] - 8;
      smoke_spr_ypos_lo[0] = spr_ypos_lo[k] + 8;
      smoke_spr_timer[0] = 27;
    }
    spr_ypos_lo[k] = -48;
    UpdateMode7SpriteAnimations(k);
    ++spr_table151c[k];
    spr_decrementing_table1540[k] = 48;
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_State05_ActivateLevelEnd(uint8 k) {  // 01d043
  if (!spr_decrementing_table1540[k]) {
    ++misc_currently_active_boss_end_cutscene;
    --timer_end_level;
    io_music_ch1 = 11;
    spr_current_status[k] = 0;
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_01D059(uint8 k) {  // 01d059
  io_sound_ch3 = 23;
  uint8 j = 4;
  while (spr_current_status[j]) {
    if ((--j & 0x80) != 0)
      return;
  }
  spr_current_status[j] = 8;
  spr_spriteid[j] = 52;
  SetSprYPos(j, GetSprYPos(k) + 3);
  SetSprXPos(j, GetSprXPos(k) + (int8)kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D057[spr_table157c[k]]);
  InitializeNormalSpriteRAMTables(j);
  spr_table157c[j] = spr_table157c[k];
  spr_xspeed[j] = kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D0BE[spr_table157c[j]];
  spr_decrementing_table1540[j] = 48;
}

uint8 Spr029_KoopaKid_MortonRoyLudwig_01D0C0(uint8 k) {  // 01d0c0
  if ((spr_yspeed[k] & 0x80) != 0 || spr_ypos_hi[k])
    return 0;
  uint8 t = kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D0DE[(HIBYTE(misc_m7_angle) >> 1) - 8];
  if (spr_ypos_lo[k] < t)
    return 0;
  spr_ypos_lo[k] = t;
  spr_yspeed[k] = 0;
  return 1;
}

void Spr029_KoopaKid_MortonRoyLudwig_ProcessRoysAttacks(uint8 k) {  // 01d116
  uint8 v1 = spr_table1528[k];
  if (v1) {
    if (v1 == 1) {
      uint8 v14 = spr_decrementing_table1540[k];
      if (v14) {
        if (v14 == 1) {
          spr_table1528[k] = 0;
          uint8 v15 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
          spr_table157c[k] = v15;
          spr_table1594[k] = (2 * v15) ^ 2;
          spr_decrementing_table15ac[k] = 10;
        }
      } else {
        spr_table1602[k] = 6;
        UpdateNormalSpritePosition_Y(k);
        if (spr_yspeed[k] < 0x70)
          spr_yspeed[k] += 4;
        if (misc_m7_rotation)
          misc_m7_rotation = (misc_m7_rotation + 8) & 0x1ff;
        if (Spr029_KoopaKid_MortonRoyLudwig_01D0C0(k)) {
          timer_shake_layer1 = 32;
          if (!player_in_air_flag)
            timer_stun_player = 40;
          io_sound_ch3 = 9;
          spr_decrementing_table1540[k] = 40;
          misc_m7_rotation = 0;
        }
      }
    } else {
      Unreachable();
    }
    return;
  }
  int8 v2 = counter_local_frames >> 1;
  if (spr_table1626[k] < 2)
    v2 = counter_local_frames >> 2;
  uint8 v3 = kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D142[v2 & 3];
  if (spr_decrementing_table15ac[k])
    v3 = 5;
  spr_table1602[k] = v3;
  uint8 v4 = spr_table164a[k];
  if (v4) {
    if ((int8)spr_xpos_lo[k] >= 80) {
      --spr_table164a[k];
      if (!(v4 & 1)) {
        ++spr_table1534[k];
        --spr_table160e[k];
      }
    }
  }
  uint8 arr[8] = {
    spr_table1534[k], spr_table1534[k],
    spr_table160e[k], spr_table160e[k], spr_table160e[k], spr_table160e[k],
    spr_table1534[k], spr_table1534[k],
  };
  if ((uint8)(2 * misc_m7_rotation)) {
LABEL_34:;
    uint8 v12 = spr_table157c[k];
    misc_m7_rotation = (misc_m7_rotation + PAIR16(kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D23B[v12], kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D239[v12])) & 0x1ff;
    return;
  }
  uint8 v5 = spr_table1594[k];
  if (!(v5 & 1)) {
    uint8 v6 = spr_xpos_lo[k];
    if (v5) {
      if (v6 < spr_table160e[k])
        goto LABEL_25;
    } else if (v6 >= spr_table1534[k]) {
      goto LABEL_25;
    }
    goto LABEL_33;
  }
  if (!spr_table157c[k])
    v5 += 4;
  spr_xpos_lo[k] = arr[v5];
  uint8 v7 = spr_table1594[k];
  uint8 v8 = spr_ypos_lo[k];
  if (v7 != 3) {
    if (v8 >= kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D13E[v7])
      goto LABEL_25;
    goto LABEL_33;
  }
  if (v8 >= kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D13E[3]) {
LABEL_33:
    spr_table1594[k] = (kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D23D[spr_table157c[k]] + spr_table1594[k]) & 3;
    goto LABEL_34;
  }
LABEL_25:;
  uint8 v9 = spr_table1626[k];
  if (v9 >= 2)
    v9 = 2;
  uint8 v10 = spr_table1594[k] + 4 * v9;
  spr_xspeed[k] = kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D122[v10];
  spr_yspeed[k] = kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D12E[v10];
  UpdateNormalSpritePosition_X(k);
  UpdateNormalSpritePosition_Y(k);
  uint8 v11 = spr_table1594[k];
  if (!spr_table157c[k])
    v11 ^= 2;
  if (v11 == 2) {
    if ((uint8)(player_current_xpos - GetSprXPos(k) + 16) < 0x20)
      ++spr_table1528[k];
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_01D2A8(uint8 k) {  // 01d2a8
  if (spr_table151c[k] < 3 && (spr_table187b[k] != 3 || spr_table1528[k] < 3)) {
    CollInfo ci;
    StandardSpriteToSpriteCollisionChecks_GetMarioClipping(&ci);
    Spr029_KoopaKid_MortonRoyLudwig_01D40B(k, &ci);
    if (StandardSpriteToSpriteCollisionChecks_CheckContact(&ci)) {
      if (!spr_decrementing_table1fe2[k]) {
        spr_decrementing_table1fe2[k] = 8;
        if (player_in_air_flag) {
          if (spr_table1602[k] < 0x10 && spr_table1602[k] >= 6 || (uint8)(player_ypos + 8) >= spr_ypos_lo[k]) {
            sub_1D31E(k);
          } else if (spr_table1594[k] & 1) {
            sub_1D334(k);
          } else if ((player_yspeed & 0x80) == 0) {
            Spr029_KoopaKid_MortonRoyLudwig_01D351(k);
            player_yspeed = -48;
            io_sound_ch1 = 2;
            if (spr_table1602[k] < 0x1B) {
              uint8 v1 = HIBYTE(misc_m7_angle) >> 1;
              misc_m7_angle = 0x2818;
              uint8 v2 = kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D0DE[12] - kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D0DE[v1 - 8];
              AddSprYPos(k, v2);
              spr_xspeed[k] = 0;
              spr_yspeed[k] = 0;
              spr_decrementing_table1540[k] = 0x80;
              spr_table151c[k] = 3;
              io_sound_ch3 = 40;
            } else {
              Spr029_KoopaKid_MortonRoyLudwig_01D309(k);
            }
          }
        } else {
          DamagePlayer_Hurt();
        }
      }
    }
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_01D309(uint8 k) {  // 01d309
  player_xspeed = sign8(spr_xpos_lo[k] - 8 - player_xpos) ? 32 : -32;
}

void sub_1D31E(uint8 k) {  // 01d31e
  io_sound_ch1 = 1;
  if ((player_yspeed & 0x80) == 0) {
    Spr029_KoopaKid_MortonRoyLudwig_01D309(k);
    player_yspeed = -48;
  } else {
    player_yspeed = 16;
  }
}

void sub_1D334(uint8 k) {  // 01d334
  io_sound_ch1 = 1;
  if ((player_yspeed & 0x80) == 0) {
    player_xspeed = ((spr_xpos_lo[k] & 0x80) != 0) ? -32 : 32;
    player_yspeed = -80;
  } else {
    player_yspeed = 32;
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_01D351(uint8 k) {  // 01d351
  uint16 xpos = GetSprXPos(k), ypos = GetSprYPos(k);
  SetSprXPos(k, xpos - 8);
  spr_ypos_lo[k] += 8;
  SpawnContactEffectFromAbove(k);
  SetSprXYPos(k, xpos, ypos);
}

void Spr029_KoopaKid_MortonRoyLudwig_01D3B1(uint8 k) {  // 01d3b1
  if (spr_table151c[k] < 3) {
    for (uint8 i = 10; i != 7; --i) {
      sprites_second_tracked_sprite_index = i;
      if (ext_spr_spriteid[i] == 5) {
        CollInfo ci;
        SetHiLo(&ci.r8, &ci.r0, PAIR16(ext_spr_xpos_hi[i], ext_spr_xpos_lo[i]));
        SetHiLo(&ci.r9, &ci.r1, PAIR16(ext_spr_ypos_hi[i], ext_spr_ypos_lo[i]));
        ci.r2 = 8;
        ci.r3 = 8;
        Spr029_KoopaKid_MortonRoyLudwig_01D40B(k, &ci);
        if (StandardSpriteToSpriteCollisionChecks_CheckContact(&ci)) {
          ext_spr_spriteid[i] = 1;
          ext_spr_decrementing_table176f[i] = 15;
          io_sound_ch1 = 1;
          if (++spr_table1626[k] >= 0xC)
            Spr029_KoopaKid_MortonRoyLudwig_01CFD0(k);
        }
      }
    }
  }
}

void Spr029_KoopaKid_MortonRoyLudwig_01D40B(uint8 k, CollInfo *ci) {  // 01d40b
  SetHiLo(&ci->r10, &ci->r4, GetSprXPos(k) - 8);
  ci->r6 = 16;
  ci->r7 = 16;
  uint8 v2 = (spr_table1602[k] >= 0x69) ? 19 : 8;
  SetHiLo(&ci->r11, &ci->r5, GetSprYPos(k) + v2);
}

void Spr034_LudwigFireball(uint8 k) {  // 01d44e
  if (!(player_freeze_player_flag | flag_sprites_locked) && spr_decrementing_table1540[k] < 0x10) {
    if (!spr_decrementing_table1540[k]) {
      SetNormalSpriteAnimationFrame(k);
      SetNormalSpriteAnimationFrame(k);
      CheckPlayerToNormalSpriteCollision(k);
    }
    UpdateNormalSpritePosition_X(k);
    uint16 r0w = GetSprXPos(k) + 32;
    if (r0w >= 0x230)
      spr_current_status[k] = 0;
  }
  GetDrawInfoRes drt;
  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  uint8 r3 = 2 * spr_table1602[k];
  uint8 r2 = 2 * spr_table157c[k];
  uint8 v2 = kSpr034_LudwigFireball_OAMIndexes[k];
  spr_oamindex[k] = v2;
  uint8 v3 = v2;
  int8 v4 = spr_decrementing_table1540[k] < 8;
  uint8 v9;
  do {
    v9 = v4;
    int8 v8 = v4;
    uint8 v5 = r2 + v4;
    OamEnt *oam = get_OamEnt(oam_buf, v3);
    oam[64].xpos = kSpr034_LudwigFireball_XDisp[v5] + drt.x;
    uint8 v7 = ((counter_local_frames & 2) != 0) ? 0x80 : 0;
    oam[64].flags = kSpr034_LudwigFireball_Prop[v5] | v7;
    oam[64].ypos = drt.y + 2;
    oam[64].charnum = kSpr034_LudwigFireball_Tiles[(uint8)(r3 + v8)];
    v3 += 4;
    v4 = v9 - 1;
  } while (v4 >= 0);
  FinishOAMWrite(k, 2, 1);
}

void Spr03F_ParachuteGoomba(uint8 k) {  // 01d4fb
  if (spr_current_status[k] != 8)
    goto LABEL_25;
  if (!flag_sprites_locked && !spr_decrementing_table1540[k]) {
    if (counter_global_frames & 1)
      AddSprYPos(k, 1);
    if (!spr_table151c[k]) {
      if (counter_global_frames & 1) {
        uint8 v2 = spr_table00c2[k] & 1;
        uint8 v3 = kSprXXX_ParachutingEnemy_DATA_01D4E7[v2] + spr_table1570[k];
        spr_table1570[k] = v3;
        if (v3 == kSprXXX_ParachutingEnemy_DATA_01D4E9[v2])
          ++spr_table00c2[k];
      }
      uint8 v17 = spr_xspeed[k];
      uint8 v4 = kSprXXX_ParachutingEnemy_DATA_01D4EB[spr_table1570[k]];
      if (spr_table00c2[k] & 1)
        v4 = -v4;
      spr_xspeed[k] += v4;
      UpdateNormalSpritePosition_X(k);
      spr_xspeed[k] = v17;
    }
  }
  SubOffscreen_Bank01_Entry1(k);
  misc_scratch7e185e = 0;
  uint8 v5 = -16;
  uint8 v6 = spr_decrementing_table1540[k];
  if (v6) {
    misc_scratch7e185e = (v6 >> 1) ^ 0xF;
    v5 = misc_scratch7e185e - 16;
  }
  uint16 old_y = GetSprYPos(k);
  SetSprYPos(k, old_y + (0xff00 | v5));
  uint8 v14 = spr_table15f6[k];
  spr_table15f6[k] = v14 & 0xF1 | 6;
  uint8 v7 = spr_table1570[k];
  spr_table1602[k] = kSprXXX_ParachutingEnemy_DATA_01D55E[v7];
  spr_table157c[k] = kSprXXX_ParachutingEnemy_DATA_01D56E[v7];
  GenericGFXRtDraw1Tile16x16(k);
  spr_table15f6[k] = v14;
  spr_oamindex[k] += 4;
  uint16 old_x = GetSprXPos(k);
  uint8 v8 = spr_table1570[k];
  AddSprXPos(k, PAIR16(kSprXXX_ParachutingEnemy_DATA_01D58E[v8], kSprXXX_ParachutingEnemy_DATA_01D57E[v8]));
  AddSprYPos(k, (int8)(kSprXXX_ParachutingEnemy_DATA_01D59E[v8] - misc_scratch7e185e));
  uint8 v11 = spr_table1602[k] - 12;
  if (spr_table1602[k] == 13)
    v11 += spr_table157c[k];
  spr_table1602[k] = v11;
  if (spr_decrementing_table1540[k])
    spr_table1602[k] = 0;
  GenericGFXRtDraw4Tiles8x8Square(k, kSprXXX_ParachutingEnemy_DATA_01D5B0[spr_table1602[k]]);
  CheckPlayerAndNormalSpriteCollisions(k);
  uint8 v12 = spr_decrementing_table1540[k];
  if (v12) {
    if (v12 == 1) {
      spr_yspeed[k] = 0;
      SetSprYPos(k, old_y);
      spr_decrementing_table1540[k] = 0x80;
LABEL_25:
      spr_spriteid[k] = kSprXXX_ParachutingEnemy_DATA_01D5AE[(uint8)(spr_spriteid[k] - 63)];
      InitializeNormalSpriteRAMTables_YXPPCCCTAndPropertyTables(k);
      return;
    }
    HandleNormalSpriteLevelCollision(k);
    if (CheckNormalSpriteLevelColl_Floor(k))
      SetNormalSpriteYSpeedBasedOnSlope(k);
    UpdateNormalSpritePosition_Y(k);
    ++spr_yspeed[k];
  } else if ((counter_global_frames ^ k) & 1) {
    HandleNormalSpriteLevelCollision(k);
    if (CheckNormalSpriteLevelColl_Wall(k)) {
      spr_table151c[k] = 1;
      spr_table1570[k] = 7;
    }
    if (CheckNormalSpriteLevelColl_Floor(k))
      spr_decrementing_table1540[k] = 32;
  }
  SetSprXPos(k, old_x);
  SetSprYPos(k, old_y);
}

void SprXXX_ParachutingEnemy_Return(uint8 k) {  // 01d6c3
  ;
}

void SprXXX_LineGuided_Init_LineGuideRopeEntry(uint8 k) {  // 01d6c4
  if (k >= 6 && sprites_sprite_memory_setting)
    ++spr_property_bits1662[k];
  ++spr_decrementing_table1540[k];
  SprXXX_LineGuided_LineFuzzyPlats(k);
  SprXXX_LineGuided_LineFuzzyPlats(k);
  ++spr_table1626[k];
}

void SprXXX_LineGuided_Init_CheckerboardLineGuidePlatformEntry(uint8 k) {  // 01d6d2
  bool v1 = (spr_xpos_lo[k] & 0x10) == 0x10;
  spr_table1602[k] = spr_xpos_lo[k] & 0x10 ^ 0x10;
  if (!v1)
    ++spr_property_bits1662[k];
  ++spr_decrementing_table1540[k];
  SprXXX_LineGuided_LineFuzzyPlats(k);
  SprXXX_LineGuided_LineFuzzyPlats(k);
  ++spr_table1626[k];
}

void SprXXX_LineGuided_Init_ChainsawEntry(uint8 k) {  // 01d6ed
  ++spr_table187b[k];
  if ((spr_xpos_lo[k] & 0x10) != 0) {
    ++spr_table157c[k];
    spr_xpos_lo[k] += 15;
  } else {
    AddSprXPos(k, -0x140);
  }
  SprXXX_LineGuided_Init_BrownLineGuidePlatformEntry(k);
}

void SprXXX_LineGuided_Init_BrownLineGuidePlatformEntry(uint8 k) {  // 01d711
  spr_decrementing_table1540[k] = 2;
}

void SprXXX_LineGuided_ChainsawEntry(uint8 k) {  // 01d719
  uint8 r2 = counter_local_frames ^ (4 * k);
  if (!(flag_sprites_locked | r2 & 7)) {
    uint8 r0 = kSprXXX_LineGuided_DATA_01D717[(r2 & 8) != 0];
    uint8 r1 = -14;
    SpawnNormalSpriteTurnAroundSmoke_Entry2(k, r0, r1);
  }
  SprXXX_LineGuided_LineGuideGrinderEntry(k);
}

void SprXXX_LineGuided_LineGuideGrinderEntry(uint8 k) {  // 01d73a
  if (!(flag_sprites_locked | spr_table1626[k] | counter_global_frames & 7))
    io_sound_ch2 = 4;
  SprXXX_LineGuided_LineFuzzyPlats(k);
}

void SprXXX_LineGuided_LineFuzzyPlats(uint8 k) {  // 01d74a
  uint8 v1 = spr_spriteid[k];
  if (v1 == 100) {
    SprXXX_LineGuided_01DC54(k);
    uint8 v17 = spr_xpos_lo[k];
    uint8 v14 = spr_ypos_lo[k];
    SprXXX_LineGuided_01D74D(k);
    misc_scratch7e185e = spr_ypos_lo[k] - v14;
    misc_scratch7e18b6 = spr_xpos_lo[k] - v17;
    if ((player_blocked_flags & 3) != 0)
      return;
    if (!(CheckPlayerToNormalSpriteColl_01A80F(k) & 1))
      goto LABEL_13;
    if (spr_current_status[k]) {
      if (player_riding_yoshi_flag | player_carrying_something_flag1) {
LABEL_13:
        if (spr_decrementing_table163e[k]) {
          spr_decrementing_table163e[k] = 0;
          flag_player_climb_on_air = 0;
        }
        return;
      }
      spr_decrementing_table163e[k] = 3;
      if (spr_decrementing_table154c[k])
        return;
      if (!flag_player_climb_on_air) {
        if ((io_controller_hold1 & 8) == 0)
          return;
        flag_player_climb_on_air = io_controller_hold1 & 8;
      }
      if ((io_controller_press1 & 0x80) == 0) {
LABEL_25:
        player_ypos += (int8)misc_scratch7e185e;
        if (sign16(player_ypos - GetSprYPos(k)))
          ++player_ypos;
        SprXXX_LineGuided_01DA90(misc_scratch7e18b6);
        int8 v4 = spr_xpos_lo[k] - 8 - player_xpos;
        if (v4)
          SprXXX_LineGuided_01DA90(v4 >= 0 ? 1 : -1);
        if (spr_table1626[k]) {
          spr_table1626[k] = 0;
          spr_decrementing_table1540[k] = 0;
        }
        return;
      }
      player_yspeed = -80;
    }
    flag_player_climb_on_air = 0;
    spr_decrementing_table154c[k] = 16;
    goto LABEL_25;
  }
  if (v1 >= 0x65) {
    if (v1 == 104) {
      SprXXX_LineGuided_01DBD4(k);
    } else {
      if (v1 != 103) {
        CheckPlayerToNormalSpriteCollision(k);
        SprXXX_LineGuided_ChainsawDraw(k);
        goto LABEL_9;
      }
      SprXXX_LineGuided_01DC0B(k);
    }
    CheckPlayerToNormalSpriteCollision(k);
LABEL_9:
    SprXXX_LineGuided_01D74D(k);
    return;
  }
  uint8 r0 = spr_table1602[k] ? 40 : 24;
  uint16 old_x = GetSprXPos(k), old_y = GetSprYPos(k);
  AddSprXYPos(k, -r0, -8);
  NormalSpritePlatformGFXRt_DrawFlatPlatform(k);
  SetSprXPos(k, old_x);
  SetSprYPos(k, old_y);
  uint8 v19 = spr_xpos_lo[k];
  SprXXX_LineGuided_01D74D(k);
  int8 v7 = v19 - spr_xpos_lo[k];
  uint8 v20 = spr_table1528[k];
  spr_table1528[k] = -v7;
  old_x = GetSprXPos(k), old_y = GetSprYPos(k);
  r0 = spr_table1602[k] ? 40 : 24;
  AddSprXYPos(k, -r0, -8);
  if (SolidSpriteBlock(k)) {
    if (spr_table1626[k]) {
      spr_table1626[k] = 0;
      spr_decrementing_table1540[k] = 0;
    }
  }
  SetSprXPos(k, old_x);
  SetSprYPos(k, old_y);
  spr_table1528[k] = v20;
}

void SprXXX_LineGuided_01D74D(uint8 k) {  // 01d74d
  SubOffscreen_Bank01_Entry2(k);
  if (spr_decrementing_table1540[k] || !(spr_table1626[k] | flag_sprites_locked))
    kSprXXX_LineGuided_Ptrs01D762[spr_table00c2[k]](k);
}

void SprXXX_LineGuided_State01_OnLineGuide(uint8 k) {  // 01d768
  if (!flag_sprites_locked) {
    if (spr_table157c[k]) {
      SprXXX_LineGuided_01D7B0(k, spr_table1570[k] - 1);
      bool v1 = spr_table1570[k]-- == 1;
      if (v1 || spr_table187b[k] && counter_global_frames & 1 && (v1 = spr_table1570[k] == 1, --spr_table1570[k], v1))
        spr_table00c2[k] = 0;
    } else {
      SprXXX_LineGuided_01D7B0(k, spr_table1534[k]);
      ++spr_table1534[k];
      if (spr_table187b[k] && counter_global_frames & 1)
        ++spr_table1534[k];
      if (spr_table1534[k] >= spr_table1570[k])
        spr_table00c2[k] = 0;
    }
  }
}

void SprXXX_LineGuided_01D7B0(uint8 k, uint8 j) {  // 01d7b0
  uint16 t = PAIR16(spr_table1528[k], spr_table151c[k]) - 0xF9DB;
  uint8 tt = kLineGuideSpeedTableData[t + j];
  uint8 r6 = tt & 0xF;
  uint8 r7 = tt >> 4;
  spr_ypos_lo[k] = r7 + (spr_ypos_lo[k] & 0xF0);
  spr_xpos_lo[k] = r6 + (spr_xpos_lo[k] & 0xF0);
}

static const uint8 kLineGuideSpeedTable_PtrsLo[32] = { 0xdb, 0xf0, 0x5, 0x1a, 0x2f, 0x3b, 0x4b, 0x5b, 0x6b, 0x7b, 0x87, 0x93, 0xa3, 0xb3, 0xc3, 0xd3, 0xdf, 0xf4, 0x9, 0x19, 0x29, 0x39, 0x49, 0x59, 0x69, 0x79, 0x89, 0x99, 0xa9, 0xb9, 0xc9, 0xde,  };
static const uint8 kLineGuideSpeedTable_PtrsHi[32] = { 0xf9, 0xf9, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfb, 0xfb, 0xfb, 0xfb, 0xfb, 0xfb, 0xfb, 0xfb, 0xfb, 0xfb, 0xfb, 0xfb, 0xfb, 0xfb,  };

void SprXXX_LineGuided_State00_AtEndOfTile(uint8 k) {  // 01d7f4
  uint8 r4, r5;
  uint8 v1 = 3;
  int r8 = -1, r10 = -1;
  r8 = GetSprYPos(k);
  r10 = GetSprXPos(k);
  do {
    sprites_second_tracked_sprite_index = v1;
    uint16 r2w = GetSprXPos(k) + PAIR16(kSprXXX_LineGuided_DATA_01D7E5[v1], kSprXXX_LineGuided_DATA_01D7E1[v1]);
    uint16 r0w = GetSprYPos(k) + PAIR16(kSprXXX_LineGuided_DATA_01D7ED[v1], kSprXXX_LineGuided_DATA_01D7E9[v1]);
    if (spr_decrementing_table1540[k] || (r4 = r0w & 0xF0, (spr_ypos_lo[k] & 0xF0) != (r0w & 0xF0)) ||
        (r5 = r2w & 0xF0, (spr_xpos_lo[k] & 0xF0) != (r2w & 0xF0))) {
      if (SprXXX_LineGuided_01D94D(r0w, r2w))
        goto LABEL_22;
      if (blocks_currently_processed_map16_tile_lo == 0x94) {
        if (flag_on_off_switch)
          goto LABEL_13;
      } else if (blocks_currently_processed_map16_tile_lo == 0x95 && !flag_on_off_switch) {
        goto LABEL_13;
      }
      if (blocks_currently_processed_map16_tile_lo < 0x76 || blocks_currently_processed_map16_tile_lo >= 0x9A)
        goto LABEL_13;
      uint8 v7 = blocks_currently_processed_map16_tile_lo - 118;
      if (blocks_currently_processed_map16_tile_lo >= 0x96) {
LABEL_22:
        v7 = spr_table160e[k];
      } else {
        SetSprYPos(k, r0w);
        SetSprXPos(k, r2w);
      }
      spr_table151c[k] = kLineGuideSpeedTable_PtrsLo[v7];
      spr_table1528[k] = kLineGuideSpeedTable_PtrsHi[v7];
      spr_table1570[k] = kSprXXX_LineGuided_DATA_01DCD1[v7];
      spr_table1534[k] = 0;
      spr_table160e[k] = v7;
      if (spr_decrementing_table1540[k]) {
        spr_table00c2[k] = 1;
        return;
      }
      spr_table157c[k] = 0;
      uint8 v8;
      if (kSprXXX_LineGuided_DATA_01DCF1[v7]) {
        v8 = spr_ypos_lo[k] ^ ((kSprXXX_LineGuided_DATA_01DCF1[v7] == 1) ? 0xf : 0);
      } else {
        v8 = spr_xpos_lo[k];
      }
      if ((v8 & 0xF) >= 0xA && spr_table00c2[k] != 2)
        spr_table157c[k] = 1;
      uint8 r12 = spr_ypos_lo[k];
      uint8 r13 = spr_xpos_lo[k];
      SprXXX_LineGuided_State01_OnLineGuide(k);
      if ((uint8)(r12 - spr_ypos_lo[k] + 8) < 0x10 && (uint8)(r13 - spr_xpos_lo[k] + 8) < 0x10) {
        spr_table00c2[k] = 1;
        return;
      }
      SetSprYPos(k, r8);
      SetSprXPos(k, r10);
    }
LABEL_13:
    v1 = sprites_second_tracked_sprite_index - 1;
  } while ((int8)(sprites_second_tracked_sprite_index - 1) >= 0);
  if (spr_table00c2[k] != 2) {
    spr_table00c2[k] = 2;
    uint8 v5 = spr_table160e[k];
    if (spr_table157c[k])
      v5 += 32;
    int8 v6 = kSprXXX_LineGuided_DATA_01DD11[v5];
    if (v6 < 0)
      v6 *= 2;
    spr_yspeed[k] = 2 * v6;
    spr_xspeed[k] = 2 * kSprXXX_LineGuided_DATA_01DD51[v5];
    spr_decrementing_table1540[k] = 16;
  }
}

uint8 SprXXX_LineGuided_01D94D(uint16 r0w, uint16 r2w) {  // 01d94d
  uint8 r2 = r2w;
  uint8 r3 = r2w >> 8;
  uint8 v4 = r2 >> 4;
  uint8 v3 = r0w & 0xF0 | (r2 >> 4);
  uint16 r5;
  if ((misc_level_layout_flags & 1) != 0) {
    r5 = GetLevelLayoutPtr_Vertical(r0w >> 8) + PAIR16(r2w >> 8, v3);
  } else {
    r5 = GetLevelLayoutPtr_Horizontal(r2w >> 8) + PAIR16(r0w >> 8, v3);
  }
  blocks_currently_processed_map16_tile_lo = g_ram[r5];
  return kSprXXX_LineGuided_DATA_018000[v4 & 7] & g_ram[r5 + 0x10000];
}

void SprXXX_LineGuided_01DA90(uint8 a) {  // 01da90
  player_xpos += (int8)a;
}

void SprXXX_LineGuided_State02_Falling(uint8 k) {  // 01db44
  if (!flag_sprites_locked) {
    HandleNormalSpriteGravity(k);
    if (!spr_decrementing_table1540[k] && !sign8(spr_yspeed[k] - 32))
      SprXXX_LineGuided_State00_AtEndOfTile(k);
  }
}

void Spr0B4_NonLineGuideGrinder(uint8 k) {  // 01db5c
  Spr0B4_NonLineGuideGrinder_Draw(k);
  if (spr_current_status[k] == 8 && !flag_sprites_locked) {
    if ((counter_global_frames & 3) == 0)
      io_sound_ch2 = 4;
    SubOffscreen_Bank01_Entry1(k);
    CheckPlayerToNormalSpriteCollision(k);
    spr_xspeed[k] = kSpr0B4_NonLineGuideGrinder_XSpeed[spr_table157c[k]];
    HandleNormalSpriteGravity(k);
    if (CheckNormalSpriteLevelColl_Floor(k))
      spr_yspeed[k] = 0;
    if (CheckNormalSpriteLevelColl_Wall(k))
      ChangeNormalSpriteDirection(k);
  }
}

void Spr0B4_NonLineGuideGrinder_Draw(uint8 k) {  // 01dba2
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  for (uint8 i = 3; (i & 0x80) == 0; --i) {
    OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
    oam[64].xpos = kSpr0B4_NonLineGuideGrinder_XDisp[i] + drt.x;
    oam[64].ypos = kSpr0B4_NonLineGuideGrinder_YDisp[i] + drt.y;
    oam[64].charnum = counter_local_frames & 2 | 0x6C;
    oam[64].flags = kSpr0B4_NonLineGuideGrinder_Prop[i];
    drt.idx += 4;
  }
  FinishOAMWrite(k, 2, 3);
}

void SprXXX_LineGuided_01DBD4(uint8 k) {  // 01dbd4
  GenericGFXRtDraw1Tile16x16(k);
  OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
  oam[64].xpos -= 8;
  oam[64].ypos -= 8;
  bool v2 = (counter_local_frames & 4) != 0;
  oam[64].charnum = -56;
  oam[64].flags = sprites_tile_priority | kSprXXX_LineGuided_DATA_01DC09[v2];
  FinishOAMWrite(k, 2, 0);
}

void SprXXX_LineGuided_01DC0B(uint8 k) {  // 01dc0b
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  for (uint8 i = 3; (i & 0x80) == 0; --i) {
    OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
    oam[64].xpos = kSprXXX_LineGuided_DATA_01DC3B[i] + drt.x;
    oam[64].ypos = kSprXXX_LineGuided_DATA_01DC3F[i] + drt.y;
    oam[64].charnum = counter_local_frames & 2 | 0x6C;
    oam[64].flags = kSprXXX_LineGuided_DATA_01DC43[i];
    drt.idx += 4;
  }
  FinishOAMWrite(k, 2, 3);
}

void SprXXX_LineGuided_01DC54(uint8 k) {  // 01dc54
  GetDrawInfoRes drt; 
  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  drt.x -= 8;
  drt.y -= 8;
  uint8 r2 = ((uint8)(counter_local_frames ^ (4 * k)) >> 3) & 3;
  uint8 v1 = 5;
  if (k >= 6 && sprites_sprite_memory_setting)
    v1 = 9;
  uint8 r3 = v1;
  uint8 v2 = spr_oamindex[k];
  uint8 v3 = 0;
  do {
    OamEnt *oam = get_OamEnt(oam_buf, v2);
    oam[64].xpos = drt.x;
    uint8 v5 = drt.y;
    oam[64].ypos = drt.y;
    drt.y = v5 + 16;
    oam[64].charnum = v3 ? kSprXXX_LineGuided_LineGuideRopeTiles[v3] : kSprXXX_LineGuided_RopeMotorTiles[r2];
    oam[64].flags = v3 ? 49 : 55;
    v2 += 4;
  } while (++v3 != r3);
  get_OamEnt(oam_buf, v2)[63].charnum = -34;
  uint8 v8 = (spr_current_slotid >= 6 && sprites_sprite_memory_setting) ? 8 : 4;
  FinishOAMWrite(spr_current_slotid, 2, v8);
}

void Spr082_BonusGame_Init(uint8 k) {  // 01ddac
  if (flag_disable_bonus_game_sprite) {
    spr_current_status[k] = 0;
  } else {
    uint8 v1 = 9;
    do {
      spr_current_status[v1] = 8;
      spr_spriteid[v1] = -126;
      SetSprXYPos(v1, kSpr082_BonusGame_Init_DATA_01DD90[v1 - 1], 
        (int8)kSpr082_BonusGame_Init_DATA_01DD99[v1 - 1] + 256);
      InitializeNormalSpriteRAMTables(v1);
      spr_table157c[v1] = kSpr082_BonusGame_Init_DATA_01DDA2[v1 - 1];
      spr_table1570[v1] = (counter_global_frames + v1) & 7;
      --v1;
    } while (v1);
    sprites_bonus_game_is_over_flag = 0;
    counter_number_of_bonus_game1ups_to_spawn = 0;
    spr_table1570[9] = kSpr082_BonusGame_DATA_01DE21[(counter_local_frames + (counter_global_frames ^ GetRand())) & 7];
    spr_table00c2[9] = 1;
    ++flag_disable_bonus_game_sprite;
  }
}

