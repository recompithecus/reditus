void SprXXX_Generic_BobOmbEntry(uint8 k) {  // 018ae5
  if (spr_table1534[k]) {
    SprXXX_Generic_ExplodeBomb(k);
  } else if (spr_decrementing_table1540[k]) {
    SprXXX_Generic_SpinyEntry(k);
  } else {
    spr_current_status[k] = 9;
    spr_decrementing_table1540[k] = 64;
    GenericGFXRtDraw1Tile16x16(k);
  }
}

void SprXXX_Generic_SpinyEntry(uint8 k) {  // 018afc
  if (flag_sprites_locked) {
    CheckPlayerToNormalSpriteCollision(k);
    CheckNormalSpriteToNormalSpriteCollision(k);
    SprXXX_Generic_Spr0to13Gfx(k);
  } else {
    SprXXX_Generic_Spr0to13Main(k);
  }
}

void SprXXX_Generic_Spr0to13Main(uint8 k) {  // 018b0a
  if (CheckNormalSpriteLevelColl_Floor(k)) {
    uint8 v1 = spr_table157c[k];
    if (kSprXXX_Generic_Spr0to13Prop[spr_spriteid[k]] & 1)
      v1 += 2;
    uint8 v2 = kSprXXX_Generic_Spr0to13SpeedX[v1];
    if ((v2 ^ spr_slope_surface_its_on[k]) & 0x80)
      v2 += spr_slope_surface_its_on[k];
    spr_xspeed[k] = v2;
  }
  if ((spr_table1588[k] & (uint8)(spr_table157c[k] + 1) & 3) != 0)
    spr_xspeed[k] = 0;
  if (CheckNormalSpriteLevelColl_Ceiling(k))
    spr_yspeed[k] = 0;
  SprXXX_Generic_018B43(k);
}

void SprXXX_Generic_018B43(uint8 k) {  // 018b43
  SubOffscreen_Bank01_Entry1(k);
  HandleNormalSpriteGravity(k);
  SetNormalSpriteAnimationFrame(k);
  if (CheckNormalSpriteLevelColl_Floor(k)) {
    SetNormalSpriteYSpeedBasedOnSlope(k);
    spr_table151c[k] = 0;
    uint8 v3 = kSprXXX_Generic_Spr0to13Prop[spr_spriteid[k]];
    if ((v3 & 4) != 0 && (spr_table1570[k] & 0x7F) == 0) {
      uint8 v2 = spr_table157c[k];
      SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
      if (v2 != spr_table157c[k])
        spr_decrementing_table15ac[k] = 8;
    }
    if ((v3 & 8) != 0)
      SprXXX_Generic_JumpOverKickedObject(k);
  } else {
    uint8 v1 = spr_spriteid[k];
    if ((kSprXXX_Generic_Spr0to13Prop[v1] & 0x80) == 0)
      spr_table1570[k] = 0;
    else
      SetNormalSpriteAnimationFrame(k);
    if ((kSprXXX_Generic_Spr0to13Prop[v1] & 2) != 0 &&
        !(spr_table1534[k] | (uint8)(spr_table1528[k] | spr_decrementing_table1558[k] | spr_table151c[k]))) {
      ChangeNormalSpriteDirection(k);
      spr_table151c[k] = 1;
    }
  }
  if (spr_table1528[k])
    SprXXX_Generic_018931(k);
  else
    CheckPlayerToNormalSpriteCollision(k);
  CheckNormalSpriteToNormalSpriteCollision(k);
  ChangeNormalSpriteDirection_CheckIfTouchingWall(k);
  SprXXX_Generic_Spr0to13Gfx(k);
}

void SprXXX_Generic_Spr0to13Gfx(uint8 k) {  // 018bc3
  uint8 v5 = spr_table157c[k];
  uint8 v1 = spr_decrementing_table15ac[k];
  if (v1) {
    spr_table1602[k] = 2;
    spr_table157c[k] ^= v1 >= 5;
  }
  if ((kSprXXX_Generic_Spr0to13Prop[spr_spriteid[k]] & 0x40) != 0) {
    uint16 old_y = GetSprYPos(k);
    SetSprYPos(k, old_y - (!(spr_table1602[k] & 1) + 15));
    GenericGFXRtDraw2Tiles16x16sStacked_Sub(k);
    SetSprYPos(k, old_y);
    if (spr_spriteid[k] >= 8)
      DrawWingTiles_ParaKoopaEntry(k);
  } else {
    GenericGFXRtDraw1Tile16x16(k);
  }
  spr_table157c[k] = v5;
}

void Spr014_SpinyEgg(uint8 k) {  // 018c18
  if (!flag_sprites_locked && spr_current_status[k] == 8) {
    SetNormalSpriteAnimationFrame(k);
    HandleNormalSpriteGravity(k);
    --spr_yspeed[k];
    if (CheckNormalSpriteLevelColl_Floor(k)) {
      spr_spriteid[k] = 19;
      InitializeNormalSpriteRAMTables(k);
      SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
      MakeStunnedSpriteBounceOrSlowDownOnGround(k);
    }
    ChangeNormalSpriteDirection_CheckIfTouchingWall(k);
    CheckPlayerAndNormalSpriteCollisions(k);
  }
  SubOffscreen_Bank01_Entry1(k);
  GenericGFXRtDraw4Tiles8x8Square(k, 2);
}

void SprXXX_Generic_GreenParaKoopaEntry(uint8 k) {  // 018c4d
  if (flag_sprites_locked) {
    SprXXX_Generic_018CB7(k);
  } else {
    uint8 v1 = spr_table157c[k];
    uint8 v2 = kSprXXX_Generic_Spr0to13SpeedX[v1];
    if ((v2 ^ spr_slope_surface_its_on[k]) & 0x80)
      v2 += spr_slope_surface_its_on[k];
    spr_xspeed[k] = v2;
    if ((spr_table1588[k] & (uint8)(v1 + 1) & 3) != 0)
      spr_xspeed[k] = 0;
    if (spr_spriteid[k] == 8) {
      UpdateNormalSpritePosition_X(k);
      spr_yspeed[k] = (spr_table1570[k] & 0x20) ? 4 : -4;
      UpdateNormalSpritePosition_Y(k);
    } else {
      HandleNormalSpriteGravity(k);
      --spr_yspeed[k];
    }
    CheckPlayerAndNormalSpriteCollisions(k);
    if (CheckNormalSpriteLevelColl_Ceiling(k))
      spr_yspeed[k] = 0;
    if (CheckNormalSpriteLevelColl_Floor(k)) {
      SetNormalSpriteYSpeedBasedOnSlope(k);
      spr_yspeed[k] = spr_table160e[k] ? -48 : -80;
    }
    ChangeNormalSpriteDirection_CheckIfTouchingWall(k);
    SetNormalSpriteAnimationFrame(k);
    SubOffscreen_Bank01_Entry1(k);
    SprXXX_Generic_018CB7(k);
  }
}

void SprXXX_Generic_018CB7(uint8 k) {  // 018cb7
  SprXXX_Generic_Spr0to13Gfx(k);
}

void SprXXX_Generic_HorizontalRedParaKoopaEntry(uint8 k) {  // 018cbe
  SubOffscreen_Bank01_Entry2(k);
  SprXXX_Generic_018CC6(k);
}

void SprXXX_Generic_VerticalRedParaKoopaEntry(uint8 k) {  // 018cc3
  SubOffscreen_Bank01_Entry1(k);
  SprXXX_Generic_018CC6(k);
}

