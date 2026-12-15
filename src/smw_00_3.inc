void SetPlayerPose() {  // 00ceb1
  if (timer_cape_flap_animation)
    goto LABEL_26;
  uint8 v0 = player_cape_image;
  uint8 v1;
  if (player_in_air_flag) {
    v1 = 4;
    if ((player_yspeed & 0x80) == 0) {
      v0 = player_cape_image + 1;
      if ((uint8)(player_cape_image + 1) >= 5) {
        if (v0 >= 0xB)
          v0 = 7;
      } else {
        v0 = 5;
      }
      goto LABEL_23;
    }
    if (player_in_air_flag != 12 && !player_swimming_flag)
      goto LABEL_13;
LABEL_19:
    v0 = player_cape_image + 1;
    if ((uint8)(player_cape_image + 1) < 3)
      v0 = 5;
    if (v0 >= 7)
      v0 = 3;
    goto LABEL_23;
  }
  uint8 v2 = player_xspeed;
  if (player_xspeed) {
    if ((player_xspeed & 0x80) != 0)
      v2 = -player_xspeed;
    v1 = kSetPlayerPose_AnimationSpeedTable[v2 >> 3];
    goto LABEL_19;
  }
  v1 = 8;
LABEL_13:
  if (player_cape_image) {
    v0 = player_cape_image - 1;
    if ((uint8)(player_cape_image - 1) >= 3)
      v0 = 2;
  }
LABEL_23:
  player_cape_image = v0;
  uint8 v3 = v1;
  if (player_swimming_flag)
    v3 = 2 * v1;
  timer_cape_flap_animation = v3;
LABEL_26:
  if (!(timer_active_cape_spin | player_spin_jump_flag)) {
    uint8 v7 = player_sliding_on_ground;
    if (player_sliding_on_ground) {
      if ((player_sliding_on_ground & 0x80) != 0)
        v7 = kSetPlayerPose_DATA_00CE7F[player_facing_direction | (player_slope_player_is_on1 >> 2)];
      goto LABEL_57;
    }
    v7 = 60;
    if (player_carrying_something_flag2)
      v7 = 29;
    if (player_ducking_flag)
      goto LABEL_57;
    if (timer_display_player_shoot_fireball_pose) {
      v7 = 63;
      if (player_in_air_flag)
        v7 = 22;
      goto LABEL_57;
    }
    v7 = 14;
    if (!timer_display_player_kicking_pose) {
      v7 = 29;
      if (!timer_display_player_pick_up_pose) {
        v7 = 15;
        if (!timer_display_player_face_screen_pose) {
          if (flag_player_in_lakitus_cloud) {
            SetPlayerPose_Entry3(0);
            return;
          }
          v7 = player_in_air_flag;
          if (player_in_air_flag) {
            if (!timer_show_running_frames_before_take_off) {
              if (player_cape_flying_phase)
                v7 = kSetPlayerPose_DATA_00CE79[player_cape_flying_phase - 1];
              if (player_carrying_something_flag2) {
                SetPlayerPose_Entry4(9);
                return;
              }
              goto LABEL_57;
            }
LABEL_58:
            SetPlayerPose_Entry2();
            return;
          }
          v7 = player_turning_around_flag;
          if (!player_turning_around_flag)
            goto LABEL_58;
        }
      }
    }
LABEL_57:
    SetPlayerPose_Entry4(v7);
    return;
  }
  player_ducking_flag = 0;
  uint8 v4 = counter_local_frames & 6;
  uint8 v5 = counter_local_frames & 6;
  if (player_in_air_flag && (player_yspeed & 0x80) == 0)
    ++v5;
  player_cape_image = kSetPlayerPose_DATA_00CEA9[v5];
  if (player_current_power_up)
    ++v4;
  uint8 v6 = kSetPlayerPose_DATA_00CEA1[v4];
  player_facing_direction = v6;
  if (player_current_power_up == 2)
    InitializeCapeSwingOrNetPunch(v6);
  SetPlayerPose_Entry4(kSetPlayerPose_DATA_00CE99[v4]);
}

void SetPlayerPose_Entry2() {  // 00cfbc
  if ((player_xspeed & 0x80) != 0)
    SetPlayerPose_Entry3(-player_xspeed);
  else
    SetPlayerPose_Entry3(player_xspeed);
}

void SetPlayerPose_Entry3(uint8 a) {  // 00cfc3
  uint8 v2, v3;
  if (!a) {
    v2 = 0;
    if ((io_controller_hold1 & 8) != 0)
      player_override_walking_frames = 3;
LABEL_11:
    v3 = v2;
    goto LABEL_12;
  }
  if (flag_ice_level) {
    v3 = io_controller_hold1 & 3;
    if ((io_controller_hold1 & 3) == 0)
      goto LABEL_12;
    player_anim_speed_index = 104;
  }
  v3 = player_walking_frame;
  if (!player_anim_timer) {
    uint8 v4 = player_walking_frame - 1;
    if ((int8)v4 < 0)
      v4 = kSetPlayerPose_WalkingPoseCount[player_current_power_up];
    v2 = v4;
    player_anim_timer = kSetPlayerPose_AnimationSpeedTable[player_anim_speed_index | (a >> 3)];
    goto LABEL_11;
  }
LABEL_12:
  player_walking_frame = v3;
  uint8 v5 = player_override_walking_frames + v3;
  if (player_carrying_something_flag2) {
    SetPlayerPose_Entry4(v5 + 7);
  } else if (a >= 0x2F) {
    SetPlayerPose_Entry4((a >= 0x2F) + v5 + 3);
  } else {
    SetPlayerPose_Entry4(v5);
  }
}

void SetPlayerPose_Entry4(uint8 a) {  // 00d01a
  if (player_wall_walk_status) {
    player_facing_direction = player_wall_walk_status & 1;
    a = 16;
    if (player_wall_walk_status >= 6)
      a = player_walking_frame + 17;
  }
  player_current_pose = a;
}

void InitializeCapeSwingOrNetPunch(uint8 a) {  // 00d044
  flag_cape_to_sprite_interaction = 1;
  int v1 = (uint8)(2 * a) >> 1;
  player_cape_hitbox_x = kInitializeCapeSwingOrNetPunch_DATA_00D034[v1] + player_xpos;
  player_cape_hitbox_y = kInitializeCapeSwingOrNetPunch_DATA_00D03C[v1] + player_ypos;
}

