void Spr035_Yoshi_MouthState02_RetractTongue(uint8 k) {  // 01f332
  uint8 v5;

  if (!spr_decrementing_table1558[k]) {
    int8 v1 = spr_table151c[k] - 4;
    if (v1 < 0) {
      spr_table151c[k] = 0;
      spr_table1594[k] = 0;
      uint8 v2 = spr_table160e[k];
      if ((v2 & 0x80) == 0) {
        if ((spr_property_bits1686[v2] & 2) != 0) {
          spr_current_status[v2] = 7;
          yoshi_swallow_timer = -1;
          if (spr_spriteid[v2] < 0xD)
            spr_spriteid[v2] = kGenericSpriteToSpawnTable[spr_spriteid[v2]];
        } else {
          spr_current_status[v2] = 0;
          spr_decrementing_table1564[k] = 27;
          spr_table160e[k] = -1;
          uint8 r0 = v2;
          if (spr_spriteid[v2] == 0x9D && spr_table00c2[v2] == 3) {
            spr_spriteid[v2] = 116;
            spr_property_bits167a[v2] |= 0x40;
          }
          uint8 v3 = spr_spriteid[v2];
          if (v3 == 0x81) {
            v3 = kSprXXX_PowerUps_ChangingItemSprite[(spr_table187b[v2] >> 6) & 3];
            spr_spriteid[r0] = v3;
          }
          uint8 v4 = r0;
          if (spr_property_bits167a[v4] & 0x40) {
            spr_table00c2[v4] = 0;
            SprXXX_PowerUps_01C4BF(v4);
            spr_table1602[k] = kSpr035_Yoshi_DATA_01F3D9[yoshi_ducking_flag];
          } else if (v3 == 126 && (v5 = spr_table00c2[v4]) != 0) {
            if (v5 == 2) {
              player_current_state = 8;
              io_sound_ch3 = 3;
            }
            Spr035_Yoshi_01F6CD(v4);
          } else {
            Spr035_Yoshi_HandleYoshiSwallowingSomething();
          }
        }
      }
    } else {
      spr_table151c[k] = v1;
    }
  }
  uint8 r13 = Spr035_Yoshi_01F3FE(k);
  Spr035_Yoshi_01F4B2(k, r13);
}

uint8 Spr035_Yoshi_01F3FE(uint8 k) {  // 01f3fe
  uint8 r13 = 0;
  if (yoshi_in_pipe | spr_yoffscreen_flag[k] | spr_xoffscreen_flag[k])
    return r13;
  uint8 v1 = spr_table1602[k];
  misc_scratch7e185e = kSpr035_Yoshi_DATA_01F61A[v1];
  uint8 r1 = spr_ypos_lo[k] + misc_scratch7e185e - mirror_current_layer1_ypos;
  if (!spr_table157c[k])
    v1 += 8;
  r13 = kSpr035_Yoshi_DATA_01F60A[v1];
  int t = (uint8)(spr_xpos_lo[k] - mirror_current_layer1_xpos) + r13;
  uint8 r0 = t;
  if (spr_table157c[k] ? !(t & 0x100) : (t & 0x100))
    return r13;
  uint8 r7 = spr_table157c[k];
  uint8 Reg = SnesDivide(spr_table151c[k] << 8, 4) >> 8;
  if (r7 & 1)
    Reg = -Reg;
  uint8 r5 = Reg;
  uint8 n = 4;
  uint8 v3 = 12;
  do {
    OamEnt *oam = get_OamEnt(oam_buf, v3);
    oam->xpos = r0;
    uint16 t = r5 + r0;
    r0 = t;
    if (sign8(r5) ? (t & 0x100) == 0 : (t & 0x100) != 0)
      break;
    oam->ypos = r1;
    int8 v6 = 118;
    if (!n)
      v6 = 102;
    oam->charnum = v6;
    int8 v7 = 9;
    if (!(r7 & 1))
      v7 = 73;
    oam->flags = sprites_tile_priority | v7;
    sprites_oamtile_size_buffer[v3 >> 2] = 0;
    v3 += 4;
    --n;
  } while ((n & 0x80) == 0);
  return r13;
}

