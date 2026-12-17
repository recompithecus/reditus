void Spr082_BonusGame(uint8 k) {  // 01de2a
  spr_xoffscreen_flag[k] = 0;
  if (k == 1)
    Spr082_BonusGame_Spawn1ups();
  Spr082_BonusGame_01DF19(k);
  if (!flag_sprites_locked && !sprites_bonus_game_is_over_flag) {
    if (!spr_table00c2[k]) {
      if ((counter_local_frames & 3) == 0 && ++spr_table1570[k] == 9)
        spr_table1570[k] = 0;
      if (CheckPlayerToNormalSpriteCollision(k) & 1 && (player_yspeed & 0x80) != 0) {
        int8 v1 = -12;
        if (player_current_power_up)
          v1 = 0;
        if ((uint8)(spr_ypos_lo[k] + v1 - mirror_current_layer1_ypos) < (uint8)player_on_screen_pos_y) {
          player_yspeed = 16;
          io_sound_ch1 = 11;
          ++spr_table00c2[k];
          spr_table1570[k] = kSpr082_BonusGame_DATA_01DE21[spr_table1570[k]];
          spr_decrementing_table1540[k] = 16;
        }
      }
    }
    uint8 v2 = spr_table157c[k];
    if ((v2 & 0x80) == 0) {
      if (spr_xpos_lo[k] == kSpr082_BonusGame_DATA_01DE19[v2] && spr_ypos_lo[k] == kSpr082_BonusGame_DATA_01DE1D[v2]) {
        uint8 v3 = 9;
        while (spr_table00c2[v3]) {
          spr_ypos_lo[v3] = (spr_ypos_lo[v3] + 4) & 0xF8;
          spr_xpos_lo[v3] = (spr_xpos_lo[v3] + 4) & 0xF8;
          if (!--v3) {
            ++sprites_bonus_game_is_over_flag;
            Spr082_BonusGame_01DFD9();
            return;
          }
        }
        v2 = (spr_table157c[k] + 1) & 3;
        spr_table157c[k] = v2;
      }
      spr_xspeed[k] = kSpr082_BonusGame_DATA_01DE11[v2];
      spr_yspeed[k] = kSpr082_BonusGame_DATA_01DE15[v2];
      UpdateNormalSpritePosition_X(k);
      UpdateNormalSpritePosition_Y(k);
    }
  }
}

void Spr082_BonusGame_01DF19(uint8 k) {  // 01df19
  uint8 r0 = kSpr082_BonusGame_DATA_01DF10[spr_decrementing_table1540[k] >> 1];
  uint8 v1 = spr_oamindex[k];
  int8 v2 = spr_xpos_lo[k] - mirror_current_layer1_xpos;
  OamEnt *oam = get_OamEnt(oam_buf, v1);
  oam[68].xpos = v2;
  oam[64].xpos = v2;
  oam[66].xpos = v2;
  v2 += 8;
  oam[65].xpos = v2;
  oam[67].xpos = v2;
  uint8 t4 = spr_decrementing_table154c[k];
  uint8 t5 = t4 ? (t4 & 0x10) != 0 : 0;

  int8 v4 = spr_ypos_lo[k] - r0 - mirror_current_layer1_ypos;
  oam[68].ypos = v4;
  if (!t5) {
    oam[64].ypos = v4;
    oam[65].ypos = v4;
    int8 v5 = v4 + 8;
    oam[66].ypos = v5;
    oam[67].ypos = v5;
  }
  uint8 v8 = spr_table1570[k];
  oam[64].charnum = kSpr082_BonusGame_DATA_01DEE3[(uint8)(4 * v8)];
  oam[65].charnum = kSpr082_BonusGame_DATA_01DEE3[(uint8)(4 * v8) + 1];
  oam[66].charnum = kSpr082_BonusGame_DATA_01DEE3[(uint8)(4 * v8) + 2];
  oam[67].charnum = kSpr082_BonusGame_DATA_01DEE3[(uint8)(4 * v8) + 3];
  oam[68].charnum = -28;
  int8 v6 = kSpr082_BonusGame_DATA_01DF07[v8] | sprites_tile_priority;
  oam[64].flags = v6;
  oam[65].flags = v6;
  oam[66].flags = v6;
  oam[67].flags = v6;
  oam[68].flags = v6 | 1;
  uint8 v7 = v1 >> 2;
  sprites_oamtile_size_buffer[v7 + 64] = 0;
  sprites_oamtile_size_buffer[v7 + 65] = 0;
  sprites_oamtile_size_buffer[v7 + 66] = 0;
  sprites_oamtile_size_buffer[v7 + 67] = 0;
  sprites_oamtile_size_buffer[v7 + 68] = 2;
}

void Spr082_BonusGame_01DFD9() {  // 01dfd9
  uint8 arr7[3], arr4[3];
  uint8 r0 = 7;
  do {
    for (uint8 i = 2; (i & 0x80) == 0; --i) {
      uint8 r1 = i;
      uint8 v1 = kSpr082_BonusGame_DATA_01DFC1[(uint8)(i + 3 * r0)];
      uint8 r2 = kSpr082_BonusGame_Init_DATA_01DD99[v1];
      uint8 r3 = kSpr082_BonusGame_Init_DATA_01DD90[v1];
      uint8 j;
      for (j = 9; j != 1; --j) {
        if (spr_ypos_lo[j] == r2 && spr_xpos_lo[j] == r3)
          break;
      }
      arr4[i] = spr_table1570[j];
      arr7[i] = j;
    }
    if (arr4[0] == arr4[1] && arr4[0] == arr4[2]) {
      ++counter_number_of_bonus_game1ups_to_spawn;
      spr_decrementing_table154c[arr7[0]] = 112;
      spr_decrementing_table154c[arr7[1]] = 112;
      spr_decrementing_table154c[arr7[2]] = 112;
    }
    --r0;
  } while ((r0 & 0x80) == 0);
  uint8 v3 = 41;
  counter_remaining_bonus_game1ups = counter_number_of_bonus_game1ups_to_spawn;
  if (!counter_number_of_bonus_game1ups_to_spawn) {
    timer_bonus_game_end = 88;
    v3 = 42;
  }
  io_sound_ch3 = v3;
}

void Spr033_Podoboo_Init(uint8 k) {  // 01e050
  SetHiLo(&spr_table151c[k], &spr_table1528[k], GetSprYPos(k));
  do {
    AddSprYPos(k, 16);
    HandleNormalSpriteLevelCollision(k);
  } while (!spr_table164a[k]);
  Spr033_Podoboo_01E0E2(k);
  spr_decrementing_table1540[k] = 32;
}

