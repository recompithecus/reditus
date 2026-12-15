void SprStatus0B_Carried_019F9B(uint8 k) {  // 019f9b
  if (spr_spriteid[k] == 125) {
    if ((counter_global_frames & 3) == 0) {
      if (!--timer_player_has_pballoon) {
LABEL_9:
        timer_inflate_from_pballoon = 0;
        SubOffscreen_Bank01_EraseSprite(k);
        return;
      }
      if (timer_player_has_pballoon < 0x30) {
        uint8 v1 = 1;
        if ((timer_player_has_pballoon & 4) != 0)
          v1 = 9;
        timer_inflate_from_pballoon = v1;
      }
    }
    if (player_current_state)
      goto LABEL_9;
    HandleHeldPBalloonAndInLakituCloudMovement(k);
    SprStatus0B_Carried_01A0B1(k);
    get_OamEnt(oam_buf, spr_oamindex[k])[64].ypos = -16;
    return;
  }
  HandleNormalSpriteLevelCollision(k);
  if (player_current_state && !yoshi_in_pipe) {
    spr_current_status[k] = 9;
    return;
  }
  if (spr_current_status[k] != 8) {
    if (flag_sprites_locked) {
      SprStatus0B_Carried_01A0B1(k);
      return;
    }
    SprStatus09_Stunned_019624(k);
    CheckNormalSpriteToNormalSpriteCollision(k);
    if (yoshi_in_pipe || (io_controller_hold1 & 0x40) != 0) {
      SprStatus0B_Carried_01A0B1(k);
      return;
    }
    spr_table1626[k] = 0;
    uint8 v2 = 0;
    if (spr_spriteid[k] == 15 && !player_in_air_flag)
      v2 = -20;
    spr_yspeed[k] = v2;
    spr_current_status[k] = 9;
    if ((io_controller_hold1 & 8) != 0) {
      SpawnContactEffectFromSide(k);
      spr_yspeed[k] = -112;
      uint8 v5 = player_xspeed;
      spr_xspeed[k] = player_xspeed;
      int8 v6 = 0;
      if (__CFSHL__(v5, 1))
        v6 = 0x80;
      spr_xspeed[k] = (spr_xspeed[k] >> 1) + v6;
      goto LABEL_39;
    }
    if (spr_spriteid[k] >= 0x15) {
      if ((io_controller_hold1 & 3) == 0) {
LABEL_29:;
        SetSprXPos(k, player_current_xpos + PAIR16(kSprStatus0B_Carried_PlacedSpriteInitialXPosHi[player_facing_direction], kSprStatus0B_Carried_PlacedSpriteInitialXPosLo[player_facing_direction]));
        spr_xspeed[k] = player_xspeed + kSprStatus0B_Carried_PlacedSpriteInitiaXSpeed[CheckPlayerPositionRelativeToSprite_Bank01_X(k)];
        spr_yspeed[k] = 0;
LABEL_39:
        spr_decrementing_table154c[k] = 16;
        timer_display_player_kicking_pose = 12;
        return;
      }
    } else if ((io_controller_hold1 & 4) != 0) {
      goto LABEL_29;
    }
    SpawnContactEffectFromSide(k);
    spr_table00c2[k] = spr_decrementing_table1540[k];
    spr_current_status[k] = 10;
    uint8 v7 = player_facing_direction + (player_riding_yoshi_flag ? 2 : 0);
    spr_xspeed[k] = kSprStatus0B_Carried_ShellXSpeed[v7];
    if (((player_xspeed ^ spr_xspeed[k]) & 0x80) == 0) {
      uint8 v9 = __CFSHL__(player_xspeed, 1) ? 0x80 : 0;
      spr_xspeed[k] = kSprStatus0B_Carried_ShellXSpeed[v7] + (player_xspeed >> 1) + v9;
    }
    goto LABEL_39;
  }
}

void SprStatus0B_Carried_01A0B1(uint8 k) {  // 01a0b1
  int8 v1 = player_facing_direction == 0;
  if (timer_display_player_face_screen_pose) {
    v1 += 2;
    if (timer_display_player_face_screen_pose >= 5)
      ++v1;
  }
  if (yoshi_in_pipe == 2 || player_climbing_flag | player_turning_around_flag)
    v1 = 5;
  uint16 px = (misc_player_on_solid_sprite == 3) ? player_xpos : player_current_xpos;
  uint16 py = (misc_player_on_solid_sprite == 3) ? player_ypos : player_current_ypos;
  SetSprXPos(k, px + PAIR16(kSprStatus0B_Carried_CarriedSpriteXOffsetHi[v1], kSprStatus0B_Carried_CarriedSpriteXOffsetLo[v1]));
  uint8 v4 = 13;
  if (player_ducking_flag || !player_current_power_up || timer_display_player_pick_up_pose)
    v4 = 15;
  SetSprYPos(k, py + v4);
  player_carrying_something_flag2 = 1;
  player_carrying_something_flag1 = 1;
}

void ProcessStunnedNormalSprite_StunnedGoomba(uint8 k) {  // 01a12f
  int8 v1 = counter_local_frames >> 2;
  uint8 v2 = spr_decrementing_table1540[k];
  if (v2 >= 0x30)
    v1 = counter_local_frames >> 3;
  spr_table1602[k] = v1 & 1;
  if (v2 == 8 && CheckNormalSpriteLevelColl_Floor(k))
    spr_yspeed[k] = -40;
  GenericGFXRtDraw1Tile16x16_Sub(k, 0x80);
}

void ProcessStunnedNormalSprite_StunnedMechaKoopa(uint8 k) {  // 01a152
  int8 v1 = mirror_current_layer1_xpos;
  if (spr_decrementing_table1540[k] < 0x30)
    LOBYTE(mirror_current_layer1_xpos) = mirror_current_layer1_xpos ^ spr_decrementing_table1540[k] & 1;
  Spr0A2_MechaKoopa_Draw(k);
  LOBYTE(mirror_current_layer1_xpos) = v1;
  ProcessStunnedNormalSprite_StunnedMechaKoopa_01A169(k);
}

void ProcessStunnedNormalSprite_StunnedMechaKoopa_01A169(uint8 k) {  // 01a169
  if (spr_current_status[k] == 11)
    spr_table157c[k] = player_facing_direction ^ 1;
}

void ProcessStunnedNormalSprite_StunnedFish(uint8 k) {  // 01a178
  SetNormalSpriteAnimationFrame(k);
  spr_table15f6[k] |= 0x80;
  GenericGFXRtDraw1Tile16x16(k);
}

