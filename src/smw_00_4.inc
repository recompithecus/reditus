void RunPlayerBlockCode_EB77() {  // 00eb77
  unsigned int v3;
  unsigned int v10;
  uint16 v13;
  int8 v14;
  uint8 v4;

  uint8 v0 = 0;
  if (player_current_power_up && !player_ducking_flag)
    v0 = 24;
  if (player_riding_yoshi_flag)
    v0 += 48;
  player_xpos_in_block = ((player_xpos & 0xF) + 8) & 0xF;
  player_hdir_block_touched = 0;
  if ((player_xpos & 0xF) >= 8) {
    v0 += 12;
    ++player_hdir_block_touched;
  }
  player_vdir_push_out_of_block = (*((uint8 *)kGetPlayerLevelCollisionMap16ID_DATA_00E89C + v0 + 6) + player_ypos_in_block) & 0xF;
  PairU16 wr = GetPlayerLevelCollisionMap16ID_WallRun(v0 += 2);
  int8 v2 = wr.first;
  v3 = wr.second;
  if (!v2) {
    if ((uint8)v3 == 0x9C && misc_level_tileset_setting == 1) {
LABEL_26:
      if (!temp8f && (io_controller_press1 & 8) != 0) {
        io_sound_ch3 = 15;
        IncrementSublevelsEnteredAndPrepareToLoadSublevel();
        player_current_state = 13;
        DamagePlayer_DisableButtons();
      }
      goto LABEL_30;
    }
    if ((uint8)v3 != 32) {
      if ((uint8)v3 != 31) {
        if (!timer_blue_pswitch)
          goto LABEL_29;
        if ((uint8)v3 == 40)
          goto LABEL_25;
        if ((uint8)v3 != 39) {
LABEL_29:
          RunPlayerBlockCode_00F28C(v3);
          goto LABEL_30;
        }
      }
      if (player_current_power_up)
        goto LABEL_30;
    }
LABEL_25:
    if (RunPlayerBlockCode_00F443() & 1)
      goto LABEL_30;
    goto LABEL_26;
  }
  if ((uint8)v3 >= 0x11) {
    if ((uint8)v3 < 0x6E) {
      v0 += 4;
      v4 = 0;
      if ((uint8)v3 != 30 && (uint8)v3 != 82)
        v4 = 2;
      goto LABEL_42;
    }
    if (CheckWaterSlope(v3) & 1)
      player_collision_var8a |= 1;
  }
LABEL_30:;
  PairU16 v5 = GetPlayerLevelCollisionMap16ID_WallRun(v0 += 2);
  uint8 second = v5.second;
  if (!LOBYTE(v5.first)) {
    RunPlayerBlockCode_00F2C9(v5.second, 0x10);
    goto LABEL_35;
  }
  if (LOBYTE(v5.second) < 0x11 || LOBYTE(v5.second) >= 0x6E) {
LABEL_35:;
    PairU16 v7 = GetPlayerLevelCollisionMap16ID_WallRun(v0 += 2);
    second = v7.second;
    if (!LOBYTE(v7.first)) {
      RunPlayerBlockCode_00F2C9(v7.second, 8);
      goto LABEL_45;
    }
    if (LOBYTE(v7.second) < 0x11 || LOBYTE(v7.second) >= 0x6E)
      goto LABEL_45;
    goto LABEL_39;
  }
  v0 += 2;
LABEL_39:
  if (player_facing_direction != player_hdir_block_touched) {
    RunPlayerBlockCode_CheckIfEnteringHorizontalPipe(v0, second, player_facing_direction);
    RunPlayerBlockCode_CheckIfGrabbingThrowBlock(second);
  }
  player_anim_speed_index = 3;
  v4 = player_hdir_block_touched;
  if ((player_xpos & 0xF) != kHandlePlayerLevelColl_DATA_00E911[player_hdir_block_touched]) {
LABEL_42:
    if (!blocks_note_block_bounce_flag || blocks_currently_processed_map16_tile_lo != 82) {
      uint8 t = kHandlePlayerLevelColl_DATA_00E90A[v4];
      player_blocked_flags |= t;
      RunPlayerBlockCode_CheckIfPlayerTouchingHurtBlock(blocks_currently_processed_map16_tile_lo, t & 3, true);
    }
  }
LABEL_45:;
  PairU16 v8 = GetPlayerLevelCollisionMap16ID_WallRun(v0 += 2);
  int8 v9 = v8.first;
  v10 = v8.second;
  int8 v11 = v10;
  if (!v9) {
    RunPlayerBlockCode_00F2C2(v10, 2);
    if ((player_yspeed & 0x80) == 0 || blocks_currently_processed_map16_tile_lo < 0x21 ||
        blocks_currently_processed_map16_tile_lo >= 0x25) {
      goto LABEL_73;
    }
    CheckIfBlockWasHit_Entry3(blocks_currently_processed_map16_tile_lo - 4, 0);
    goto LABEL_61;
  }
  if ((uint8)v10 < 0x11)
    goto LABEL_73;
  if ((uint8)v10 >= 0x6E) {
    if ((uint8)v10 >= 0xD8) {
      blocks_ypos += 16;
      PairU16 pair = GetPlayerLevelCollisionMap16ID_Entry2(v0);
      v11 = pair.second;
      if (!LOBYTE(pair.first) || LOBYTE(pair.second) < 0x6E ||
          LOBYTE(pair.second) >= 0xD8) {
        goto LABEL_73;
      }
      player_vdir_push_out_of_block -= (LOBYTE(pair.second) < 0xD8) + 15;
    }
    const uint8 *slope_steepness = GetSlopeSteepness();
    v13 = 16 * slope_steepness[(uint8)(v11 - 110)];
    LOBYTE(v13) = player_xpos_in_block | v13;
    v14 = kSlopeDataTables_ShapeOfSlope[v13];
    if (v14 >= 0)
      goto LABEL_73;
    goto LABEL_62;
  }
  v10 = RunPlayerBlockCode_00F3E9(2, v10);
  RunPlayerBlockCode_CheckIfPlayerTouchingHurtBlock(v10, 0, true);
  if (blocks_currently_processed_map16_tile_lo != 30) {
LABEL_61:
    v14 = -16;
LABEL_62:;
    int8 v15 = player_vdir_push_out_of_block + v14;
    if (v15 >= 0)
      goto LABEL_73;
    if ((uint8)v15 >= 0xF9 || player_in_air_flag) {
      if (player_in_air_flag) {
        player_ypos += (uint8)~v15;
      }
      player_blocked_flags |= 8;
    } else {
      player_blocked_flags = player_blocked_flags & 0xF4 | 9;
      player_xspeed = 0;
    }
  }
  if ((player_yspeed & 0x80) != 0) {
    player_yspeed = 0;
    if (!io_sound_ch1)
      io_sound_ch1 = 1;
  }
LABEL_73:;
  PairU16 v18 = GetPlayerLevelCollisionMap16ID_WallRun(v0 += 2);
  uint8 v19 = v18.second;
  if (!LOBYTE(v18.first)) {
    if (LOBYTE(v18.second) == 5)
      DamagePlayer_KillAndDisableButtons();
    else
      RunPlayerBlockCode_00F2C2(v18.second, 4);
    goto LABEL_95;
  }
  if (LOBYTE(v18.second) < 0x6E) {
    RunPlayerBlockCode_00F3E9(3, v18.second);
    goto LABEL_99;
  }
  if (LOBYTE(v18.second) >= 0xD8) {
    if (LOBYTE(v18.second) >= 0xFB) {
      DamagePlayer_KillAndDisableButtons();
      return;
    }
    blocks_ypos -= 16;
    PairU16 v20 = GetPlayerLevelCollisionMap16ID_Entry2(v0);
    v19 = v20.second;
    if (!LOBYTE(v20.first) || LOBYTE(v20.second) < 0x6E || LOBYTE(v20.second) >= 0xD8) {
LABEL_95:;
      PairU16 v23 = GetPlayerLevelCollisionMap16ID_WallRun(v0 += 2);
      if (!LOBYTE(v23.first)) {
        RunPlayerBlockCode_00F309(v23.second);
        RunPlayerBlockCode_00EE1D();
        return;
      }
      if (LOBYTE(v23.second) >= 0x6E) {
LABEL_106:
        RunPlayerBlockCode_00EE1D();
        return;
      }
LABEL_99:
      if ((player_yspeed & 0x80) != 0)
        return;
      if (misc_level_tileset_setting != 3 && misc_level_tileset_setting != 14 || blocks_currently_processed_map16_tile_lo < 0x59 ||
          blocks_currently_processed_map16_tile_lo >= 0x5C) {
        uint8 v24 = player_ypos_in_block & 0xF;
        player_ypos_in_block = 0;
        player_vdir_push_out_of_block = v24;
        if (v24 < 8) {
          RunPlayerBlockCode_00EE3A();
          return;
        }
      }
      goto LABEL_106;
    }
    player_ypos_in_block += (LOBYTE(v20.second) >= 0xD8) + 16;
  }
  if ((misc_level_tileset_setting == 3 || misc_level_tileset_setting == 14) && v19 >= 0xD2)
    goto LABEL_95;
  const uint8 *slope_steepness = GetSlopeSteepness();
  uint8 k = slope_steepness[(uint8)(v19 - 110)];
  uint8 v22 = player_ypos_in_block - kSlopeDataTables_ShapeOfSlope[player_xpos_in_block | 16 * k];
  if ((v22 & 0x80) != 0)
    ++player_on_ground_flag;
  if (v22 >= kSlopeDataTables_Player_SnapToSlopeDistance[k])
    goto LABEL_95;
  player_vdir_push_out_of_block = v22;
  player_ypos_in_block = 0;
  if (RunPlayerBlockCode_00F005_ReturnsTwice(k))
    return;
  if (k < 0x1C) {
    RunPlayerBlockCode_00EFBC();
    RunPlayerBlockCode_00EE85(k);
  } else {
    timer_player_slides_when_turing = 8;
    RunPlayerBlockCode_00EED1(k);
  }
}