void Spr033_Podoboo(uint8 k) {  // 01e093
  spr_table15d0[k] = 0;
  uint8 v1 = spr_decrementing_table1540[k];
  if (v1) {
    spr_table15d0[k] = v1;
    if (v1 == 1)
      io_sound_ch3 = 39;
  } else {
    if (!flag_sprites_locked) {
      CheckPlayerToNormalSpriteCollision(k);
      SetNormalSpriteAnimationFrame(k);
      SetNormalSpriteAnimationFrame(k);
      uint8 v2 = spr_table15f6[k] & 0x7F;
      if ((spr_yspeed[k] & 0x80) == 0) {
        spr_table1602[k] += 2;
        v2 |= 0x80;
      }
      spr_table15f6[k] = v2;
      HandleNormalSpriteLevelCollision(k);
      if (spr_table164a[k] && (spr_yspeed[k] & 0x80) == 0) {
        spr_decrementing_table1540[k] = (GetRand() & 0x3F) + 96;
        Spr033_Podoboo_01E0E2(k);
        return;
      }
      UpdateNormalSpritePosition_Y(k);
      if (!(spr_table00c2[k] | counter_local_frames & 7))
        Spr033_Podoboo_SpawnPodobooFire(k);
      if (!spr_decrementing_table1564[k]) {
        int8 v3 = spr_yspeed[k];
        if (v3 < 0 || (uint8)v3 < kSpr033_Podoboo_DATA_01E091[spr_table00c2[k]])
          spr_yspeed[k] = v3 + 2;
      }
      SubOffscreen_Bank01_Entry1(k);
    }
    if (spr_table00c2[k]) {
      if (!flag_sprites_locked) {
        if ((spr_table1588[k] & 4) != 0) {
          spr_yspeed[k] = 0;
          uint8 v4 = spr_decrementing_table1558[k];
          if (v4) {
            if (v4 == 1) {
              SprStatus02_Dead_SetNorSprStatus04(k);
              return;
            }
          } else {
            spr_decrementing_table1558[k] = 0x80;
          }
        } else {
          spr_xspeed[k] = (((counter_global_frames + 4 * k) & 4) != 0) ? 16 : -16;
          UpdateNormalSpritePosition_X(k);
        }
      }
      if (spr_ypos_lo[k] >= 0xF0)
        spr_current_status[k] = 0;
      GenericGFXRtDraw1Tile16x16(k);
      uint8 v6 = spr_oamindex[k];
      uint8 v7 = ((uint8)(spr_current_slotid + ((uint8)(counter_local_frames & 0xC) >> 1)) >> 1) & 3;
      OamEnt *oam = get_OamEnt(oam_buf, v6);
      oam[64].charnum = kSpr033_Podoboo_BowserFlameTiles[v7];
      oam[64].flags = sprites_tile_priority | kSpr033_Podoboo_BowserFlameProp[v7];
    } else {
      GenericGFXRtDraw4Tiles8x8Square(k, 1);
      *(uint16 *)&graphics_dynamic_sprite_pointers_top_lo[6] = 0x8600;
      *(uint16 *)&graphics_dynamic_sprite_pointers_bottom_lo[6] = 0x8800;
    }
  }
}

void Spr033_Podoboo_01E0E2(uint8 k) {  // 01e0e2
  uint8 v1 = spr_ypos_lo[k];
  bool v2 = v1 < spr_table1528[k];
  uint8 r0 = v1 - spr_table1528[k];
  int8 v3 = 0;
  if ((spr_ypos_hi[k] - (v2 + spr_table151c[k])) & 1)
    v3 = 0x80;
  r0 = (r0 >> 1) + v3;
  int8 v4 = kSpr033_Podoboo_DATA_01E07B[r0 >> 3];
  if (v4 >= 0) {
    spr_decrementing_table1564[k] = v4;
    v4 = 0x80;
  }
  spr_yspeed[k] = v4;
}

void Spr00E_Keyhole_Init(uint8 k) {  // 01e1b8
  AddSprXPos(k, 8);
}

void Spr00E_Keyhole(uint8 k) {  // 01e1c8
  GetDrawInfoRes drt;
  uint8 i;
  CollInfo ci;
  for (i = 11; (i & 0x80) == 0; --i) {
    if (spr_current_status[i] >= 8 && spr_spriteid[i] == 0x80)
      break;
  }
  if (player_riding_yoshi_flag && yoshi_key_in_mouth_flag) {
    StandardSpriteToSpriteCollisionChecks_GetMarioClipping(&ci);
  } else {
    spr_table151c[k] = i;
    if ((i & 0x80) != 0 || spr_current_status[i] != 11)
      goto LABEL_15;
    StandardSpriteToSpriteCollisionChecks_GetSpriteClippingB(i, &ci);
  }
  StandardSpriteToSpriteCollisionChecks_GetSpriteClippingA(k, &ci);
  if (StandardSpriteToSpriteCollisionChecks_CheckContact(&ci) && !spr_decrementing_table154c[k]) {
    timer_end_level_via_keyhole = 48;
    io_music_ch1 = 16;
    ++player_freeze_player_flag;
    ++flag_sprites_locked;
    player_on_tilting_platform_xpos = GetSprXPos(k);
    player_on_tilting_platform_ypos = GetSprYPos(k);
    spr_decrementing_table154c[k] = 48;
  }
LABEL_15:
  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
  oam[64].xpos = drt.x;
  oam[65].xpos = drt.x;
  oam[64].ypos = drt.y;
  oam[65].ypos = drt.y + 8;
  oam[64].charnum = -21;
  oam[65].charnum = -5;
  oam[64].flags = 48;
  oam[65].flags = 48;
  FinishOAMWrite(k, 0, 1);
}

void Spr082_BonusGame_Spawn1ups() {  // 01e26a
  if ((counter_global_frames & 0x3F) == 0 && counter_number_of_bonus_game1ups_to_spawn) {
    --counter_number_of_bonus_game1ups_to_spawn;
    Spr082_BonusGame_01E281();
  }
  flag_run_cluster_sprites = 1;
}

void Spr082_BonusGame_01E281() {  // 01e281
  uint8 v0 = 7;
  while (cluster_spr_spriteid[v0]) {
    if ((--v0 & 0x80) != 0)
      return;
  }
  cluster_spr_spriteid[v0] = 1;
  cluster_spr_ypos_lo[v0] = 0;
  cluster_spr_ypos_hi[v0] = 1;
  cluster_spr_xpos_lo[v0] = 24;
  cluster_spr_xpos_hi[v0] = 0;
  cluster_spr_table1e66[v0] = 1;
  cluster_spr_table1e52[v0] = 16;
}

void Spr04E_LedgeMontyMole(uint8 k) {  // 01e2cf
  SubOffscreen_Bank01_Entry1(k);
  kSprXXX_SmallMontyMole_GroundMontyMolePtrs[spr_table00c2[k]](k);
}

void SprXXX_SmallMontyMole_State00_Invisible(uint8 k) {  // 01e2e0
  if ((uint8)(player_current_xpos - GetSprXPos(k) + 96) < 0xC0 && !spr_xoffscreen_flag[k]) {
    ++spr_table00c2[k];
    uint8 v1 = 104;
    if (ow_players_map[player_current_character] != 1)
      v1 = 32;
    spr_decrementing_table1540[k] = v1;
  }
  GetDrawInfo_Bank01_ReturnsTwice(k);
}

void SprXXX_SmallMontyMole_State01_AboutToEmerge(uint8 k) {  // 01e309
  if (!(spr_table15d0[k] | spr_decrementing_table1540[k])) {
    ++spr_table00c2[k];
    spr_yspeed[k] = -80;
    if (!CheckIfNormalSpriteOffScreen(k))
      BreakThrowBlock_MontyMoleEntry(k, 0);
    SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
    if (spr_spriteid[k] == 78) {
      blocks_xpos = GetSprXPos(k);
      blocks_ypos = GetSprYPos(k);
      blocks_map16_to_generate = 8;
      GenerateTile();
    }
  }
  if (spr_spriteid[k] == 77) {
    bool v1 = (counter_local_frames & 0x10) != 0;
    spr_table1602[k] = kSprXXX_SmallMontyMole_DATA_01E35F[v1];
    GenericGFXRtDraw4Tiles8x8Square(k, kSprXXX_SmallMontyMole_DATA_01E361[v1]);
  } else {
    spr_table15f6[k] = (4 * counter_local_frames) & 0xC0 | 0x31;
    spr_table1602[k] = 3;
    GenericGFXRtDraw1Tile16x16(k);
    spr_table15f6[k] &= 0x3F;
  }
}