void ProcessStunnedNormalSprite(uint8 k) {  // 01a187
  if ((spr_property_bits167a[k] & 8) == 0) {
LABEL_20:
    StunnedShellDraw(k);
    return;
  }
  uint8 v1 = spr_spriteid[k];
  switch (v1) {
  case 0xA2: ProcessStunnedNormalSprite_StunnedMechaKoopa(k); return;
  case 0x15:
  case 0x16: ProcessStunnedNormalSprite_StunnedFish(k); return;
  case 0xF: ProcessStunnedNormalSprite_StunnedGoomba(k); return;
  case 0x53: ProcessStunnedNormalSprite_StunnedThrowBlock(k); return;
  case 0x2C: GenericGFXRtDraw1Tile16x16(k); return;
  case 0x80:
    ProcessStunnedNormalSprite_StunnedMechaKoopa_01A169(k);
    GenericGFXRtDraw1Tile16x16(k);
    int8 v2 = -20;
    goto LABEL_30;
  case 0x7D: return;
  case 0x3E:;
    uint8 v3 = spr_decrementing_table163e[k];
    if (v3) {
      if (v3 == 1) {
        SprStatus02_Dead_SetNorSprStatus04(k);
      } else {
        GenericSmushedSpriteDraw(k);
        OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
        oam[64].flags &= ~1;
      }
      return;
    }
    spr_table157c[k] = 1;
    GenericGFXRtDraw1Tile16x16(k);
    v2 = 66;
LABEL_30:
    get_OamEnt(oam_buf, spr_oamindex[k])[64].charnum = v2;
    return;
  case 0x2F: Spr02F_PortableSpringboard_01E6F0(k); return;
  case 0xD:
    GenericGFXRtDraw1Tile16x16(k);
    v2 = -54;
    goto LABEL_30;
  }
  if (v1 != 45) {
    if (v1 == 0x85) {
      GenericGFXRtDraw1Tile16x16(k);
      get_OamEnt(oam_buf, spr_oamindex[k])[64].charnum = 71;
      return;
    }
    goto LABEL_20;
  }
  if (flag_sprites_locked) {
LABEL_40:
    ProcessStunnedNormalSprite_StunnedBabyYoshi_01A34F(k);
    return;
  }
  CollInfo ci;
  SetHiLo(&ci.r8, &ci.r0, GetSprXPos(k) + 8);
  SetHiLo(&ci.r9, &ci.r1, GetSprYPos(k) + 8);

  CheckBerryTileCollisionWithYoshiTongue(&ci);
  CheckIfBabyYoshiCanEatNormalSprite2(k);
  uint8 v7 = spr_decrementing_table163e[k];
  if (!v7) {
    spr_table160e[k] = -1;
    if (spr_current_status[k] == 9 && CheckNormalSpriteLevelColl_Floor(k))
      spr_yspeed[k] = -16;
    spr_table1602[k] = (counter_local_frames & 0x18) == 0 ? 3 : 0;
    goto LABEL_40;
  }
  spr_oamindex[k] = 0;
  if (v7 == 32) {
    uint8 v9 = spr_table160e[k];
    spr_current_status[v9] = 0;
    io_sound_ch1 = 6;
    if (spr_table160e[v9])
      goto LABEL_49;
    uint8 v10 = spr_spriteid[v9];
    if (v10 == 0x81)
      v10 = kSprXXX_PowerUps_ChangingItemSprite[(counter_local_frames >> 4) & 3];
    if (v10 < 0x74 || v10 >= 0x78)
LABEL_49:
      ProcessStunnedNormalSprite_StunnedBabyYoshi_01A2F4(k);
    else
      ProcessStunnedNormalSprite_StunnedBabyYoshi_01A2B5(k);
  } else {
    ProcessStunnedNormalSprite_StunnedBabyYoshi_01A30A(k);
  }
}

void ProcessStunnedNormalSprite_StunnedThrowBlock(uint8 k) {  // 01a1d4
  if (spr_decrementing_table1540[k] >= 0x40 || !(spr_decrementing_table1540[k] & 1))
    spr_table15f6[k] = (spr_table15f6[k] + 2) & 0xF;
  GenericGFXRtDraw1Tile16x16(k);
}

void ProcessStunnedNormalSprite_StunnedBabyYoshi_01A2B5(uint8 k) {  // 01a2b5
  yoshi_swallow_timer = 0;
  yoshi_yoshi_has_wings = 0;
  spr_spriteid[k] = 53;
  spr_current_status[k] = 8;
  io_sound_ch3 = 31;
  AddSprYPos(k, -16);
  uint8 v2 = spr_table15f6[k];
  InitializeNormalSpriteRAMTables(k);
  spr_table15f6[k] = v2 & 0xFE;
  spr_table1602[k] = 12;
  --spr_table160e[k];
  growing_yoshi_timer = 64;
}

void ProcessStunnedNormalSprite_StunnedBabyYoshi_01A2F4(uint8 k) {  // 01a2f4
  if (++spr_table1570[k] == 5)
    ProcessStunnedNormalSprite_StunnedBabyYoshi_01A2B5(k);
  else
    ProcessStunnedNormalSprite_StunnedBabyYoshi_01A300(k);
}

void ProcessStunnedNormalSprite_StunnedBabyYoshi_01A300(uint8 k) {  // 01a300
  GiveCoins_OneCoin();
  GivePoints(k, 1);
  ProcessStunnedNormalSprite_StunnedBabyYoshi_01A30A(k);
}

void ProcessStunnedNormalSprite_StunnedBabyYoshi_01A30A(uint8 k) {  // 01a30a
  spr_table1602[k] = kProcessStunnedNormalSprite_StunnedBabyYoshi_DATA_01A35A[spr_decrementing_table163e[k] >> 3];
  if (spr_decrementing_table163e[k] >= 0x20) {
    uint8 v1 = (spr_decrementing_table163e[k] - 16) >> 2;
    if (spr_table157c[k])
      v1 = -v1;
    SetSprXYPos(spr_table160e[k], GetSprXPos(k) + (int8)v1, GetSprYPos(k) - 2);
    ProcessStunnedNormalSprite_StunnedBabyYoshi_01A34F(k);
  } else {
    ProcessStunnedNormalSprite_StunnedBabyYoshi_01A34F(k);
  }
}

void ProcessStunnedNormalSprite_StunnedBabyYoshi_01A34F(uint8 k) {  // 01a34f
  ProcessStunnedNormalSprite_StunnedMechaKoopa_01A169(k);
  GenericGFXRtDraw1Tile16x16(k);
  SetBabyYoshiDynamicGraphicsPointer(k);
}

GetDrawInfoRes GetDrawInfo_Bank01_ReturnsTwice(uint8 k) {  // 01a365
  spr_yoffscreen_flag[k] = 0;
  spr_xoffscreen_flag[k] = (uint16)(GetSprXPos(k) - mirror_current_layer1_xpos) >= 256;

  uint8 r0 = spr_xpos_lo[k] - mirror_current_layer1_xpos;
  uint8 r1 = spr_ypos_lo[k] - mirror_current_layer1_ypos;

  // Screen shape: draw while within 0x40 px of the picture's edges (0 = upstream).
  int wl = SmwSpriteMarginLeft(), wr = SmwSpriteMarginRight();
  uint16 tx = GetSprXPos(k) + 0x40 + wl - mirror_current_layer1_xpos;
  spr_table15c4[k] = (tx >= 0x180 + wl + wr);
  if (tx >= 0x180 + wl + wr) {
    return (GetDrawInfoRes) { .idx = 0xff, .x = r0, .y = r1 };
  } else {
    uint8 v2 = (spr_current_status[k] != 9 && (spr_property_bits190f[k] & 0x20) != 0) ? 1 : 0;
    do {
      uint16 ty = GetSprYPos(k) + kGetDrawInfo_DATA_01A361[v2] - mirror_current_layer1_ypos + SmwSpriteMarginTop();
      if (ty >= 256 + SmwSpriteMarginTop() + SmwSpriteMarginBottom())
        spr_yoffscreen_flag[k] |= kGetDrawInfo_DATA_01A363[v2];
    } while ((--v2 & 0x80) == 0);
    return (GetDrawInfoRes) { .idx = spr_oamindex[k], .x = r0, .y = r1 };
  }
}

void GenericGFXRtMoveTileOffscreenVertically(uint8 k, uint8 j) {  // 01a3df
  OamEnt *oam = get_OamEnt(oam_buf, (uint8)(4 * j));
  uint8 v2 = spr_yoffscreen_flag[k];
  if (v2 & 1) {
    sprites_oamtile_size_buffer[j + 64] = 1;
    oam[64].xpos = 0x80;
  }
  if (v2 & 2) {
    sprites_oamtile_size_buffer[j + 65] = 1;
    oam[65].xpos = 0x80;
  }
}