void SprXXX_Generic_018CC6(uint8 k) {  // 018cc6
  if (!flag_sprites_locked) {
    uint8 v4 = spr_table157c[k];
    SetFacingDirectionBasedOnSpeed(k);
    if (v4 != spr_table157c[k])
      spr_decrementing_table15ac[k] = 8;
    SetNormalSpriteAnimationFrame(k);
    if (spr_spriteid[k] == 10) {
      UpdateNormalSpritePosition_Y(k);
    } else {
      spr_yspeed[k] = ((spr_table1570[k] & 0x20) != 0) ? 4 : -4;
      UpdateNormalSpritePosition_Y(k);
      UpdateNormalSpritePosition_X(k);
    }
    if (!spr_decrementing_table1540[k] && (++spr_table00c2[k] & 3) == 0) {
      uint8 v2 = spr_table151c[k] & 1;
      uint8 v3 = kSprXXX_Generic_DATA_018CBA[v2] + spr_xspeed[k];
      spr_yspeed[k] = v3;
      spr_xspeed[k] = v3;
      if (v3 == kSprXXX_Generic_DATA_018CBC[v2]) {
        ++spr_table151c[k];
        spr_decrementing_table1540[k] = 48;
      }
    }
    CheckPlayerAndNormalSpriteCollisions(k);
  }
  SprXXX_Generic_018CB7(k);
}

void Spr010_ParaGoomba(uint8 k) {  // 018d2e
  SubOffscreen_Bank01_Entry1(k);
  if (flag_sprites_locked) {
    Spr010_ParaGoomba_018DAC(k);
  } else {
    SetXSpeedBasedOnNormalSpriteFacingDirection(k);
    HandleNormalSpriteGravity(k);
    --spr_yspeed[k];
    spr_table1602[k] = (spr_table00c2[k] & 8) != 0;
    Spr010_ParaGoomba_018DAC(k);
    ++spr_table00c2[k];
    if (!spr_table151c[k] && (spr_yspeed[k] & 0x80) != 0)
      spr_table1570[k] += 2;
    ++spr_table1570[k];
    if (CheckNormalSpriteLevelColl_Ceiling(k))
      spr_yspeed[k] = 0;
    if (CheckNormalSpriteLevelColl_Floor(k)) {
      if ((spr_table00c2[k] & 0x3F) == 0)
        SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
      SetNormalSpriteYSpeedBasedOnSlope(k);
      if (!spr_table151c[k])
        spr_table1570[k] = 0;
      if (!spr_decrementing_table1540[k]) {
        ++spr_table151c[k];
        uint8 v1 = -16;
        if (spr_table151c[k] == 4) {
          spr_table151c[k] = 0;
          spr_decrementing_table1540[k] = GetRand() & 0x2F | 0x50;
          v1 = -48;
        }
        spr_yspeed[k] = v1;
      }
    }
    ChangeNormalSpriteDirection_CheckIfTouchingWall(k);
    CheckPlayerAndNormalSpriteCollisions(k);
  }
}

void Spr010_ParaGoomba_018DAC(uint8 k) {  // 018dac
  Spr010_ParaGoomba_GoombaWingDraw(k);
  spr_oamindex[k] += 4;
  GenericGFXRtDraw1Tile16x16(k);
}

void SetXSpeedBasedOnNormalSpriteFacingDirection(uint8 k) {  // 018dbb
  uint8 v1 = -8;
  if (!spr_table157c[k])
    v1 = 8;
  spr_xspeed[k] = v1;
}

void Spr010_ParaGoomba_GoombaWingDraw(uint8 k) {  // 018de9
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  uint8 r5 = spr_table1602[k] + ((spr_table1570[k] >> 2) & 2);
  uint8 r2 = 2 * r5;
  uint8 r4 = spr_table157c[k];
  uint8 v1 = spr_oamindex[k];
  for (int8 i = 1; i >= 0; i--) {
    uint8 r3 = i;
    uint8 v3 = r2 + i;
    uint8 v8 = r2 + i;
    if (!r4)
      v3 += 8;
    OamEnt *oam = get_OamEnt(oam_buf, v1);
    oam[64].xpos = kSpr010_ParaGoomba_WingXDisp[v3] + drt.x;
    oam[64].ypos = kSpr010_ParaGoomba_WingYDisp[v8] + drt.y;
    int v5 = r5;
    oam[64].charnum = kSpr010_ParaGoomba_WingTiles[r5];
    sprites_oamtile_size_buffer[(v1 >> 2) + 64] = kSpr010_ParaGoomba_WingTileSize[v5];
    uint8 v6 = r3;
    uint8 v7 = kSpr010_ParaGoomba_WingProp[r3];
    if (!(r4 & 1))
      v7 ^= 0x40;
    get_OamEnt(oam_buf, v1)[64].flags = sprites_tile_priority | v7;
    v1 += 8;
  }
  FinishOAMWrite(k, 0xFF, 2);
}

void SetNormalSpriteAnimationFrame(uint8 k) {  // 018e5f
  spr_table1602[k] = (++spr_table1570[k] & 8) != 0;
}

void Spr01A_ClassicPiranhaPlant(uint8 k) {  // 018e76
  if (!spr_table1594[k]) {
    uint8 v3 = sprites_tile_priority;
    if (!spr_table15d0[k])
      sprites_tile_priority = 16;
    GenericGFXRtDraw2Tiles16x16sStacked_Sub(k);
    OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
    oam[66].flags = oam[66].flags & 0xF0 | 0xB;
    sprites_tile_priority = v3;
  }
  SubOffscreen_Bank01_Entry1(k);
  if (!flag_sprites_locked) {
    SetNormalSpriteAnimationFrame(k);
    if (!spr_table1594[k])
      CheckPlayerAndNormalSpriteCollisions(k);
    if (spr_decrementing_table1540[k]) {
      uint8 v2 = kSprXXX_RegularPiranhaPlant_YSpeed[spr_table00c2[k] & 3];
      if (spr_spriteid[k] == 42)
        v2 = -v2;
      spr_yspeed[k] = v2;
      UpdateNormalSpritePosition_Y(k);
    } else {
      uint8 r0 = spr_table00c2[k] & 3;
      if (r0 || (CheckPlayerPositionRelativeToSprite_Bank01_X(k), spr_table1594[k] = 1, (uint8)(player_current_xpos - GetSprXPos(k) + 0x1b) >= 0x37)) {
        spr_table1594[k] = 0;
        spr_decrementing_table1540[k] = kSprXXX_RegularPiranhaPlant_PhaseTimers[r0];
        ++spr_table00c2[k];
      }
    }
  }
}

uint8 CheckAvailableExtendedSpriteSlot(uint8 k) {  // 018eef
  uint8 j = 7;
  while (ext_spr_spriteid[j]) {
    if ((--j & 0x80) != 0) {
      if ((--ext_spr_slot_to_overwrite_when_slots_full & 0x80) != 0)
        ext_spr_slot_to_overwrite_when_slots_full = 7;
      return ext_spr_slot_to_overwrite_when_slots_full;
    }
  }
  return j;
}

void Spr01D_HoppingFlame(uint8 k) {  // 018f0d
  if (!flag_sprites_locked) {
    ++spr_table1602[k];
    SetNormalSpriteAnimationFrame(k);
    HandleNormalSpriteGravity(k);
    --spr_yspeed[k];
    SetXSpeedBasedOnNormalSpriteFacingDirection(k);
    spr_xspeed[k] *= 2;
    if (CheckNormalSpriteLevelColl_Floor(k)) {
      spr_xspeed[k] = 0;
      SetNormalSpriteYSpeedBasedOnSlope(k);
      uint8 v1 = spr_decrementing_table1540[k];
      if (v1) {
        if (v1 == 1)
          Spr01D_HoppingFlame_018F50(k);
      } else {
        spr_decrementing_table1540[k] = GetRand() & 0x1F | 0x20;
      }
    }
    ChangeNormalSpriteDirection_CheckIfTouchingWall(k);
    CheckPlayerToNormalSpriteCollision(k);
  }
  SubOffscreen_Bank01_Entry1(k);
  GenericGFXRtDraw1Tile16x16(k);
}