void Spr035_Yoshi_01F4B2(uint8 k, uint8 r13) {  // 01f4b2
  int8 v8;
  CollInfo ci;

  if ((spr_table160e[k] & 0x80) != 0) {
    if ((r13 & 0x80) != 0)
      v8 = r13 - spr_table151c[k];
    else
      v8 = spr_table151c[k] + r13;
    SetHiLo(&ci.r8, &ci.r0, GetSprXPos(k) + (int8)v8);
    SetHiLo(&ci.r9, &ci.r1, GetSprYPos(k) + (uint8)(misc_scratch7e185e + 2));
    ci.r2 = 8;
    ci.r3 = 4;
    for (uint8 i = 11; (i & 0x80) == 0; --i) {
      sprites_second_tracked_sprite_index = i;
      if (i != spr_current_slotid && (spr_table160e[k] & 0x80) != 0 && spr_current_status[i] >= 8 && !spr_table1632[i]) {
        Spr035_Yoshi_TryEatSprite(k, i, &ci);
      }
    }
    CheckBerryTileCollisionWithYoshiTongue(&ci);
  } else {
    uint8 v2;
    if ((r13 & 0x80) != 0)
      v2 = r13 - spr_table151c[k];
    else
      v2 = spr_table151c[k] + r13;
    uint8 j = spr_table160e[k];
    SetSprXPos(j, GetSprXPos(k) + (int8)(v2 - 4));
    uint8 r0 = -4;
    if ((spr_property_bits1662[j] & 0x40) == 0 && (spr_property_bits190f[j] & 0x20) != 0)
      r0 = -8;
    uint8 v6 = misc_scratch7e185e + r0;
    SetSprYPos(j, GetSprYPos(k) + (int8)v6);
    spr_yspeed[j] = 0;
    spr_xspeed[j] = 0;
    spr_table15d0[j] = 1;
  }
}

void Spr035_Yoshi_TryEatSprite(uint8 k, uint8 j, CollInfo *ci) {  // 01f58e
  StandardSpriteToSpriteCollisionChecks_GetSpriteClippingA(j, ci);
  if (StandardSpriteToSpriteCollisionChecks_CheckContact(ci)) {
    if (spr_property_bits1686[j] & 1) {
      io_sound_ch1 = 1;
      return;
    }
    if (spr_spriteid[j] == 112) {
      misc_scratch7e185e = j;
      uint8 r13 = Spr070_Pokey_RemovePokeySegment(j, ci->r1 - spr_ypos_lo[j]);
      j = FindFreeNormalSpriteSlot_HighPriority();
      if ((j & 0x80) != 0)
        return;
      spr_current_status[j] = 8;
      spr_spriteid[j] = 112;
      SetSprXPos(j, PAIR16(ci->r8, ci->r0));
      SetSprYPos(j, PAIR16(ci->r9, ci->r1));
      InitializeNormalSpriteRAMTables(j);
      spr_table00c2[j] = r13 & spr_table00c2[misc_scratch7e185e];
      spr_table1534[j] = 1;
    }
    spr_table160e[k] = j;
    spr_table1594[k] = 2;
    spr_decrementing_table1558[k] = 10;
  }
}

void Spr035_Yoshi_01F622(uint8 k) {  // 01f622
  if (!(flag_sprites_locked | spr_decrementing_table163e[k])) {
    uint8 v1 = 11;
    do {
      sprites_second_tracked_sprite_index = v1;
      if (((counter_global_frames ^ v1) & 1) == 0 && v1 != spr_table160e[k] && v1 != spr_current_slotid && spr_current_status[v1] >= 8 &&
          spr_current_status[v1] != 9 && !(spr_table1632[v1] | spr_table15d0[v1] | spr_property_bits167a[v1] & 2)) {
        Spr035_Yoshi_01F668(k, v1);
      }
      v1 = sprites_second_tracked_sprite_index - 1;
    } while ((int8)(sprites_second_tracked_sprite_index - 1) >= 0);
  }
}