void CheckPowerUpSpecificPlayerAttacks() {  // 00d062
  if (player_current_power_up == 2) {
    if ((io_controller_press1 & 0x40) != 0 && !(player_spin_jump_flag | (uint8)(player_riding_yoshi_flag | player_ducking_flag))) {
      timer_active_cape_spin = 18;
      io_sound_ch3 = 4;
    }
  } else if (player_current_power_up == 3 && !(player_riding_yoshi_flag | player_ducking_flag)) {
    if ((io_controller_press1 & 0x40) == 0) {
      if (!player_spin_jump_flag || (++player_spinjump_fireball_timer & 0xF) != 0)
        return;
      player_facing_direction = (player_spinjump_fireball_timer & 0x10) != 0;
    }
    SpawnPlayerFireball();
  }
}

void PlayerState09_Death() {  // 00d0b6
  player_current_power_up = 0;
  player_current_pose = 62;
  if ((counter_global_frames & 3) == 0)
    --player_anim_timer;
  if (!player_anim_timer) {
    misc_exit_level_action = 0x80;
    if (!flag_prevent_yoshi_carry_over)
      yoshi_carry_over_levels_flag = 0;
    if ((--player_current_life_count & 0x80) == 0) {
      if (HAS_LM_FEATURE(kLmFeature_TimerTweaks) && lm_timer_var != 0 || 
          counter_timer_ones | counter_timer_tens | counter_timer_hundreds) {
        misc_game_mode = 11;
        return;
      }
      misc_death_message_to_display = 29;
    } else {
      io_music_ch1 = 10;
      misc_death_message_to_display = 20;
    }
    timer_display_death_message_animation = -64;
    timer_time_to_display_death_message = -1;
    misc_game_mode = 21;
    return;
  }
  if (player_anim_timer < 0x26) {
    player_xspeed = 0;
    UpdatePlayerSpritePosition();
    HandlePlayerPhysics_D930(0);
    player_facing_direction = (counter_global_frames & 4) != 0;
  }
}

void PlayerStateXX_PowerupAnims_PowerDownEntry() {  // 00d129
  if (player_anim_timer) {
    player_current_pose = kPlayerStateXX_PowerupAnims_GrowingAniImgs[player_anim_timer >> 2];
    if (player_anim_timer)
      --player_anim_timer;
  } else {
    timer_player_hurt = 127;
    PlayerStateXX_PowerupAnims_Done();
  }
}

void PlayerStateXX_PowerupAnims_GrowAnimationEntry() {  // 00d147
  if (player_anim_timer) {
    player_current_pose = kPlayerStateXX_PowerupAnims_GrowingAniImgs[11 - (player_anim_timer >> 2)];
    if (player_anim_timer)
      --player_anim_timer;
  } else {
    ++player_current_power_up;
    PlayerStateXX_PowerupAnims_Done();
  }
}

void PlayerStateXX_PowerupAnims_Done() {  // 00d158
  player_current_state = 0;
  flag_sprites_locked = 0;
}

void PlayerStateXX_PowerupAnims_GotCape() {  // 00d15f
  player_hide_player_tile_flags = 127;
  if (!--player_anim_timer) {
    if (!(player_current_power_up >> 1))
      timer_player_hurt = 127;
    PlayerStateXX_PowerupAnims_Done();
  }
}

void PlayerStateXX_PowerupAnims_GotFlower() {  // 00d16f
  if (player_cape_flying_phase | player_sliding_on_ground & 0x80) {
    player_cape_flying_phase = 0;
    player_sliding_on_ground &= ~0x80;
    player_current_pose = 0;
  }
  if (!--timer_player_palette_cycle)
    PlayerStateXX_PowerupAnims_Done();
}

void PlayerStateXX_EnterPipe_Horizontal() {  // 00d197
  DamagePlayer_DisableButtons();
  player_override_walking_frames = 0;
  SetPlayerPose();
  SetPlayerPose_Entry2();
  PlayerStateXX_EnterPipe_00D1F4();
  if (player_riding_yoshi_flag)
    player_current_pose = 41;
  player_ypos = (player_ypos - 8) & 0xFFF0 | 0xE;
  uint8 v0 = (player_pipe_action >> 1) + 1;
  uint8 v1 = kPlayerStateXX_EnterPipe_HIDEPIPESETS[v0 - 1];
  if (player_carrying_something_flag2) {
    v1 ^= 0x1C;
    --timer_display_player_face_screen_pose;
    timer_display_player_face_screen_pose += (timer_display_player_face_screen_pose & 0x80) != 0;
  }
  if (player_timer_pipe_warping < 0x1D) {
    if (v0 >= 3) {
      ++player_ypos;
      ++player_ypos;
    }
    v1 = kPlayerStateXX_EnterPipe_HIDEPIPESETS[v0];
  }
  player_hide_player_tile_flags = v1;
  PlayerStateXX_EnterPipe_00D22D();
}

void PlayerStateXX_EnterPipe_00D1F4() {  // 00d1f4
  if (timer_cape_flap_animation)
    --timer_cape_flap_animation;
  if (player_anim_timer)
    --player_anim_timer;
}

void PlayerStateXX_EnterPipe_Vertical() {  // 00d203
  DamagePlayer_DisableButtons();
  player_cape_image = 0;
  uint8 pose = 15;
  if (player_riding_yoshi_flag) {
    uint8 v1 = 0;
    if ((player_xpos & 0xF) != kPlayerStateXX_EnterPipe_PipeCntrBoundryX[player_facing_direction]) {
      if ((int8)((player_xpos & 0xF) - kPlayerStateXX_EnterPipe_PipeCntrBoundryX[player_facing_direction]) < 0)
        v1 = 1;
      LOBYTE(player_xpos) = kPlayerStateXX_EnterPipe_PipeCntringSpeed[v1] + player_xpos;
    }
    pose = 33;
  }
  player_current_pose = pose;
  PlayerStateXX_EnterPipe_00D22D();
}

void PlayerStateXX_EnterPipe_00D22D() {  // 00d22d
  io_controller_hold1 = 64;
  player_current_layer_priority = 2;
  if (player_timer_pipe_warping) {
    uint8 v0 = player_pipe_action & 3;
    if (!--player_timer_pipe_warping && player_pipe_action < 4) {
      player_hide_player_tile_flags = 127;
      ++flag_about_to_warp_in_pipe;
    }
    if (!(player_yspeed | player_xspeed))
      io_sound_ch1 = 4;
    player_xspeed = kPlayerStateXX_EnterPipe_PipeXSpeed[v0];
    player_yspeed = kPlayerStateXX_EnterPipe_PipeYSpeed[v0];
    player_in_air_flag = 0;
    UpdatePlayerSpritePosition();
  } else {
    if (player_pipe_action < 4)
      IncrementSublevelsEnteredAndPrepareToLoadSublevel();
    else
      PlayerStateXX_EnterPipe_00D26A();
  }
}

void PlayerStateXX_EnterPipe_00D26A() {  // 00d26a
  player_current_layer_priority = 0;
  yoshi_in_pipe = 0;
  PlayerStateXX_PowerupAnims_Done();
}