void SprXXX_SmallMontyMole_State02_PopOutOfGround(uint8 k) {  // 01e37f
  if (SprXXX_SmallMontyMole_01E3EF_ReturnsTwice(k))
    return;
  spr_table1602[k] = 2;
  if (CheckNormalSpriteLevelColl_Floor(k))
    ++spr_table00c2[k];
}

void SprXXX_SmallMontyMole_State03_Walking(uint8 k) {  // 01e393
  if (SprXXX_SmallMontyMole_01E3EF_ReturnsTwice(k))
    return;
  if (spr_table151c[k]) {
    if (CheckNormalSpriteLevelColl_Floor(k)) {
      SetNormalSpriteAnimationFrame(k);
      SetNormalSpriteAnimationFrame(k);
      spr_xspeed[k] = kSprXXX_SmallMontyMole_NoFollowXSpeed[spr_table157c[k]];
      if (!spr_decrementing_table1558[k]) {
        spr_decrementing_table1558[k] = 80;
        spr_yspeed[k] = -40;
      }
    } else {
      spr_table1602[k] = 1;
    }
  } else {
    SetNormalSpriteAnimationFrame(k);
    SetNormalSpriteAnimationFrame(k);
    if ((GetRand() & 1) == 0) {
      uint8 t = SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
      uint8 v3 = spr_xspeed[k];
      if (v3 != kSprXXX_SmallMontyMole_FollowMaxXSpeed[t]) {
        spr_xspeed[k] = kGenericNormalSpriteAccelerationTable[t] + v3;
        int8 v4 = 0;
        if (t & 1)
          v4 = 0x80;
        if (((spr_xspeed[k] ^ ((t >> 2) + v4)) & 0x80) != 0) {
          SpawnNormalSpriteTurnAroundSmoke(k);
          SetNormalSpriteAnimationFrame(k);
        }
      }
    }
  }
}

uint8 SprXXX_SmallMontyMole_01E3EF_ReturnsTwice(uint8 k) {  // 01e3ef
  uint8 v1 = sprites_tile_priority;
  if (spr_decrementing_table1540[k])
    sprites_tile_priority = 16;
  GenericGFXRtDraw1Tile16x16(k);
  sprites_tile_priority = v1;
  if (flag_sprites_locked) {
    return true;
  } else {
    CheckPlayerAndNormalSpriteCollisions(k);
    HandleNormalSpriteGravity(k);
    if (CheckNormalSpriteLevelColl_Floor(k))
      SetNormalSpriteYSpeedBasedOnSlope(k);
    if (CheckNormalSpriteLevelColl_Wall(k))
      ChangeNormalSpriteDirection(k);
    return false;
  }
}

void Spr031_BonyBeetle(uint8 k) {  // 01e42b
  if (spr_current_status[k] != 8) {
    spr_table15f6[k] *= 2;
    spr_table15f6[k] = (spr_table15f6[k] >> 1) + 0x80;
LABEL_57:
    Spr030_ThrowingDryBones_DryBonesAndBonyBeetleDraw(k);
    return;
  }
  if (!spr_table1534[k]) {
    if (spr_decrementing_table163e[k] | flag_sprites_locked) {
LABEL_56:
      Spr030_ThrowingDryBones_01E5C4(k);
      CheckNormalSpriteToNormalSpriteCollision(k);
      ChangeNormalSpriteDirection_CheckIfTouchingWall(k);
      goto LABEL_57;
    }
    uint8 v8 = spr_table157c[k];
    uint8 v9 = kSpr030_ThrowingDryBones_XSpeed[v8];
    if (__CFSHL__(spr_slope_surface_its_on[k] ^ v9, 1))
      v9 += spr_slope_surface_its_on[k];
    spr_xspeed[k] = v9;
    if (spr_decrementing_table1540[k] || (spr_table1588[k] & (uint8)(v8 + 1) & 3) != 0)
      spr_xspeed[k] = 0;
    if (CheckNormalSpriteLevelColl_Ceiling(k))
      spr_yspeed[k] = 0;
    SubOffscreen_Bank01_Entry1(k);
    HandleNormalSpriteGravity(k);
    uint8 v10 = spr_spriteid[k];
    if (v10 == 49) {
      uint8 v11 = spr_decrementing_table1540[k];
      if (v11) {
        uint8 v12 = 0;
        if (v11 < 0x70) {
          v12 = 2;
          if (v11 >= 8 && v11 < 0x68)
            v12 = 3;
        }
        spr_table1602[k] = v12;
        goto LABEL_43;
      }
    } else if (v10 == 48 || v10 == 50 && ow_level_number_lo == 49) {
      uint8 v13 = spr_decrementing_table1540[k];
      if (v13) {
        if (v13 == 1)
          Spr030_ThrowingDryBones_SpawnDryBonesBone(k);
        spr_table1602[k] = 2;
        goto LABEL_56;
      }
    }
    if (CheckNormalSpriteLevelColl_Floor(k)) {
      SetNormalSpriteYSpeedBasedOnSlope(k);
      SetNormalSpriteAnimationFrame(k);
      if (spr_spriteid[k] == 50) {
        spr_table00c2[k] = 0;
      } else if ((spr_table1570[k] & 0x7F) == 0) {
        SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
      }
      goto LABEL_46;
    }
LABEL_43:
    spr_table1570[k] = 0;
    if (spr_spriteid[k] == 50 && !spr_table00c2[k]) {
      ++spr_table00c2[k];
      ChangeNormalSpriteDirection(k);
      UpdateNormalSpritePosition_X(k);
      UpdateNormalSpritePosition_X(k);
    }
LABEL_46:;
    uint8 v14 = spr_spriteid[k];
    if (v14 == 49) {
      if (counter_global_frames & 1)
        ++spr_table1528[k];
      if (!spr_table1528[k]) {
        ++spr_table1528[k];
        spr_decrementing_table1540[k] = -96;
      }
    } else if ((v14 == 48 || v14 == 50 && ow_level_number_lo == 49) && ((spr_table1570[k] + 64) & 0x7F) == 0) {
      spr_decrementing_table1540[k] = 63;
    }
    goto LABEL_56;
  }
  GenericGFXRtDraw1Tile16x16(k);
  uint8 v1 = spr_decrementing_table1540[k];
  if (!v1) {
    spr_table1534[k] = 0;
    SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
    v1 = 0;
  }
  int8 v2 = 72;
  if (v1 >= 0x10 && v1 < 0xF0)
    v2 = 46;
  uint8 v3 = spr_oamindex[k];
  OamEnt *oam = get_OamEnt(oam_buf, v3);
  oam[64].charnum = v2;
  spr_oamindex[k] = v3 + 4;
  oam[65].xpos = kSpr030_ThrowingDryBones_DATA_01E43C[spr_table157c[k]] + oam[64].xpos;
  oam[65].ypos = oam[64].ypos;
  oam[65].flags = oam[64].flags;
  oam[65].charnum = oam[64].charnum - 1;
  uint8 v5 = spr_decrementing_table1540[k];
  if (v5 && v5 < 0x40) {
    oam[64].xpos += (v5 & 2) != 0;
    oam[65].xpos += (v5 & 2) != 0;
  }
  FinishOAMWrite(k, 2, 1);
  HandleNormalSpriteGravity(k);
  if (CheckNormalSpriteLevelColl_Floor(k)) {
    spr_xspeed[k] = spr_yspeed[k] = 0;
  }
}