void Spr01D_HoppingFlame_018F50(uint8 k) {  // 018f50
  spr_yspeed[k] = GetRand() & 0xF | 0xD0;
  if ((misc_random_byte1 & 3) == 0)
    SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
  if (!CheckIfNormalSpriteOffScreen(k)) {
    uint8 j = CheckAvailableExtendedSpriteSlot(k);
    SetHiLo(&ext_spr_xpos_hi[j], &ext_spr_xpos_lo[j], GetSprXPos(k) + 4);
    SetHiLo(&ext_spr_ypos_hi[j], &ext_spr_ypos_lo[j], GetSprYPos(k) + 8);
    ext_spr_spriteid[j] = 3;
    ext_spr_decrementing_table176f[j] = -1;
  }
}

void Spr01E_Lakitu(uint8 k) {  // 018f97
  spr_table1602[k] = spr_decrementing_table1558[k] ? 2 : 0;
  GenericGFXRtDraw2Tiles16x16sStacked_Sub(k);
  if (spr_decrementing_table1558[k]) {
    OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
    oam[65].ypos -= 3;
  }
  if (spr_table151c[k])
    Spr01E_Lakitu_LakituFishingLineDraw(k);
  CheckPlayerAndNormalSpriteCollisions(k);
}

void CheckPlayerAndNormalSpriteCollisions(uint8 k) {  // 018fc1
  CheckNormalSpriteToNormalSpriteCollision(k);
  CheckPlayerToNormalSpriteCollision(k);
}

void Spr01C_BulletBill(uint8 k) {  // 018fe7
  spr_table157c[k] = 1;
  if (!flag_sprites_locked) {
    uint8 v1 = spr_table00c2[k];
    spr_table15f6[k] = kSpr01C_BulletBill_Prop[v1];
    spr_table1602[k] = kSpr01C_BulletBill_AnimationFrame[v1];
    spr_xspeed[k] = kSpr01C_BulletBill_XSpeed[v1];
    spr_yspeed[k] = kSpr01C_BulletBill_YSpeed[v1];
    UpdateNormalSpritePosition_X(k);
    UpdateNormalSpritePosition_Y(k);
    HandleNormalSpriteLevelCollision(k);
    CheckPlayerAndNormalSpriteCollisions(k);
  }
  SubOffscreen_Bank01_Entry1(k);
  if ((uint8)(spr_ypos_lo[k] - mirror_current_layer1_ypos) >= 0xF0)
    spr_current_status[k] = 0;
  if (spr_decrementing_table1540[k])
    SprStatus09_Stunned_BulletBillEntry(k);
  else
    GenericGFXRtDraw1Tile16x16(k);
}

void HandleNormalSpriteGravity(uint8 k) {  // 019032
  UpdateNormalSpritePosition_Y(k);
  uint8 v1 = 0;
  if (spr_table164a[k]) {
    v1 = 1;
    if ((int8)spr_yspeed[k] <= -25)
      spr_yspeed[k] = -24;
  }
  uint8 v2 = spr_yspeed[k];
  bool v3 = (int8)(kHandleNormalSpriteGravity_YAcceleration[v1] + v2) < 0;
  uint8 v4 = kHandleNormalSpriteGravity_YAcceleration[v1] + v2;
  spr_yspeed[k] = v4;
  if (!v3 && v4 >= kHandleNormalSpriteGravity_MaxYSpeed[v1])
    spr_yspeed[k] = kHandleNormalSpriteGravity_MaxYSpeed[v1];
  uint8 old_xspeed = spr_xspeed[k];
  if (spr_table164a[k]) {
    uint8 v7 = (int8)old_xspeed >> 1;
    spr_xspeed[k] = ((int8)v7 >> 1) + v7;
  }
  UpdateNormalSpritePosition_X(k);
  spr_xspeed[k] = old_xspeed;
  if (spr_no_level_collision_flag[k])
    spr_table1588[k] = 0;
  else
    HandleNormalSpriteLevelCollision(k);
}

void ChangeNormalSpriteDirection_CheckIfTouchingWall(uint8 k) {  // 019089
  if ((spr_table1588[k] & (uint8)(spr_table157c[k] + 1) & 3) != 0)
    ChangeNormalSpriteDirection(k);
}

void ChangeNormalSpriteDirection(uint8 k) {  // 019098
  if (!spr_decrementing_table15ac[k]) {
    spr_decrementing_table15ac[k] = 8;
    ChangeNormalSpriteDirection_FlipXSpeedAndDirection(k);
  }
}

void ChangeNormalSpriteDirection_FlipXSpeedAndDirection(uint8 k) {  // 0190a2
  spr_xspeed[k] = -spr_xspeed[k];
  spr_table157c[k] ^= 1;
}

void HandleNormalSpriteLevelCollision(uint8 k) {  // 019140
  sprites_distance_to_snap_down_to_nearest_tile = 0;
  spr_table1588[k] = 0;
  spr_slope_surface_its_on[k] = 0;
  misc_scratch7e185e = 0;
  sprites_second_tracked_sprite_index = spr_table164a[k];
  spr_table164a[k] = 0;
  HandleNormalSpriteLevelColl_019211(k);
  if ((misc_level_layout_flags & 0x80) != 0) {
    ++misc_scratch7e185e;
    AddSprXYPos(k, misc_second_level_layer_xpos, misc_second_level_layer_ypos);
    HandleNormalSpriteLevelColl_019211(k);
    AddSprXYPos(k, -misc_second_level_layer_xpos, -misc_second_level_layer_ypos);
    int8 v6 = spr_table1588[k];
    if (v6 < 0 && (v6 & 3) == 0)
      AddSprXPos(k, -(int8)misc_layer2_xdisp);
  }
  if ((spr_property_bits190f[k] & 0x80) != 0 && (spr_table1588[k] & 3) != 0) {
    uint8 v8 = spr_table1588[k] & 3;
    if (!spr_table15d0[k]) {
      AddSprXPos(k, PAIR16(kHandleNormalSpriteLevelColl_DATA_019286[v8 - 1], kHandleNormalSpriteLevelColl_DATA_019284[v8 - 1]));
      if (!spr_xspeed[k])
        spr_table1588[k] &= 0xFC;
    }
  }
  // note: carry issue
  uint8 t = sprites_second_tracked_sprite_index ^ spr_table164a[k];
  if (t && !(spr_decrementing_table1fe2[k] | spr_property_bits166e[k] & 0x40)) {
    if ((t & 0x80) || (misc_nmito_use_flag & 0x80) != 0)
      SpawnLavaSplash(k);
    else
      SpawnWaterSplash(k);
  }
}

void HandleNormalSpriteLevelColl_019211(uint8 k) {  // 019211
  uint8 v3;
  PointU16 pt;

  if (sprites_sprite_buoyancy_settings) {
    uint8 v1 = flag_underwater_level;
    if (flag_underwater_level) {
LABEL_13:
      spr_table164a[k] = v1;
      goto LABEL_14;
    }
    if (HandleNormalSpriteLevelColl_01944D(k, 0x3C, &pt)) {
      if (blocks_currently_processed_map16_tile_lo < 0x6E)
        goto LABEL_14;
      int8 v2 = CheckWaterSlope(blocks_currently_processed_map16_tile_lo) & 1;
      v3 = blocks_currently_processed_map16_tile_lo;
      if (!v2)
        goto LABEL_14;
      if (v2)
        goto LABEL_8;
    }
    v3 = blocks_currently_processed_map16_tile_lo;
    if (blocks_currently_processed_map16_tile_lo < 6) {
LABEL_8:;
      uint8 v4 = v3;
      v1 = spr_table164a[k] | 1;
      if (v4 == 4) {
        int8 v6 = spr_table164a[k] | 1;
        if (spr_spriteid[k] == 53 || (spr_property_bits167a[k] & 2) == 0) {
          spr_current_status[k] = 5;
          spr_decrementing_table1558[k] = 64;
        }
        v1 = v6 | 0x80;
      }
      goto LABEL_13;
    }
  }
LABEL_14:
  if ((spr_property_bits1686[k] & 0x80) == 0 &&
      (!misc_scratch7e185e || (sprites_sprite_buoyancy_settings & 0x40) == 0 && (spr_property_bits166e[k] & 0x80) == 0)) {
    HandleNormalSpriteLevelColl_0192C9(k);
    if ((spr_property_bits190f[k] & 0x80) == 0 || spr_decrementing_table15ac[k] | spr_xspeed[k]) {
      uint8 v5 = spr_xspeed[k];
      if (v5)
        HandleNormalSpriteLevelColl_01928E(k, 4 * v5 + __CFSHL__(v5, 1));
    } else {
      HandleNormalSpriteLevelColl_01928E(k, counter_global_frames);
    }
  }
}