void IncrementSublevelsEnteredAndPrepareToLoadSublevel() {  // 00d273
  ++counter_sublevels_entered;
  misc_game_mode = 15;
}

void UnusedAddToWarpPipeTimerRoutine() {  // 00d27c
  player_timer_pipe_warping += player_ypos - player_current_ypos;
}

void PlayerState07_ShootOutOfPipe() {  // 00d287
  DamagePlayer_DisableButtons();
  player_current_layer_priority = 2;
  player_in_air_flag = 12;
  PlayerState00_00CD8B();
  if (!--player_timer_pipe_warping) {
    PlayerStateXX_EnterPipe_00D26A();
    return;
  }
  if (player_timer_pipe_warping < 0x18)
    goto LABEL_6;
  if (player_timer_pipe_warping == 24) {
    io_sound_ch3 = 9;
LABEL_6:
    player_current_layer_priority = 0;
    yoshi_in_pipe = 0;
    flag_sprites_locked = 0;
  }
  player_xspeed = 64;
  player_yspeed = -64;
  UpdatePlayerSpritePosition();
}

void HandlePlayerPhysics() {  // 00d5f2
  uint8 v4;
  uint8 r1 = 0;
  if (!player_in_air_flag) {
    player_ducking_flag = 0;
    if (!player_sliding_on_ground && (io_controller_hold1 & 4) != 0) {
      player_ducking_flag = io_controller_hold1 & 4;
      flag_cape_to_sprite_interaction = 0;
    }
    if (misc_player_on_solid_sprite == 2 || (player_blocked_flags & 8) != 0 ||
        ((io_controller_press2 | io_controller_press1) & 0x80) == 0) {
      if (player_ducking_flag) {
        if (player_xspeed) {
          if (!flag_ice_level)
            SpawnPlayerTurnAroundSmoke();
        }
        goto LABEL_12;
      }
    } else {
      uint8 v0 = player_xspeed;
      if ((player_xspeed & 0x80) != 0)
        v0 = -player_xspeed;
      uint8 v1 = (v0 >> 2) & 0xFE;
      if ((io_controller_press2 & 0x80) == 0 || player_carrying_something_flag2) {
        io_sound_ch2 = 1;
      } else {
        player_spin_jump_flag = player_carrying_something_flag2 + 1;
        io_sound_ch3 = 4;
        player_spinjump_fireball_timer = kHandlePlayerPhysics_DATA_00D5F0[player_facing_direction];
        if (player_riding_yoshi_flag)
          goto LABEL_25;
        ++v1;
      }
      player_yspeed = kHandlePlayerPhysics_JumpHeightTable[v1];
      uint8 v2 = 11;
      if (player_pmeter >= 0x70) {
        if (!timer_wait_before_cape_flight_begins)
          timer_wait_before_cape_flight_begins = 80;
        v2 = 12;
      }
      player_in_air_flag = v2;
      player_sliding_on_ground = 0;
    }
  }
LABEL_25:
  if ((player_sliding_on_ground & 0x80) != 0) {
LABEL_28:
    SpawnPlayerTurnAroundSmoke();
    if (player_slope_player_is_on2) {
      HandlePlayerPhysics_UpdatePMeter();
      HandlePlayerPhysics_00D742(((player_slope_player_is_on1 & 2) != 0) + (player_slope_player_is_on1 >> 2) + 118,
                                      ((player_slope_player_is_on1 & 4) != 0) + (player_slope_player_is_on1 >> 3) - 121);
      return;
    }
LABEL_12:
    HandlePlayerPhysics_00D764();
    return;
  }
  if ((io_controller_hold1 & 3) == 0) {
LABEL_27:
    if (!player_sliding_on_ground)
      goto LABEL_12;
    goto LABEL_28;
  }
  player_sliding_on_ground = 0;
  int8 v3 = io_controller_hold1 & 1;
  if (!player_cape_flying_phase) {
    if (v3 != player_facing_direction) {
      if (!player_carrying_something_flag2) {
LABEL_39:
        player_facing_direction = io_controller_hold1 & 1;
        goto LABEL_40;
      }
      if (!timer_display_player_face_screen_pose) {
        timer_display_player_face_screen_pose = 8;
        goto LABEL_39;
      }
    }
LABEL_40:
    r1 = io_controller_hold1 & 1;
    v4 = player_slope_player_is_on1 | (4 * v3);
    if (player_xspeed && ((*((uint8 *)kHandlePlayerPhysics_MarioAccel + v4 + 1) ^ player_xspeed) & 0x80) != 0 &&
        !timer_player_slides_when_turing) {
      if (!flag_ice_level) {
        player_turning_around_flag = 13;
        SpawnPlayerTurnAroundSmoke();
      }
      v4 -= 112;
    }
    goto LABEL_46;
  }
  if (v3 != player_facing_direction && (io_controller_press1 & 0x80) == 0)
    goto LABEL_27;
  player_slope_player_is_on1 = kHandlePlayerPhysics_DATA_00D5EE[player_facing_direction];
  r1 = io_controller_hold1 & 1;
  v4 = player_slope_player_is_on1 | (4 * v3);
LABEL_46:;
  uint8 v5 = 0;
  if ((io_controller_hold1 & 0x40) == 0)
    goto LABEL_54;
  v4 += 2;
  v5 = 1;
  uint8 v6 = player_xspeed;
  if ((player_xspeed & 0x80) != 0)
    v6 = -player_xspeed;
  if (sign8(v6 - 35))
    goto LABEL_54;
  if (!player_in_air_flag) {
    timer_show_running_frames_before_take_off = 16;
LABEL_53:
    v5 = 2;
    goto LABEL_54;
  }
  if (player_in_air_flag == 12)
    goto LABEL_53;
LABEL_54:
  v5 = HandlePlayerPhysics_UpdatePMeterEx(v5);
  HandlePlayerPhysics_00D742(v4, r1 | player_slope_player_is_on1 | (2 * v5));
}

void HandlePlayerPhysics_00D742(uint8 k, uint8 j) {  // 00d742
  if (player_xspeed == kHandlePlayerPhysics_DATA_00D535[j] ||
      ((kHandlePlayerPhysics_DATA_00D535[j] ^ (player_xspeed - kHandlePlayerPhysics_DATA_00D535[j])) & 0x80) == 0) {
    HandlePlayerPhysics_00D76B();
  } else {
    int v2 = k >> 1;
    uint16 v3 = kHandlePlayerPhysics_MarioAccel[v2];
    if (flag_ice_level) {
      if (!player_in_air_flag)
        v3 = kHandlePlayerPhysics_DATA_00D43D[v2];
    }
    *(uint16 *)&player_sub_xspeed = *(uint16 *)&player_sub_xspeed + v3;
  }
}