void Spr035_Yoshi_01F668(uint8 k, uint8 j) {  // 01f668
  CollInfo ci;
  uint8 v6;
  uint8 ka = k;
  uint8 r0;
  StandardSpriteToSpriteCollisionChecks_GetSpriteClippingB(j, &ci);
  StandardSpriteToSpriteCollisionChecks_GetSpriteClippingA(k, &ci);
  if (StandardSpriteToSpriteCollisionChecks_CheckContact(&ci)) {
    uint8 v2 = spr_spriteid[j];
    if (v2 != 0x9D) {
      if (v2 == 21 || v2 == 22) {
        if (!spr_table164a[j]) {
LABEL_9:
          KickHelplessSprite(j);
          return;
        }
      } else if (v2 < 4 && v2 != 2 && (spr_decrementing_table163e[j] & 0x80) != 0) {
        goto LABEL_9;
      }
      if (spr_spriteid[j] != 0xBF || !sign8(player_ypos - spr_ypos_lo[j] + 24)) {
        uint8 v3 = spr_spriteid[j];
        if (v3 == 126) {
          uint8 v4 = spr_table00c2[j];
          if (v4) {
            if (v4 == 2) {
              player_current_state = 8;
              io_sound_ch3 = 3;
            }
            Spr035_Yoshi_01F6CD(j);
          }
        } else if ((v3 != 78 && v3 != 77 || spr_table00c2[j] >= 2) && !sign8(ci.r5 + 13 - ci.r1)) {
          if (spr_current_status[j] != 10 ||
              (r0 = CheckPlayerPositionRelativeToSprite_Bank01_X(j), v6 = spr_xspeed[j], k = ka, ((4 * v6 + __CFSHL__(v6, 1)) & 1) == r0)) {
            if (!timer_star_power) {
              spr_decrementing_table163e[k] = 16;
              io_sound_ch2 = 3;
              io_sound_ch3 = 19;
              spr_table00c2[k] = 2;
              player_riding_yoshi_flag = 0;
              player_yspeed = -64;
              player_xspeed = 0;
              spr_xspeed[k] = kSpr035_Yoshi_PanicXSpeed[CheckPlayerPositionRelativeToSprite_Bank01_X(k)];
              spr_table1594[k] = 0;
              spr_table151c[k] = 0;
              timer_yoshi_tongue_init = 0;
              yoshi_carry_over_levels_flag = 0;
              timer_player_hurt = 48;
              Spr035_Yoshi_01EDCC(k);
            }
          }
        }
      }
    }
  }
}

void Spr035_Yoshi_01F6CD(uint8 j) {  // 01f6cd
  unusedram_7e14aa = 64;
  yoshi_yoshi_has_wings = 2;
  spr_current_status[j] = 0;
}

void PrepareToHatchNormalSpriteYoshiEgg_Entry2(uint8 k) {  // 01f74c
  spr_current_status[k] = 8;
  PrepareToHatchNormalSpriteYoshiEgg(k);
}

void PrepareToHatchNormalSpriteYoshiEgg(uint8 k) {  // 01f751
  spr_decrementing_table1540[k] = 32;
  io_sound_ch3 = 10;
}

void Spr02C_YoshiEgg(uint8 k) {  // 01f764
  if (spr_table187b[k]) {
    if (!CheckIfNormalSpriteOffScreen(k)) {
      if ((uint8)(player_current_xpos - GetSprXPos(k) + 32) < 0x40) {
        spr_table187b[k] = 0;
        PrepareToHatchNormalSpriteYoshiEgg(k);
        spr_table151c[k] = yoshi_stray_yoshi_flag ? 120 : 45;
      }
    }
    GenericGFXRtDraw1Tile16x16(k);
    get_OamEnt(oam_buf, spr_oamindex[k])[64].charnum = 0;
  } else {
    uint8 v2 = spr_decrementing_table1540[k];
    if (v2) {
      uint8 v3 = v2 >> 3;
      uint8 v8 = kSpr02C_YoshiEgg_YoshiEggTiles[v3];
      uint8 v7 = kSpr02C_YoshiEgg_DATA_01F75C[v3];
      GenericGFXRtDraw1Tile16x16(k);
      uint8 v4 = spr_oamindex[k];
      OamEnt *oam = get_OamEnt(oam_buf, v4);
      oam[64].flags = v7 | oam[64].flags & 0xFE;
      oam[64].charnum = v8;
    } else {
      Spr02C_YoshiEgg_01F7C8(k);
      uint8 v6 = spr_table151c[k];
      spr_spriteid[k] = v6;
      if (v6 == 53) {
        InitializeNormalSpriteRAMTables(k);
        ProcessStunnedNormalSprite_StunnedBabyYoshi_01A2B5(k);
      } else if (v6 == 45) {
        spr_current_status[k] = 9;
        uint8 v9 = spr_table15f6[k] & 0xE;
        InitializeNormalSpriteRAMTables(k);
        spr_table15f6[k] = v9 | spr_table15f6[k] & 0xF1;
      } else {
        InitializeNormalSpriteRAMTables(k);
      }
    }
  }
}