void RunPlayerBlockCode_00EE1D() {  // 00ee1d
  if (misc_player_on_solid_sprite && (player_yspeed & 0x80) == 0) {
    temp8e = 0;
    RunPlayerBlockCode_00EEE1(0x20);
  } else if (!(player_in_air_flag | player_blocked_flags & 4)) {
    player_in_air_flag = 36;
  }
}

void RunPlayerBlockCode_00EE3A() {  // 00ee3a
  if ((misc_level_tileset_setting == 2 || misc_level_tileset_setting == 8) && (uint8)(blocks_currently_processed_map16_tile_lo - 12) < 2) {
    RunPlayerBlockCode_00EFCD(2 * (blocks_currently_processed_map16_tile_lo - 12));
  } else {
    RunPlayerBlockCode_CheckIfGrabbingThrowBlock(blocks_currently_processed_map16_tile_lo);
    if (blocks_currently_processed_map16_tile_lo == 30) {
      if (temp8f && player_current_power_up && player_spin_jump_flag) {
        CheckIfBlockWasHit_Entry3(0x21, 3);
        RunPlayerBlockCode_00EE1D();
        return;
      }
    } else {
      if (blocks_currently_processed_map16_tile_lo == 50)
        flag_active_create_eat_block = 0;
      RunPlayerBlockCode_CheckIfPlayerTouchingHurtBlock(blocks_currently_processed_map16_tile_lo, 3, false);
    }
  }
  RunPlayerBlockCode_00EE85(0x20);
}

void RunPlayerBlockCode_00EE85(uint8 j) {  // 00ee85
  if ((player_yspeed & 0x80) == 0 || temp8d >= 2) {
    if (!misc_color_of_palace_switch_pressed2) {
LABEL_10:
      RunPlayerBlockCode_00EED1(j);
      return;
    }
    if (((misc_color_of_palace_switch_pressed2 - 1) & 3) != 0) {
      if (((misc_color_of_palace_switch_pressed2 - 1) & 3) >= 2)
        goto LABEL_10;
      blocks_xpos -= 16;
    }
    uint8 v1 = (uint8)(misc_color_of_palace_switch_pressed2 - 1) >> 2;
    if (!flag_activated_switches[v1]) {
      flag_activated_switches[v1] = 1;
      misc_color_of_palace_switch_pressed1 = 1;
      sprites_color_of_flat_palace_switch_to_spawn = v1;
      RunPlayerBlockCode_SpawnFlatPalaceSwitch();
      io_music_ch1 = 12;
      misc_music_register_backup = -1;
      timer_end_level = 8;
    }
    goto LABEL_10;
  }
}

void RunPlayerBlockCode_00EED1(uint8 j) {  // 00eed1
  ++player_on_ground_flag;
  player_ypos -= player_vdir_push_out_of_block;
  RunPlayerBlockCode_00EEE1(j);
}

void RunPlayerBlockCode_00EEE1(uint8 j) {  // 00eee1
  int8 v5;

  if (kSlopeDataTables_SlopeType[j])
    goto LABEL_4;
  if (player_sliding_on_ground) {
    uint8 v1 = player_xspeed;
    if (!player_xspeed) {
LABEL_7:
      player_sliding_on_ground = v1;
      goto LABEL_8;
    }
LABEL_4:
    player_slope_player_is_on2 = kSlopeDataTables_SlopeType[j];
    if ((io_controller_hold1 & 4) == 0 || player_sliding_on_ground | player_carrying_something_flag2)
      goto LABEL_8;
    v1 = 28;
    goto LABEL_7;
  }
LABEL_8:;
  uint8 v2 = kSlopeDataTables_Player[j];
  player_slope_player_is_on1 = v2;
  if (j >= 0x1C)
    goto LABEL_18;
  if (player_xspeed) {
    uint8 v3 = kSlopeDataTables_SlopeType[j];
    if (v3) {
      if (((player_xspeed ^ v3) & 0x80) != 0) {
        player_anim_speed_index = v2;
        uint8 v4 = player_xspeed;
        if ((player_xspeed & 0x80) != 0)
          v4 = -player_xspeed;
        if (v4 >= 0x28) {
          v5 = kSlopeDataTables_Player_TowardsPeakYSpeed[j];
          goto LABEL_23;
        }
        j = 32;
      }
    }
  }
  v5 = player_yspeed;
  if (player_yspeed >= kSlopeDataTables_Player_StationaryYSpeed[j])
LABEL_18:
    v5 = kSlopeDataTables_Player_StationaryYSpeed[j];
  if ((temp8e & 0x80) != 0) {
    ++sprites_layer2_is_touched_flag;
    player_xpos -= (int8)misc_layer2_xdisp;
    v5 += 40;
  }
LABEL_23:
  player_yspeed = v5;
  if (v5 < 0)
    ++player_on_ground_flag;
  flag_standing_on_beta_cage = 0;
  player_in_air_flag = 0;
  player_climbing_flag = 0;
  camera_bounce_off_spring_flag = 0;
  player_spin_jump_flag = 0;
  player_blocked_flags |= 4;
  uint8 v9 = player_cape_flying_phase;
  if (player_cape_flying_phase) {
    counter_consecutive_enemies_stomped = 0;
    player_cape_flying_phase = 0;
    if (v9 >= 5) {
      if (temp8f) {
        RunPlayerBlockCode_TriggerCapeDiveGroundPound();
        io_sound_ch3 = 9;
      }
    } else if (player_current_power_up == 2) {
      player_sliding_on_ground = (player_sliding_on_ground >> 1) + 0x80;
    }
  } else {
    if (player_riding_yoshi_flag && temp8f) {
      if (yoshi_stomp_ground_flag) {
        YoshiStompRoutine();
        io_sound_ch3 = 37;
      }
    }
    counter_consecutive_enemies_stomped = 0;
  }
}

void RunPlayerBlockCode_00EFBC() {  // 00efbc
  if (blocks_currently_processed_map16_tile_lo >= 0xCE && blocks_currently_processed_map16_tile_lo < 0xD2)
    RunPlayerBlockCode_00EFCD(2 * (blocks_currently_processed_map16_tile_lo + 52));
}