void Spr030_ThrowingDryBones_01E5C4(uint8 k) {  // 01e5c4
  if (CheckPlayerToNormalSpriteCollision(k) & 1) {
    if ((int8)(player_current_ypos + 20 - spr_ypos_lo[k]) >= 0 || 
      !counter_consecutive_enemies_stomped && (player_yspeed & 0x80) != 0 ||
        spr_spriteid[k] == 49 && (uint8)(spr_decrementing_table1540[k] - 8) < 0x60) {
      DamagePlayer_Hurt();
      if (!timer_player_hurt)
        SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
    } else {
      CheckPlayerToNormalSpriteColl_01AB46(k);
      SpawnContactEffectFromAbove(k);
      io_sound_ch1 = 7;
      BoostMarioSpeed();
      ++spr_table1534[k];
      spr_decrementing_table1540[k] = -1;
    }
  }
}

void Spr02F_PortableSpringboard(uint8 k) {  // 01e623
  if (flag_sprites_locked)
    goto LABEL_33;
  SubOffscreen_Bank01_Entry1(k);
  HandleNormalSpriteGravity(k);
  if (CheckNormalSpriteLevelColl_Floor(k))
    MakeStunnedSpriteBounceOrSlowDownOnGround(k);
  if (CheckNormalSpriteLevelColl_Wall(k)) {
    ChangeNormalSpriteDirection(k);
    spr_xspeed[k] = (int8)spr_xspeed[k] >> 2;
  }
  if (CheckNormalSpriteLevelColl_Ceiling(k))
    spr_yspeed[k] = 0;
  uint8 v2 = spr_decrementing_table1540[k];
  if (v2) {
    uint8 v3 = v2 >> 1;
    uint8 v4 = kSpr02F_PortableSpringboard_PlayerYDisp[v2 >> 1];
    if (player_riding_yoshi_flag)
      v4 += 18;
    uint8 r0 = v4;
    spr_table1602[k] = kSpr02F_PortableSpringboard_AnimationFrames[v3];
    player_ypos = GetSprYPos(k) - r0;
    player_in_air_flag = 0;
    player_xspeed = 0;
    misc_player_on_solid_sprite = 2;
    if (spr_decrementing_table1540[k] >= 7)
      goto LABEL_33;
    misc_player_on_solid_sprite = 0;
    uint8 v6 = -80;
    if ((io_controller_hold2 & 0x80) == 0) {
      if ((io_controller_hold1 & 0x80) == 0) {
LABEL_18:
        player_yspeed = v6;
        io_sound_ch3 = 8;
LABEL_33:
        Spr02F_PortableSpringboard_01E6F0(k);
        return;
      }
    } else {
      player_spin_jump_flag = 1;
    }
    player_in_air_flag = 11;
    v6 = 0x80;
    camera_bounce_off_spring_flag = 0x80;
    goto LABEL_18;
  }
  if (!(CheckPlayerToNormalSpriteColl_ProcessInteract(k) & 1))
    goto LABEL_33;
  spr_decrementing_table154c[k] = 0;
  if ((uint8)(spr_ypos_lo[k] - player_ypos + 4) >= 0x1C) {
    if ((int8)(spr_ypos_lo[k] - player_ypos - 24) >= 0) {
      if ((player_yspeed & 0x80) == 0)
        spr_decrementing_table1540[k] = 17;
    } else if ((player_yspeed & 0x80) != 0) {
      player_yspeed = 0;
    }
    goto LABEL_33;
  }
  if ((io_controller_hold1 & 0x40) != 0 && !(player_riding_yoshi_flag | player_carrying_something_flag1)) {
    spr_current_status[k] = 11;
    spr_table1602[k] = 0;
  }
  CheckPlayerToNormalSpriteColl_01AB31(k);
  Spr02F_PortableSpringboard_01E6F0(k);
}

void Spr02F_PortableSpringboard_01E6F0(uint8 k) {  // 01e6f0
  GenericGFXRtDraw4Tiles8x8Square_Entry1(k, 2, kSpr02F_PortableSpringboard_YDispOffset[spr_table1602[k]]);
}

void GenericSmushedSpriteDraw(uint8 k) {  // 01e700
  GetDrawInfoRes drt;

  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  if (!CheckIfNormalSpriteOffScreen(k)) {
    uint8 v2 = drt.x;
    OamEnt *oam = get_OamEnt(oam_buf, drt.idx);
    oam[64].xpos = drt.x;
    oam[65].xpos = v2 + 8;
    int8 v4 = drt.y + 8;
    oam[64].ypos = drt.y + 8;
    oam[65].ypos = v4;
    uint8 v5 = spr_spriteid[k];
    int8 v6 = -2;
    if (v5 != 62) {
      v6 = -18;
      if (v5 != 0xBD && v5 >= 4) {
        v6 = -57;
        if (v5 < 0xF)
          v6 = 77;
      }
    }
    oam[64].charnum = v6;
    oam[65].charnum = v6;
    int8 v7 = spr_table15f6[k] | sprites_tile_priority;
    oam[64].flags = v7;
    oam[65].flags = v7 | 0x40;
    uint8 v8 = drt.idx >> 2;
    sprites_oamtile_size_buffer[v8 + 64] = 0;
    sprites_oamtile_size_buffer[v8 + 65] = 0;
  }
}

void Spr03E_PSwitch(uint8 k) {  // 01e75b
  if (spr_decrementing_table1564[k] == 1) {
    ow_players_map[0] = spr_decrementing_table1564[k];
    ow_save_buffer[111] = 1;
    spr_current_status[k] = 0;
    ++misc_display_message;
  }
}

void Spr087_LakituCloud(uint8 k) {  // 01e7a4
  if (flag_sprites_locked)
    goto LABEL_2;
  if (timer_despawn_lakitu_cloud && (counter_local_frames & 3) == 0) {
    if (timer_despawn_lakitu_cloud && !--timer_despawn_lakitu_cloud)
      spr_decrementing_table1540[k] = 31;
  }
  uint8 v1 = spr_decrementing_table1540[k];
  if (v1) {
    if (v1 != 1) {
LABEL_2:
      Spr087_LakituCloud_Draw(k);
      return;
    }
    spr_current_status[k] = 0;
    timer_respawn_sprite = -1;
    sprites_sprite_to_respawn = 30;
  } else {
    for (uint8 i = 9; (i & 0x80) == 0; --i) {
      if (spr_current_status[i] == 8 && spr_spriteid[i] == 30) {
        spr_table160e[k] = i;
        Spr087_LakituCloud_01E98D(k);
        uint8 r0 = kSpr087_LakituCloud_CloudYPosOffset[(counter_local_frames >> 3) & 7];
        SetSprXPos(i, GetSprXPos(k));
        SetSprYPos(i, GetSprYPos(k) - r0);
        spr_decrementing_table154c[k] = 16;
        Spr087_LakituCloud_Draw(k);
        return;
      }
    }
    if (!spr_table00c2[k]) {
      if (spr_table151c[k]) {
        UpdateNormalSpritePosition_X(k);
        UpdateNormalSpritePosition_Y(k);
      }
      if (!spr_decrementing_table154c[k] && CheckPlayerToNormalSpriteColl_ProcessInteract(k) & 1 && (player_yspeed & 0x80) == 0) {
        ++spr_table00c2[k];
        uint8 v3 = player_riding_yoshi_flag ? 34 : 17;
        SetSprYPos(k, player_current_ypos + v3);
        SetSprXPos(k, player_current_xpos);
        spr_yspeed[k] = 16;
        spr_table151c[k] = 16;
        spr_xspeed[k] = player_xspeed;
      }
      goto LABEL_2;
    }
    Spr087_LakituCloud_Draw(k);
    HandleHeldPBalloonAndInLakituCloudMovement(k);
    player_yspeed = spr_yspeed[k] + 3;
    uint8 v4 = (counter_local_frames >> 3) & 7 | (player_riding_yoshi_flag ? 8 : 0);
    SetSprYPos(k, player_current_ypos + kSpr087_LakituCloud_CloudYPosOffset[v4]);
    SetSprXPos(k, player_current_xpos);
    player_in_air_flag = 0;
    ++misc_player_on_solid_sprite;
    ++flag_player_in_lakitus_cloud;
    if ((io_controller_press1 & 0x80) != 0) {
      player_yspeed = -64;
      spr_decrementing_table154c[k] = 16;
      spr_table00c2[k] = 0;
    }
  }
}