void Spr02C_YoshiEgg_01F7C8(uint8 k) {  // 01f7c8
  if (!CheckIfNormalSpriteOffScreen(k)) {
    uint8 r0 = spr_xpos_lo[k];
    uint16 r2w = GetSprYPos(k);
    uint8 v1 = 3;
    uint8 j = 11;
    while (1) {
      if (!mextspr_spriteid[j]) {
LABEL_8:
        mextspr_spriteid[j] = 3;
        mextspr_xpos_lo[j] = kSpr02C_YoshiEgg_EggShellInitialXPosLo[v1] + r0;
        // Screen shape: the X high byte for the margins (upstream sets only Y's).
        SmwMarginSetHi(&mextspr_xpos_hi[j], mextspr_xpos_lo[j], GetSprXPos(k));
        mextspr_ypos_lo[j] = kSpr02C_YoshiEgg_EggShellInitialYPosLo[v1] + r2w;
        mextspr_ypos_hi[j] = r2w >> 8;
        mextspr_yspeed[j] = kSpr02C_YoshiEgg_EggShellInitialYSpeed[v1];
        mextspr_xspeed[j] = kSpr02C_YoshiEgg_EggShellInitialXSpeed[v1];
        mextspr_timer[j] = (v1-- << 6) | 0x28;
        if ((v1 & 0x80) != 0)
          return;
      }
      if ((--j & 0x80) != 0) {
        if ((--mextspr_slot_to_overwrite_when_slots_full & 0x80) != 0)
          mextspr_slot_to_overwrite_when_slots_full = 11;
        j = mextspr_slot_to_overwrite_when_slots_full;
        goto LABEL_8;
      }
    }
  }
}

void Spr012_Unused_Init(uint8 k) {  // 01f875
  spr_table1534[k] = SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
}

void Spr012_Unused_Init_Return(uint8 k) {  // 01f87b
  ;
}

void SprXXX_Eeries_Init(uint8 k) {  // 01f87c
  spr_xspeed[k] = kSprXXX_Eeries_Init_XSpeed[CheckPlayerPositionRelativeToSprite_Bank01_X(k)];
  SprXXX_Eeries_Init_SetInitialFrameCounter(k);
}

void SprXXX_Eeries_Init_SetInitialFrameCounter(uint8 k) {  // 01f884
  spr_table1570[k] = GetRand();
}

void SprXXX_Eeries(uint8 k) {  // 01f890
  if (spr_current_status[k] == 8 && !flag_sprites_locked) {
    UpdateNormalSpritePosition_X(k);
    if (spr_spriteid[k] == 57) {
      uint8 v1 = spr_table00c2[k] & 1;
      spr_yspeed[k] = kGenericNormalSpriteAccelerationTable[v1] + spr_yspeed[k];
      if (spr_yspeed[k] == kSprXXX_Eeries_YSpeed[v1])
        ++spr_table00c2[k];
      UpdateNormalSpritePosition_Y(k);
      SubOffscreen_Bank01_Entry4(k);
    } else {
      SubOffscreen_Bank01_Entry1(k);
    }
    CheckPlayerToNormalSpriteCollision(k);
    SetNormalSpriteAnimationFrame(k);
  }
  SetFacingDirectionBasedOnSpeed(k);
  GenericGFXRtDraw1Tile16x16(k);
}

void SprXXX_NonBossBoos_BigBooEntry(uint8 k) {  // 01f8d5
  SubOffscreen_Bank01_Entry2(k);
  sub_1F8E1(k, 0x20);
}

void SprXXX_NonBossBoos_BooEntry(uint8 k) {  // 01f8dc
  SubOffscreen_Bank01_Entry1(k);
  sub_1F8E1(k, 0x10);
}