void CheckNormalSpriteToNormalSpriteCollision(uint8 j) {  // 01a40d
  if (j && ((counter_global_frames ^ j) & 1)) {
    uint8 k = j - 1;
    do {
      if (spr_current_status[k] >= 8 &&
          spr_table1632[j] == (spr_table1632[k] | spr_table15d0[k] | spr_decrementing_table1564[j] | spr_decrementing_table1564[k] |
                                (spr_property_bits1686[j] | spr_property_bits1686[k]) & 8)) {
        sprites_second_tracked_sprite_index = k;
        uint16 r0w = GetSprXPos(k);
        uint16 r2w = GetSprXPos(j);
        if ((uint16)(r0w - r2w + 16) < 0x20) {
          r0w = GetSprYPos(k) + kCheckNormalSpriteToNormalSpriteColl_DATA_01A40B[(spr_property_bits1662[k] & 0xF) != 0];
          r2w = GetSprYPos(j) + kCheckNormalSpriteToNormalSpriteColl_DATA_01A40B[(spr_property_bits1662[j] & 0xF) != 0];
          if ((uint16)(r0w - r2w + 12) < 0x18)
            CheckNormalSpriteToNormalSpriteColl_01A4BA(k, j);
        }
      }
    } while ((--k & 0x80) == 0);
  }
}

void CheckNormalSpriteToNormalSpriteColl_01A4BA(uint8 k, uint8 j) {  // 01a4ba
  uint8 v2 = spr_current_status[j];
  if (v2 == 8) {
    uint8 v3 = spr_current_status[k];
    if (v3 == 8)
      goto LABEL_41;
    if (v3 != 9) {
      if (v3 != 10) {
        if (v3 != 11)
          return;
        goto LABEL_39;
      }
      goto LABEL_50;
    }
    goto LABEL_35;
  }
  if (v2 != 9) {
    if (v2 != 10) {
      if (v2 != 11)
        return;
      uint8 v6 = spr_current_status[k];
      if (v6 != 8 && v6 != 9 && v6 != 10 && v6 != 11)
        return;
LABEL_39:
      sub_1A685(k, j);
      return;
    }
    goto LABEL_19;
  }
  if ((spr_table1588[j] & 4) != 0) {
    uint8 v4 = spr_current_status[k];
    if (v4 != 8) {
      if (v4 != 9) {
        if (v4 != 10) {
          if (v4 != 11)
            return;
          goto LABEL_39;
        }
        goto LABEL_50;
      }
LABEL_36:
      if (spr_current_status[k] == 9 && !CheckNormalSpriteLevelColl_Floor(k)) {
        if (spr_spriteid[k] == 15)
          goto LABEL_39;
LABEL_50:
        if ((uint8)(spr_spriteid[j] + 125) < 2) {
          ChangeNormalSpriteDirection(k);
          spr_yspeed[k] = 0;
          CheckNormalSpriteToNormalSpriteColl_01A5D3(j);
        } else {
          sub_1A5DA();
        }
        return;
      }
LABEL_41:;
      uint8 r0 = GetSprXPos(k) >= GetSprXPos(j);
      if ((spr_property_bits1686[j] & 0x10) == 0) {
        uint8 v7 = spr_current_slotid;
        uint8 ka = spr_table157c[v7];
        spr_table157c[v7] = r0;
        if (ka != spr_table157c[v7] && !spr_decrementing_table15ac[v7])
          spr_decrementing_table15ac[v7] = 8;
      }
      if ((spr_property_bits1686[k] & 0x10) == 0) {
        uint8 kb = spr_table157c[k];
        spr_table157c[k] = r0 ^ 1;
        if (kb != spr_table157c[k] && !spr_decrementing_table15ac[k])
          spr_decrementing_table15ac[k] = 8;
      }
      return;
    }
LABEL_35:
    CheckNormalSpriteToNormalSpriteColl_01A6D9(k, j);
    CheckNormalSpriteToNormalSpriteColl_01A6D9(j, k);
    if (spr_decrementing_table1558[j] | spr_decrementing_table1558[k])
      return;
    goto LABEL_36;
  }
  if (spr_spriteid[j] == 15)
    goto LABEL_39;
LABEL_19:;
  uint8 v5 = spr_current_status[k];
  switch (v5) {
  case 8: sub_1A625(k, j); return;
  case 9: sub_1A642(k, j); return;
  case 0xA:
  case 0xB: goto LABEL_39;
  }
}

void CheckNormalSpriteToNormalSpriteColl_01A5D3(uint8 j) {  // 01a5d3
  SolidSpriteBlock_Entry2(j);
}

void sub_1A5DA() {  // 01a5da
  if (CheckNormalSpriteToNormalSpriteColl_01A77C_ReturnsTwice(spr_current_slotid, sprites_second_tracked_sprite_index))
    return;
  uint8 v1 = spr_current_slotid;
  uint8 v0 = sprites_second_tracked_sprite_index;
  spr_current_status[v1] = 2;
  SpawnContactEffectFromSide_NoKickSound(v1);
  spr_xspeed[v1] = spr_xspeed[v0] & 0x80 ? -16 : 16;
  spr_yspeed[v1] = -48;
  uint8 j = v1;
  uint8 v3 = ++spr_table1626[v0];
  if (v3 < 8)
    io_sound_ch1 = kStompSoundTable_Bank01[v3 - 1];
  uint8 v4 = v3;
  if (v3 >= 8)
    v4 = 8;
  GivePoints_Entry2(j, v4);
}

void sub_1A625(uint8 k, uint8 j) {  // 01a625
  if ((uint8)(spr_spriteid[k] + 125) >= 2) {
    if (CheckNormalSpriteToNormalSpriteColl_01A77C_ReturnsTwice(k, j))
      return;
    k = sprites_second_tracked_sprite_index;
    j = spr_current_slotid;
    sub_1A64A(k, j);
  } else {
    ChangeNormalSpriteDirection(j);
    spr_yspeed[j] = 0;
    SolidSpriteBlock_Entry2(k);
  }
}

void sub_1A642(uint8 k, uint8 j) {  // 01a642
  if (CheckNormalSpriteLevelColl_Floor(k))
    sub_1A64A(k, j);
  else
    sub_1A685(k, j);
}

void sub_1A64A(uint8 k, uint8 j) {  // 01a64a
  uint8 v2 = ++spr_table1626[j];
  if (v2 < 8)
    io_sound_ch1 = kStompSoundTable_Bank01[v2 - 1];
  uint8 v3 = v2;
  if (v2 >= 8)
    v3 = 8;
  GivePoints(k, v3);
  spr_current_status[k] = 2;
  SpawnContactEffectFromSide_NoKickSound(k);
  uint8 v4 = 16;
  if (spr_xspeed[j] & 0x80)
    v4 = -16;
  spr_xspeed[k] = v4;
  spr_yspeed[k] = -48;
}

void sub_1A685(uint8 k, uint8 j) {  // 01a685
  if (spr_spriteid[k] == 0x83 || spr_spriteid[k] == 0x84) {
    SolidSpriteBlock_Entry2(k);
  } else {
    spr_current_status[k] = 2;
    spr_yspeed[k] = -48;
  }
  uint8 v2 = spr_spriteid[j];
  if (v2 != 0x80) {
    if (v2 == 0x83 || v2 == 0x84) {
      CheckNormalSpriteToNormalSpriteColl_01A5D3(j);
    } else {
      spr_current_status[j] = 2;
      spr_yspeed[j] = -48;
    }
  }
  SpawnContactEffectFromSide(k);
  GivePoints(k, 4);
  spr_xspeed[k] = (spr_xspeed[k] & 0x80) ? 16 : -16;
  spr_xspeed[j] = -spr_xspeed[k];
}