void Spr087_LakituCloud_Draw(uint8 k) {  // 01e8ca
  GetDrawInfoRes drt;
  if ((drt = GetDrawInfo_Bank01_ReturnsTwice(k)).idx == 0xff)
    return;
  if (!spr_yoffscreen_flag[k]) {
    uint8 v1 = 0;
    if (!spr_table00c2[k])
      v1 = 48;
    misc_scratch7e18b6 = v1;
    uint8 oam_idxs[4] = { 0xf8, 0xfc, v1, v1 | 4 };

    uint8 temp14b0 = drt.x;
    uint8 temp14b2 = drt.y;
    uint8 r2 = (counter_local_frames >> 2) & 0xC;
    uint8 r3 = 3;
    do {
      uint8 v2 = r2 + r3;
      OamEnt *oam = get_OamEnt(oam_buf, oam_idxs[r3]);
      oam[64].xpos = temp14b0 + kSpr087_LakituCloud_XDisp[(uint8)(r2 + r3)];
      oam[64].ypos = temp14b2 + kSpr087_LakituCloud_YDisp[v2];
      uint8 v4 = spr_current_slotid;
      oam[64].charnum = 96;
      uint8 v5 = spr_decrementing_table1540[v4];
      if (v5)
        oam[64].charnum = kSpr087_LakituCloud_EvaporatingCloudTiles[v5 >> 3];
      oam[64].flags = sprites_tile_priority;
    } while ((--r3 & 0x80) == 0);
    uint8 v6 = spr_current_slotid;
    spr_oamindex[spr_current_slotid] = -8;
    FinishOAMWrite(v6, 2, 1);
    spr_oamindex[v6] = misc_scratch7e18b6;
    FinishOAMWrite(v6, 2, 1);
    if (!spr_xoffscreen_flag[v6]) {
      OamEnt *v7 = get_OamEnt(oam_buf, 0);
      v7[2].xpos = temp14b0 + 4;
      v7[2].ypos = temp14b2 + 7;
      v7[2].charnum = 77;
      v7[2].flags = 57;
      sprites_oamtile_size_buffer[2] = 0;
    }
  }
}

void Spr087_LakituCloud_01E98D(uint8 k) {  // 01e98d
  if (!flag_sprites_locked) {
    uint8 v1 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
    spr_table157c[spr_table160e[k]] = v1;
    uint8 r0 = v1;
    uint8 v2 = r0;
    if (timer_disappearing_sprite) {
      uint8 v10 = r0;
      uint8 ka = k;
      uint8 v3 = spr_table160e[k];
      SubOffscreen_Bank01_Entry1(v3);
      uint8 v4 = spr_current_status[v3];
      k = ka;
      if (!v4)
        spr_current_status[ka] = 0;
      v2 = v10 ^ 1;
    }
    if ((counter_global_frames & 1) == 0) {
      uint8 v5 = spr_xspeed[k];
      if (v5 != kSpr087_LakituCloud_MaxLakituXSpeed[v2])
        spr_xspeed[k] = kGenericNormalSpriteAccelerationTable[v2] + v5;
      uint8 v6 = spr_table1534[k] & 1;
      uint8 v7 = kGenericNormalSpriteAccelerationTable[v6] + spr_yspeed[k];
      spr_yspeed[k] = v7;
      if (v7 == kSpr087_LakituCloud_MaxLakituYSpeed[v6])
        ++spr_table1534[k];
    }
    uint8 v11 = spr_xspeed[k];
    if (!timer_disappearing_sprite)
      spr_xspeed[k] += 8 * misc_layer1_xdisp;
    UpdateNormalSpritePosition_X(k);
    spr_xspeed[k] = v11;
    UpdateNormalSpritePosition_Y(k);
    uint8 v8 = spr_table160e[k];
    if (!(spr_table151c[v8] | counter_global_frames & 0x7F)) {
      spr_decrementing_table1558[v8] = 32;
      MakeLakituThrowSpiny(k);
    }
  }
}

void MakeLakituThrowSpiny(uint8 k) {  // 01ea21
  uint8 j = FindFreeNormalSpriteSlot_HighPriority();
  if ((j & 0x80) == 0) {
    spr_current_status[j] = 8;
    uint8 v2 = timer_silver_pswitch ? 33 : 20;
    spr_spriteid[j] = v2;
    SetSprXPos(j, GetSprXPos(k));
    SetSprYPos(j, GetSprYPos(k));
    InitializeNormalSpriteRAMTables(j);
    spr_yspeed[j] = -40;
    spr_xspeed[j] = kMakeLakituThrowSpiny_InitialXSpeed[CheckPlayerPositionRelativeToSprite_Bank01_X(j)];
    if (spr_spriteid[j] == 33)
      spr_table15f6[j] = 2;
  }
}

void PlayerGFXRt_01EA70() {  // 01ea70
  if (yoshi_stray_yoshi_flag) {
    player_relative_yposition_during_screen_shake = 0;
    yoshi_key_in_mouth_flag = 0;
    uint8 v0 = spr_current_slotid;
    spr_current_slotid = yoshi_stray_yoshi_flag - 1;
    // Yoshi's tiles are drawn here, inside the player's draw: they are Yoshi's, at his
    // position (owned by the player they decoded 256 px off once he ran 128+ px away).
    OamOwner_Begin();
    PlayerGFXRt_01EA8F(yoshi_stray_yoshi_flag - 1);
    OamOwner_EndAt(GetSprXPos(yoshi_stray_yoshi_flag - 1), GetSprYPos(yoshi_stray_yoshi_flag - 1));
    spr_current_slotid = v0;
  }
}

void PlayerGFXRt_01EA8F(uint8 k) {  // 01ea8f
  uint8 v1, v2;

  if (misc_currently_active_boss_end_cutscene | growing_yoshi_timer)
    goto LABEL_35;
  yoshi_ducking_flag = 0;
  if (spr_table00c2[k] < 2) {
    v2 = 0;
    v1 = player_xspeed;
    if (!player_xspeed) {
      spr_table1570[k] = 0;
      goto LABEL_14;
    }
    if ((player_xspeed & 0x80) != 0)
      v1 = -player_xspeed;
  } else {
    v1 = 48;
  }
  if (!flag_sprites_locked && (--spr_table1570[k] & 0x80) != 0) {
    spr_table1570[k] = kSpr035_Yoshi_DATA_01EDF5[v1 >> 4];
    if ((--yoshi_walking_frames & 0x80) != 0)
      yoshi_walking_frames = 2;
  }
  v2 = kSpr035_Yoshi_YoshiWalkFrames[yoshi_walking_frames];
  if (spr_table00c2[k] >= 2)
    goto LABEL_31;
LABEL_14:
  if (player_in_air_flag) {
    v2 = 2;
    if ((player_yspeed & 0x80) != 0)
      v2 = 5;
  }
  if (spr_decrementing_table15ac[k])
    v2 = 3;
  if (player_in_air_flag)
    goto LABEL_28;
  if (spr_table151c[k]) {
    v2 = 7;
    if ((io_controller_hold1 & 8) != 0)
      v2 = 6;
    goto LABEL_28;
  }
  if (timer_yoshi_squatting) {
    --timer_yoshi_squatting;
LABEL_27:
    v2 = 4;
    ++yoshi_ducking_flag;
    goto LABEL_28;
  }
  if ((io_controller_hold1 & 4) != 0)
    goto LABEL_27;
LABEL_28:
  if (spr_table00c2[k] != 1 && !spr_table151c[k])
    v2 = 4;
LABEL_31:
  if (player_riding_yoshi_flag && yoshi_in_pipe == 1)
    v2 = ((uint8)(counter_global_frames & 8) >> 3) + 8;
  spr_table1602[k] = v2;
LABEL_35:
  if (spr_table00c2[k] == 1) {
    uint8 v4 = spr_table157c[k];
    SetSprXPos(k, player_xpos + PAIR16(kSpr035_Yoshi_DATA_01EDF3[v4], kSpr035_Yoshi_YoshiPositionX[v4]));
    SetSprYPos(k, player_ypos + 16);
    player_relative_yposition_during_screen_shake = kSpr035_Yoshi_DATA_01EDE4[spr_table1602[k]];
    player_riding_yoshi_flag = (spr_table1602[k] == 3) ? 2 : 1;
    yoshi_carry_over_levels_flag = 1;
    yoshi_current_yoshi_color = spr_table15f6[k];
    player_facing_direction = spr_table157c[k] ^ 1;
  }
  uint8 v8 = sprites_tile_priority;
  if (!player_riding_yoshi_flag || !yoshi_in_pipe)
    goto LABEL_43;
  if (!flag_about_to_warp_in_pipe) {
    sprites_tile_priority = 16;
LABEL_43:
    Spr035_Yoshi_HandleOffYoshi(k);
  }
  sprites_tile_priority = v8;
}