void RunPlayerBlockCode_00EFCD(uint8 k) {  // 00efcd
  if ((counter_global_frames & 3) == 0) {
    int v1 = k >> 1;
    player_xpos += kHandlePlayerLevelColl_DATA_00E913[v1];
    player_ypos += kHandlePlayerLevelColl_DATA_00E91F[v1];
  }
}

bool RunPlayerBlockCode_00EFE8_ReturnsTwice(uint8 k) {  // 00efe8
  unsigned int v3;
  bool ret = false;

  PairU16 pair = GetPlayerLevelCollisionMap16ID_WallRun(k);
  int8 v2 = pair.first;
  v3 = HIWORD(pair.second);
  if (v2) {
    if ((uint8)v3 >= 0x11 && (uint8)v3 < 0x6E) {
      CheckIfBlockWasHit(v3, 0);
      ret = true;
      RunPlayerBlockCode_00EB48(player_wall_walk_status & 1);
    }
  } else {
    RunPlayerBlockCode_00F309(v3);
  }
  return ret;
}

bool RunPlayerBlockCode_00F005_ReturnsTwice(uint8 j) {  // 00f005
  if ((uint8)(j - 14) < 2 && ((uint8)(j - 14) ^ 1) == player_facing_direction) {
    uint8 v1 = (j - 14) ^ 1;
    uint8 v2 = player_xpos_in_block;
    if (v1 & 1)
      v2 ^= 0xF;
    if (v2 < 8) {
      if (player_riding_yoshi_flag) {
        io_sound_ch3 = 8;
        player_yspeed = 0x80;
        camera_bounce_off_spring_flag = 0x80;
        player_in_air_flag = 36;
        return true;
      } else if (((kRunPlayerBlockCode_DATA_00EAB9[v1] ^ (player_xspeed - kRunPlayerBlockCode_DATA_00EAB9[v1])) & 0x80) == 0 &&
                 !(player_ducking_flag | player_carrying_something_flag2)) {
        player_wall_walk_status = v1 + 2;
      }
    }
  }
  return false;
}

uint8 CheckWaterSlope(uint8 a) {  // 00f04d
  uint8 v1 = 25;
  while (1) {
    if (a == kRunPlayerBlockCode_WaterSlopeMap16Numbers[v1])
      return 1;
    if ((--v1 & 0x80) != 0)
      return 0;
  }
}

void RunPlayerBlockCode_CheckIfPlayerTouchingHurtBlock(uint8 a, uint8 j, bool ignore_yoshi) {  // 00f120
  if (ignore_yoshi || !player_riding_yoshi_flag) {
    if (a == 47 ||
      a >= 0x59 && a < 0x5C && (misc_level_tileset_setting == 5 || misc_level_tileset_setting == 13) ||
      (a >= 0x59 && a < 0x5d || a >= 0x66 && a < 0x6A) && misc_level_tileset_setting == 1) {
      DamagePlayer_Hurt();
      return;
    }
  }
  CheckIfBlockWasHit(a, j);
}

void CheckIfBlockWasHit(uint8 a, uint8 j) {  // 00f160
  a = a - 17;
  if (a >= 0x1D) {
    if ((kInitializeLevelRAM_DATA_00A625[misc_level_tileset_setting] & 3) == 0 && (uint8)(a - 89) < 2)
      CheckIfBlockWasHit_Entry3(a - 89 + 34, j);
  } else {
    CheckIfBlockWasHit_Entry3(a, j);
  }
}

void CheckIfBlockWasHit_Entry3(uint8 a, uint8 j) {  // 00f17f
  uint8 r4, r5;
  uint8 v3;
  int8 v5;

  if ((kCheckIfBlockWasHit_DATA_00F0A4[a] & kCheckIfBlockWasHit_DATA_00F0EC[j]) == 0)
    return;
  uint8 r6 = j;
  uint8 r7 = kCheckIfBlockWasHit_DATA_00F0C8[a];
  r4 = kCheckIfBlockWasHit_DATA_00F05C[a];
  int8 v2 = kCheckIfBlockWasHit_DATA_00F080[a];
  if (v2 >= 0)
    goto LABEL_9;
  if (v2 != -1) {
    uint8 v4 = (v2 & 1) ? 0x80 : 0;
    v2 = kCheckIfBlockWasHit_DATA_00F100[(uint8)(((uint8)blocks_xpos >> 1) + v4) >> 3];
LABEL_9:
    v5 = v2 & 1;
    v3 = (uint8)v2 >> 1;
    if (v5) {
      if (v3 != 3) {
        if (!player_current_power_up)
          v3 = 1;
        goto LABEL_15;
      }
      if (!timer_star_power)
        goto LABEL_14;
    }
    goto LABEL_15;
  }
  v3 = 5;
  if (counter_green_star_block)
LABEL_14:
    v3 = 6;
LABEL_15:
  r5 = v3;
  if (v3 == 5) {
    v3 = 22;
    r7 = 22;
  }
  blocks_xpos &= ~0xf;
  blocks_ypos &= ~0xf;
  if (v3 != 6 || misc_level_tileset_setting != 4)
    goto LABEL_19;
  uint8 v6 = (blocks_ypos >> 6) & 7;
  uint8 v7 = kCheckIfBlockWasHit_DATA_00F0EC[(uint8)blocks_xpos >> 4] | *(&timer_inflate_from_pballoon + v6);
  int8 v8 = *(&timer_inflate_from_pballoon + v6);
  *(&timer_inflate_from_pballoon + v6) = v7;
  if (v7 == 0xFF) {
    r5 = 5;
LABEL_23:
    r7 = 23;
LABEL_19:
    SpawnBounceSprite(r4, r5, r6, r7);
    goto LABEL_20;
  }
  if (!flag_prevent_coin_bonus_game_replay) {
    uint8 v9 = v8 ? 2 : 0;
    if ((counter_global_frames & (v9 ^ 3)) != 0)
      goto LABEL_23;
  }
  io_sound_ch3 = 42;
  r5 = 0;
  SpawnBounceSprite(r4, r5, r6, r7);
  int8 v10 = 7;
  uint8 v11 = *(&timer_inflate_from_pballoon + v6);
  do {
    v5 = v11 & 1;
    v11 >>= 1;
    if (!v5) {
      uint8 v12 = v11;
      blocks_map16_to_generate = 13;
      LOBYTE(blocks_xpos) = kCheckIfBlockWasHit_DATA_00F0F8[(uint8)v10];
      GenerateTile();
      v11 = v12;
    }
  } while (--v10 >= 0);
LABEL_20:;
}

void RunPlayerBlockCode_CheckIfGrabbingThrowBlock(uint8 j) {  // 00f267
  if (j == 46 && (io_controller_press1 & 0x40) != 0 && !(player_riding_yoshi_flag | player_carrying_something_flag2) &&
      (GrabThrowBlockBlock() & 0x80) == 0) {
    blocks_map16_to_generate = 2;
    GenerateTile();
  }
}

void RunPlayerBlockCode_00F28C(uint8 j) {  // 00f28c
  int8 v1 = j - 111;
  if ((uint8)(j - 111) >= 4) {
    RunPlayerBlockCode_00F2C2(j, 1);
    return;
  }
  if (v1 == counter_1up_check_points_collected)
    goto LABEL_6;
  if (v1 + 1 != counter_1up_check_points_collected && counter_1up_check_points_collected < 4) {
    v1 = -1;
LABEL_6:
    counter_1up_check_points_collected = v1 + 1;
    if (v1 == 3) {
      TriggerHidden1up();
      flag_collected1up_checkpoints[ow_level_number_lo >> 3] |= kBitTable_Bank05[ow_level_number_lo & 7];
    }
  }
}

void RunPlayerBlockCode_00F2C2(uint8 j, uint8 a) {  // 00f2c2
  if (j < 6)
    player_collision_var8a |= a;
  else
    RunPlayerBlockCode_00F2C9(j, a);
}