void CheckNormalSpriteToNormalSpriteColl_01A6D9(uint8 k, uint8 j) {  // 01a6d9
  uint8 r0 = j;
  if (CheckNormalSpriteLevelColl_Floor(k) && (spr_table1588[j] & 4) != 0 && (spr_property_bits1656[k] & 0x40) != 0 &&
      !(spr_decrementing_table1558[k] | spr_decrementing_table1558[j])) {
    uint16 r2 = 0;
    int8 v2 = spr_xpos_lo[k] - spr_xpos_lo[j];
    if (v2 >= 0)
      ++r2;
    if ((uint8)(v2 + 8) >= 0x10 && spr_table157c[k] == r2) {
      if (spr_spriteid[k] == 2) {
        spr_decrementing_table163e[k] = 32;
        spr_decrementing_table1558[k] = 32;
        spr_decrementing_table1564[k] = 35;
        spr_table160e[k] = j;
      } else {
        sub_1A72E(k, j);
      }
    }
  }
}

void CheckNormalSpriteToNormalSpriteColl_PlayKickSfx() {  // 01a728
  io_sound_ch1 = 3;
}

void sub_1A72E(uint8 k, uint8 j) {  // 01a72e
  if (!spr_decrementing_table1540[j] && spr_spriteid[j] < 0xF && (spr_table1588[j] & 4) != 0) {
    int8 v2 = spr_table15f6[j];
    if (v2 >= 0) {
      spr_yspeed[k] = -32;
      uint8 v3 = 24;
      if (spr_table164a[k])
        v3 = 44;
      spr_decrementing_table1558[k] = v3;
      spr_table1594[j] = k;
      spr_table1594[k] = j;
    } else {
      spr_table15f6[j] = v2 & 0x7F;
      spr_yspeed[j] = -32;
      spr_decrementing_table1564[j] = 32;
      CheckNormalSpriteToNormalSpriteColl_01A755(k);
    }
  }
}

void CheckNormalSpriteToNormalSpriteColl_01A755(uint8 k) {  // 01a755
  spr_table00c2[k] = 32;
  spr_decrementing_table1558[k] = 32;
}

uint8 CheckNormalSpriteToNormalSpriteColl_01A77C_ReturnsTwice(uint8 k, uint8 j) {  // 01a77c
  if (spr_spriteid[k] == 2 && !spr_table187b[j]) {
    uint8 v2 = spr_table157c[k];
    if (v2 != spr_table157c[j]) {
      if (!spr_table1534[k]) {
        spr_table1528[k] = 0;
        spr_decrementing_table163e[k] = 0;
        SetSprXPos(j, GetSprXPos(k) + PAIR16(kCheckNormalSpriteToNormalSpriteColl_DATA_01A77A[v2], kCheckNormalSpriteToNormalSpriteColl_DATA_01A778[v2]));
        spr_table160e[k] = j;
        spr_table1534[k] = 1;
      }
      return true;
    }
  }
  return false;
}

uint8 CheckPlayerToNormalSpriteCollision(uint8 k) {  // 01a7e4
  if ((spr_property_bits167a[k] & 0x20) != 0 || !(spr_xoffscreen_flag[k] | (counter_global_frames ^ k) & 1))
    return CheckPlayerToNormalSpriteColl_ProcessInteract(k);
  else
    return 0;
}

uint8 CheckPlayerToNormalSpriteColl_ReturnNoContact() {  // 01a7f5
  return 0;
}

uint8 CheckPlayerToNormalSpriteColl_ProcessInteract(uint8 k) {  // 01a7f7
  if ((uint8)(player_current_xpos - GetSprXPos(k) + 80) >= 0xA0)
    return 0;
  if ((uint8)(player_current_ypos - GetSprYPos(k) + 96) >= 0xC0)
    return 0;
  else
    return CheckPlayerToNormalSpriteColl_01A80F(k);
}

uint8 CheckPlayerToNormalSpriteColl_01A80F(uint8 k) {  // 01a80f
  uint8 v8;
  CollInfo ci;

  if (player_current_state)
    return 0;
  int8 v2 = 0;
  if ((misc_nmito_use_flag & 0x40) == 0)
    v2 = spr_table1632[k] ^ player_current_layer_priority;
  if (v2)
    return 0;
  StandardSpriteToSpriteCollisionChecks_GetMarioClipping(&ci);
  StandardSpriteToSpriteCollisionChecks_GetSpriteClippingA(k, &ci);
  if (!StandardSpriteToSpriteCollisionChecks_CheckContact(&ci))
    return 0;
  if ((spr_property_bits167a[k] & 0x80) != 0)
    return 1;
  if (timer_star_power && (spr_property_bits167a[k] & 2) == 0)
    return CheckPlayerToNormalSpriteColl_01A847(k);
  player_star_kill_count = 0;
  if (spr_decrementing_table154c[k])
    return 0;
  spr_decrementing_table154c[k] = 8;
  if (spr_current_status[k] == 9) {
    CheckPlayerToNormalSpriteColl_01AA42(k);
    return 0;
  }
  uint8 v3 = (ci.r5 >= 0x14);
  if ((int8)(ci.r11 - !v3 - (((uint8)(ci.r5 - 20) < (uint8)player_current_ypos) + HIBYTE(player_current_ypos))) < 0 ||
      (player_yspeed & 0x80) != 0 && (spr_property_bits190f[k] & 0x10) == 0 && !counter_consecutive_enemies_stomped ||
      CheckNormalSpriteLevelColl_Floor(k) && !player_in_air_flag) {
LABEL_27:
    if (!player_sliding_on_ground || (spr_property_bits190f[k] & 4) != 0) {
      v3 = 0;
      if (!timer_player_hurt) {
        v3 = 0;
        if (!player_riding_yoshi_flag) {
          if ((spr_property_bits1686[k] & 0x10) == 0)
            spr_table157c[k] = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
          uint8 v4 = spr_spriteid[k];
          v3 = v4 >= 0x53;
          if (v4 != 83)
            DamagePlayer_Hurt();
        }
      }
      return v3;
    } else {
      CheckNormalSpriteToNormalSpriteColl_PlayKickSfx();
      return CheckPlayerToNormalSpriteColl_01A847(k);
    }
  }
  if ((spr_property_bits1656[k] & 0x10) == 0) {
    if (player_riding_yoshi_flag | player_spin_jump_flag) {
      CheckPlayerToNormalSpriteColl_01A8D8(k);
      return v3;
    }
    goto LABEL_27;
  }
  if (player_riding_yoshi_flag | player_spin_jump_flag) {
    SpawnContactEffectFromAbove(k);
    player_yspeed = -8;
    if (player_riding_yoshi_flag)
      BoostMarioSpeed();
    SprStatus02_Dead_SetNorSprStatus04(k);
    SpawnSpinJumpStars(k);
    CheckPlayerToNormalSpriteColl_01AB46(k);
    io_sound_ch1 = 8;
LABEL_62:;
    uint8 v10 = spr_spriteid[k];
    if (v10 == 30)
      spr_decrementing_table1540[sprites_lakitu_cloud_slot_index] = 31;
    return v10 >= 0x1E;
  }
  CheckPlayerToNormalSpriteColl_01A8D8(k);
  if (spr_table187b[k]) {
    uint8 v5 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
    uint8 v6 = 24;
    if (v5)
      v6 = -24;
    player_xspeed = v6;
    return 1;
  } else {
    CheckPlayerToNormalSpriteColl_01AB46(k);
    uint8 v7 = spr_spriteid[k];
    if ((spr_property_bits1686[k] & 0x40) == 0) {
      if ((uint8)(spr_spriteid[k] - 4) < 0xD && player_cape_flying_phase || (spr_property_bits1656[k] & 0x20) != 0) {
        spr_current_status[k] = 3;
        spr_decrementing_table1540[k] = 32;
        spr_xspeed[k] = spr_yspeed[k] = 0;
        return 0;
      }
      if ((spr_property_bits1662[k] & 0x80) == 0) {
        uint8 v11 = spr_current_status[k];
        spr_table1626[k] = 0;
        if (v11 == 8)
          CheckPlayerToNormalSpriteColl_SetStunnedTimer(k);
        else
          CheckPlayerToNormalSpriteColl_01AA0B(k);
//        printf("Unknown return value in carry!\n");
        return 0;
      }
      spr_current_status[k] = 2;
      spr_xspeed[k] = spr_yspeed[k] = 0;
      goto LABEL_62;
    }
    if (v7 < 0x72) {
      if (v7 == 110) {
        spr_table00c2[k] = 2;
        spr_decrementing_table1540[k] = -1;
        v8 = 111;
      } else if (v7 < 0x3F) {
        v8 = kGenericSpriteToSpawnTable[v7];
      } else {
        spr_decrementing_table1540[k] = 0x80;
        v8 = kGenericSpriteToSpawnTable[v7 - 46];
      }
    } else {
      CheckPlayerToNormalSpriteColl_SpawnFeatherFromSuperKoopa(k);
      v8 = 2;
    }
    spr_spriteid[k] = v8;
    uint8 r15 = spr_table15f6[k] & 0xE;
    InitializeNormalSpriteRAMTables_YXPPCCCTAndPropertyTables(k);
    spr_table15f6[k] = r15 | spr_table15f6[k] & 0xF1;
    spr_yspeed[k] = 0;
    uint8 v9 = spr_spriteid[k];
    if (v9 == 2)
      ++spr_table151c[k];
    return v9 >= 2;
  }
}