void Spr035_Yoshi(uint8 k) {  // 01ebca
  player_freeze_player_flag = 0;
  flag_display_yoshis_wings = yoshi_yoshi_has_wings;
  yoshi_yoshi_has_wings = 0;
  yoshi_stomp_ground_flag = 0;
  unusedram_7e191b = 0;
  if (spr_current_status[k] != 8) {
    yoshi_carry_over_levels_flag = 0;
    Spr035_Yoshi_HandleOffYoshi(k);
    return;
  }
  sprites_yoshi_slot_index = k + 1;
  if (!player_riding_yoshi_flag) {
    SubOffscreen_Bank01_Entry1(k);
    if (!spr_current_status[k]) {
      if (!in_yoshi_wings_bonus_area)
        yoshi_carry_over_levels_flag = 0;
      return;
    }
  }
  if ((!player_riding_yoshi_flag || !yoshi_in_pipe) && !yoshi_egg_lay_timer) {
    uint8 v1 = growing_yoshi_timer;
    if (growing_yoshi_timer) {
      --growing_yoshi_timer;
      flag_sprites_locked = v1;
      player_freeze_player_flag = v1;
      if (v1 == 1) {
        flag_sprites_locked = 0;
        player_freeze_player_flag = 0;
        uint8 tt = misc_intro_level_flag | flag_yoshi_saved | (ow_players_map[player_current_character] - 1);
        if (!tt) {
          ++flag_yoshi_saved;
          misc_display_message = 3;
        }
      }
      spr_table1602[k] = kSpr035_Yoshi_GrowingAniSequence[(uint8)(v1 - 1) >> 3];
      return;
    }
    if (flag_sprites_locked) {
      sub_1EC50();
      return;
    }
  }
  if (player_in_air_flag)
    goto LABEL_27;
  uint8 v2 = yoshi_egg_lay_timer;
  if (!yoshi_egg_lay_timer)
    goto LABEL_27;
  --yoshi_egg_lay_timer;
  if (v2 == 1) {
    flag_sprites_locked = 0;
LABEL_27:
    if (spr_table00c2[k] != 1) {
      HandleNormalSpriteGravity(k);
      if (CheckNormalSpriteLevelColl_Floor(k)) {
        SetNormalSpriteYSpeedBasedOnSlope(k);
        if (spr_table00c2[k] < 2) {
          spr_xspeed[k] = 0;
          spr_yspeed[k] = -16;
        }
      }
      SetFacingDirectionBasedOnSpeed(k);
      if (CheckNormalSpriteLevelColl_Wall(k))
        ChangeNormalSpriteDirection_FlipXSpeedAndDirection(k);
      CollInfo ci;
      SetHiLo(&ci.r10, &ci.r4, GetSprXPos(k) + 4);
      SetHiLo(&ci.r11, &ci.r5, GetSprYPos(k) + 19);
      ci.r7 = 8;
      ci.r6 = 8;
      StandardSpriteToSpriteCollisionChecks_GetMarioClipping(&ci);
      if (StandardSpriteToSpriteCollisionChecks_CheckContact(&ci) && player_in_air_flag &&
          !(player_riding_yoshi_flag | player_carrying_something_flag1) && (player_yspeed & 0x80) == 0) {
        Spr035_Yoshi_01EDCE(k, 1);
        player_xspeed = 0;
        player_yspeed = 0;
        timer_yoshi_squatting = 12;
        spr_table00c2[k] = 1;
        io_sound_ch2 = 2;
        io_sound_ch3 = 31;
        Spr035_Yoshi_SpawnUnusedYoshiSmoke(k);
        spr_decrementing_table163e[k] = 32;
        ++counter_consecutive_enemies_stomped;
      }
    }
    if (spr_table00c2[k] == 1) {
      Spr035_Yoshi_01F622(k);
      if ((io_controller_hold1 & 3) != 0 && (io_controller_hold1 & 3) - 1 != spr_table157c[k] &&
          !(yoshi_ducking_flag | (uint8)(spr_table151c[k] | spr_decrementing_table15ac[k]))) {
        spr_decrementing_table15ac[k] = 16;
      }
      if (timer_inflate_from_pballoon || (io_controller_press2 & 0x80) != 0) {
        spr_decrementing_table1fe2[k] = 2;
        spr_table00c2[k] = 0;
        io_sound_ch2 = 3;
        yoshi_carry_over_levels_flag = 0;
        spr_xspeed[k] = player_xspeed;
        uint8 v8 = -96;
        if (!player_in_air_flag) {
          player_xspeed = kSpr035_Yoshi_DismountXSpeed[CheckPlayerPositionRelativeToSprite_Bank01_X(k)];
          v8 = -64;
        }
        player_yspeed = v8;
        player_riding_yoshi_flag = 0;
        spr_yspeed[k] = 0;
        Spr035_Yoshi_01EDCC(k);
      }
    }
    return;
  }
  ++player_freeze_player_flag;
  flag_sprites_locked = sub_1EC50();

  if (v2 == 2) {
    uint8 slot = FindFreeNormalSpriteSlot_HighPriority();
    if ((slot & 0x80) == 0) {
      spr_current_status[slot] = 9;
      spr_spriteid[slot] = 44;
      uint8 r15 = spr_table157c[k];
      SetSprXPos(slot, GetSprXPos(k) + PAIR16(kSpr035_Yoshi_YoshiEggInitialXOffsetHi[spr_table157c[k]], kSpr035_Yoshi_YoshiEggInitialXOffsetLo[spr_table157c[k]]));
      SetSprYPos(slot, GetSprYPos(k) + 8);
      InitializeNormalSpriteRAMTables(slot);
      spr_xspeed[slot] = kSpr035_Yoshi_YoshiEggInitialXSpeed[r15];
      spr_yspeed[slot] = -16;
      spr_decrementing_table154c[slot] = 16;
      spr_table151c[slot] = yoshi_laid_egg_contents;
    }
  }
}

uint8 sub_1EC50() {  // 01ec50
  if (!player_riding_yoshi_flag)
    return 0;
  player_relative_yposition_during_screen_shake = 6;
  return 6;
}