void RunPlayerBlockCode_00F2C9(uint8 j, uint8 a) {  // 00f2c9
  if (j == 56) {
    blocks_map16_to_generate = 2;
    GenerateTile();
    SpawnGlitterEffectForCoin();
    if (g_lunar_magic || lm_var13CD)
      PlayerState00_SetMidpointFlag();
    if (!player_current_power_up)
      player_current_power_up = 1;
    io_sound_ch1 = 5;
  } else {
    if (j != 6) {
      if (j < 7 || j >= 0x1D) {
        RunPlayerBlockCode_00F309(j);
        return;
      }
      a |= 0x80;
    }
    if (a == 1)
      a = 25;
    player_collision_var8b |= a;
    player_collision_var8c = player_hdir_block_touched;
  }
}

void RunPlayerBlockCode_00F309(uint8 j) {  // 00f309
  if (j >= 0x2F || j < 0x2A) {
    if (j != 110)
      return;
    SpawnScoreSpriteAtPlayerPosition(0xF);
    ++unusedram_3up_moons_counter;
    flag_collected_moons[ow_level_number_lo >> 3] |= kBitTable_Bank05[ow_level_number_lo & 7];
    blocks_map16_to_generate = 1;
    goto LABEL_15;
  }
  if (j != 42 || timer_blue_pswitch) {
    if (j != 45) {
      if (j < 0x2D) {
        GiveCoins_OneCoin();
        blocks_map16_to_generate = 1;
LABEL_15:
        GenerateTile();
        SpawnGlitterEffectForCoin();
        return;
      }
      LOBYTE(blocks_ypos) = blocks_ypos - 16;
    }
    RunPlayerBlockCode_00F377();
    if (++counter_yoshi_coins_to_display >= 5)
      flag_collected5_yoshi_coins[ow_level_number_lo >> 3] |= kBitTable_Bank05[ow_level_number_lo & 7];
    io_sound_ch1 = 28;
    GiveCoins_MultipleCoins_NoCoinSound(1);
    blocks_map16_to_generate = 24;
    goto LABEL_15;
  }
}

void RunPlayerBlockCode_00F377() {  // 00f377
  uint8 v1 = 9 + counter_yoshi_coins_collected++;
  SpawnScoreSpriteAtPlayerPosition(v1 < 13 ? v1 : 13);
}

void SpawnScoreSpriteAtPlayerPosition_LakituEntry() {  // 00f388
  SpawnScoreSpriteAtPlayerPosition(0xD);
}

void SpawnScoreSpriteAtPlayerPosition(uint8 a) {  // 00f38a
  uint8 v1 = CheckAvailableScoreSpriteSlot();
  score_spr_spriteid[v1] = a;
  SetHiLo(&score_spr_xpos_hi[v1], &score_spr_xpos_lo[v1], player_xpos);
  SetHiLo(&score_spr_ypos_hi[v1], &score_spr_ypos_lo[v1], player_ypos);
  score_spr_yspeed[v1] = 48;
  score_spr_layer_index[v1] = 0;
}

void RunPlayerBlockCode_CheckIfEnteringHorizontalPipe(uint8 k, uint8 j, uint8 a) {  // 00f3c4
  if (j == 63) {
    if (temp8f) {
      RunPlayerBlockCode_00F43F();
    } else {
      int8 v4 = player_xpos;
      if (a)
        v4 = -player_xpos;
      sub_F40A(a, 5, 2 * (v4 & 0xF) + 32);
    }
  }
}

uint8 RunPlayerBlockCode_00F3E9(uint8 a, uint8 j) {  // 00f3e9
  if ((uint8)(j - 55) >= 2)
    return j;
  j -= 55;
  if ((uint8)(player_xpos_in_block - (1 + kRunPlayerBlockCode_DATA_00F3E3[j])) < 5) {
    uint8 v3 = player_riding_yoshi_flag ? 48 : 32;
    return sub_F40A(a, 6, v3);
  } else {
    return blocks_currently_processed_map16_tile_lo;
  }
}

uint8 sub_F40A(uint8 k, uint8 j, uint8 a) {  // 00f40a
  player_timer_pipe_warping = a;
  int8 v3 = kRunPlayerBlockCode_PIPE_BUTTONS[k] & io_controller_hold1;
  if (v3) {
    flag_sprites_locked = kRunPlayerBlockCode_PIPE_BUTTONS[k] & io_controller_hold1;
    player_facing_direction = v3 & 1;
    player_pipe_action = k;
    int8 v4 = k >> 1;
    if (!v4 && player_carrying_something_flag2) {
      player_facing_direction ^= 1;
      timer_display_player_face_screen_pose = 8;
    }
    yoshi_in_pipe = v4 + 1;
    player_current_state = j;
    DamagePlayer_DisableButtons();
    io_sound_ch1 = 4;
  }
  return blocks_currently_processed_map16_tile_lo;
}

uint8 RunPlayerBlockCode_00F43F() {  // 00f43f
  return blocks_currently_processed_map16_tile_lo;
}

uint8 RunPlayerBlockCode_00F443() {  // 00f443
  return (((uint8)player_xpos + 4) & 0xF) >= 8;
}

PairU16 GetPlayerLevelCollisionMap16ID_WallRun(uint8 k) {  // 00f44d
  uint8 v1 = k;  // moved incr to outside
  blocks_xpos = kGetPlayerLevelCollisionMap16ID_DATA_00E832[(v1 >> 1) - 1] + player_xpos;
  blocks_ypos = kGetPlayerLevelCollisionMap16ID_DATA_00E89C[(v1 >> 1) - 1] + player_ypos;
  PairU16 p = GetPlayerLevelCollisionMap16ID_Entry2(v1);
  return p;
}

static const uint8 kLevelDataLayoutTables_EightBitLo_Horizontal[32] = { 0x0, 0xb0, 0x60, 0x10, 0xc0, 0x70, 0x20, 0xd0, 0x80, 0x30, 0xe0, 0x90, 0x40, 0xf0, 0xa0, 0x50, 
0x0, 0xb0, 0x60, 0x10, 0xc0, 0x70, 0x20, 0xd0, 0x80, 0x30, 0xe0, 0x90, 0x40, 0xf0, 0xa0, 0x50,};

static const uint8 kLevelDataLayoutTables_EightBitLo_Vertical[28] = { 
  0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
  0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};
static const uint8 kLevelDataLayoutTables_EightBitHi_Horizontal[32] = { 0xc8, 0xc9, 0xcb, 0xcd, 0xce, 0xd0, 0xd2, 0xd3, 0xd5, 0xd7, 0xd8, 0xda, 0xdc, 0xdd, 0xdf, 0xe1, 
0xe3, 0xe4, 0xe6, 0xe8, 0xe9, 0xeb, 0xed, 0xee, 0xf0, 0xf2, 0xf3, 0xf5, 0xf7, 0xf8, 0xfa, 0xfc,};

static const uint8 kLevelDataLayoutTables_EightBitHi_Vertical[28] = { 0xc8, 0xca, 0xcc, 0xce, 0xd0, 0xd2, 0xd4, 0xd6, 0xd8, 0xda, 0xdc, 0xde, 0xe0, 0xe2,
0xe4, 0xe6, 0xe8, 0xea, 0xec, 0xee, 0xf0, 0xf2, 0xf4, 0xf6, 0xf8, 0xfa, 0xfc, 0xfe,};


uint16 GetLevelLayoutPtr_Vertical(int i) {
  assert(i < 28);
  return PAIR16(kLevelDataLayoutTables_EightBitHi_Vertical[i], kLevelDataLayoutTables_EightBitLo_Vertical[i]);
}

uint16 GetLevelLayoutPtr_Horizontal(int i) {
  if (i >= 32)
    printf("WARNING: GetLevelLayoutPtr_Horizontal: Reading invalid slot %d\n", i);
  if (HAS_LM_FEATURE(kLmFeature_LoadLevel))
    return PAIR16(L1_Screen_8bit_Hi[i], L1_Screen_8bit_Lo[i]);
  else
    return PAIR16(kLevelDataLayoutTables_EightBitHi_Horizontal[i], kLevelDataLayoutTables_EightBitLo_Horizontal[i]);
}