void HandleNormalSpriteLevelColl_01928E(uint8 k, uint8 a) {  // 01928e
  uint8 r15 = a & 1;
  PointU16 pt;

  sprites_map16_tile_touched_horiz_hi = HandleNormalSpriteLevelColl_019441(k, r15, &pt);
  if (sprites_map16_tile_touched_horiz_hi) {
    if (blocks_currently_processed_map16_tile_lo >= 0x11 && blocks_currently_processed_map16_tile_lo < 0x6E) {
      HandleNormalSpriteLevelColl_019425(k, pt.x, pt.y, r15);
      blocks_copy_of_currently_processed_map16_tile_lo2 = blocks_currently_processed_map16_tile_lo;
      if (misc_scratch7e185e)
        spr_table1588[k] |= 0x40;
    }
  }
  sprites_map16_tile_touched_horiz_lo = blocks_currently_processed_map16_tile_lo;
}

void HandleNormalSpriteLevelColl_0192C9(uint8 k) {  // 0192c9
  PointU16 pt;
  uint8 r15 = ((spr_yspeed[k] & 0x80) != 0) ? 3 : 2;
  sprites_map16_tile_being_touched_vertically_hi = HandleNormalSpriteLevelColl_019441(k, r15, &pt);
  sprites_map16_tile_touched_vert_lo = blocks_currently_processed_map16_tile_lo;
  if (sprites_map16_tile_being_touched_vertically_hi) {
    uint8 v2 = blocks_currently_processed_map16_tile_lo;
    if (r15 == 2) {
      if (blocks_currently_processed_map16_tile_lo >= 0x59 && blocks_currently_processed_map16_tile_lo < 0x5C &&
          (misc_level_tileset_setting == 14 || misc_level_tileset_setting == 3) &&
          (spr_spriteid[k] == 53 || (v2 = spr_property_bits167a[k] & 2) == 0)) {
        spr_current_status[k] = 5;
        spr_decrementing_table1558[k] = 64;
      } else {
        HandleNormalSpriteLevelColl_01933B(k, v2, pt.x, pt.y, r15);
      }
    } else if (blocks_currently_processed_map16_tile_lo >= 0x11 &&
               (blocks_currently_processed_map16_tile_lo < 0x6E ||
                blocks_currently_processed_map16_tile_lo >= blocks_lowest_number_solid_map16_tile_for_sprites &&
                    blocks_currently_processed_map16_tile_lo < blocks_highest_number_solid_map16_tile_for_sprites)) {
      HandleNormalSpriteLevelColl_019425(k, pt.x, pt.y, r15);
      blocks_copy_of_currently_processed_map16_tile_lo1 = blocks_currently_processed_map16_tile_lo;
      if (misc_scratch7e185e)
        spr_table1588[k] |= 0x20;
    }
  }
}

uint8 GetCurrentSlope(int i) {
  return (kSlopeDataTables_ShapeOfSlope + R5_slopeptr.addr - 0xE632)[i];
}

void HandleNormalSpriteLevelColl_01933B(uint8 k, uint8 a, uint8 r10, uint8 r12, uint8 r15) {  // 01933b
  if (a < 0x11) {
    if ((r12 & 0xF) >= 5)
      return;
  } else if (a >= 0x6E) {
    if (a >= 0xD8)
      goto LABEL_18;
    uint8 r8_slope_type;
    uint8 v2 = CheckWhatSlopeSpriteIsOn(a, r10, r12, &r8_slope_type);
    uint8 v3 = GetCurrentSlope(v2);
    if (v3 == 16)
      return;
    if (v3 >= 0x10) {
LABEL_18:
      if ((r12 & 0xF) < 5) {
        uint8 v6 = spr_current_status[k];
        if (v6 != 2 && v6 != 5 && v6 != 11) {
          AddSprYPos(k, -1);
          HandleNormalSpriteLevelColl_0192C9(k);
        }
      }
      return;
    }
    uint8 v4 = r12 & 0xf;
    if (v4 < 0xC && v4 < v3)
      return;
    sprites_distance_to_snap_down_to_nearest_tile = v3;
    uint8 v5 = kSlopeDataTables_SlopeType[r8_slope_type];
    spr_slope_surface_its_on[k] = v5;
    if (v5 == 4 || v5 == 0xFC) {
      if (((spr_xspeed[k] ^ v5) & 0x80) != 0 && spr_xspeed[k])
        ChangeNormalSpriteDirection(k);
      HandleNormalSpriteLevelColl_03C1CA(k);
    }
  }
  if ((spr_property_bits1686[k] & 4) != 0) {
LABEL_35:
    spr_table1588[k] |= kHandleNormalSpriteLevelColl_DATA_019134[r15];
    if (misc_scratch7e185e)
      spr_table1588[k] |= 0x80;
    return;
  }
  uint8 v8 = spr_current_status[k];
  if (v8 != 2 && v8 != 5 && v8 != 11) {
    uint8 v9 = blocks_currently_processed_map16_tile_lo;
    if ((v9 == 12 || v9 == 13) &&
        (counter_global_frames & 3) == 0 && !CheckNormalSpriteLevelColl_Wall(k) &&
        (misc_level_tileset_setting == 2 || misc_level_tileset_setting == 8)) {
      AddSprXPos(k, PAIR16(kHandleNormalSpriteLevelColl_DATA_0192C7[v9 - 12], kHandleNormalSpriteLevelColl_DATA_0192C5[v9 - 12]));
    }
    if (!spr_table15d0[k])
      spr_ypos_lo[k] = sprites_distance_to_snap_down_to_nearest_tile + (spr_ypos_lo[k] & 0xF0);
    goto LABEL_35;
  }
}

void HandleNormalSpriteLevelColl_019425(uint8 k, uint16 xpos_r10w, uint16 ypos_r12w, uint8 r15) {  // 019425
  blocks_xpos = xpos_r10w;
  blocks_ypos = ypos_r12w;
  spr_table1588[k] |= kHandleNormalSpriteLevelColl_DATA_019134[r15];
}

uint8 HandleNormalSpriteLevelColl_019441(uint8 k, uint8 j, PointU16 *pt_out) {  // 019441
  return HandleNormalSpriteLevelColl_01944D(k, j + 4 * (spr_property_bits1656[k] & 0xF), pt_out);
}