void Spr035_Yoshi_01EDCC(uint8 k) {  // 01edcc
  Spr035_Yoshi_01EDCE(k, 0);
}

void Spr035_Yoshi_01EDCE(uint8 k, uint8 j) {  // 01edce
  player_ypos = GetSprYPos(k) - kSpr035_Yoshi_DATA_01EDE2[j];
  player_current_ypos = player_ypos;
}

void Spr035_Yoshi_HandleOffYoshi(uint8 k) {  // 01ee61
  uint8 v6 = spr_table1602[k];
  if (spr_decrementing_table15ac[k] == 8 && !(flag_sprites_locked | yoshi_in_pipe)) {
    player_facing_direction = spr_table157c[k];
    spr_table157c[k] = player_facing_direction ^ 1;
  }
  if (yoshi_in_pipe == 2)
    spr_table1602[k] = 3;
  uint8 r14 = Spr035_Yoshi_01EF18(k);
  OamEnt *oam = get_OamEnt(oam_buf, r14);
  uint16 r0w = oam[64].charnum;
  oam[64].charnum = 6;
  OamEnt *v2 = get_OamEnt(oam_buf, spr_oamindex[k]);
  uint16 r2w = v2[64].charnum;
  v2[64].charnum = 8;
  *(uint16 *)&graphics_dynamic_sprite_pointers_top_lo[6] = 32 * r0w + 0x8500;
  *(uint16 *)&graphics_dynamic_sprite_pointers_bottom_lo[6] = *(uint16 *)&graphics_dynamic_sprite_pointers_top_lo[6] + 512;
  *(uint16 *)&graphics_dynamic_sprite_pointers_top_lo[8] = 32 * r2w + 0x8500;
  *(uint16 *)&graphics_dynamic_sprite_pointers_bottom_lo[8] = *(uint16 *)&graphics_dynamic_sprite_pointers_top_lo[8] + 512;
  spr_table1602[k] = v6;
  Spr035_Yoshi_01F0A2(k);
  if (flag_display_yoshis_wings >= 2) {
    uint8 v3 = player_riding_yoshi_flag;
    if (player_riding_yoshi_flag) {
      if (player_in_air_flag) {
        v3 = ((player_yspeed & 0x80) == 0) ? counter_local_frames >> 4 & 1 : counter_local_frames >> 2 & 1;
        if (!v3)
          io_sound_ch3 = 33;
      } else {
        uint8 v4 = player_xspeed;
        if ((player_xspeed & 0x80) != 0)
          v4 = -player_xspeed;
        v3 = v4 >= 0x28;
      }
    }
    Spr035_Yoshi_DrawYoshisWings(k, v3);
  }
}

uint8 Spr035_Yoshi_01EF18(uint8 k) {  // 01ef18
  static const uint8 kSpr035_Yoshi_YoshiThroatXDisp[40] = { 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xd, 0xd, 0xd, 0xd, 0xfc, 0xfc, 0xfc, 0xfc, 0xfc, 0xfc, 0xfb, 0xfb, 0xfb, 0xfb, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xd, 0xd, 0xd, 0xd, 0xfc, 0xfc, 0xfc, 0xfc, 0xfc, 0xfc, 0xfb, 0xfb, 0xfb, 0xfb,  };
  static const uint8 kSpr035_Yoshi_YoshiThroatYDisp[40] = { 0xe, 0xe, 0xe, 0xd, 0xd, 0xd, 0xc, 0xc, 0xb, 0xb, 0xe, 0xe, 0xe, 0xd, 0xd, 0xd, 0xc, 0xc, 0xb, 0xb, 0x12, 0x12, 0x12, 0x11, 0x11, 0x11, 0x10, 0x10, 0xf, 0xf, 0x12, 0x12, 0x12, 0x11, 0x11, 0x11, 0x10, 0x10, 0xf, 0xf,  };

  int8 v9, v11;

  uint8 v1 = spr_table1602[k];
  misc_scratch7e185e = v1;
  uint8 r15 = spr_table1602[k] = kSpr035_Yoshi_YoshiHeadTiles[v1];
  uint16 old_x = GetSprXPos(k), old_y = GetSprYPos(k);
  AddSprYPos(k, kSpr035_Yoshi_YoshiPositionY[v1]);
  uint8 v4 = v1 + (spr_table157c[k] ? 13 : 0);
  AddSprXPos(k, PAIR16(kSpr035_Yoshi_DATA_01EE2D[v4], kSpr035_Yoshi_YoshiHeadXDisp[v4]));
  uint8 v15 = spr_oamindex[k];
  if (yoshi_in_pipe | spr_decrementing_table15ac[k])
    spr_oamindex[k] = 4;
  uint8 r14 = spr_oamindex[k];
  GenericGFXRtDraw1Tile16x16(k);
  OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
  oam[64].ypos += kSpr035_Yoshi_YoshiHeadYDisp[misc_scratch7e185e];
  spr_oamindex[k] = v15 + 4;
  SetSprXPos(k, old_x);
  spr_table1602[k] = kSpr035_Yoshi_YoshiBodyTiles[misc_scratch7e185e];
  AddSprYPos(k, 16);
  GenericGFXRtDraw1Tile16x16(k);
  SetSprYPos(k, old_y);
  uint8 v7 = r14;
  if ((r15 & 0x80) != 0)
    get_OamEnt(oam_buf, r14)[64].ypos = -16;
  uint8 v8 = spr_table00c2[k];
  if (!v8) {
    if ((counter_local_frames & 0x30) == 0) {
      v9 = 42;
LABEL_23:
      get_OamEnt(oam_buf, v7)[64].charnum = v9;
      goto LABEL_24;
    }
LABEL_17:
    if (spr_table1594[k] == 3 || spr_table151c[k] && get_OamEnt(oam_buf, v7)[64].charnum != 36)
      get_OamEnt(oam_buf, v7)[64].charnum = 42;
    if (timer_yoshi_tongue_init)
      goto LABEL_22;
    goto LABEL_24;
  }
  if (v8 != 2 || misc_currently_active_boss_end_cutscene | spr_table151c[k])
    goto LABEL_17;
  if ((counter_local_frames & 0x10) != 0) {
LABEL_22:
    v9 = 12;
    goto LABEL_23;
  }
LABEL_24:;
  uint8 v10 = spr_decrementing_table1564[k];
  if (yoshi_swallow_timer) {
    if (yoshi_swallow_timer >= 0x26 || (v10 = counter_local_frames & 0x18, (counter_local_frames & 0x18) != 0)) {
LABEL_33:
      v11 = 4;
      goto LABEL_34;
    }
  }
  v10 = spr_decrementing_table1564[k];
  if (!v10)
    return r14;
  v11 = 0;
  if (v10 >= 0xF) {
    if (v10 >= 0x1C) {
      if (v10 == 28) {
        Spr035_Yoshi_ChangeBerryIntoBushTile();
        Spr035_Yoshi_HandleYoshiSwallowingSomething();
      }
      ++player_freeze_player_flag;
      v10 = 0;
      v11 = 42;
      goto LABEL_34;
    }
    goto LABEL_33;
  }
LABEL_34:
  get_OamEnt(oam_buf, r14)[64].charnum = v11;
  if (v10 < 0xF && v10 >= 5) {
    uint8 v12 = v10 - 5;
    if (spr_table157c[k])
      v12 += 10;
    if (spr_table1602[k] == 10)
      v12 += 20;
    uint8 r2 = v12;
    if (!CheckIfNormalSpriteOffScreen(k)) {
      uint8 r0 = spr_xpos_lo[k] - mirror_current_layer1_xpos;
      uint8 r1 = spr_ypos_lo[k] - mirror_current_layer1_ypos;
      OamEnt *v14 = get_OamEnt(oam_buf, 0);
      v14[64].xpos = kSpr035_Yoshi_YoshiThroatXDisp[r2] + r0;
      v14[64].ypos = kSpr035_Yoshi_YoshiThroatYDisp[r2] + r1;
      v14[64].charnum = 63;
      v14[64].flags = get_OamEnt(oam_buf, spr_oamindex[k])[64].flags | 1;
      sprites_oamtile_size_buffer[64] = 0;
    }
  }
  return r14;
}