PairU16 GetPlayerLevelCollisionMap16ID_Entry2(uint8 k) {  // 00f465
  uint16 r0w;
  uint16 level_height = g_lunar_magic ? lm_level_height : 0x1b0;

  misc_color_of_palace_switch_pressed2 = 0;
  if ((temp8e & 0x80) != 0) {
    if (temp8e & 0x7f) {
      if (HIBYTE(blocks_xpos) >= 2 || HIBYTE(blocks_ypos) >= 0xE)
        goto default_return;
      r0w = GetLevelLayoutPtr_Vertical(HIBYTE(blocks_ypos) + 14) + (blocks_ypos & 0xF0 | ((uint8)blocks_xpos >> 4) | HIBYTE(blocks_xpos) << 8);
    } else if (blocks_ypos < level_height) {
      if (HIBYTE(blocks_xpos) >= 0x10)
        goto default_return;
      r0w = GetLevelLayoutPtr_Horizontal(HIBYTE(blocks_xpos) + 16) + (blocks_ypos & 0xF0 | ((uint8)blocks_xpos >> 4) | HIBYTE(blocks_ypos) << 8);
    } else {
      goto default_return;
    }
  } else {
    if (temp8e) {
      if (HIBYTE(blocks_xpos) >= 2 || HIBYTE(blocks_ypos) >= misc_screens_in_lvl)
        goto default_return;
      r0w = GetLevelLayoutPtr_Vertical(HIBYTE(blocks_ypos)) + (blocks_ypos & 0xF0 | ((uint8)blocks_xpos >> 4) | HIBYTE(blocks_xpos) << 8);
    } else {
      if (blocks_ypos >= level_height || HIBYTE(blocks_xpos) >= misc_screens_in_lvl)
        goto default_return;
      r0w = GetLevelLayoutPtr_Horizontal(HIBYTE(blocks_xpos)) + (blocks_ypos & 0xF0 | ((uint8)blocks_xpos >> 4) | HIBYTE(blocks_ypos) << 8);
    }
  }
  blocks_currently_processed_map16_tile_lo = g_ram[r0w];
  uint8 v7 = LmHook_ModifyMap16IDForSpecialBlocks(g_ram[0x10000 + r0w]);
  return MakePairU16_AY(v7, blocks_currently_processed_map16_tile_lo);

default_return:
  if (g_lunar_magic)
    blocks_currently_processed_map16_tile_lo = 0x25;
  return MakePairU16_AY(0, 0x25);
}

uint8 ModifyMap16IDForSpecialBlocks(uint8 a) {  // 00f545
  if (!a) {
    if (blocks_currently_processed_map16_tile_lo == 41) {
      if (timer_blue_pswitch)
        return blocks_currently_processed_map16_tile_lo = 36;
    } else if (blocks_currently_processed_map16_tile_lo == 43) {
      if (timer_blue_pswitch)
        return blocks_currently_processed_map16_tile_lo = 50;
    } else if ((uint8)(blocks_currently_processed_map16_tile_lo + 20) < 0x10) {
      misc_color_of_palace_switch_pressed2 = blocks_currently_processed_map16_tile_lo + 21;
      return blocks_currently_processed_map16_tile_lo = 50;
    }
    return 0;
  }
  if (blocks_currently_processed_map16_tile_lo == 50) {
    if (!timer_blue_pswitch)
      return a;
    blocks_currently_processed_map16_tile_lo = 43;
    return 0;
  }
  if (blocks_currently_processed_map16_tile_lo == 47 && timer_silver_pswitch) {
    blocks_currently_processed_map16_tile_lo = 43;
    return 0;
  }
  return a;
}

void PlayerState00_CheckPlayerPitFall() {  // 00f595
  if (!sign16(mirror_current_layer1_ypos - 128 - player_ypos))
    player_ypos = mirror_current_layer1_ypos - 128;
  if ((int8)(HIBYTE(player_on_screen_pos_y) - 1) >= 0) {
    if (in_yoshi_wings_bonus_area)
      PlayerState00_00C95B();
    else if (!Coop_Falling())
      DamagePlayer_PitFall();
  }
}

void DamagePlayer_Hurt() {  // 00f5b7
  if (!player_current_state && !(timer_end_level | (uint8)(timer_star_power | timer_player_hurt))) {
    counter_pink_berry_cloud_coins = 0;
    if (player_wall_walk_status)
      RunPlayerBlockCode_00EB48(player_wall_walk_status & 1);
    if (player_current_power_up) {
      if (player_current_power_up == 2 && player_cape_flying_phase) {
        io_sound_ch1 = 15;
        player_spin_jump_flag = 1;
        timer_player_hurt = 48;
        DamagePlayer_00F622();
      } else {
        io_sound_ch1 = 4;
        DropReservedItem();
        player_current_state = 1;
        player_current_power_up = 0;
        DamagePlayer_SetHurtAnimationTimer(0x2F);
      }
    } else {
      DamagePlayer_Kill();
    }
  }
}

void DamagePlayer_Kill() {  // 00f606
  player_yspeed = -112;
  DamagePlayer_PitFall();
}

void DamagePlayer_PitFall() {  // 00f60a
  if (Coop_Down()) return;
  io_music_ch1 = 9;
  misc_music_register_backup = -1;
  player_current_state = 9;
  player_spin_jump_flag = 0;
  DamagePlayer_SetHurtAnimationTimer(0x30);
}

void DamagePlayer_SetHurtAnimationTimer(uint8 a) {  // 00f61d
  player_anim_timer = a;
  flag_sprites_locked = a;
  DamagePlayer_00F622();
}

void DamagePlayer_00F622() {  // 00f622
  player_cape_flying_phase = 0;
  unusedram_7e188a = 0;
}

void DamagePlayer_KillAndDisableButtons() {  // 00f629
  DamagePlayer_Kill();
  DamagePlayer_DisableButtons();
}

void DamagePlayer_DisableButtons() {  // 00f62d
  io_controller_hold1 = 0;
  io_controller_press1 = 0;
  io_controller_hold2 = 0;
  io_controller_press2 = 0;
}

void PlayerGFXRt_00F636(uint8 r10, uint8 r11, uint8 r12, uint8 r13) {  // 00f636
  uint16 t = (r10 & 0xf7) << 6 | ((r10 & 0x8) ? 0x4000 : 0);
  *(uint16 *)graphics_dynamic_sprite_pointers_top_lo = t + 0x2000;
  *(uint16 *)graphics_dynamic_sprite_pointers_bottom_lo = t + 0x2200;

  t = (r11 & 0xf7) << 6 | ((r11 & 0x8) ? 0x4000 : 0);
  *(uint16 *)&graphics_dynamic_sprite_pointers_top_lo[2] = t + 0x2000;
  *(uint16 *)&graphics_dynamic_sprite_pointers_bottom_lo[2] = t + 0x2200;

  t = 32 * r12;
  *(uint16 *)&graphics_dynamic_sprite_pointers_top_lo[4] = t + 0x2000;
  *(uint16 *)&graphics_dynamic_sprite_pointers_bottom_lo[4] = t + 0x2200;

  graphics_dynamic_sprite_tile7 = 32 * r13 + 0x2000;
  player_number_of_tiles_to_update = 10;
}