void sub_1F8E1(uint8 k, uint8 a) {  // 01f8e1
  misc_scratch7e18b6 = a;
  if (spr_current_status[k] == 8 && !flag_sprites_locked) {
    uint8 v2 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
    if (!spr_decrementing_table1540[k]) {
      spr_decrementing_table1540[k] = 32;
      if (spr_table00c2[k] && (uint8)(player_current_xpos - GetSprXPos(k) + 10) < 0x14)
        goto LABEL_13;
      spr_table00c2[k] = (v2 == player_facing_direction);
    }
    if ((uint8)(player_current_xpos - GetSprXPos(k) + 10) >= 0x14) {
      uint8 v3 = spr_decrementing_table15ac[k];
      if (v3) {
LABEL_25:
        if (v3 == 16) {
          spr_table157c[k] ^= 1;
          v3 = 16;
        }
        spr_table1602[k] = kSprXXX_NonBossBoos_DATA_01F8D1[v3 >> 3];
        goto LABEL_28;
      }
      if (v2 != spr_table157c[k]) {
        v3 = 31;
        spr_decrementing_table15ac[k] = 31;
        goto LABEL_25;
      }
    }
LABEL_13:
    spr_table1602[k] = 0;
    if (spr_table00c2[k]) {
      spr_table1602[k] = 3;
      uint8 v5 = spr_spriteid[k];

      int8 v4 = 3;
      if (v5 != 40)
        v4 = v5 != 0xAF;
      if ((counter_global_frames & (uint8)v4) == 0) {
        if (!++spr_table1570[k])
          spr_decrementing_table1558[k] = 32;
        if (spr_xspeed[k])
          spr_xspeed[k] += (int8)spr_xspeed[k] < 0 ? 1 : -1;
        if (spr_yspeed[k])
          spr_yspeed[k] += (int8)spr_yspeed[k] < 0 ? 1 : -1;
      }
      goto LABEL_33;
    }
LABEL_28:
    spr_table1570[k] = 0;
    if ((counter_global_frames & 7) == 0) {
      uint8 v8 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
      uint8 v9 = spr_xspeed[k];
      if (v9 != kSprXXX_NonBossBoos_MaxSpeed[v8])
        spr_xspeed[k] = kGenericNormalSpriteAccelerationTable[v8] + v9;
      int8 v20 = player_current_ypos;
      bool v10 = (uint8)player_current_ypos >= misc_scratch7e18b6;
      LOBYTE(player_current_ypos) = player_current_ypos - misc_scratch7e18b6;
      int8 v18 = HIBYTE(player_current_ypos);
      HIBYTE(player_current_ypos) -= !v10;
      uint8 v11 = CheckPlayerPositionRelativeToSprite_Bank01_Y(k);
      HIBYTE(player_current_ypos) = v18;
      LOBYTE(player_current_ypos) = v20;
      uint8 v12 = spr_yspeed[k];
      if (v12 != kSprXXX_NonBossBoos_MaxSpeed[v11])
        spr_yspeed[k] = kGenericNormalSpriteAccelerationTable[v11] + v12;
    }
LABEL_33:
    UpdateNormalSpritePosition_X(k);
    UpdateNormalSpritePosition_Y(k);
  }
  if (spr_spriteid[k] == 0xAF) {
    int8 v13 = spr_xspeed[k];
    if (v13 < 0)
      v13 = -v13;
    uint8 v14 = 0;
    if ((uint8)v13 >= 8) {
      if (spr_current_status[k] == 8) {
        CheckPlayerToNormalSpriteCollision(k);
        v14 = 0;
      }
    } else {
      int8 v21 = v13;
      uint8 v19 = spr_property_bits1662[k];
      uint8 v17 = spr_property_bits167a[k];
      spr_property_bits167a[k] = v17 | 0x80;
      spr_property_bits1662[k] = 12;
      SolidSpriteBlock(k);
      spr_property_bits167a[k] = v17;
      spr_property_bits1662[k] = v19;
      v14 = 1;
      if ((uint8)v21 < 4)
        v14 = 2;
    }
    spr_table1602[k] = v14;
    GenericGFXRtDraw1Tile16x16(k);
    uint8 v15 = spr_table1602[k];
    OamEnt *oam = get_OamEnt(oam_buf, spr_oamindex[k]);
    oam[64].charnum = kSprXXX_NonBossBoos_BooBlockTiles[v15];
    oam[64].flags = kSprXXX_NonBossBoos_BooBlockProp[v15] | oam[64].flags & 0xF1;
  } else {
    if (spr_current_status[k] == 8)
      CheckPlayerToNormalSpriteCollision(k);
    NormalSpriteBooDraw(k);
  }
}