void HandlePlayerPhysics_00D764() {  // 00d764
  HandlePlayerPhysics_UpdatePMeter();
  if (!player_in_air_flag)
    HandlePlayerPhysics_00D76B();
}

void HandlePlayerPhysics_00D76B() {  // 00d76b
  HandlePlayerPhysics_00D772(player_slope_player_is_on1 >> 2, player_slope_player_is_on1 >> 1);
}

void HandlePlayerPhysics_00D772(uint8 k, uint8 j) {  // 00d772
  uint16 v2;
  if ((int8)(player_xspeed - *((uint8 *)kHandlePlayerPhysics_DATA_00D5C9 + k + 1)) < 0)
    j += 2;
  if (player_in_air_flag | timer_end_level || (v2 = kHandlePlayerPhysics_DATA_00D309[j >> 1], *(int16 *)&flag_underwater_level >= 0)) {
    v2 = kHandlePlayerPhysics_DATA_00D2CD[j >> 1];
  }
  *(uint16 *)&player_sub_xspeed += v2;
  int v3 = k >> 1;
  if (((kHandlePlayerPhysics_DATA_00D2CD[j >> 1] ^ (*(uint16 *)&player_sub_xspeed - kHandlePlayerPhysics_DATA_00D5C9[v3])) & 0x8000) == 0)
    *(uint16 *)&player_sub_xspeed = kHandlePlayerPhysics_DATA_00D5C9[v3];
}

void HandlePlayerPhysics_InAir() {  // 00d7e4
  uint8 v0, v6;
  if (!player_cape_flying_phase) {
    if (!player_in_air_flag || player_spin_jump_flag | (uint8)(player_riding_yoshi_flag | player_carrying_something_flag2) ||
        (int8)player_sliding_on_ground > 0 || (player_sliding_on_ground = 0, player_current_power_up != 2) ||
        (player_yspeed & 0x80) != 0 || !timer_wait_before_cape_flight_begins) {
LABEL_43:
      if (player_in_air_flag) {
        uint8 v5 = 0;
        if (player_riding_yoshi_flag && yoshi_yoshi_has_wings >> 1) {
          v6 = 2;
          if (player_current_power_up != 2)
            v5 = 1;
          goto LABEL_54;
        }
        if (player_current_power_up == 2) {
          if (player_in_air_flag == 12) {
            v6 = 1;
            if (timer_wait_before_cape_flight_begins > 1)
              goto LABEL_54;
            ++timer_wait_before_cape_flight_begins;
          }
          v6 = 0;
LABEL_54:
          if (!timer_time_to_float_after_cape_flight) {
            if ((*(&io_controller_hold1 + v5) & 0x80) == 0) {
LABEL_60:
              if (v6 == 2) {
                HandlePlayerPhysics_D930(2);
                return;
              }
              goto LABEL_62;
            }
            timer_time_to_float_after_cape_flight = 16;
          }
          if (((player_yspeed & 0x80) == 0 ||
               (kHandlePlayerPhysics_DATA_00D7B9[v6] & 0x80) != 0 && player_yspeed >= kHandlePlayerPhysics_DATA_00D7B9[v6]) &&
              (int8)(kHandlePlayerPhysics_DATA_00D7B9[v6] - player_yspeed) <= 0) {
            player_yspeed = kHandlePlayerPhysics_DATA_00D7B9[v6];
            return;
          }
          goto LABEL_60;
        }
      }
LABEL_62:
      if ((io_controller_hold1 & 0x80) == 0)
        HandlePlayerPhysics_D930(0);
      else
        HandlePlayerPhysics_D930(1);
      return;
    }
    player_ducking_flag = 0;
    player_in_air_flag = 11;
    player_furthest_cape_dive_stage = 0;
    HandlePlayerPhysics_00D94F();
    v0 = 2;
    goto LABEL_21;
  }
  if (player_cape_flying_phase >= 2)
    HandlePlayerPhysics_00D94F();
  v0 = player_cape_glide_index;
  if (player_cape_glide_index == 4)
    goto LABEL_20;
  v0 = 3;
  if ((player_yspeed & 0x80) != 0)
    goto LABEL_20;
  if ((io_controller_hold1 & 3) == 0) {
    if (player_cape_flying_phase < 4)
      v0 = 2;
    goto LABEL_20;
  }
  uint8 v1 = (uint8)(io_controller_hold1 & 3) >> 1;
  if (player_facing_direction)
    v1 ^= 1;
  v0 = v1;
  if (v1 == player_cape_glide_index) {
LABEL_20:
    if (timer_change_diving_state)
      goto LABEL_27;
  }
LABEL_21:
  if ((io_controller_hold1 & 0x40) == 0)
    v0 = 4;
  if (player_cape_flying_phase != kHandlePlayerPhysics_DATA_00D7D4[v0]) {
    player_cape_flying_phase += kHandlePlayerPhysics_CapeSpeed[v0];
    uint8 v2 = 8;
    if (player_furthest_cape_dive_stage == 0xC8)
      v2 = 2;
    timer_change_diving_state = v2;
  }
LABEL_27:
  player_cape_glide_index = v0;
  uint8 v3 = player_cape_flying_phase;
  if (!player_cape_flying_phase)
    goto LABEL_43;
  uint8 v4 = player_yspeed;
  if ((player_yspeed & 0x80) == 0) {
    if (player_yspeed >= kHandlePlayerPhysics_DATA_00D7C8[player_cape_flying_phase])
      v4 = kHandlePlayerPhysics_DATA_00D7C8[player_cape_flying_phase];
  } else if (player_yspeed < 0xC8) {
    v4 = -56;
  }
  if (player_cape_flying_phase == 1) {
    if (!player_furthest_cape_dive_stage)
      goto LABEL_41;
    if ((player_yspeed & 0x80) != 0) {
      if (player_yspeed < player_furthest_cape_dive_stage) {
        player_yspeed = player_furthest_cape_dive_stage;
        player_furthest_cape_dive_stage = 0;
      }
    } else {
      io_sound_ch1 = 9;
    }
    if (!player_xspeed || ((kHandlePlayerPhysics_DATA_00D535[player_facing_direction] ^ player_xspeed) & 0x80) != 0)
LABEL_41:
      v3 = 2;
  }
  player_yspeed = kHandlePlayerPhysics_DATA_00D7A5[v3 + 3] + v4;
}

void HandlePlayerPhysics_D930(uint8 j) {  // 00d930
  uint8 v1 = player_yspeed;
  if ((player_yspeed & 0x80) == 0) {
    if (player_yspeed >= kHandlePlayerPhysics_DATA_00D7AF[j])
      v1 = kHandlePlayerPhysics_DATA_00D7AF[j];
    if (player_in_air_flag && player_in_air_flag == 11)
      player_in_air_flag = 36;
  }
  player_yspeed = kHandlePlayerPhysics_DATA_00D7A5[j] + v1;
}