void HandleStandardLevelCameraScroll() {  // 00f6db
  if (g_lunar_magic)
    LmHook_HandleStandardLevelCameraScroll();

  camera_pos_for_scroll[0] = player_relative_position_needed_to_scroll_screen - 12;
  camera_pos_for_scroll[1] = player_relative_position_needed_to_scroll_screen - 12 + 24;
  PointU16 *pt = get_PointU16(misc_layer1_pos, 0);
  mirror_current_layer1_xpos = pt->x;
  mirror_current_layer1_ypos = pt->y;
  mirror_current_layer2_xpos = pt[1].x;
  mirror_current_layer2_ypos = pt[1].y;
  if (misc_level_layout_flags & 1) {
    HandleStandardLevelCameraScroll_00F7F4((camera_last_screen_vert - 1) << 8);
    if (flag_layer1_horiz_scroll_level_setting) {
      uint8 v7 = 0;
      uint16 r0w = player_xpos - mirror_current_layer1_xpos;
      if ((int16)(r0w - player_relative_position_needed_to_scroll_screen) >= 0)
        v7 = 2;
      uint16 r2w = r0w - camera_pos_for_scroll[v7 >> 1];
      if ((r2w != 0 || !g_lunar_magic) && ((kHandleStandardLevelCameraScroll_DATA_00F6A3[v7 >> 1] ^ r2w) & 0x8000) != 0) {
        r2w = HandleStandardLevelCameraScroll_00F8AB(r2w);
        uint16 v8 = mirror_current_layer1_xpos + r2w;
        if ((int16)v8 < 0)
          v8 = 0;
        if (!sign16(v8 - 257))
          v8 = 256;
        mirror_current_layer1_xpos = v8;
      }
    }
  } else {
    HandleStandardLevelCameraScroll_00F7F4(g_lunar_magic ? LmHook_HandleStandardLevelCameraScrollD() : 0xc0);
    if (flag_layer1_horiz_scroll_level_setting) {
      uint16 r0w = player_xpos - mirror_current_layer1_xpos;
      uint8 v1 = ((int16)(r0w - player_relative_position_needed_to_scroll_screen) < 0) ? 0 : 2;
      camera_layer1_scrolling_direction = v1;
      camera_layer2_scrolling_direction = v1;
      int16 v2 = r0w - camera_pos_for_scroll[v1 >> 1];
      if (v2) {
        uint16 r2w = player_xpos - mirror_current_layer1_xpos - camera_pos_for_scroll[v1 >> 1];
        if (((kHandleStandardLevelCameraScroll_DATA_00F6A3[v1 >> 1] ^ v2) & 0x8000) != 0) {
          r2w = HandleStandardLevelCameraScroll_00F8AB(r2w);
          uint16 v3 = mirror_current_layer1_xpos + r2w;
          if ((int16)(mirror_current_layer1_xpos + r2w) < 0)
            v3 = 0;
          mirror_current_layer1_xpos = v3;
          int16 v5 = (camera_last_screen_horiz - 1) << 8;
          if (v5 < 0)
            v5 = 128;
          if (sign16(v5 - mirror_current_layer1_xpos))
            mirror_current_layer1_xpos = v5;
        }
      }
    }
  }
  if (g_lunar_magic) {
    LmHook_HandleStandardLevelCameraScrollB();
  } else {
    if (flag_layer2_horiz_scroll_level_setting) {
      uint16 v9 = mirror_current_layer1_xpos;
      if (flag_layer2_horiz_scroll_level_setting != 1)
        v9 >>= 1;
      mirror_current_layer2_xpos = v9;
    }
    if (flag_layer2_vert_scroll_level_setting) {
      uint16 v10 = mirror_current_layer1_ypos;
      if (flag_layer2_vert_scroll_level_setting != 1)
        v10 = (flag_layer2_vert_scroll_level_setting != 2) ? v10 >> 5 : v10 >> 1;
      mirror_current_layer2_ypos = camera_layer2_ypos_relative_to_layer1 + v10;
    }
  }
  misc_layer1_xdisp = mirror_current_layer1_xpos - LOBYTE(pt->x);
  misc_layer1_ydisp = mirror_current_layer1_ypos - LOBYTE(pt->y);
  misc_layer2_xdisp = mirror_current_layer2_xpos - LOBYTE(pt[1].x);
  misc_layer2_ydisp = mirror_current_layer2_ypos - LOBYTE(pt[1].y);
  if (g_lunar_magic) {
    LmHook_HandleStandardLevelCameraScrollC();
  } else {
    for (uint8 i = 7; (i & 0x80) == 0; --i)
      LOBYTE(get_PointU16(misc_layer1_pos, i)->x) = *((uint8 *)&mirror_current_layer1_xpos + i);
  }
}

void HandleStandardLevelCameraScroll_00F7F4(uint16 a) {  // 00f7f4
  uint16 v7;

  if (flag_layer1_vert_scroll_level_setting) {
    uint16 r4w = a;
    uint8 v1 = 0;
    uint16 r0w = player_ypos - mirror_current_layer1_ypos;
    if (!sign16(player_ypos - mirror_current_layer1_ypos - 112))
      v1 = 2;
    camera_layer1_scrolling_direction = v1;
    camera_layer2_scrolling_direction = v1;
    int v2 = v1 >> 1;
    uint16 r2w = player_ypos - mirror_current_layer1_ypos - kHandleStandardLevelCameraScroll_DATA_00F69F[v2];
    if (((kHandleStandardLevelCameraScroll_DATA_00F6A3[v2] ^ r2w) & 0x8000) == 0) {
      v1 = 2;
      r2w = 0;
    }
    if ((r2w & 0x8000) != 0) {
      uint8 v3 = player_wall_walk_status;
      if (player_wall_walk_status < 6)
        v3 = camera_bounce_off_spring_flag | flag_player_in_lakitus_cloud | timer_inflate_from_pballoon | player_climbing_flag |
             timer_wait_before_cape_flight_begins | (flag_display_yoshis_wings >> 1);
      uint8 v4 = v3;
      if (v3 || player_riding_yoshi_flag && (v4 = yoshi_yoshi_has_wings, yoshi_yoshi_has_wings >= 2) ||
          player_swimming_flag && (v4 = player_in_air_flag) != 0 ||
          flag_layer1_vert_scroll_level_setting != 1 && (v4 = flag_enable_vert_scroll) == 0) {
        flag_enable_vert_scroll = v4;
        if (!v4) {
          if (g_lunar_magic) {
            v7 = LmHook_HandleStandardLevelCameraScrollG(r2w, r4w);
            goto get_out;
          }
          v1 = 4;
        }
      } else if (!flag_scroll_up_to_player) {
        if (player_in_air_flag)
          return;
        ++*(uint16 *)&flag_scroll_up_to_player;
      }
    } else {
      flag_scroll_up_to_player = 0;
    }
    int v5 = v1 >> 1;
    uint16 v6 = r2w;
    uint16 t = (v6 - kHandleStandardLevelCameraScroll_DATA_00F6A7[v5]) ^ kHandleStandardLevelCameraScroll_DATA_00F6A7[v5];
    if (!sign16(t))
      v6 = kHandleStandardLevelCameraScroll_DATA_00F6A7[v5];
    v7 = mirror_current_layer1_ypos + v6;
    if ((int16)(v7 - kHandleStandardLevelCameraScroll_DATA_00F6AD[v5]) < 0)
      v7 = kHandleStandardLevelCameraScroll_DATA_00F6AD[v5];

get_out:
    mirror_current_layer1_ypos = v7;
    if (sign16(r4w - v7)) {
      mirror_current_layer1_ypos = r4w;
      *(uint16 *)&flag_enable_vert_scroll = 0;
    }
  }
}

uint16 HandleStandardLevelCameraScroll_00F8AB(uint16 r2w) {  // 00f8ab
  if (!flag_lrscroll_flag) {
    uint8 v0 = 8;
    int v1 = player_facing_directionx2 >> 1;
    if ((int16)(player_relative_position_needed_to_scroll_screen - kHandleStandardLevelCameraScroll_DATA_00F6B3[v1]) < 0)
      v0 = 10;
    int v2 = v0 >> 1;
    if (((r2w ^ kHandleStandardLevelCameraScroll_DATA_00F6BF[v2]) & 0x8000) != 0 &&
        ((r2w ^ kHandleStandardLevelCameraScroll_DATA_00F6BF[v1]) & 0x8000) != 0) {
      if ((uint16)(kHandleStandardLevelCameraScroll_DATA_00F6CB[v2 + 2] + r2w)) {
        r2w += kHandleStandardLevelCameraScroll_DATA_00F6CB[v2 + 2];
        camera_lrscroll_move_flag = v0;
      }
    }
  }
  // A partner respawn can move the midpoint by hundreds of pixels.
  // The level streamer can refresh only one column per step.
  if (Coop_Active()) {
    if ((int16)r2w > 6) return 6;
    if ((int16)r2w < -6) return (uint16)-6;
  }
  return r2w;
}