void Spr0A7_IggyBall(uint8 k) {  // 01fa58
  GenericGFXRtDraw1Tile16x16(k);
  uint8 r0 = kSpr0A7_IggyBall_XFlip[spr_table157c[k]];
  uint8 v1 = spr_oamindex[k];
  uint8 v2 = (counter_local_frames >> 2) & 3;
  OamEnt *oam = get_OamEnt(oam_buf, v1);
  oam[64].charnum = kSpr0A7_IggyBall_Tiles[v2];
  oam[64].flags = r0 ^ kSpr0A7_IggyBall_Prop[v2];
  if (!flag_sprites_locked) {
    spr_xspeed[k] = kSpr0A7_IggyBall_XSpeed[spr_table157c[k]];
    UpdateNormalSpritePosition_X(k);
    UpdateNormalSpritePosition_Y(k);
    if (sign8(spr_yspeed[k] - 64))
      spr_yspeed[k] += 4;
    if (Spr0A7_IggyBall_CheckTiltingPlatformCollision(k).retval)
      spr_yspeed[k] = -16;
    CheckPlayerToNormalSpriteCollision(k);
    if (spr_ypos_lo[k] >= 0x44 && spr_ypos_lo[k] < 0x50)
      SprStatus02_Dead_SetNorSprStatus04(k);
  }
}

void Spr029_KoopaKids(uint8 k) {  // 01fac1
  kSpr029_KoopaKids_KoopaKidPtrs[spr_table00c2[k]](k);
}

void Spr029_KoopaKid_IggyLarry(uint8 k) {  // 01faf5
  PointU16 pt;
  if (!(spr_decrementing_table154c[k] | flag_sprites_locked)) {
    uint8 r0 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
    if (((4 * (uint8)misc_m7_rotation + __CFSHL__(misc_m7_rotation, 1)) & 1) == r0 && (++spr_table1534[k] & 0x7F) == 0)
      spr_decrementing_table1564[k] = 127;
  }
  spr_xoffscreen_flag[k] = 0;
  uint8 v1 = spr_decrementing_table163e[k];
  if (v1) {
    if (v1 == 1) {
      ++misc_currently_active_boss_end_cutscene;
      timer_end_level = -1;
      io_music_ch1 = 11;
      spr_current_status[k] = 0;
    }
    return;
  }
  InitializeNormalSpriteRAMTables_PropertyTables(k);
  if (!flag_sprites_locked) {
    if (spr_table160e[k]) {
      UpdateNormalSpritePosition_X(k);
      UpdateNormalSpritePosition_Y(k);
      if (sign8(spr_yspeed[k] - 64))
        spr_yspeed[k] += 2;
      if ((int8)spr_ypos_lo[k] >= 88) {
        io_sound_ch3 = 32;
        spr_decrementing_table163e[k] = 80;
        DespawnNonBossSprites();
      }
      pt = (PointU16){ .x = spr_xpos_lo[k] , .y = spr_ypos_lo[k] };
      goto LABEL_35;
    }
    UpdateNormalSpritePosition_X(k);
    if (!(spr_decrementing_table1564[k] | counter_global_frames & 0x1F)) {
      uint8 v8 = spr_table157c[k];
      SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
      if (v8 != spr_table157c[k])
        spr_decrementing_table15ac[k] = 16;
    }
    spr_yspeed[k] = 0;
    spr_xspeed[k] = 0;
    uint8 r0 = (uint8)(misc_m7_rotation + ((misc_m7_rotation & 0x80) != 0 ? 8 : 0)) >> 4;
    uint8 r1 = -r0 & 0xF;
    uint8 v2;
    if (spr_decrementing_table154c[k]) {
      uint8 v3;
      if (HIBYTE(misc_m7_rotation))
        v3 = kSpr029_KoopaKid_IggyLarry_HurtXSpeed[r1 + 8];
      else
        v3 = -kSpr029_KoopaKid_IggyLarry_HurtXSpeed[r0 + 8];
      v2 = 4 * v3;
    } else if (HIBYTE(misc_m7_rotation)) {
      if (spr_xpos_lo[k] >= 0x78)
        v2 = -1;
      else
        v2 = 1;
    } else if (spr_xpos_lo[k] < 0x78) {
      v2 = 1;
    } else {
      v2 = -1;
    }
    spr_xspeed[k] = v2;
    ++spr_table1570[k];
    if (spr_xspeed[k])
      ++spr_table1570[k];
    spr_table1602[k] = kSpr029_KoopaKid_IggyLarry_WalkingAnimationFrames[(spr_table1570[k] >> 2) & 0xF];
  }
  pt = Spr029_KoopaKid_IggyLarry_01FD50(k);

  Spr029_KoopaKid_IggyLarry_01FC62(k, pt);
LABEL_35:;
  uint8 v4 = spr_decrementing_table154c[k];
  if (v4) {
    if (v4 >= 0x10 || v4 < 8) {
      spr_table1602[k] = 3;
      Spr029_KoopaKid_IggyLarry_Draw(k, pt);
    } else {
      Spr029_KoopaKid_IggyLarry_InShellDraw(k, pt);
    }
  } else {
    uint8 v9 = spr_table157c[k];
    uint8 v5 = spr_decrementing_table15ac[k];
    if (v5) {
      if (v5 >= 8)
        spr_table157c[k] ^= 1;
      spr_table1602[k] = 6;
    }
    uint8 v6 = spr_decrementing_table1564[k];
    if (v6) {
      uint8 v7 = spr_decrementing_table1564[k];
      spr_table1602[k] = kSpr029_KoopaKid_IggyLarry_ThrowingAnimationFrames[v6 >> 3];
      if (v7 == 40 && !flag_sprites_locked)
        Spr029_KoopaKid_IggyLarry_ThrowBall(k, pt);
    }
    Spr029_KoopaKid_IggyLarry_Draw(k, pt);
    spr_table157c[k] = v9;
  }
}