uint8 CheckPlayerToNormalSpriteColl_01A847(uint8 k) {  // 01a847
  SpawnContactEffectFromSide(k);
  uint8 v1 = ++player_star_kill_count;
  if (player_star_kill_count >= 8) {
    v1 = 8;
    player_star_kill_count = 8;
  }
  GivePoints(k, v1);
  if (player_star_kill_count < 8)
    io_sound_ch1 = kStompSoundTable_Bank01[player_star_kill_count - 1];
  spr_current_status[k] = 2;
  spr_yspeed[k] = -48;
  spr_xspeed[k] = kCheckPlayerToNormalSpriteColl_DATA_01A839[CheckPlayerPositionRelativeToSprite_Bank01_X(k)];
  return 0;
}

uint8 CheckPlayerToNormalSpriteColl_ReturnNoContact2() {  // 01a87c
  return 0;
}

void CheckPlayerToNormalSpriteColl_01A8D8(uint8 k) {  // 01a8d8
  io_sound_ch1 = 2;
  BoostMarioSpeed();
  SpawnContactEffectFromAbove(k);
}

void CheckPlayerToNormalSpriteColl_01AA0B(uint8 k) {  // 01aa0b
  if (spr_table00c2[k]) {
    CheckPlayerToNormalSpriteColl_SetStunnedTimer(k);
  } else {
    spr_decrementing_table1540[k] = 0;
    spr_current_status[k] = 9;
  }
}

void CheckPlayerToNormalSpriteColl_SetStunnedTimer(uint8 k) {  // 01aa14
  uint8 v2 = spr_spriteid[k];
  uint8 v1 = (v2 == 15 || v2 == 17 || v2 == 0xA2 || v2 == 13) ? -1 : 2;
  spr_decrementing_table1540[k] = v1;
  spr_current_status[k] = 9;
}

void BoostMarioSpeed() {  // 01aa33
  if (!player_climbing_flag) {
    player_yspeed = ((io_controller_hold1 & 0x80) != 0) ? -88 : -48;
  }
}

void CheckPlayerToNormalSpriteColl_01AA42(uint8 k) {  // 01aa42
  if (player_riding_yoshi_flag | player_spin_jump_flag && (player_yspeed & 0x80) == 0 && (spr_property_bits1656[k] & 0x10) != 0) {
    SpawnContactEffectFromAbove(k);
    player_yspeed = -8;
    if (player_riding_yoshi_flag)
      BoostMarioSpeed();
    SprStatus02_Dead_SetNorSprStatus04(k);
    SpawnSpinJumpStars(k);
    CheckPlayerToNormalSpriteColl_01AB46(k);
    io_sound_ch1 = 8;
    if (spr_spriteid[k] == 30)
      spr_decrementing_table1540[sprites_lakitu_cloud_slot_index] = 31;
  } else {
    if ((io_controller_hold1 & 0x40) != 0 && !(player_riding_yoshi_flag | player_carrying_something_flag1)) {
      spr_current_status[k] = 11;
      ++player_carrying_something_flag1;
      timer_display_player_pick_up_pose = 8;
      return;
    }
    uint8 v1 = spr_spriteid[k];
    if (v1 != 0x80) {
      if (v1 != 62) {
        if (v1 != 13 && v1 != 45 && v1 != 0xA2) {
          if (v1 == 15)
            spr_yspeed[k] = -16;
          else
            CheckPlayerToNormalSpriteColl_01AB46(k);
        }
        CheckNormalSpriteToNormalSpriteColl_PlayKickSfx();
        spr_table00c2[k] = spr_decrementing_table1540[k];
        spr_current_status[k] = 10;
        spr_decrementing_table154c[k] = 16;
        spr_xspeed[k] = kSprStatus0B_Carried_ShellXSpeed[CheckPlayerPositionRelativeToSprite_Bank01_X(k)];
        return;
      }
      if (spr_decrementing_table163e[k])
        return;
    }
    spr_decrementing_table154c[k] = 0;
    if ((uint8)(spr_ypos_lo[k] - player_current_ypos + 8) >= 0x20) {
      if ((int8)(spr_ypos_lo[k] - player_current_ypos - 24) >= 0) {
        if ((player_yspeed & 0x80) == 0) {
          player_yspeed = 0;
          player_in_air_flag = 0;
          ++misc_player_on_solid_sprite;
          uint8 r0 = player_riding_yoshi_flag ? 47 : 31;
          player_ypos = GetSprYPos(k) - r0;
          if (spr_spriteid[k] == 62) {
            spr_property_bits167a[k] &= ~0x80;
            io_sound_ch1 = 11;
            if ((misc_music_register_backup & 0x80) == 0)
              io_music_ch1 = 14;
            spr_decrementing_table163e[k] = 32;
            spr_table15f6[k] &= ~1;
            uint8 v4 = spr_table151c[k];
            *(&timer_blue_pswitch + v4) = -80;
            timer_shake_layer1 = 32;
            if (v4 == 1)
              CheckPlayerToNormalSpriteColl_TurnSpritesIntoSilverCoins();
          }
        }
      } else {
        player_yspeed = 16;
      }
    } else {
      CheckPlayerToNormalSpriteColl_01AB31(k);
    }
  }
}

void CheckPlayerToNormalSpriteColl_01AB31(uint8 k) {  // 01ab31
  player_xspeed = 0;
  player_xpos += kCheckPlayerToNormalSpriteColl_DATA_01AB2D[CheckPlayerPositionRelativeToSprite_Bank01_X(k)];
}

void CheckPlayerToNormalSpriteColl_01AB46(uint8 k) {  // 01ab46
  int8 v1 = spr_table1626[k] + counter_consecutive_enemies_stomped++;
  uint8 v2 = v1 + 1;
  if ((uint8)(v1 + 1) < 8)
    io_sound_ch1 = kStompSoundTable_Bank01[v2 - 1];
  uint8 v3 = v1 + 1;
  if (v2 >= 8)
    v3 = 8;
  GivePoints(k, v3);
}

void SpawnContactEffectFromSide(uint8 k) {  // 01ab6f
  CheckNormalSpriteToNormalSpriteColl_PlayKickSfx();
  SpawnContactEffectFromSide_NoKickSound(k);
}