void PlayerState00_00F8F2() {  // 00f8f2
  ResetPlayerLevelCollisionRAM();
  if ((misc_nmito_use_flag & 0x40) != 0) {
    HandlePlayerLevelCollision();
    uint8 v0 = misc_currently_active_boss;
    if ((player_yspeed & 0x80) != 0 && (int16)(player_ypos - kPlayerState00_DATA_00F8E8[v0]) < 0) {
      player_ypos = kPlayerState00_DATA_00F8E8[v0];
      player_yspeed = 0;
      io_sound_ch1 = 1;
    }
    if (kPlayerState00_DATA_00F8E8[misc_currently_active_boss] == 42) {
      uint8 v1 = 0;
      int16 t = spr_table160e[9] + 1 - player_xpos;
      if (t > 0) {
        t = player_xpos + 15 - spr_table1534[9];
        v1 = 1;
      }
      HandlePlayerLevelColl_00E9C8(v1, t < 0);
    }
  } else {
    if (!(player_yspeed & 0x80)) {
      CheckPlatformCollRet cpcr = CheckTiltingPlatformCollision(player_xpos + 8, player_ypos + 32);
      if (cpcr.retval) {
        if (player_in_air_flag) {
          player_on_tilting_platform_xpos = cpcr.pt.x & 0xff;
          player_on_tilting_platform_ypos = cpcr.pt.y & 0xf0;
          PlayerState00_00F9C9(player_on_tilting_platform_xpos, player_on_tilting_platform_ypos, cpcr.pt);
        }
        uint8 v2 = kPlayerState00_DATA_00F8DF[(uint8)(misc_m7_rotation + 72) >> 4];
        temp8e = 0x80;
        RunPlayerBlockCode_00EEE1(v2);
      } else {
        RunPlayerBlockCode_00EE1D();
      }
    }
    if ((int16)(player_on_screen_pos_y - 174) >= 0)
      DamagePlayer_KillAndDisableButtons();
    HandlePlayerLevelColl_00E98C();
  }
}

void PlayerState00_00F9C9(uint16 temp14b4, uint16 temp14b6, PointU16 pt) {  // 00f9c9
  uint16 v0 = misc_m7_rotation;
  misc_m7_rotation = -misc_m7_rotation;
  CheckPlatformCollRet ret = CheckTiltingPlatformCollision(temp14b4, temp14b6);
  if (ret.out_of_bounds)
    ret.pt = pt;
  misc_m7_rotation = v0;
  player_xpos = (uint8)ret.pt.x - 8;
  player_ypos = (uint8)ret.pt.y - 32;
}

uint8 CheckWhatSlopeSpriteIsOn(uint8 a, uint8 r10, uint8 r12, uint8 *slope_type) {  // 00fa19
  R5_slopeptr.addr = 0xe632;
  const uint8 *slope_steepness = GetSlopeSteepness();
  uint8 r8 = slope_steepness[(uint8)(a - 110)];
  *slope_type = r8;
  uint8 r1 = 16 * r8;
  if (__CFSHL__(8 * r8, 1))
    R5_slopeptr.addr = 0xe732;
  return r1 | r10 & 0xF;
}

void RunPlayerBlockCode_SpawnFlatPalaceSwitch() {  // 00fa45
  timer_shake_layer1 = 32;
  spr_spriteid[2] = 96;
  spr_current_status[2] = 8;
  SetSprXPos(2, blocks_xpos & ~0xf);
  SetSprYPos(2, (blocks_ypos & ~0xf) + 16);
  InitializeNormalSpriteRAMTables(2);
  spr_decrementing_table1540[2] = 95;
}

void Spr07B_GoalTape_TriggerGoalTape() {  // 00fa80
  timer_inflate_from_pballoon = 0;
  timer_player_has_pballoon = 0;
  timer_respawn_sprite = 0;
  gen_spr_spriteid = 0;
  counter_current_silver_coins = 0;
  for (uint8 i = 11; (i & 0x80) == 0; --i) {
    if (spr_current_status[i] >= 8) {
      if (spr_current_status[i] == 11) {
        Spr07B_GoalTape_LvlEndPowerUp(i);
      } else if (spr_spriteid[i] != 123 && spr_yoffscreen_flag[i] | spr_xoffscreen_flag[i] || (spr_property_bits1686[i] & 0x20) != 0) {
        if ((spr_property_bits190f[i] & 2) == 0)
          spr_current_status[i] = 0;
      } else {
        spr_decrementing_table1540[i] = 16;
        spr_current_status[i] = 6;
      }
    }
  }
  for (int8 j = 7; j >= 0; --j)
    ext_spr_spriteid[(uint8)j] = 0;
}

void Spr07B_GoalTape_LvlEndPowerUp(uint8 j) {  // 00fb00
  uint8 v1 = player_current_power_up;
  if (timer_star_power)
    v1 = 4;
  if (player_riding_yoshi_flag)
    v1 = 5;
  uint8 v2 = spr_spriteid[j];
  switch (v2) {
  case 0x2F:
  case 0x3E: goto LABEL_11;
  case 0x80:
LABEL_10:
    v1 += 7;
LABEL_11:
    v1 += 7;
    break;
  case 0x2D: v1 += 7; goto LABEL_10;
  }
  uint8 v3 = kSpr07B_GoalTape_DATA_00FADF[v1];
  if (v3 == kSpr07B_GoalTape_DATA_00FAFB[player_current_item_box])
    v3 = 120;
  uint8 r15 = 0;
  if (v3 >= 0xE0) {
    r15 = v3 & 0xF;
    v3 = 120;
  }
  spr_spriteid[j] = v3;
  if (v3 == 118)
    ++unusedram_got_invincible_star_from_goal;
  InitializeNormalSpriteRAMTables(j);
  spr_table1594[j] = r15;
  spr_current_status[j] = 12;
  spr_yspeed[j] = -48;
  spr_xspeed[j] = 5;
  spr_decrementing_table154c[j] = 32;
  io_sound_ch1 = 12;
  uint8 v4 = 3;
  while (smoke_spr_spriteid[v4]) {
    if ((--v4 & 0x80) != 0)
      return;
  }
  smoke_spr_spriteid[v4] = 1;
  smoke_spr_ypos_lo[v4] = spr_ypos_lo[j];
  smoke_spr_xpos_lo[v4] = spr_xpos_lo[j];
  smoke_spr_timer[v4] = 27;
}

void SprStatus06_GoalCoins(uint8 k) {  // 00fbb4
  AddSprXPos(k, (int8)misc_layer1_xdisp);
  uint8 v3 = spr_decrementing_table1540[k];
  if (v3) {
    if (v3 == 1)
      spr_yspeed[k] = -48;
    spr_table15f6[k] = 4;
    GenericGFXRtDraw1Tile16x16(k);
    get_OamEnt(oam_buf, spr_oamindex[k])[64].charnum = kSprStatus06_GoalCoins_SmokeTiles[spr_decrementing_table1540[k] >> 2];
  } else {
    ++spr_table1570[k];
    UpdateNormalSpritePosition_Y(k);
    spr_yspeed[k] += 2;
    if (!sign8(spr_yspeed[k] - 32)) {
      GiveCoins_OneCoin();
      uint8 v4 = counter_current_silver_coins;
      if (counter_current_silver_coins >= 0xD)
        v4 = 13;
      GivePoints(k, v4);
      counter_current_silver_coins += 2;
      spr_current_status[k] = 0;
    }
    PowerUpAndItemGFXRt_DrawCoinSprite(k);
  }
}

void UnusedYoshiRelatedRoutine() {  // 00fc23
  uint8 j = 11;
  while (spr_current_status[j] != 8 || spr_spriteid[j] != 53) {
    if ((--j & 0x80) != 0) {
      yoshi_carry_over_levels_flag = 0;
      return;
    }
  }
  yoshi_carry_over_levels_flag = 1;
  yoshi_yoshi_has_wings = 0;
  spr_table15f6[j] = spr_table15f6[j] & 0xF1 | 0xA;
  if (!player_riding_yoshi_flag) {
    SetSprXPos(j, mirror_current_layer1_xpos - 16);
    SetSprYPos(j, player_ypos);
    spr_table00c2[j] = 3;
    spr_table157c[j] = 0;
    spr_xspeed[j] = 16;
  }
}