void HandlePlayerPhysics_00D94F() {  // 00d94f
  unusedram_7e140a = 0;
  uint8 v0 = player_yspeed;
  if ((player_yspeed & 0x80) != 0)
    v0 = 0;
  if ((int8)(kHandlePlayerPhysics_DATA_00D7D9[v0 >> 3] - player_furthest_cape_dive_stage) < 0)
    player_furthest_cape_dive_stage = kHandlePlayerPhysics_DATA_00D7D9[v0 >> 3];
}

void HandlePlayerPhysics_UpdatePMeter() {  // 00d968
  HandlePlayerPhysics_UpdatePMeterEx(0);
}

uint8 HandlePlayerPhysics_UpdatePMeterEx(uint8 j) {  // 00d96a
  int8 v1 = kHandlePlayerPhysics_DATA_00D5EB[j] + player_pmeter;
  if (v1 < 0)
    v1 = 0;
  if ((uint8)v1 >= 0x70) {
    j += 1;
    v1 = 112;
  }
  player_pmeter = v1;
  return j;
}

void HandlePlayerPhysics_Swimming() {  // 00d988
  int8 v4;
  player_sliding_on_ground = 0;
  player_ducking_flag = 0;
  player_cape_flying_phase = 0;
  player_spin_jump_flag = 0;
  uint8 v0 = player_yspeed;
  if (player_carrying_something_flag2) {
    if (player_in_air_flag || ((io_controller_press2 | io_controller_press1) & 0x80) == 0) {
      if ((io_controller_hold1 & 4) == 0)
        goto LABEL_7;
    } else {
      player_in_air_flag = 11;
      player_sliding_on_ground = 0;
      v0 = -16;
    }
    HandlePlayerPhysics_00DAA9();
    v0 += 8;
LABEL_7:;
    int8 v1 = v0 + 1;
    if (!player_can_jump_out_of_water) {
      --v1;
      if ((counter_local_frames & 3) == 0)
        v1 -= 2;
    }
    uint8 v2 = v1;
    if ((int8)v1 < 0) {
      if ((uint8)v1 < 0xF0)
        v2 = -16;
    } else if ((uint8)v1 >= 0x10) {
      v2 = 16;
    }
    player_yspeed = v2;
    uint8 v3 = 0x80;
    v4 = io_controller_hold1 & 3;
    if ((io_controller_hold1 & 3) != 0)
      goto LABEL_34;
    v4 = player_facing_direction;
LABEL_33:
    v3 = 120;
LABEL_34:
    player_facing_direction = v4 & 1;
    uint8 v7 = 4 * (v4 & 1);
    uint8 v8 = v3 | v4 & 1;
    if (flag_layer3_tide_level)
      v8 += 4;
    uint8 v9 = v8;
    if (player_in_air_flag)
      v9 = v8 + 2;
    HandlePlayerPhysics_00D742(v7, v9);
    goto LABEL_43;
  }
  if (((io_controller_press2 | io_controller_press1) & 0x80) != 0 && !player_can_jump_out_of_water) {
    HandlePlayerPhysics_00DAA9();
    if (!player_in_air_flag) {
      player_in_air_flag = 11;
      player_sliding_on_ground = 0;
      v0 = -16;
    }
    v0 -= 32;
  }
  if ((counter_local_frames & 3) == 0)
    v0 += 2;
  uint8 v5 = (uint8)(io_controller_hold1 & 0xC) >> 2;
  uint8 v6 = v0;
  if ((v0 & 0x80) != 0) {
    if (v0 < kHandlePlayerPhysics_SwimYSpeed[v5])
      v6 = kHandlePlayerPhysics_SwimYSpeed[v5];
  } else if (v0 >= 0x40) {
    v6 = 64;
  }
  player_yspeed = v6;
  if (player_in_air_flag || (io_controller_hold1 & 4) == 0) {
    v4 = io_controller_hold1 & 3;
    if ((io_controller_hold1 & 3) != 0)
      goto LABEL_33;
  } else {
    flag_cape_to_sprite_interaction = 0;
    ++player_ducking_flag;
  }
  uint8 v10 = 0;
  if (flag_layer3_tide_level) {
    v10 = 30;
    if (!player_in_air_flag)
      v10 = 32;
  }
  HandlePlayerPhysics_00D772(v10, 0);
LABEL_43:
  CheckPowerUpSpecificPlayerAttacks();
  SetPlayerPose();
  if (!timer_active_cape_spin && player_in_air_flag) {
    uint8 v11 = 24;
    if (!timer_display_player_shoot_fireball_pose)
      v11 = kHandlePlayerPhysics_SwimPoses[(player_anim_timer >> 2) & 3];
    if (player_carrying_something_flag2)
      ++v11;
    player_current_pose = v11;
  }
}

void HandlePlayerPhysics_00DAA9() {  // 00daa9
  io_sound_ch1 = 14;
  player_anim_timer |= 0x10;
}