void Spr029_KoopaKid_IggyLarry_01FC62(uint8 k, PointU16 pt) {  // 01fc62
  if (!player_current_state && !spr_table160e[k]) {
    if (spr_xpos_lo[k] < 0x20 || spr_xpos_lo[k] >= 0xD8) {
      spr_xpos_lo[k] = pt.x;
      spr_ypos_lo[k] = pt.y;
      ++spr_table160e[k];
    }
    CollInfo ci = { 
      .r0 = pt.x - 8,
      .r1 = pt.y + 96,
      .r2 = 15,
      .r3 = 12,
      .r4 = player_on_screen_pos_x + 2,
      .r5 = player_on_screen_pos_y + 16,
      .r6 = 12, .r7 = 14, .r8 = 0, .r9 = 0, .r10 = 0, .r11 = 0 };
    if (StandardSpriteToSpriteCollisionChecks_CheckContact(&ci)) {
      if (!spr_decrementing_table1558[k]) {
        spr_decrementing_table1558[k] = 8;
        if (player_in_air_flag) {
          io_sound_ch3 = 40;
          BoostMarioSpeed();
          uint8 v3 = spr_xpos_lo[k];
          uint8 v2 = spr_ypos_lo[k];
          spr_xpos_lo[k] = pt.x - 8;
          spr_ypos_lo[k] = pt.y - 16;
          spr_xoffscreen_flag[k] = 0;
          SpawnContactEffectFromAbove(k);
          spr_ypos_lo[k] = v2;
          spr_xpos_lo[k] = v3;
          if (!spr_decrementing_table154c[k])
            spr_decrementing_table154c[k] = 24;
        } else {
          DamagePlayer_Hurt();
        }
      }
    } else {
      for (uint8 i = 10; i != 7; --i) {
        sprites_second_tracked_sprite_index = i;
        if (ext_spr_spriteid[i] == 5) {
          uint8 r4 = ext_spr_xpos_lo[i] - mirror_current_layer1_xpos;
          uint8 r5 = ext_spr_ypos_lo[i] - mirror_current_layer1_ypos;
          ci = (CollInfo){ 
            .r0 = pt.x - 8,
            .r1 = pt.y + 96,
            .r2 = 15,
            .r3 = 12,
            .r4 = r4, .r5 = r5, .r6 = 8, .r7 = 8, .r8 = 0, .r9 = 0, .r10 = 0, .r11 = 0 };
          if (StandardSpriteToSpriteCollisionChecks_CheckContact(&ci)) {
            ext_spr_spriteid[i] = 1;
            ext_spr_decrementing_table176f[i] = 15;
            io_sound_ch1 = 1;
            spr_decrementing_table154c[k] = 16;
          }
        }
      }
    }
  }
}