void Spr035_Yoshi_01F0A2(uint8 k) {  // 01f0a2
  if (spr_table00c2[k] == 1)
    Spr035_Yoshi_CheckBerryTileCollisionWithAdultYoshiMouth(k);
  if (flag_display_yoshis_wings != 1) {
    if (timer_yoshi_tongue_is_out == 16 && !timer_yoshi_tongue_init)
      timer_yoshi_tongue_init = 6;
    kSpr035_Yoshi_Ptrs01F0CB[spr_table1594[k]](k);
  }
}

void Spr035_Yoshi_HandleYoshiSwallowingSomething() {  // 01f0d3
  io_sound_ch1 = 6;
  GiveCoins_OneCoin();
  uint8 v0 = yoshi_berry_being_eaten;
  if (yoshi_berry_being_eaten) {
    yoshi_berry_being_eaten = 0;
    if (v0 == 1) {
      if (++counter_eaten_red_berries != 10)
        return;
      counter_eaten_red_berries = 0;
      yoshi_laid_egg_contents = 116;
      yoshi_egg_lay_timer = 32;
      return;
    }
    if (v0 != 3) {
      if (++counter_eaten_pink_berries != 2)
        return;
      counter_eaten_pink_berries = 0;
      yoshi_laid_egg_contents = 106;
      yoshi_egg_lay_timer = 32;
      return;
    }
    io_sound_ch3 = 41;
    uint8 v2 = counter_timer_tens + 2;
    if ((uint8)(counter_timer_tens + 2) >= 0xA) {
      v2 -= ((uint8)(counter_timer_tens + 2) < 0xA) + 10;
      ++counter_timer_hundreds;
    }
    counter_timer_tens = v2;
  }
}

void Spr035_Yoshi_MouthState03_Spitting(uint8 k) {  // 01f12e
  if (!spr_decrementing_table1558[k])
    spr_table1594[k] = 0;
}

void Spr035_Yoshi_MouthState00(uint8 k) {  // 01f14b
  if (in_yoshi_wings_bonus_area)
    yoshi_yoshi_has_wings = 2;
  if (yoshi_swallow_timer) {
    uint8 v1 = spr_table160e[k];
    uint8 v2 = spr_spriteid[v1];
    if (v2 == 0x80)
      ++yoshi_key_in_mouth_flag;
    if (v2 < 0xD) {
      uint8 v3 = 3;
      if (!spr_table187b[v1]) {
        uint8 r0 = 4 * kSpr035_Yoshi_YoshiAbilityIndex[(spr_table15f6[k] >> 1) & 7];
        v3 = kSpr035_Yoshi_YoshiShellAbility[r0 | kSpr035_Yoshi_YoshiAbilityIndex[(spr_table15f6[v1] >> 1) & 7]];
      }
      yoshi_yoshi_has_wings = v3 & 2;
      yoshi_stomp_ground_flag = v3 & 1;
    }
  }
  if ((counter_local_frames & 3) != 0 || !yoshi_swallow_timer || (--yoshi_swallow_timer, yoshi_swallow_timer)) {
    if (timer_yoshi_tongue_init) {
      if (!--timer_yoshi_tongue_init) {
        ++spr_table1594[k];
        spr_table151c[k] = 0;
        spr_table160e[k] = -1;
        spr_decrementing_table1564[k] = 0;
      }
    } else if (spr_table00c2[k] == 1 && (io_controller_press1 & 0x40) != 0) {
      if (yoshi_swallow_timer) {
        yoshi_swallow_timer = 0;
        uint8 j = spr_table160e[k];
        SetSprXPos(j, GetSprXPos(k) + PAIR16(kSpr035_Yoshi_DATA_01F307[spr_table157c[k]], kSpr035_Yoshi_DATA_01F305[spr_table157c[k]]));
        SetSprYPos(j, GetSprYPos(k));
        spr_table00c2[j] = 0;
        spr_table15d0[j] = 0;
        spr_table1626[j] = 0;
        spr_current_status[j] = yoshi_ducking_flag ? 9 : 10;
        uint8 v7 = spr_table157c[k];
        spr_table157c[j] = v7;
        uint8 v8 = v7 + (yoshi_ducking_flag ? 2 : 0);
        spr_xspeed[j] = kSpr035_Yoshi_SpatOutSpriteXSpeed[v8];
        spr_yspeed[j] = 0;
        spr_decrementing_table1558[k] = 16;
        spr_table1594[k] = 3;
        spr_table160e[k] = -1;
        if (spr_spriteid[j] < 0xD && (spr_table187b[j] || (spr_table15f6[j] & 0xE) == 8 || (spr_table15f6[k] & 0xE) == 8)) {
          spr_current_status[j] = 0;
          Spr035_Yoshi_01F295(j, 2);
          Spr035_Yoshi_01F295(j, 1);
          Spr035_Yoshi_01F295(j, 0);
          io_sound_ch3 = 23;
        } else {
          Spr035_Yoshi_01F2DF(j);
        }
      } else {
        Spr035_Yoshi_01F309();
      }
    }
  } else {
    spr_current_status[spr_table160e[k]] = 0;
    spr_table160e[k] = -1;
    spr_decrementing_table1564[k] = 27;
    Spr035_Yoshi_HandleYoshiSwallowingSomething();
  }
}

void Spr035_Yoshi_01F295(uint8 k, uint8 r0) {  // 01f295
  uint8 j = CheckAvailableExtendedSpriteSlot(k);
  ext_spr_spriteid[j] = 17;
  SetHiLo(&ext_spr_xpos_hi[j], &ext_spr_xpos_lo[j], GetSprXPos(k));
  SetHiLo(&ext_spr_ypos_hi[j], &ext_spr_ypos_lo[j], GetSprYPos(k));
  ext_spr_table1779[j] = 0;
  uint8 v2 = spr_table157c[k] & 1;
  uint8 v3 = r0;
  uint8 v4 = kSpr035_Yoshi_YoshiFireballInitialXSpeed[r0];
  ext_spr_xspeed[j] = v2 ? -v4 : v4;
  ext_spr_yspeed[j] = kSpr035_Yoshi_YoshiFireballInitialYSpeed[v3];
  ext_spr_decrementing_table176f[j] = -96;
}

void Spr035_Yoshi_01F2DF(uint8 j) {  // 01f2df
  io_sound_ch1 = 32;
  if ((spr_property_bits1686[j] & 0x40) != 0) {
    spr_spriteid[j] = kGenericSpriteToSpawnTable[spr_spriteid[j]];
    InitializeNormalSpriteRAMTables_YXPPCCCTAndPropertyTables(j);
  }
}

void Spr035_Yoshi_01F309() {  // 01f309
  timer_yoshi_tongue_is_out = 18;
  io_sound_ch3 = 33;
}

void Spr035_Yoshi_MouthState01_ExtendTongue(uint8 k) {  // 01f314
  uint8 v1 = spr_table151c[k] + 3;
  spr_table151c[k] = v1;
  if (v1 >= 0x20) {
    spr_decrementing_table1558[k] = 8;
    ++spr_table1594[k];
  }
  uint8 r13 = Spr035_Yoshi_01F3FE(k);
  Spr035_Yoshi_01F4B2(k, r13);
}