void SpawnContactEffectFromSide_NoKickSound(uint8 k) {  // 01ab72
  if (!CheckIfNormalSpriteOffScreen(k)) {
    uint8 j = 3;
    while (smoke_spr_spriteid[j]) {
      if ((--j & 0x80) != 0) {
        ++j;
        break;
      }
    }
    smoke_spr_spriteid[j] = 2;
    smoke_spr_xpos_lo[j] = spr_xpos_lo[k];
    smoke_spr_ypos_lo[j] = spr_ypos_lo[k];
    smoke_spr_timer[j] = 8;
  }
}

void SpawnContactEffectFromAbove(uint8 k) {  // 01ab99
  if (!CheckIfNormalSpriteOffScreen(k)) {
    uint8 j = 3;
    while (smoke_spr_spriteid[j]) {
      if ((--j & 0x80) != 0) {
        ++j;
        break;
      }
    }
    smoke_spr_spriteid[j] = 2;
    smoke_spr_xpos_lo[j] = player_xpos;
    smoke_spr_ypos_lo[j] = player_ypos + (player_riding_yoshi_flag ? 30 : 20);
    smoke_spr_timer[j] = 8;
  }
}

void SubOffscreen_Bank01_Entry4(uint8 k) {  // 01ac21
  SubOffscreen_Bank01_01AC2D(k, 6);
}

void SubOffscreen_Bank01_Entry3(uint8 k) {  // 01ac27
  SubOffscreen_Bank01_01AC2D(k, 4);
}

void SubOffscreen_Bank01_Entry2(uint8 k) {  // 01ac2b
  SubOffscreen_Bank01_01AC2D(k, 2);
}

void SubOffscreen_Bank01_01AC2D(uint8 k, uint8 a) {  // 01ac2d
  SubOffscreen_Bank01_01AC33(k, a);
}

void SubOffscreen_Bank01_Entry1(uint8 k) {  // 01ac31
  SubOffscreen_Bank01_01AC33(k, 0);
}

void SubOffscreen_Bank01_01AC33(uint8 k, uint8 r3) {  // 01ac33
  if (CheckIfNormalSpriteOffScreen(k)) {
    if ((misc_level_layout_flags & 1) != 0) {
      if ((spr_property_bits167a[k] & 4) == 0 && !(counter_global_frames & 1)) {
        if (spr_xpos_hi[k] >= 2) {
          SubOffscreen_Bank01_EraseSprite(k);
        } else {
          uint8 v4 = (counter_global_frames & 2) != 0;
          if (!v4 || spr_spriteid[k] != 34 && spr_spriteid[k] != 36) {
            uint16 t = SmwWidenOffscreenY(PAIR16(kSubOffscreen_Bank01_SpriteOffScreen1_Hi[v4], kSubOffscreen_Bank01_SpriteOffScreen1_Lo[v4]), v4 & 1) +
                mirror_current_layer1_ypos - GetSprYPos(k);
            uint8 r0 = (t >> 8) ^ (v4 ? 0x80 : 0);
            if ((r0 & 0x80) != 0)
              SubOffscreen_Bank01_EraseSprite(k);
          }
        }
      }
    } else {
      uint16 y = GetSprYPos(k);
      bool want_erase = g_lunar_magic ? LmHook_WantEraseSprite(k, y) : !sign8(((y + 80) >> 8) - 2);
      if (want_erase) {
        SubOffscreen_Bank01_EraseSprite(k);
      } else if ((spr_property_bits167a[k] & 4) == 0) {
        uint8 v4 = r3 | counter_global_frames & 1;
        uint16 t = SmwWidenOffscreenX(PAIR16(kSubOffscreen_Bank01_SpriteOffScreen2_Hi[v4], kSubOffscreen_Bank01_SpriteOffScreen2_Lo[v4]), v4 & 1) +
            mirror_current_layer1_xpos - GetSprXPos(k);
        uint8 r0 = (t >> 8) ^ (v4 & 1 ? 0x80 : 0);
        if ((r0 & 0x80) != 0)
          SubOffscreen_Bank01_EraseSprite(k);
      }
    }
  }
}

void SubOffscreen_Bank01_EraseSprite(uint8 k) {  // 01ac80
  if (spr_spriteid[k] == 31) {
    sprites_sprite_to_respawn = spr_spriteid[k];
    timer_respawn_sprite = -1;
  }
  if (spr_current_status[k] >= 8) {
    uint8 v1 = spr_load_status_table_index[k];
    if (v1 != 0xFF)
      sprites_load_status[v1] = 0;
  }
  spr_current_status[k] = 0;
}

uint8 GetRand() {  // 01acf9
  GetRand_01AD07(1);
  return GetRand_01AD07(0);
}

uint8 GetRand_01AD07(uint8 j) {  // 01ad07
  misc_rngroutine_scratchram148b += 4 * misc_rngroutine_scratchram148b + 1;
  uint8 carry = misc_rngroutine_scratchram148c >> 7;
  misc_rngroutine_scratchram148c *= 2;
  misc_rngroutine_scratchram148c ^= carry ^ (misc_rngroutine_scratchram148c >> 5 & 1) ^ 1;
  uint8 rv = misc_rngroutine_scratchram148b ^ misc_rngroutine_scratchram148c;
  *(&misc_random_byte1 + j) = rv;
  return rv;
}

uint8 CheckPlayerPositionRelativeToSprite_Bank01_X(uint8 k) {  // 01ad30
  int t = player_current_xpos - GetSprXPos(k);
//  r15 = t;
  return sign16(t) != 0;
}

uint8 CheckPlayerPositionRelativeToSprite_Bank01_Y(uint8 k) {  // 01ad42
  int t = player_current_ypos - GetSprYPos(k);
//  r14 = t;
  return sign16(t) != 0;
}

void Spr085_Unused(uint8 k) {  // 01ad59
  spr_table151c[k] = (spr_xpos_lo[k] >> 4) & 3;
  ++spr_table157c[k];
}

void Spr083_LeftFlyingBlock(uint8 k) {  // 01ad6e
  if (spr_decrementing_table163e[k]) {
    spr_oamindex[k] = 0;
    if (!player_riding_yoshi_flag)
      spr_oamindex[k] = 4;
  }
  GenericGFXRtDraw1Tile16x16(k);
  OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
  --oam[64].ypos;
  spr_table1528[k] = 0;
  if (!spr_table00c2[k]) {
    DrawWingTiles(k);
    if (!flag_sprites_locked) {
      if ((counter_global_frames & 1) == 0) {
        uint8 v2 = spr_table1594[k] & 1;
        spr_yspeed[k] += kSpr083_LeftFlyingBlock_Acceleration[v2];
        if (spr_yspeed[k] == kSpr083_LeftFlyingBlock_MaxYSpeed[v2])
          ++spr_table1594[k];
      }
      UpdateNormalSpritePosition_Y(k);
      if (spr_spriteid[k] == 0x83) {
        spr_xspeed[k] = -12;
      } else if (!spr_decrementing_table1540[k] && (counter_global_frames & 3) == 0) {
        uint8 v4 = spr_table1534[k] & 1;
        spr_xspeed[k] += kSpr083_LeftFlyingBlock_Acceleration[v4];
        if (spr_xspeed[k] == kSpr083_LeftFlyingBlock_MaxXSpeed[v4]) {
          ++spr_table1534[k];
          spr_decrementing_table1540[k] = 32;
        }
      }
      UpdateNormalSpritePosition_X(k);
      spr_table1528[k] = sprites_position_disp;
      ++spr_table1570[k];
    }
  }
  CheckNormalSpriteToNormalSpriteCollision(k);
  SolidSpriteBlock(k);
  SubOffscreen_Bank01_Entry1(k);
  uint8 v6 = spr_decrementing_table1558[k];
  if (v6 == 8 && spr_table00c2[k] != 2) {
    uint8 v12 = spr_decrementing_table1558[k];
    ++spr_table00c2[k];
    spr_decrementing_table163e[k] = 80;
    blocks_xpos = GetSprXPos(k);
    blocks_ypos = GetSprYPos(k);
    spr_load_status_table_index[k] = -1;
    uint8 v7 = spr_table151c[k];
    if (!player_current_power_up)
      v7 += 4;
    uint8 r5 = kSpr083_LeftFlyingBlock_DATA_01AE88[v7];
    SpawnBounceSprite_02887D(r5);
    uint8 v8 = misc_scratch7e185e;
    int v9 = misc_scratch7e185e;
    spr_table1528[misc_scratch7e185e] = 1;
    if (spr_spriteid[v9] == 117)
      spr_table00c2[v8] = -1;
    v6 = v12;
  }
  uint8 r0 = kSpr083_LeftFlyingBlock_DATA_01AE7F[v6 >> 1];
  OamEnt *v10 = get_OamEnt(oam_buf, spr_oamindex[k]);
  v10[64].ypos -= r0;
  v10[64].charnum = spr_table00c2[k] ? 46 : 42;
}