uint8 HandleNormalSpriteLevelColl_01944D(uint8 k, uint8 j, PointU16 *pt_out) {  // 01944d
  if ((misc_level_layout_flags & (uint8)(misc_scratch7e185e + 1)) != 0) {
    uint16 ypos = GetSprYPos(k) + kHandleNormalSpriteLevelColl_SpriteObjClippingY[j];
    pt_out->y = ypos;
    uint8 r0 = ypos & 0xF0;
    if ((ypos >> 8) < misc_screens_in_lvl) {
      uint8 r13 = (ypos >> 8);
      pt_out->x = GetSprXPos(k) + kHandleNormalSpriteLevelColl_SpriteObjClippingX[j];
      if ((pt_out->x >> 8) < 2) {
        r0 |= (uint8)pt_out->x >> 4;
        uint16 pp = GetLevelLayoutPtr_Vertical(r13 + (misc_scratch7e185e ? 14 : 0));
        return HandleNormalSpriteLevelColl_019523(pp + PAIR16(pt_out->x >> 8, r0));
      }
    }
LABEL_9:
    sprites_distance_to_snap_down_to_nearest_tile = 0;
    if (HAS_LM_FEATURE(kLmFeature_EnemyCollTweak)) {
      blocks_currently_processed_map16_tile_lo = lm_word_7E145E & 4 ? 0x25 : 0;
    } else {
      blocks_currently_processed_map16_tile_lo = 0;
    }
    return 0;
  }
  uint16 r12w = GetSprYPos(k) + kHandleNormalSpriteLevelColl_SpriteObjClippingY[j];
  pt_out->y = r12w;
  if (r12w >= (g_lunar_magic ? lm_level_height : 0x1B0))
    goto LABEL_9;
  pt_out->x = GetSprXPos(k) + kHandleNormalSpriteLevelColl_SpriteObjClippingX[j];
  int xx = pt_out->x >> 8;
  if ((int8)xx < 0 || (uint8)xx >= misc_screens_in_lvl)
    goto LABEL_9;
  uint8 r0 = (r12w & 0xF0) | ((uint8)pt_out->x >> 4);
  uint16 v10 = GetLevelLayoutPtr_Horizontal(xx + (misc_scratch7e185e ? 16 : 0));
  return HandleNormalSpriteLevelColl_019523(PAIR16(r12w >> 8, r0) + v10);
}

uint8 HandleNormalSpriteLevelColl_019523(uint16 r5) {  // 019523
  blocks_currently_processed_map16_tile_lo = g_ram[r5];
  return LmHook_ModifyMap16IDForSpecialBlocks(g_ram[r5 + 0x10000]);
}

void SprStatus09_Stunned(uint8 k) {  // 01953c
  if (spr_spriteid[k] == 44) {
    if (spr_table00c2[k])
      SprStatus09_Stunned_BulletBillEntry(k);
    else
      SprStatus09_Stunned_01956A(k);
  } else {
    SprStatus09_Stunned_019554(k, spr_spriteid[k]);
  }
}

void SprStatus09_Stunned_BulletBillEntry(uint8 k) {  // 019546
  uint8 v1 = sprites_tile_priority;
  sprites_tile_priority = 16;
  GenericGFXRtDraw1Tile16x16(k);
  sprites_tile_priority = v1;
}

void SprStatus09_Stunned_019554(uint8 k, uint8 a) {  // 019554
  if (a == 47 || a == 0x85) {
    SprStatus09_Stunned_SetNormalStatus2(k);
  } else if (a == 125) {
    spr_yspeed[k] = 0;
    SprStatus09_Stunned_SetNormalStatus2(k);
  } else {
    SprStatus09_Stunned_01956A(k);
  }
}

void SprStatus09_Stunned_SetNormalStatus2(uint8 k) {  // 019562
  spr_current_status[k] = 8;
  ProcessStunnedNormalSprite(k);
}

void SprStatus09_Stunned_01956A(uint8 k) {  // 01956a
  if (!flag_sprites_locked) {
    SprStatus09_Stunned_019624(k);
    HandleNormalSpriteGravity(k);
    if (CheckNormalSpriteLevelColl_Floor(k)) {
      MakeStunnedSpriteBounceOrSlowDownOnGround(k);
      uint8 v1 = spr_spriteid[k];
      if (v1 == 22 || v1 == 21) {
        SprStatus09_Stunned_SetNormalStatus2(k);
        return;
      }
      if (v1 == 44) {
        spr_yspeed[k] = -16;
        PrepareToHatchNormalSpriteYoshiEgg_Entry2(k);
      }
    }
    if (CheckNormalSpriteLevelColl_Ceiling(k)) {
      spr_yspeed[k] = 16;
      if (!CheckNormalSpriteLevelColl_Wall(k)) {
        blocks_xpos = GetSprXPos(k) + 8;
        blocks_ypos = GetSprYPos(k) & ~0xf;
        LOBYTE(misc_current_layer_being_processed) = spr_table1588[k] >> 5 & 1;
        CheckIfBlockWasHit(blocks_copy_of_currently_processed_map16_tile_lo1, 0);
        spr_decrementing_table1fe2[k] = 8;
      }
    }
    if (CheckNormalSpriteLevelColl_Wall(k)) {
      if (spr_spriteid[k] >= 0xD)
        MakeNormalSpriteReboundOffWall(k);
      spr_xspeed[k] = (int8)spr_xspeed[k] >> 2;
    }
    CheckPlayerAndNormalSpriteCollisions(k);
  }
  ProcessStunnedNormalSprite(k);
  SubOffscreen_Bank01_Entry1(k);
}

void SprStatus09_Stunned_019624(uint8 k) {  // 019624
  if (spr_spriteid[k] == 13) {
    uint8 v1 = spr_decrementing_table1540[k];
    if (v1 == 1) {
      io_sound_ch3 = 9;
      spr_table1534[k] = 1;
      spr_decrementing_table1540[k] = 64;
      spr_current_status[k] = 8;
      spr_property_bits1686[k] &= ~8;
    } else if (v1 < 0x40) {
      spr_table15f6[k] ^= (2 * v1) & 0xE;
    }
  } else {
    spr_table00c2[k] = spr_decrementing_table1558[k] | spr_decrementing_table1540[k];
    if (spr_decrementing_table1558[k] != 1 || spr_table15d0[spr_table1594[k]]) {
      uint8 v3 = spr_decrementing_table1540[k];
      if (!v3)
        return;
      if (v3 == 3 || v3 == 1) {
        uint8 v4 = spr_spriteid[k];
        switch (v4) {
        case 0x11:
        case 0x2E: goto LABEL_25;
        case 0x2D: return;
        case 0xA2:
        case 0xF:
LABEL_25:
          spr_current_status[k] = 8;
          spr_table15f6[k] &= ~0x80;
          return;
        }
        if (v4 != 44) {
          if (v4 == 83) {
            SprStatus02_Dead_SetNorSprStatus04(k);
          } else {
            uint8 j = FindFreeNormalSpriteSlot_HighPriority();
            if ((j & 0x80) == 0) {
              spr_current_status[j] = 8;
              spr_spriteid[j] = kSprStatus09_Stunned_SpriteKoopasSpawn[spr_spriteid[k]];
              InitializeNormalSpriteRAMTables(j);
              SetSprXPos(j, GetSprXPos(k));
              SetSprYPos(j, GetSprYPos(k));
              spr_table157c[j] = 0;
              spr_decrementing_table1564[j] = 16;
              spr_table164a[j] = spr_table164a[k];
              uint8 v7 = spr_decrementing_table1540[k];
              spr_decrementing_table1540[k] = 0;
              if (v7 == 1) {
                uint8 v9 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
                uint8 v10 = kSprStatus09_Stunned_DATA_0197AD[v9];
                uint8 r0 = v9;
                spr_xspeed[j] = v10;
                uint8 v11 = r0 ^ 1;
                spr_table157c[j] = r0 ^ 1;
                uint8 r1 = v11;
                spr_decrementing_table154c[j] = 16;
                spr_table1528[j] = 16;
                if (spr_spriteid[k] == 7) {
                  uint8 v12 = 8;
                  while (spr_current_status[v12]) {
                    if ((--v12 & 0x80) != 0)
                      return;
                  }
                  spr_current_status[v12] = 8;
                  spr_spriteid[v12] = 33;
                  SetSprXPos(v12, GetSprXPos(k));
                  SetSprYPos(v12, GetSprYPos(k));
                  InitializeNormalSpriteRAMTables(v12);
                  spr_yspeed[v12] = -48;
                  spr_table157c[v12] = r1;
                  spr_decrementing_table154c[v12] = 32;
                }
              } else {
                spr_yspeed[j] = -48;
                uint8 v8 = CheckPlayerPositionRelativeToSprite_Bank01_X(k) ^ 1;
                spr_table157c[j] = v8;
                spr_xspeed[j] = kSprXXX_Generic_Spr0to13SpeedX[v8];
              }
            }
          }
        }
      } else if ((counter_global_frames & 1) == 0) {
        ++spr_decrementing_table1540[k];
      }
    } else {
      InitializeNormalSpriteRAMTables_YXPPCCCTAndPropertyTables(k);
      SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
      spr_table15f6[k] &= ~0x80;
      uint8 v2 = 8;
      if (spr_table160e[k] == 3) {
        ++spr_table187b[k];
        spr_property_bits166e[k] |= 0x30;
        v2 = 10;
      }
      spr_current_status[k] = v2;
    }
  }
}