void HandlePlayerPhysics_Climbing() {  // 00db17
  uint8 v7;
  player_in_air_flag = 0;
  player_yspeed = 0;
  player_cape_image = 0;
  player_spin_jump_flag = 0;
  uint8 j = timer_on_swinging_climbing_net_door;
  if (j) {
    uint8 v1 = sprites_player_xspeed_on_swinging_net_door;
    if ((v1 & 0x80) != 0)
      v1 = -v1;
    uint8 k = v1;
    if (j >= 0x1E) {
      uint8 v3 = kHandlePlayerPhysics_DATA_00DADF[v1];
      if ((sprites_player_xspeed_on_swinging_net_door & 0x80) != 0)
        v3 = -v3;
      player_xspeed = v3;
      player_sub_xspeed = 0;
      player_sub_xpos = 0;
    }
    uint8 t = sprites_player_xspeed_on_swinging_net_door ^ (j < 8 ? 0x80 : 0);
    uint16 v4 = kHandlePlayerPhysics_DATA_00DAF1[k];
    if (!(t & 0x80))
      v4 = -v4;
    *(uint16 *)&player_sub_xspeed += v4;
    uint8 v5 = player_facing_direction_on_net_door | (j >> 1) & 0xE;
    uint8 v6 = kHandlePlayerPhysics_DATA_00DABD[v5];
    if ((sprites_player_xspeed_on_swinging_net_door & 0x80) == 0)
      v6 ^= 1;
    player_facing_direction = v6;
    v7 = kHandlePlayerPhysics_SwingOnNetDoorPoses[v5];
    goto LABEL_15;
  }
  player_xspeed = 0;
  player_sub_xspeed = 0;
  uint8 v8 = player_current_layer_priority;
  if (timer_display_player_net_punch_pose) {
    InitializeCapeSwingOrNetPunch(player_current_layer_priority + 2);
    v7 = kHandlePlayerPhysics_NetPunchingPoses[v8];
LABEL_15:
    player_current_pose = v7;
    return;
  }
  uint8 v9 = player_swimming_flag;
  if ((io_controller_press1 & 0x80) != 0) {
    player_in_air_flag = 11;
    player_yspeed = kHandlePlayerPhysics_JumpFromVineYSpeed[player_swimming_flag];
    io_sound_ch2 = 1;
LABEL_29:
    player_climbing_flag = 0;
    return;
  }
  if ((io_controller_press1 & 0x40) && (player_climbing_flag & 0x80) != 0) {
    io_sound_ch1 = 1;
    player_facing_direction_on_net_door = v8;
    player_facing_direction = ((uint8)(player_xpos & 8) >> 3) ^ 1;
    timer_display_player_net_punch_pose = 8;
  }
  player_current_pose = kHandlePlayerPhysics_ClimbingPoses[v8];
  if ((io_controller_hold1 & 3) != 0) {
    int8 v10 = (uint8)(io_controller_hold1 & 3) >> 1;
    if ((player_collision_var8b & 0x18) == 24)
      goto LABEL_25;
    if ((player_climbing_flag & 0x80) == 0)
      goto LABEL_29;
    if (v10 != player_collision_var8c)
LABEL_25:
      player_xspeed = kHandlePlayerPhysics_ClimbingSpeed[(uint8)(player_swimming_flag | (2 * v10))];
  }
  uint8 v11 = io_controller_hold1 & 0xC;
  if ((io_controller_hold1 & 0xC) != 0) {
    if ((io_controller_hold1 & 8) == 0) {
      int8 v12 = player_collision_var8b & 1;
      player_collision_var8b >>= 1;
      if (!v12)
        goto LABEL_29;
      goto LABEL_31;
    }
    v9 += 2;
    v11 = player_collision_var8b & 2;
    if ((player_collision_var8b & 2) != 0) {
LABEL_31:
      if ((player_climbing_flag & 0x80) == 0)
        player_xspeed = 0;
      v11 = kHandlePlayerPhysics_ClimbingSpeed[v9];
      player_yspeed = v11;
    }
  }
  if (player_xspeed | v11) {
    player_anim_timer |= 8;
    if ((player_anim_timer & 7) == 0)
      player_facing_direction ^= 1;
  }
}

void UpdatePlayerSpritePosition() {  // 00dc2d
  uint8 tmp8a = player_yspeed;
  if (player_wall_walk_status) {
    uint8 v0 = player_xspeed;
    player_yspeed = (player_wall_walk_status & 1) ? -v0 : v0;
  }
  uint16 tx = player_sub_xpos + (uint8)(player_xspeed * 16);
  player_sub_xpos = tx;
  player_xpos += ((int8)player_xspeed >> 4) + (tx >> 8);

  uint16 ty = player_sub_ypos + (uint8)(player_yspeed * 16);
  player_sub_ypos = ty;
  player_ypos += ((int8)player_yspeed >> 4) + (ty >> 8);
  player_yspeed = tmp8a;
}

void PlayerDraw() {  // 00e2bd
  int8 v4;
  if (player_hide_player_tile_flags != 0xFF && !Coop_PartnerRiding())
    PlayerGFXRt_01EA70();
  if (timer_player_palette_cycle)
    goto LABEL_14;
  uint8 star = timer_star_power;
  if (timer_star_power) {
    if (player_hide_player_tile_flags != 0xFF && (counter_local_frames & 3) == 0)
      --timer_star_power;
    if (star >= 0x1E) {
      if (star != 30) {
        v4 = (counter_global_frames & 3) + 4;
        goto LABEL_18;
      } else {
        if (misc_music_register_backup != 0xFF) {
          misc_music_register_backup &= ~0x80;
          uint8 t = misc_music_register_backup;
          if (spr45_directional_coins_despawn_timer | timer_silver_pswitch | timer_blue_pswitch)
            t = 14;
          io_music_ch1 = t;
        }
      }
    }
LABEL_14:
    v4 = (counter_global_frames >> 2 & 3) + 4;
  } else {
    v4 = player_current_character | (2 * player_current_power_up);
  }
LABEL_18:
  pointer_player_palette = kPlayerGFXRt_PalettePointers[v4];
  uint8 v5 = player_current_pose;
  int8 v6 = player_wall_walk_status <= 5;
  if (player_wall_walk_status > 5) {
    int8 v7 = player_wall_walk_status;
    if (!player_current_power_up || player_current_pose == 19)
      v7 = player_wall_walk_status ^ 1;
    v6 = v7 & 1;
  }
  player_on_screen_pos_x = player_xpos - (!v6 + mirror_current_layer1_xpos);
  int16 v8 = player_ypos + player_relative_yposition_during_screen_shake;
  uint8 v9 = 1;
  if (player_current_power_up < 1) {
    --v8;
    v9 = 0;
  }
  bool v10 = v5 >= 0xA;
  if (v5 < 0xA)
    v10 = v9 >= player_walking_frame;
  uint16 v11 = v8 - (!v10 + mirror_current_layer1_ypos);
  if (v5 == 28)
    v11 += 2;
  player_on_screen_pos_y = v11;
  if (!timer_player_hurt ||
      player_freeze_player_flag | (uint8)(flag_sprites_locked | timer_player_hurt & kPlayerGFXRt_DATA_00E292[timer_player_hurt >> 3])) {
    uint8 v12 = -56;
    if (v5 == 67)
      v12 = -24;
    uint8 r4 = v12;
    if (v5 == 41 && !player_current_power_up)
      v5 = 32;
    uint8 r5 = kPlayerGFXRt_PlayerXYDispIndex[player_facing_direction | kPlayerGFXRt_PlayerXYDispIndexIndex[v5]];
    uint8 v13 = player_current_pose;
    if (player_current_pose < 0x3D)
      v13 = kPlayerGFXRt_PowerupTilesetIndex[player_current_power_up] + player_current_pose;
    uint8 r6 = kPlayerGFXRt_TilesIndex[v13];
    uint8 r10 = kPlayerGFXRt_HeadTilePointerIndex[v13];
    uint8 r11 = kPlayerGFXRt_BodyTilePointerIndex[v13];
    uint8 v14 = sprites_tile_priority;
    if (player_current_layer_priority)
      v14 = kPlayerGFXRt_TilePriority[player_current_layer_priority - 1];
    uint8 v15 = kPlayerGFXRt_PlayerStartingOAMIndex[player_current_layer_priority];
    int8 v16 = kPlayerGFXRt_TileXFlip[player_facing_direction] | v14;
    OamEnt *oam = get_OamEnt(oam_buf, v15);
    oam[64].flags = v16;
    oam[65].flags = v16;
    oam[67].flags = v16;
    oam[68].flags = v16;
    oam[62].flags = v16;
    oam[63].flags = v16;
    if (r4 == 0xE8)
      v16 ^= 0x40;
    oam[66].flags = v16;
    uint8 v18 = PlayerGFXRt_00E45D(v15, r4 & 0x80, r5 + 0, r6 + 0);
    uint8 v19 = PlayerGFXRt_00E45D(v18, r4 & 0x40, r5 + 2, r6 + 1);
    uint8 v20 = PlayerGFXRt_00E45D(v19, r4 & 0x20, r5 + 4, r6 + 2);
    uint8 v21 = PlayerGFXRt_00E45D(v20, r4 & 0x10, r5 + 6, r6 + 3);
    
    uint8 r12 = 0, r13 = 0;
    if (player_current_power_up == 2) {
      uint8 j = v21;
      uint8 v22 = kPlayerGFXRt_DATA_00E18E[player_current_pose];
      r13 = kPlayerGFXRt_DATA_00E1D4[v22 + 3];
      uint8 r14 = kPlayerGFXRt_DATA_00E1D4[v22 + 4];
      r12 = kPlayerGFXRt_DATA_00E1D4[v22 + 1];
      uint8 v24;
      if (r12 >= 4) {
        v24 = kPlayerGFXRt_DATA_00E1D4[v22 + 2];
      } else {
        uint8 v23 = r12 | (4 * player_cape_image);
        r12 = kPlayerGFXRt_CapeTilePointerIndex[v23];
        v24 = kPlayerGFXRt_DATA_00E266[v23];
      }
      r5 = kPlayerGFXRt_CapeXYDispIndex[player_facing_direction | v24];
      player_hide_player_tile_flags |= kPlayerGFXRt_DATA_00E1D4[v22];
      uint8 r6 = 44;
      if (!(kPlayerGFXRt_DATA_00E1D4[v22] & 0x80))
        PlayerGFXRt_00E45D(j, r4 & 0x08, r5, r6++), r5 += 2, r4 <<= 1;
      uint8 v25 = PlayerGFXRt_00E45D(kPlayerGFXRt_CapeStartingOAMIndex[player_current_layer_priority], r4 & 0x08, r5, r6++);
      PlayerGFXRt_00E45D(v25, r4 & 0x04, r5 + 2, r14);
    }
    PlayerGFXRt_00F636(r10, r11, r12, r13);
  }
}