void Spr060_FlatPalaceSwitch_Init(uint8 k) {  // 01ae90
  ;
}

void Spr060_FlatPalaceSwitch(uint8 k) {  // 01ae91
  Spr060_FlatPalaceSwitch_Sub(k);
}

void Spr026_Thwomp_Init(uint8 k) {  // 01ae96
  spr_table151c[k] = spr_ypos_lo[k];
  spr_xpos_lo[k] += 8;
}

void Spr026_Thwomp_Init_Return(uint8 k) {  // 01aea2
  ;
}

void Spr026_Thwomp(uint8 k) {  // 01aea3
  Spr026_Thwomp_Draw(k);
  if (spr_current_status[k] == 8 && !flag_sprites_locked) {
    SubOffscreen_Bank01_Entry1(k);
    CheckPlayerToNormalSpriteCollision(k);
    kSpr026_Thwomp_ThwompPtrs[spr_table00c2[k]](k);
  }
}

void Spr026_Thwomp_Waiting(uint8 k) {  // 01aec3
  if (spr_yoffscreen_flag[k])
    goto LABEL_6;
  if (!spr_xoffscreen_flag[k]) {
    spr_table157c[k] = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
    int xx = player_current_xpos - GetSprXPos(k);
    spr_table1528[k] = 0;
    if ((uint8)(xx + 64) < 0x80)
      spr_table1528[k] = 1;
    if ((uint8)(xx + 36) < 0x50) {
LABEL_6:
      spr_table1528[k] = 2;
      ++spr_table00c2[k];
      spr_yspeed[k] = 0;
    }
  }
}

void Spr026_Thwomp_Falling(uint8 k) {  // 01aefa
  UpdateNormalSpritePosition_Y(k);
  if (spr_yspeed[k] < 0x3E)
    spr_yspeed[k] += (spr_yspeed[k] >= 0x3E) + 4;
  HandleNormalSpriteLevelCollision(k);
  if (CheckNormalSpriteLevelColl_Floor(k)) {
    SetNormalSpriteYSpeedBasedOnSlope(k);
    timer_shake_layer1 = 24;
    io_sound_ch3 = 9;
    spr_decrementing_table1540[k] = 64;
    ++spr_table00c2[k];
  }
}

void Spr026_Thwomp_Rising(uint8 k) {  // 01af24
  if (!spr_decrementing_table1540[k]) {
    spr_table1528[k] = 0;
    if (spr_ypos_lo[k] == spr_table151c[k]) {
      spr_table00c2[k] = 0;
    } else {
      spr_yspeed[k] = -16;
      UpdateNormalSpritePosition_Y(k);
    }
  }
}

void Spr026_Thwomp_Draw(uint8 k) {  // 01af54
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  uint8 r2 = spr_table1528[k];
  uint8 v2 = 3;
  if (r2)
    v2 = 4;
  do {
    OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
    oam[64].xpos = kSpr026_Thwomp_XDisp[v2] + drt.x;
    oam[64].ypos = kSpr026_Thwomp_YDisp[v2] + drt.y;
    oam[64].flags = sprites_tile_priority | kSpr026_Thwomp_Prop[v2];
    uint8 v4 = kSpr026_Thwomp_Tiles[v2];
    if (v2 == 4) {
      if (r2 == 2)
        v4 = -54;
      v2 = 4;
    }
    oam[64].charnum = v4;
    drt.idx += 4;
  } while ((--v2 & 0x80) == 0);
  NormalSpritePlatformGFXRt_01B37E(k, 4);
}

void Spr027_Thwimp(uint8 k) {  // 01af9f
  uint8 v2;
  if (spr_current_status[k] != 8 || flag_sprites_locked)
    goto LABEL_17;
  SubOffscreen_Bank01_Entry1(k);
  CheckPlayerToNormalSpriteCollision(k);
  UpdateNormalSpritePosition_X(k);
  UpdateNormalSpritePosition_Y(k);
  HandleNormalSpriteLevelCollision(k);
  int8 v1 = spr_yspeed[k];
  if (v1 >= 0) {
    if ((uint8)v1 >= 0x40) {
      v2 = 64;
      goto LABEL_8;
    }
    v1 += ((uint8)v1 >= 0x40) + 5;
  }
  v2 = v1 + 3;
LABEL_8:
  spr_yspeed[k] = v2;
  if (CheckNormalSpriteLevelColl_Ceiling(k))
    spr_yspeed[k] = 16;
  if (CheckNormalSpriteLevelColl_Floor(k)) {
    SetNormalSpriteYSpeedBasedOnSlope(k);
    spr_xspeed[k] = spr_yspeed[k] = 0;
    uint8 v3 = spr_decrementing_table1540[k];
    if (v3) {
      if (v3 == 1) {
        spr_yspeed[k] = -96;
        ++spr_table00c2[k];
        spr_xspeed[k] = (spr_table00c2[k] & 1) ? -16 : 16;
      }
    } else {
      io_sound_ch1 = 1;
      spr_decrementing_table1540[k] = 64;
    }
  }
LABEL_17:
  GenericGFXRtDraw4Tiles8x8Square(k, 1);
}

void Spr016_VerticalCheepCheep_Init(uint8 k) {  // 01b00b
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
  ++spr_table151c[k];
}

void SprXXX_FixedMovementCheepCheep_Init_Return(uint8 k) {  // 01b011
  ;
}

void Spr017_GeneratorCheepCheep_Init(uint8 k) {  // 01b014
  spr_xspeed[k] = kSpr017_GeneratorCheepCheep_Init_InitXSpeed[CheckPlayerPositionRelativeToSprite_Bank01_X(k)];
}