void MakeStunnedSpriteBounceOrSlowDownOnGround(uint8 k) {  // 0197d5
  int8 v1 = spr_xspeed[k];
  if (v1 < 0)
    v1 = -v1;
  uint8 v2 = (uint8)v1 >> 1;
  if (spr_xspeed[k] & 0x80)
    v2 = -v2;
  spr_xspeed[k] = v2;
  uint8 v4 = spr_yspeed[k];
  SetNormalSpriteYSpeedBasedOnSlope(k);
  uint8 v3 = (v4 >> 2) + ((spr_spriteid[k] == 15) ? 19 : 0);
  if ((spr_table1588[k] & 0x80) == 0)
    spr_yspeed[k] = kMakeStunnedSpriteBounceOrSlowDownOnGround_DATA_0197AF[v3];
}

void StunnedShellDraw(uint8 k) {  // 019806
  if (spr_oamindex[k])
    StunnedShellGFXRt_01980F(k, 6);
  else
    StunnedShellGFXRt_01980F(k, 8);
}

void StunnedShellGFXRt_01980F(uint8 k, uint8 a) {  // 01980f
  spr_table1602[k] = a;
  uint8 v2 = spr_oamindex[k];
  uint8 v16 = v2;
  if (v2)
    v2 += 8;
  spr_oamindex[k] = v2;
  GenericGFXRtDraw1Tile16x16(k);
  spr_oamindex[k] = v16;
  if ((ow_level_tile_settings[73] & 0x80) == 0 && spr_table1602[k] == 6) {
    uint8 v3 = spr_oamindex[k];
    uint8 v4 = spr_decrementing_table1558[k];
    if (v4)
      goto LABEL_8;
    v4 = spr_decrementing_table1540[k];
    if (!v4)
      return;
    if (v4 < 0x30) {
LABEL_8:;
      OamEnt *oam = get_OamEnt(oam_buf, v3);
      int xpos = oam[66].xpos + (v4 & 1);
      if (xpos < 256)
        oam[66].xpos = xpos;
    }
    if (spr_spriteid[k] != 17 && !CheckIfNormalSpriteOffScreen(k)) {
      uint8 r0 = __CFSHL__(spr_table15f6[k], 1) ? 0 : 8;
      OamEnt *v9 = get_OamEnt(oam_buf, v3);
      uint8 v10 = v9[66].xpos + 2;
      v9[64].xpos = v10;
      v9[65].xpos = v10 + 4;
      uint8 v11 = r0 + v9[66].ypos;
      v9[64].ypos = v11;
      v9[65].ypos = v11;
      uint8 v17 = v3;
      uint8 v12 = ((counter_local_frames & 0xF8) == 0) ? 77 : 100;
      OamEnt *v13 = get_OamEnt(oam_buf, v17);
      v13[64].charnum = v12;
      v13[65].charnum = v12;
      uint8 v14 = sprites_tile_priority;
      v13[64].flags = sprites_tile_priority;
      v13[65].flags = v14;
      uint8 v15 = v17 >> 2;
      sprites_oamtile_size_buffer[v15 + 64] = 0;
      sprites_oamtile_size_buffer[v15 + 65] = 0;
    }
  }
}

void SprStatus0A_Kicked_0198A9(uint8 k) {  // 0198a9
  if (flag_sprites_locked) {
    KickedShellDraw(k);
  } else {
    HandleNormalSpriteGravity(k);
    if ((spr_table151c[k] & 0x1F) == 0)
      SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
    uint8 v1 = spr_xspeed[k];
    if (spr_table157c[k]) {
      if (!sign8(v1 + 32))
        spr_xspeed[k] -= 2;
    } else if (sign8(v1 - 32)) {
      spr_xspeed[k] += 2;
    }
    uint8 v2 = CheckNormalSpriteLevelColl_Wall(k);
    if (v2) {
      uint8 v3 = v2;
      MakeNormalSpriteReboundOffWall(k);
      spr_xspeed[k] = kSprStatus0A_Kicked_XSpeed[(v3 & 3) - 1];
    }
    if (CheckNormalSpriteLevelColl_Floor(k)) {
      SetNormalSpriteYSpeedBasedOnSlope(k);
      spr_yspeed[k] = 16;
    }
    if (CheckNormalSpriteLevelColl_Ceiling(k))
      spr_yspeed[k] = 0;
    if ((counter_global_frames & 1) == 0)
      spr_table15f6[k] = (spr_table15f6[k] + 2) & 0xCF;
    SprStatus0A_Kicked_01998C(k);
  }
}

void SprStatus0A_Kicked(uint8 k) {  // 019913
  if (spr_table187b[k]) {
    SprStatus0A_Kicked_0198A9(k);
    return;
  }
  if ((spr_property_bits167a[k] & 0x10) != 0) {
    CheckPlayerToNormalSpriteColl_01AA0B(k);
    ProcessStunnedNormalSprite(k);
    return;
  }
  if (!spr_table1528[k] && (uint8)(spr_xspeed[k] + 32) < 0x40)
    CheckPlayerToNormalSpriteColl_01AA0B(k);
  spr_table1528[k] = 0;
  if (spr_decrementing_table163e[k] | flag_sprites_locked) {
    SprStatus0A_Kicked_01998F(k);
    return;
  }
  SetFacingDirectionBasedOnSpeed(k);
  uint8 v1 = spr_slope_surface_its_on[k];
  HandleNormalSpriteGravity(k);
  if (v1) {
    uint8 r0 = v1;
    if (!spr_table164a[k] && v1 != spr_slope_surface_its_on[k] && ((spr_xspeed[k] ^ v1) & 0x80) == 0) {
      spr_yspeed[k] = -8;
LABEL_17:
      if (sprites_map16_tile_touched_horiz_lo == 0xB5 || sprites_map16_tile_touched_horiz_lo == 0xB4) {
        spr_yspeed[k] = -72;
      }
      goto LABEL_20;
    }
  }
  if (CheckNormalSpriteLevelColl_Floor(k)) {
    SetNormalSpriteYSpeedBasedOnSlope(k);
    spr_yspeed[k] = 16;
    goto LABEL_17;
  }
LABEL_20:
  if (CheckNormalSpriteLevelColl_Wall(k))
    MakeNormalSpriteReboundOffWall(k);
  SprStatus0A_Kicked_01998C(k);
}

void SprStatus0A_Kicked_01998C(uint8 k) {  // 01998c
  CheckPlayerAndNormalSpriteCollisions(k);
  SprStatus0A_Kicked_01998F(k);
}

void SprStatus0A_Kicked_01998F(uint8 k) {  // 01998f
  SubOffscreen_Bank01_Entry1(k);
  if (spr_spriteid[k] == 83)
    ProcessStunnedNormalSprite_StunnedThrowBlock(k);
  else
    KickedShellDraw(k);
}