PointU16 Spr029_KoopaKid_IggyLarry_01FD50(uint8 k) {  // 01fd50
  uint16 temp14b4 = GetSprXPos(k) + 8;
  uint16 temp14b6 = GetSprYPos(k) + 47;
  misc_m7_rotation = ((misc_m7_rotation ^ 0x1FF) + 1) & 0x1FF;
  CheckPlatformCollRet cpcr = CheckTiltingPlatformCollision(temp14b4, temp14b6);
  misc_m7_rotation = ((misc_m7_rotation ^ 0x1FF) + 1) & 0x1FF;
  if (cpcr.out_of_bounds) {
    cpcr.pt = (PointU16){ .x = spr_xpos_lo[k] , .y = spr_ypos_lo[k] };
  }
  return cpcr.pt;
}

void Spr029_KoopaKid_IggyLarry_ThrowBall(uint8 k, PointU16 pt) {  // 01fda7
  uint8 j = 5;
  while (spr_current_status[j]) {
    if ((--j & 0x80) != 0)
      return;
  }
  io_sound_ch1 = 32;
  spr_current_status[j] = 8;
  spr_spriteid[j] = -89;
  InitializeNormalSpriteRAMTables(j);
  uint8 v2 = spr_table157c[k];
  spr_table157c[j] = v2;
  SetSprXPos(j, (uint8)(kSpr029_KoopaKid_IggyLarry_BallXDisp[v2] + (uint8)pt.x - 8));
  SetSprYPos(j, (uint8)pt.y - 24);
}

void Spr029_KoopaKid_IggyLarry_Draw(uint8 k, PointU16 pt) {  // 01febc
  uint8 v1 = spr_table00c2[k];
  uint8 r13 = *((uint8 *)kSpr029_KoopaKid_IggyLarry_TileSize + v1 + 1);
  uint8 r5 = v1;
  uint8 v2 = spr_oamindex[k];
  uint8 v3 = spr_table157c[k];
  int8 v4 = v3 & 1;
  uint8 v5 = v3 >> 1;
  int8 v6 = 0;
  if (v4)
    v6 = 0x80;
  uint8 r2 = ((uint8)((v5 >> 1) + v6) >> 1) & 0x40 ^ 0x40;
  uint8 r3 = 4 * spr_table1602[k];
  int8 v7 = 3;
  int8 v13;
  do {
    v13 = v7;
    uint8 v8 = r3 + v7;
    uint8 v12 = v8;
    if (r2)
      v8 += 48;
    OamEnt *oam = get_OamEnt(oam_buf, v2);
    oam[64].xpos = kSpr029_KoopaKid_IggyLarry_XDisp[v8] + pt.x - 8;
    oam[64].ypos = kSpr029_KoopaKid_IggyLarry_YDisp[v12] + pt.y + 96;
    uint8 v10 = kSpr029_KoopaKid_IggyLarry_Tiles[v12];
    oam[64].charnum = v10;
    if (r5 == 3 && v10 < 5)
      oam[64].charnum = kSpr029_KoopaKid_IggyLarry_IggyTiles[v10 >> 1];
    uint8 v11 = r13;
    if (oam[64].charnum >= 0x4A)
      v11 = 53;
    oam[64].flags = r2 | v11;
    sprites_oamtile_size_buffer[(v2 >> 2) + 64] = *((uint8 *)kSpr029_KoopaKid_IggyLarry_TileSize + (v12 & 3));
    v2 += 4;
    v7 = v13 - 1;
  } while (v7 >= 0);
  FinishOAMWrite(k, 0xFF, 3);
}

void Spr029_KoopaKid_IggyLarry_InShellDraw(uint8 k, PointU16 pt) {  // 01ff5b
  uint8 r13 = *((uint8 *)kSpr029_KoopaKid_IggyLarry_TileSize + spr_table00c2[k] + 1);
  OamEnt *oam = get_OamEnt(oam_buf, 0x70);
  oam[64].xpos = pt.x - 8;
  oam[64].ypos = pt.y + 96;
  uint8 v2 = (counter_local_frames >> 1) & 3;
  oam[64].charnum = kSpr029_KoopaKid_IggyLarry_InShellTiles[v2];
  oam[64].flags = r13 | kSpr029_KoopaKid_IggyLarry_InShellProp[v2] | 0x30;
  sprites_oamtile_size_buffer[92] = 2;
}

CheckPlatformCollRet Spr0A7_IggyBall_CheckTiltingPlatformCollision(uint8 k) {  // 01ff98
  uint16 temp14b4 = GetSprXPos(k) + 8;
  uint16 temp14b6 = GetSprYPos(k) + 15;
  return CheckTiltingPlatformCollision(temp14b4, temp14b6);
}