uint8 PlayerGFXRt_00E45D(uint8 j, uint8 r4, uint8 r5, uint8 r6) {  // 00e45d
  bool xflag = true;

  bool v1 = player_hide_player_tile_flags & 1;
  player_hide_player_tile_flags >>= 1;
  if (!v1) {
    int8 v2 = kPlayerGFXRt_Tiles[r6];
    if (v2 >= 0) {
      OamEnt *oam = get_OamEnt(oam_buf, j);
      oam[64].charnum = v2;
      int v4 = r5 >> 1;
      uint16 v5 = kPlayerGFXRt_YDisp[v4] + player_on_screen_pos_y;
      if ((uint16)(v5 + 0x10) < 0x100) {
        oam[64].ypos = v5;
        uint16 v6 = kPlayerGFXRt_XDisp[v4] + player_on_screen_pos_x;
        if ((uint16)(v5 + 0x80) < 0x200) {
          oam[64].xpos = v6;
          xflag = (v6 >> 8) & 1;
        }
      }
    } else {
      xflag = false;
    }
  }
  sprites_oamtile_size_buffer[(j >> 2) + 64] = (2 * (r4 != 0) + xflag) & 3;
  return j + 4;
}

void HandlePlayerLevelCollision() {  // 00e92b
  ResetPlayerLevelCollisionRAM();
  if (player_disable_object_interaction_flag) {
    RunPlayerBlockCode_00EE1D();
    HandlePlayerLevelColl_00E98C();
  } else {
    temp8d = player_on_ground_flag;
    player_on_ground_flag = 0;
    temp8f = player_in_air_flag;
    if ((misc_level_layout_flags & 0x80) != 0) {
      temp8e = misc_level_layout_flags & 0x82;
      LOBYTE(misc_current_layer_being_processed) = 1;
      player_xpos += misc_second_level_layer_xpos;
      player_ypos += misc_second_level_layer_ypos;
      RunPlayerBlockCode();
      player_xpos -= misc_second_level_layer_xpos;
      player_ypos -= misc_second_level_layer_ypos;
    }
    player_on_ground_flag *= 2;
    temp8e = misc_level_layout_flags & 0x41;
    if ((misc_level_layout_flags & 0x40) == 0) {
      LOBYTE(misc_current_layer_being_processed) = 0;
      temp8d *= 2;
      RunPlayerBlockCode();
    }
    HandlePlayerLevelColl_00E98C();
  }
}

void HandlePlayerLevelColl_00E98C() {  // 00e98c
  if (Coop_WideBoundary()) {
    HandlePlayerLevelColl_00E9FB();
  } else if (flag_side_exits) {
    if (player_on_screen_pos_x < 0xFA) {
LABEL_3:
      HandlePlayerLevelColl_00E9FB();
      return;
    }
    DisplayMessage_ExitToOverworldNoEvent();
  } else if ((uint8)player_on_screen_pos_x < 0xF0) {
    if ((player_blocked_flags & 3) != 0)
      goto LABEL_3;
    if ((int16)(misc_layer1_pos[0].x + 232 - player_xpos) > 0)
      HandlePlayerLevelColl_00E9C8(1, (int16)(player_xpos - 8 - misc_layer1_pos[0].x) < 0);
    else
      HandlePlayerLevelColl_00E9C8(0, (int16)(misc_layer1_pos[0].x + 232 - player_xpos) < 0);
  } else {
    HandlePlayerLevelColl_00EA08();
  }
}

void HandlePlayerLevelColl_00E9C8(uint8 j, uint8 sign) {  // 00e9c8
  if (sign) {
    if (!flag_layer1_horiz_scroll_level_setting) {
      player_blocked_flags |= 0x80;
      uint8 r0 = get_PointU16(l1_l2_scroll_spr_speed, 0)->x >> 4;
      if (((kHandlePlayerLevelColl_DATA_00E90D[j + 1] ^ (r0 - player_xspeed)) & 0x80) == 0) {
        player_xspeed = r0;
        player_sub_xpos = get_PointU16(l1_l2_scroll_spr_sub_pos, 0)->x;
      }
    }
    player_blocked_flags |= kHandlePlayerLevelColl_DATA_00E90A[j];
  }
  HandlePlayerLevelColl_00E9FB();
}