void SpawnMountedYoshiOnLevelLoad() {  // 00fc7a
  io_sound_ch2 = 2;
  uint8 j = 0;
  if (!flag_disable_bonus_game_sprite) {
    j = 5;
    if (sprites_sprite_memory_setting != 10) {
      j = FindFreeNormalSpriteSlot_HighPriority();
      if ((j & 0x80) != 0)
        j = 3;
    }
  }
  spr_current_status[j] = 8;
  spr_spriteid[j] = 53;
  SetSprXPos(j, player_xpos);
  player_ypos -= 16;
  SetSprYPos(j, player_ypos);
  InitializeNormalSpriteRAMTables(j);
  spr_decrementing_table1fe2[j] = 4;
  spr_table15f6[j] = yoshi_current_yoshi_color;
  if (in_yoshi_wings_bonus_area)
    spr_table15f6[j] = 6;
  ++player_riding_yoshi_flag;
  ++spr_table00c2[j];
  spr_table157c[j] = player_facing_direction ^ 1;
  --spr_table160e[j];
  sprites_yoshi_slot_index = j + 1;
  yoshi_stray_yoshi_flag = j + 1;
}

void ClearOutNormalSpriteSlots() {  // 00fcec
  for (int8 i = 11; i >= 0; --i)
    spr_current_status[(uint8)i] = 0;
}

void Spr029_KoopaKids_Init_SetPosition(uint8 k) {  // 00fcf5
  SetSprXPos(k, 160);
  SetSprYPos(k, 0);
}

void SpawnPlayerBreathBubble() {  // 00fd08
  uint8 v3;
  uint8 v0 = 63;
  if ((io_controller_hold1 & 0x83) == 0)
    v0 = 127;
  if (!(flag_sprites_locked | (uint8)(counter_local_frames & v0))) {
    uint8 v1 = 7;
    while (ext_spr_spriteid[v1]) {
      if ((--v1 & 0x80) != 0)
        return;
    }
    ext_spr_spriteid[v1] = 18;
    SetHiLo(&ext_spr_xpos_hi[v1], &ext_spr_xpos_lo[v1],
        player_xpos + kSpawnPlayerBreathBubble_xlo[player_facing_direction]);
    if (!player_current_power_up || (v3 = 4, player_ducking_flag))
      v3 = 12;
    SetHiLo(&ext_spr_ypos_hi[v1], &ext_spr_ypos_lo[v1], player_ypos + v3);
    ext_spr_decrementing_table176f[v1] = 0;
  }
}

void SpawnGlitterEffectForCoin() {  // 00fd5a
  if (!(HIBYTE(player_on_screen_pos_y) | HIBYTE(player_on_screen_pos_x))) {
    uint8 v0 = 3;
    while (smoke_spr_spriteid[v0]) {
      if ((--v0 & 0x80) != 0)
        return;
    }
    smoke_spr_spriteid[v0] = 5;
    smoke_spr_xpos_lo[v0] = blocks_xpos & 0xF0;
    smoke_spr_ypos_lo[v0] = blocks_ypos & 0xF0;
    if ((uint8)misc_current_layer_being_processed) {
      smoke_spr_xpos_lo[v0] = (blocks_xpos - misc_second_level_layer_xpos) & 0xF0;
      smoke_spr_ypos_lo[v0] = (blocks_ypos - misc_second_level_layer_ypos) & 0xF0;
    }
    smoke_spr_timer[v0] = 16;
  }
}

void SpawnPlayerWaterSplashAndBubbles() {  // 00fda5
  uint8 j = 0;
  if (player_in_air_flag) {
    j = 11;
    while (mextspr_spriteid[j]) {
      if ((--j & 0x80) != 0)
        goto LABEL_5;
    }
  } else {
LABEL_5:
    j++;
  }
  uint8 v1 = player_current_power_up != 0;
  if (player_riding_yoshi_flag)
    v1 += 2;
  uint16 ypos = player_ypos + PAIR16(kSpawnPlayerWaterSplashAndBubbles_YHi[v1], kSpawnPlayerWaterSplashAndBubbles_YLo[v1]);
  SetHiLo(&mextspr_ypos_hi[j], &mextspr_ypos_lo[j], (ypos & ~0xf) + 3);
  SetHiLo(&mextspr_xpos_hi[j], &mextspr_xpos_lo[j], player_xpos);
  mextspr_spriteid[j] = 7;
  mextspr_timer[j] = 0;
  if ((player_yspeed & 0x80) == 0) {
    player_yspeed = 0;
    if (player_in_air_flag)
      player_xspeed = 0;
    uint8 v5 = player_current_power_up ? 3 : 2;
    do {
      if (!ext_spr_spriteid[v5]) {
        ext_spr_spriteid[v5] = 18;
        ext_spr_table1765[v5] = 8 * v5 + 0xf7;
        SetHiLo(&ext_spr_ypos_hi[v5], &ext_spr_ypos_lo[v5], player_ypos + kSpawnPlayerWaterSplashAndBubbles_Bubble_YLo[v5]);
        SetHiLo(&ext_spr_xpos_hi[v5], &ext_spr_xpos_lo[v5], player_xpos + kSpawnPlayerWaterSplashAndBubbles_Bubble_XLo[v5]);
        ext_spr_decrementing_table176f[v5] = 0;
      }
    } while ((--v5 & 0x80) == 0);
  }
}

void SpawnPlayerTurnAroundSmoke() {  // 00fe4a
  if (!(flag_sprites_locked | HIBYTE(player_on_screen_pos_y) | HIBYTE(player_on_screen_pos_x) | player_in_air_flag |
        counter_global_frames & 3) &&
      ((io_controller_hold1 & 4) == 0 || (uint8)(player_xspeed + 8) >= 0x10)) {
    uint8 v0 = 3;
    while (smoke_spr_spriteid[v0]) {
      if (!--v0)
        return;
    }
    SpawnPlayerTurnAroundSmoke_00FE72(v0);
  }
}

void SpawnPlayerTurnAroundSmoke_00FE72(uint8 j) {  // 00fe72
  smoke_spr_spriteid[j] = 3;
  smoke_spr_xpos_lo[j] = player_xpos + 4;
  smoke_spr_ypos_lo[j] = player_ypos + 26 + (player_riding_yoshi_flag ? 16 : 0);
  smoke_spr_timer[j] = 19;
}

void SpawnPlayerFireball() {  // 00fea8
  uint8 v0 = 9;
  while (ext_spr_spriteid[v0]) {
    if (--v0 == 7)
      return;
  }
  io_sound_ch3 = 6;
  timer_display_player_shoot_fireball_pose = 10;
  ext_spr_spriteid[v0] = 5;
  ext_spr_yspeed[v0] = 48;
  uint8 dir = player_facing_direction;
  ext_spr_xspeed[v0] = kSpawnPlayerFireball_InitialXSpeed[dir];
  if (player_riding_yoshi_flag)
    dir += yoshi_ducking_flag ? 4 : 2;
  SetHiLo(&ext_spr_xpos_hi[v0], &ext_spr_xpos_lo[v0], player_xpos + PAIR16(kSpawnPlayerFireball_xhi[dir], kSpawnPlayerFireball_xlo[dir]));
  SetHiLo(&ext_spr_ypos_hi[v0], &ext_spr_ypos_lo[v0], player_ypos + kSpawnPlayerFireball_ylo[dir]);
  ext_spr_table1779[v0] = player_current_layer_priority;
}

void Spr088_WingedCage_SyncPlayerPosToLayer1() {  // 00ff07
  player_xpos += (int8)misc_layer1_xdisp;
  player_ypos -= (int8)misc_layer1_ydisp;
}

void Spr088_WingedCage_SyncLayer3ScrollToLayer1(uint8 k) {  // 00ff32
  uint16 v1 = GetSprXPos(k);
  mirror_layer3_xpos = 48 - (v1 - mirror_current_layer1_xpos);
  v1 = GetSprYPos(k);
  mirror_layer3_ypos = 256 - (v1 - mirror_current_layer1_ypos);
}

void Spr089_Layer3Smasher_UpdatePos(uint8 k) {  // 00ff61
  uint16 v1 = GetSprXPos(k);
  if (sign16(v1 + 256) || !sign16(v1 - 256))
    v1 = 256;
  mirror_layer3_xpos = v1;
  uint16 v2 = GetSprYPos(k);
  mirror_layer3_ypos = shaking_layer1_disp_y + 160 - v2;
}