void MakeNormalSpriteReboundOffWall(uint8 k) {  // 01999e
  io_sound_ch1 = 1;
  ChangeNormalSpriteDirection_FlipXSpeedAndDirection(k);
  if (!spr_xoffscreen_flag[k] && (uint8)(spr_xpos_lo[k] - mirror_current_layer1_xpos + 20) >= 0x1C) {
    LOBYTE(misc_current_layer_being_processed) = (spr_table1588[k] >> 6) & 1;
    CheckIfBlockWasHit(blocks_copy_of_currently_processed_map16_tile_lo2, 0);
    spr_decrementing_table1fe2[k] = 5;
  }
  if (spr_spriteid[k] == 83)
    BreakThrowBlock(k);
}

void BreakThrowBlock(uint8 k) {  // 0199dc
  spr_current_status[k] = 0;
  BreakThrowBlock_MontyMoleEntry(k, 0xFF);
}

void BreakThrowBlock_MontyMoleEntry(uint8 k, uint8 j) {  // 0199e1
  if (!CheckIfNormalSpriteOffScreen(k)) {
    blocks_xpos = GetSprXPos(k);
    blocks_ypos = GetSprYPos(k);
    SpawnBrickPieces(j);
  }
}

void SetNormalSpriteYSpeedBasedOnSlope(uint8 k) {  // 019a04
  uint8 v1;
  if ((spr_table1588[k] & 0x80) != 0 || (v1 = 0, spr_slope_surface_its_on[k]))
    v1 = 24;
  spr_yspeed[k] = v1;
}

void SetFacingDirectionBasedOnSpeed(uint8 k) {  // 019a15
  if (spr_xspeed[k])
    spr_table157c[k] = (int8)spr_xspeed[k] < 0;
}

void KickedShellDraw(uint8 k) {  // 019a2a
  spr_decrementing_table1558[k] = spr_table00c2[k];
  uint8 v2 = (counter_local_frames >> 2) & 3;
  StunnedShellGFXRt_01980F(k, kKickedShellGFXRt_ShellAniTiles[v2]);
  spr_decrementing_table1558[k] = 0;
  OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
  oam[66].flags ^= kKickedShellGFXRt_Prop[v2];
}

void SprStatus04_SpinJumpKill(uint8 k) {  // 019a52
  if (spr_decrementing_table1540[k]) {
    GenericGFXRtDraw1Tile16x16(k);
    uint8 v1 = kSprStatus04_SpinJumpKill_SmokeTiles[(spr_decrementing_table1540[k] >> 3) & 3];
    OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
    oam[64].charnum = v1;
    oam[64].flags = v1;
    oam[64].flags = v1 & 0x30;
  } else {
    SubOffscreen_Bank01_EraseSprite(k);
  }
}

void SprStatus02_Dead_Status05Entry(uint8 k) {  // 019a7b
  if (spr_decrementing_table1558[k]) {
    spr_yspeed[k] = 4;
    spr_property_bits190f[k] *= 2;
    spr_property_bits190f[k] >>= 1;
    int8 v1 = spr_xspeed[k];
    if (v1) {
      if (v1 >= 0) {
        --spr_xspeed[k];
        if (CheckNormalSpriteLevelColl_Wall(k))
          spr_xspeed[k] = 0;
      } else {
        ++spr_xspeed[k];
      }
    }
    spr_table1632[k] = 1;
    SprStatus02_Dead(k);
  } else {
    SubOffscreen_Bank01_EraseSprite(k);
  }
}

void SprStatus02_Dead(uint8 k) {  // 019aa2
  uint8 v1 = spr_spriteid[k];
  if (v1 == 0x86) {
    SprStatus08(k);
  } else {
    if (v1 == 30)
      timer_despawn_lakitu_cloud = -1;
    if (v1 == 83) {
      BreakThrowBlock(k);
    } else {
      if (v1 == 76)
        ShatterExplodingBlock(k);
      if ((spr_property_bits1656[k] & 0x80) != 0)
        SprStatus02_Dead_SetNorSprStatus04(k);
      else
        SprStatus02_Dead_019AD6(k);
    }
  }
}

void SprStatus02_Dead_SetNorSprStatus04(uint8 k) {  // 019acb
  spr_current_status[k] = 4;
  spr_decrementing_table1540[k] = 31;
}

void SprStatus02_Dead_019AD6(uint8 k) {  // 019ad6
  if (!flag_sprites_locked)
    HandleNormalSpriteGravity(k);
  SubOffscreen_Bank01_Entry1(k);
  //  if (g_debug_flag)
  //    printf("What is Y?!\n");
  uint8 v1 = 0;
  SprStatus02_Dead_HandleGenericSpriteDeath(k, v1);
}

void SprStatus03_Smushed(uint8 k) {  // 019ae4
  if (!flag_sprites_locked) {
    if (!spr_decrementing_table1540[k]) {
      spr_current_status[k] = 0;
      return;
    }
    HandleNormalSpriteGravity(k);
    if (CheckNormalSpriteLevelColl_Floor(k)) {
      SetNormalSpriteYSpeedBasedOnSlope(k);
      spr_xspeed[k] = 0;
    }
  }
  if (spr_spriteid[k] == 111) {
    GenericGFXRtDraw1Tile16x16(k);
    get_OamEnt(oam_buf, spr_oamindex[k])[64].charnum = -84;
  } else {
    GenericSmushedSpriteDraw(k);
  }
}

void SprStatus02_Dead_HandleGenericSpriteDeath(uint8 k, uint8 j) {  // 019b13
  if ((spr_property_bits167a[k] & 1) != 0) {
    SprStatus08(k);
    return;
  }
  spr_table1602[k] = 0;
  if ((spr_property_bits190f[k] & 0x20) != 0) {
    if ((spr_property_bits1662[k] & 0x40) == 0) {
      if (spr_spriteid[k] != 30) {
        if (spr_spriteid[k] != 75) {
          spr_table15f6[k] |= 0x80;
          goto LABEL_10;
        }
        spr_table1632[k] = 1;
      }
      spr_table1602[k] = 1;
LABEL_10:;
      uint8 v2 = sprites_tile_priority;
      uint8 v5 = sprites_tile_priority;
      if (spr_table1632[k])
        v2 = 16;
      sprites_tile_priority = v2;
      GenericGFXRtDraw2Tiles16x16sStacked_Sub(k);
      sprites_tile_priority = v5;
      return;
    }
    spr_table1602[k] = 6;
  }
  uint8 v3 = 0;
  if (j != 28)
    v3 = 0x80;
  uint8 r0 = v3;
  uint8 v4 = sprites_tile_priority;
  uint8 v6 = sprites_tile_priority;
  if (spr_table1632[k])
    v4 = 16;
  sprites_tile_priority = v4;
  GenericGFXRtDraw1Tile16x16_Sub(k, r0);
  sprites_tile_priority = v6;
}

void GenericGFXRtDraw4Tiles8x8Square(uint8 k, uint8 a) {  // 019cf3
  GenericGFXRtDraw4Tiles8x8Square_Entry1(k, a, 0);
}

void GenericGFXRtDraw4Tiles8x8Square_Entry1(uint8 k, uint8 a, uint8 j) {  // 019cf5
  GetDrawInfoRes drt;
  uint8 r5 = a;
  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  drt.y += j;
  uint8 r2 = kGenericSpriteOAMData_TilesOffset[spr_spriteid[k]] + __CFSHL__(2 * spr_table1602[k], 1) + 4 * spr_table1602[k];
  uint8 r3 = sprites_tile_priority | spr_table15f6[k];
  uint8 v3 = spr_oamindex[k];
  uint8 r4 = 3;
  do {
    uint8 v4 = r4;
    OamEnt *oam = get_OamEnt(oam_buf, v3);
    oam[64].xpos = kGenericSpriteOAMData_XDisp[r4] + drt.x;
    oam[64].ypos = kGenericSpriteOAMData_YDisp[v4] + drt.y;
    oam[64].charnum = *((uint8 *)kGenericSpriteOAMData_Tiles + (uint8)(r4 + r2));
    oam[64].flags = r3 | kGenericSpriteOAMData_Prop[(uint8)(r4 + 4 * r5)];
    v3 += 4;
  } while ((--r4 & 0x80) == 0);
  FinishOAMWrite(k, 0, 3);
}