void HandlePlayerLevelColl_00E9FB() {  // 00e9fb
  if ((player_blocked_flags & 0x1C) != 28 || misc_player_on_solid_sprite)
    HandlePlayerLevelColl_00EA0D();
  else
    HandlePlayerLevelColl_00EA08();
}

void HandlePlayerLevelColl_00EA08() {  // 00ea08
  DamagePlayer_KillAndDisableButtons();
  player_xspeed = 0;
  HandlePlayerLevelColl_00EA34();
}

void HandlePlayerLevelColl_00EA0D() {  // 00ea0d
  if ((player_blocked_flags & 3) != 0 &&
      (player_xpos += *(uint16 *)&kHandlePlayerLevelColl_DATA_00E90D[player_blocked_flags & 2], (player_blocked_flags & 0x80) == 0) &&
      (player_anim_speed_index = 3,
       ((kHandlePlayerLevelColl_DATA_00E90D[player_blocked_flags & 2] ^ player_xspeed) & 0x80) != 0)) {
    player_xspeed = 0;
  }
  HandlePlayerLevelColl_00EA34();
}

void HandlePlayerLevelColl_00EA34() {  // 00ea34
  if (player_current_layer_priority == 1 && !player_collision_var8b)
    player_current_layer_priority = 0;
  player_can_jump_out_of_water = 0;
  if (flag_underwater_level) {
    player_swimming_flag = 1;
    SpawnPlayerBreathBubble();
    return;
  }
  int8 v0 = player_collision_var8a & 1;
  player_collision_var8a >>= 1;
  if (!v0) {
    player_swimming_flag = 0;
    return;
  }
  if (!player_swimming_flag && (player_yspeed & 0x80) == 0) {
    v0 = player_collision_var8a & 1;
    player_collision_var8a >>= 1;
    if (!v0)
      return;
    SpawnPlayerWaterSplashAndBubbles();
    player_yspeed = 0;
    player_swimming_flag = 1;
    SpawnPlayerBreathBubble();
    return;
  }
  v0 = player_collision_var8a & 1;
  player_collision_var8a >>= 1;
  if (v0) {
    player_swimming_flag = 1;
    SpawnPlayerBreathBubble();
    return;
  }
  if (!player_swimming_flag)
    return;
  if (!sign8(-4 - player_yspeed))
    player_yspeed = -4;
  ++player_can_jump_out_of_water;
  if ((io_controller_hold1 & 0x88) != 0x88) {
    SpawnPlayerBreathBubble();
    return;
  }
  if ((io_controller_hold2 & 0x80) != 0 && !player_carrying_something_flag2) {
    player_spin_jump_flag = player_carrying_something_flag2 + 1;
    io_sound_ch3 = 4;
  }
  if ((player_blocked_flags & 8) != 0) {
    SpawnPlayerBreathBubble();
    return;
  }
  SpawnPlayerWaterSplashAndBubbles();
  player_in_air_flag = 11;
  player_yspeed = -86;
  player_swimming_flag = 0;
}

void ResetPlayerLevelCollisionRAM() {  // 00eaa6
  player_anim_speed_index = 0;
  player_blocked_flags = 0;
  player_slope_player_is_on1 = 0;
  player_slope_player_is_on2 = 0;
  player_collision_var8a = 0;
  player_collision_var8b = 0;
  sprites_layer2_is_touched_flag = 0;
}

void RunPlayerBlockCode() {  // 00eadb
  player_ypos_in_block = player_ypos & 0xF;
  if (!player_wall_walk_status) {
    RunPlayerBlockCode_EB77();
    return;
  }
  uint8 v0 = player_wall_walk_status & 1;
  if (((kRunPlayerBlockCode_DATA_00EAB9[v0] ^ (player_xspeed - kRunPlayerBlockCode_DATA_00EAB9[v0])) & 0x80) != 0 ||
      player_riding_yoshi_flag | (uint8)(player_ducking_flag | player_carrying_something_flag2 | player_in_air_flag)) {
    RunPlayerBlockCode_00EB48(v0);
    return;
  }
  if (player_wall_walk_status < 6) {
    if (player_ypos_in_block < 8)
      return;
    if (player_wall_walk_status >= 4) {
      RunPlayerBlockCode_00EB73();
      return;
    }
    player_wall_walk_status |= 4;
    goto LABEL_11;
  }
  uint8 v1 = 96;
  if (v0)
    v1 = 102;
  v1 += 2;
  if (RunPlayerBlockCode_00EFE8_ReturnsTwice(v1))
    return;
  v1 += 2;
  if (player_current_power_up && RunPlayerBlockCode_00EFE8_ReturnsTwice(v1))
    return;
  if ((uint8)GetPlayerLevelCollisionMap16ID_WallRun(v1 += 2).first) {
LABEL_11:
    LOBYTE(player_xpos) = player_xpos & 0xF0 | 8;
    return;
  }
  player_wall_walk_status &= ~2;
}

void RunPlayerBlockCode_00EB48(uint8 j) {  // 00eb48
  player_xspeed = kRunPlayerBlockCode_DATA_00EABB[j];
  player_xpos += kRunPlayerBlockCode_DATA_00EABD[j];
  player_ypos += (player_current_power_up) ? 16 : 8;
  player_in_air_flag = 36;
  player_yspeed = -32;
  RunPlayerBlockCode_00EB73();
}

void RunPlayerBlockCode_00EB73() {  // 00eb73
  player_wall_walk_status = 0;
}

static const uint8 kSlopeSteepness_e55e[106] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 8, 8, 8, 8, 8, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12, 13, 13, 13, 13, 13, 14, 15, 16, 17, 3, 3, 4, 4, 9, 9, 10, 10, 12, 12, 13, 13, 18, 19, 20, 21, 22, 23, 28, 29, 30, 31, 24, 25, 26, 27, 8, 9, 10, 11, 12, 13,  };
static const uint8 kSlopeSteepness_e5c8[106] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 8, 8, 8, 8, 8, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12, 13, 13, 13, 13, 13, 14, 15, 16, 17, 3, 3, 4, 4, 9, 9, 10, 10, 12, 12, 13, 13, 12, 13, 13, 12, 22, 23, 28, 29, 30, 31, 24, 25, 26, 27, 8, 9, 10, 11, 12, 13,  };

const uint8 *GetSlopeSteepness() {
  switch (ptr_slope_steepness.addr) {
  case 0xe55e: return kSlopeSteepness_e55e;
  case 0xe5c8: return kSlopeSteepness_e5c8;
  }
  return Unreachable(), NULL;
}