void Spr016_VerticalCheepCheep(uint8 k) {  // 01b033
  if (spr_current_status[k] != 8 || flag_sprites_locked)
    goto LABEL_23;
  SetNormalSpriteAnimationFrame(k);
  if (spr_table164a[k]) {
    HandleNormalSpriteLevelCollision(k);
    SetFacingDirectionBasedOnSpeed(k);
    spr_table15f6[k] &= ~0x80;
    if ((kSprXXX_FixedMovementCheepCheep_DATA_01B031[spr_table151c[k]] & spr_table1588[k]) != 0 ||
        !spr_decrementing_table1540[k]) {
      spr_decrementing_table1540[k] = 0x80;
      ++spr_table00c2[k];
    }
    uint8 v1 = spr_table00c2[k] & 1;
    if (spr_table151c[k])
      v1 += 2;
    spr_xspeed[k] = kSprXXX_FixedMovementCheepCheep_SwimmingXSpeed[v1];
    spr_yspeed[k] = kSprXXX_FixedMovementCheepCheep_SwimmingYSpeed[v1];
    if ((UpdateNormalSpritePosition_X(k) & 0xC) == 0)
      UpdateNormalSpritePosition_Y(k);
  } else {
    HandleNormalSpriteGravity(k);
    if (CheckNormalSpriteLevelColl_Wall(k))
      ChangeNormalSpriteDirection(k);
    if (CheckNormalSpriteLevelColl_Floor(k)) {
      if (sprites_sprite_buoyancy_settings)
        SpawnWaterSplash_VerticalCheepCheepEntry(k);
      spr_xspeed[k] = kSprXXX_FixedMovementCheepCheep_FloppingXSpeed[(counter_global_frames + GetRand()) & 7];
      GetRand();
      spr_yspeed[k] = kSprXXX_FixedMovementCheepCheep_FloppingYSpeed[misc_random_byte2 & 3];
      if ((misc_random_byte1 & 0x40) == 0)
        spr_table15f6[k] ^= 0x80;
      GetRand();
      if ((misc_random_byte1 & 0x80) == 0)
        SetFacingDirectionBasedOnSpeed(k);
    }
    spr_table1602[k] += 2;
  }
  CheckNormalSpriteToNormalSpriteCollision(k);
  if (!(CheckPlayerToNormalSpriteCollision(k) & 1))
    goto LABEL_23;
  if (spr_table164a[k] && !timer_star_power) {
    if (!player_riding_yoshi_flag)
      DamagePlayer_Hurt();
LABEL_23:
    SprXXX_FixedMovementCheepCheep_01B10A(k);
    return;
  }
  KickHelplessSprite(k);
  SprXXX_FixedMovementCheepCheep_01B10A(k);
}

void SprXXX_FixedMovementCheepCheep_01B10A(uint8 k) {  // 01b10a
  uint8 r0 = (spr_table1602[k] >> 1) ^ 1;
  spr_table15f6[k] = r0 | spr_table15f6[k] & 0xFE;
  GenericGFXRtDraw1Tile16x16(k);
  SubOffscreen_Bank01_Entry1(k);
  spr_table15f6[k] >>= 1;
  spr_table15f6[k] = 2 * spr_table15f6[k] + 1;
}

void KickHelplessSprite(uint8 k) {  // 01b12a
  timer_display_player_kicking_pose = 16;
  io_sound_ch1 = 3;
  uint8 v1 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
  spr_xspeed[k] = kSprXXX_FixedMovementCheepCheep_KickedXSpeed[v1];
  spr_yspeed[k] = -32;
  spr_current_status[k] = 2;
  player_facing_direction = v1;
  GivePoints(k, 1);
}

void SpawnSparklesSpriteEntry(uint8 k) {  // 01b14e
  SpawnSparkles_GoalSphereEntry(k, counter_global_frames & 3);
}

void SpawnSparkles_GoalSphereEntry(uint8 k, uint8 a) {  // 01b152
  if (!(flag_sprites_locked | (uint8)(spr_yoffscreen_flag[k] | a))) {
    int8 v3 = (GetRand() & 0xF) - 4;
    uint16 x = GetSprXPos(k) + v3;
    uint8 r2 = x;
    if ((uint16)(x - mirror_current_layer1_xpos) < 256) {
      uint8 v5 = (misc_random_byte2 & 0xF) - 2;  // not signed?
      uint16 r0w = GetSprYPos(k) + v5;
      SpawnSparkles(r0w, r2);
    }
  }
}

void Spr017_GeneratorCheepCheep(uint8 k) {  // 01b192
  Spr018_SurfaceJumpingCheepCheep_01B209(k);
  if (!flag_sprites_locked) {
    SetNormalSpriteAnimationFrame(k);
    UpdateNormalSpritePosition_X(k);
    UpdateNormalSpritePosition_Y(k);
    HandleNormalSpriteLevelCollision(k);
    uint8 v1 = spr_yspeed[k];
    if (sign8(v1 - 32))
      ++v1;
    spr_yspeed[k] = v1;
  }
}

void Spr018_SurfaceJumpingCheepCheep(uint8 k) {  // 01b1b4
  if (flag_sprites_locked) {
    Spr018_SurfaceJumpingCheepCheep_01B209(k);
  } else {
    spr_table151c[k] = spr_table164a[k];
    HandleNormalSpriteGravity(k);
    if (spr_table164a[k]) {
      uint8 v1 = spr_table00c2[k];
      if (v1 == 3) {
        spr_yspeed[k] -= ((counter_global_frames & 3) == 0) ? 2 : 1;
      } else {
        ++spr_table00c2[k];
        spr_yspeed[k] = kSpr018_SurfaceJumpingCheepCheep_YSpeed[v1];
        spr_decrementing_table1540[k] = 16;
        spr_table164a[k] = 0;
      }
    } else {
      spr_table1570[k] += 2;
      if (spr_table151c[k]) {
        spr_decrementing_table1540[k] = 16;
        if (spr_table00c2[k] == 3) {
          spr_table00c2[k] = 0;
          spr_yspeed[k] = -48;
        }
      }
    }
    SetNormalSpriteAnimationFrame(k);
    Spr018_SurfaceJumpingCheepCheep_01B209(k);
  }
}

void Spr018_SurfaceJumpingCheepCheep_01B209(uint8 k) {  // 01b209
  CheckPlayerAndNormalSpriteCollisions(k);
  SetFacingDirectionBasedOnSpeed(k);
  SprXXX_FixedMovementCheepCheep_01B10A(k);
}

void SprXXX_BuoyantPlatformsAndMine_Init_SpikeBallEntry(uint8 k) {  // 01b216
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
  uint8 v1 = spr_table157c[k];
  if ((spr_xpos_lo[k] & 0x10) != 0)
    v1 += 2;
  spr_xspeed[k] = kSprXXX_BuoyantPlatformsAndMine_Init_InitialXSpeed[v1];
  SprXXX_BuoyantPlatformsAndMine_Init_InitFloatingPlat(k);
}

void SprXXX_BuoyantPlatformsAndMine_Init_BuoyantCheckboardPlatformEntry(uint8 k) {  // 01b22b
  ++spr_table1602[k];
  SprXXX_BuoyantPlatformsAndMine_Init_FloatingOrangePlatformEntry(k);
}

void SprXXX_BuoyantPlatformsAndMine_Init_FloatingOrangePlatformEntry(uint8 k) {  // 01b22e
  if (sprites_sprite_buoyancy_settings)
    SprXXX_BuoyantPlatformsAndMine_Init_InitFloatingPlat(k);
  else
    ++spr_table00c2[k];
}

void SprXXX_BuoyantPlatformsAndMine_Init_InitFloatingPlat(uint8 k) {  // 01b236
  spr_table151c[k] = 3;
  do {
    HandleNormalSpriteLevelCollision(k);
    if (spr_table164a[k])
      break;
    if ((--spr_table151c[k] & 0x80) != 0) {
      SprXXX_BuoyantPlatformsAndMine_Init_01B262(k);
      return;
    }
    SetSprYPos(k, GetSprYPos(k) + 8);
  } while ((GetSprYPos(k) >> 8) < 2);
}

void SprXXX_BuoyantPlatformsAndMine_Init_Return(uint8 k) {  // 01b25d
  ;
}

void Spr057_VerticalCheckerboardPlatform_Init(uint8 k) {  // 01b25e
  ++spr_table1602[k];
}

void SprXXX_BuoyantPlatformsAndMine_Init_01B262(uint8 k) {  // 01b262
  spr_current_status[k] = 1;
}