void GenericGFXRtDraw2Tiles16x16sStacked_Sub(uint8 k) {  // 019d67
  GetDrawInfoRes drt;

  if ((spr_table15f6[k] & 0x80) == 0) {
    if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
      return;
    uint8 r2 = spr_table157c[k];
    uint8 v2 = drt.idx;
    uint8 v3 = spr_spriteid[k];
    if (v3 < 0xF)
      v2 += (v3 >= 0xF) + 4;
    uint8 v4 = v2;
    uint8 v5 = kGenericSpriteOAMData_TilesOffset[spr_spriteid[k]] + 2 * spr_table1602[k];
    OamEnt *oam = get_OamEnt(oam_buf, v2);
    oam[64].charnum = *((uint8 *)kGenericSpriteOAMData_Tiles + v5);
    oam[65].charnum = *((uint8 *)kGenericSpriteOAMData_Tiles + v5 + 1);
    uint8 v7 = spr_current_slotid;
    oam[64].ypos = drt.y;
    oam[65].ypos = drt.y + 16;
    GenericGFXRtDraw2Tiles16x16sStacked_019DA9(v7, v4, drt.x);
  } else {
    GenericGFXRtDraw2Tiles16x16sStacked_UpsideDown(k);
  }
}

void GenericGFXRtDraw2Tiles16x16sStacked_019DA9(uint8 k, uint8 j, uint8 r0) {  // 019da9
  uint8 v2 = r0;
  OamEnt *oam = get_OamEnt(oam_buf, j);
  oam[64].xpos = r0;
  oam[65].xpos = v2;
  uint8 v4 = sprites_tile_priority | spr_table15f6[k];
  if (!(spr_table157c[k] & 1))
    v4 |= 0x40;
  oam[64].flags = v4;
  oam[65].flags = v4;
  uint8 v5 = j >> 2;
  uint8 v6 = spr_xoffscreen_flag[k] | 2;
  sprites_oamtile_size_buffer[v5 + 64] = v6;
  sprites_oamtile_size_buffer[v5 + 65] = v6;
  GenericGFXRtMoveTileOffscreenVertically(k, v5);
}

void GenericGFXRtDraw2Tiles16x16sStacked_UpsideDown(uint8 k) {  // 019dd9
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  uint8 r2 = spr_table157c[k];
  uint8 v2 = kGenericSpriteOAMData_TilesOffset[spr_spriteid[k]] + 2 * spr_table1602[k];
  OamEnt *oam = get_OamEnt(oam_buf, (uint8)(drt.idx + 8));
  oam[65].charnum = *((uint8 *)kGenericSpriteOAMData_Tiles + v2);
  oam[64].charnum = *((uint8 *)kGenericSpriteOAMData_Tiles + v2 + 1);
  uint8 v4 = spr_current_slotid;
  oam[64].ypos = drt.y;
  oam[65].ypos = drt.y + 16;
  GenericGFXRtDraw2Tiles16x16sStacked_019DA9(v4, drt.idx + 8, drt.x);
}

void DrawWingTiles_ParaKoopaEntry(uint8 k) {  // 019e28
  if (CheckNormalSpriteLevelColl_Floor(k))
    DrawWingTiles_019E35(k, 0);
  else
    DrawWingTiles_019E35(k, spr_table1602[k] & 1);
}

void DrawWingTiles_019E35(uint8 k, uint8 j) {  // 019e35
  uint8 r2 = j;
  DrawWingTiles_019E37(k, r2);
}

void DrawWingTiles_019E37(uint8 k, uint8 r2) {  // 019e37
  if (!spr_yoffscreen_flag[k]) {
    uint16 xpos = GetSprXPos(k);
    uint8 r1 = spr_ypos_lo[k];
    uint8 v1 = spr_oamindex[k];
    uint8 v2 = r2 + 2 * spr_table157c[k];
    uint16 t = xpos + PAIR16(kDrawWingTiles_XDispHi[v2], kDrawWingTiles_XDispLo[v2]);
    OamEnt *oam = get_OamEnt(oam_buf, v1);
    uint16 t2 = t - mirror_current_layer1_xpos;
    oam[64].xpos = t2;
    if (t2 < 256) {
      oam[64].ypos = kDrawWingTiles_YDisp[v2] + r1 - mirror_current_layer1_ypos;
      oam[64].charnum = kDrawWingTiles_Tiles[v2];
      oam[64].flags = kDrawWingTiles_Prop[v2] | sprites_tile_priority;
      sprites_oamtile_size_buffer[(v1 >> 2) + 64] = kDrawWingTiles_TileSize[v2];
    }
  }
}

void DrawWingTiles(uint8 k) {  // 019e95
  uint16 old_x = GetSprXPos(k), old_y = GetSprYPos(k);
  AddSprXYPos(k, -2, 2);
  uint8 v3 = spr_oamindex[k];
  uint8 v2 = spr_table157c[k];
  spr_oamindex[k] = v3 + 4;
  spr_table157c[k] = 0;
  uint8 r2 = (spr_table1570[k] & 8) != 0;
  DrawWingTiles_019E35(k, r2);
  AddSprXPos(k, 4);
  spr_oamindex[k] += 4;
  spr_table157c[k] = 1;
  DrawWingTiles_019E37(k, r2);
  spr_table157c[k] = v2;
  spr_oamindex[k] = v3;
  SetSprXPos(k, old_x);
  SetSprYPos(k, old_y);
}

void GenericGFXRtDraw1Tile16x16_Sub(uint8 k, uint8 a) {  // 019f09
  GenericGFXRtDraw1Tile16x16_019F0F(k, a);
}

void GenericGFXRtDraw1Tile16x16(uint8 k) {  // 019f0d
  GenericGFXRtDraw1Tile16x16_019F0F(k, 0);
}

void GenericGFXRtDraw1Tile16x16_019F0F(uint8 k, uint8 r4) {  // 019f0f
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  uint8 r2 = spr_table157c[k];
  uint8 v1 = spr_oamindex[k];
  OamEnt *oam = get_OamEnt(oam_buf, v1);
  uint8 fixt = spr_spriteid[k];
  fixt = (fixt >= 84) ? 0 : fixt;
  oam[64].charnum =
      *((uint8 *)kGenericSpriteOAMData_Tiles + (uint8)(kGenericSpriteOAMData_TilesOffset[fixt] + spr_table1602[k]));
  uint8 v3 = spr_current_slotid;
  oam[64].xpos = drt.x;
  oam[64].ypos = drt.y;
  uint8 a = spr_table15f6[v3];
  if (!(spr_table157c[k] & 1))
    a ^= 0x40;
  oam[64].flags = sprites_tile_priority | r4 | a;
  v1 >>= 2;
  sprites_oamtile_size_buffer[v1 + 64] = spr_xoffscreen_flag[v3] | 2;
  GenericGFXRtMoveTileOffscreenVertically(v3, v1);
}

void SprStatus0B_Carried(uint8 k) {  // 019f71
  SprStatus0B_Carried_019F9B(k);
  if (player_turning_around_flag || yoshi_in_pipe || timer_display_player_face_screen_pose)
    spr_oamindex[k] = 0;
  uint8 v1 = sprites_tile_priority;
  if (yoshi_in_pipe)
    sprites_tile_priority = 16;
  ProcessStunnedNormalSprite(k);
  sprites_tile_priority = v1;
}

