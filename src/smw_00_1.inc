void GameMode12_PrepareLevel_PrepareMode7Level() {  // 0097bc
  uint8 v0;

  mirror_screen_display_register = 15;
  mirror_mosaic_size_and_bgenable = 0;
  GameModeXX_FadeInOrOut_GMMosaic();
  misc_m7_angle = 0x2020;
  LOBYTE(shaking_layer1_disp_y) = 0;
  ClearLayer3Tilemap();
  misc_level_tileset_setting = 0xff;
  GameMode12_PrepareLevel_UploadTiltingPlatformTilemap();
  if ((misc_nmito_use_flag & 0x40) == 0) {
    BufferPalettesRoutines_IggyLarryPlatform();
    SetupHDMAWindowingEffects_0092A8();
    GameMode12_PrepareLevel_009A3D(0x50);
    player_xpos = 80;
    player_ypos = -48;
    mirror_current_layer1_xpos = 0;
    PointU16 *pt = get_PointU16(misc_layer1_pos, 0);
    pt->x = 0;
    mirror_current_layer1_ypos = -112;
    pt->y = -112;
    mirror_m7_center_xpos = 128;
    mirror_m7_center_ypos = 80;
    mirror_m7_xpos = 128;
    mirror_m7_ypos = 16;
    goto LABEL_8;
  }
  GameMode12_PrepareLevel_PrepareNonIggyLarryRoom();
  if (misc_currently_active_boss < 3) {
    player_current_layer_priority = 3;
    mirror_oamaddress_lo = 0xc8;
    v0 = 18;
    goto LABEL_6;
  }
  if (misc_currently_active_boss != 3) {
LABEL_8:
    v0 = 19;
    goto LABEL_9;
  }
  v0 = 24;
LABEL_6:
  --misc_level_tileset_setting;
LABEL_9:
  graphics_level_sprite_graphics_setting = v0;
  UploadGraphicsFiles();
  RtlPpuWrite(TMW, 0x11);
  RtlPpuWrite(TS, 0);
  RtlPpuWrite(TSW, 0);
  mirror_bg1_and2_window_mask_settings = 2;
  mirror_object_and_color_window_settings = 50;
  mirror_color_math_initial_settings = 32;
  InitializeStatusBarTilemap();
  ManipulateMode7Image();
  GameMode12_PrepareLevel_009860();
}

void GameMode12_PrepareLevel_009860() {  // 009860
  PlayerDraw();
  UpdateCurrentPlayerPositionRAM();
  GameMode14_InLevel_HandlePlayerState();
  player_yspeed = 0;
  ProcessNormalSprites();
  ResetSpritesFunc(0);
}

void GameMode14_InLevel_InMode7Level() {  // 00987d
  ManipulateMode7Image();
  if ((misc_nmito_use_flag & 0x40) != 0) {
    if (misc_nmito_use_flag & 1 ||
        (HandleStandardLevelCameraScroll(), HandleScrollSpriteAndLayer3Scrolling(), misc_currently_active_boss == 4)) {
      ResetSpritesFunc(0);
    } else {
      GameMode14_InLevel_0086C7();
      GameMode14_InLevel_02827D();
    }
  } else {
    ResetSpritesFunc(0);
    GameMode14_InLevel_03C0C6();
  }
}

void UploadMode7KoopaBossesAndLavaAnimation() {  // 0098a9
  int8 v0 = misc_nmito_use_flag & 1;
  if (!(misc_nmito_use_flag & 1)) {
    uint8 v1 = (counter_local_frames >> 2) & 6;
    SmwCopyToVram(0x7800, g_ram + kLevelTileAnimations_FrameData[(v1 + 0xa0) >> 1], 0x80);    
    v0 = 0;
  }
  uint16 v2 = 4;
  uint8 v3 = 6;
  if (v0) {
    v2 = 8;
    v3 = 22;
  }
  uint16 r0w = v2;
  uint16 r2w = 0xc680;
  do {
    SmwCopyToVramLow(kUploadMode7KoopaBossesAndLavaAnimation_VRAMAddressToUpload[v3 >> 1],
        g_ram + r2w, r0w);
    r2w += r0w;
    v3 -= 2;
  } while ((v3 & 0x80) == 0);
}

void GameMode12_PrepareLevel_PrepareNonIggyLarryRoom() {  // 009925
  int16 v7;
  int16 v10;

  HIBYTE(player_ypos) = 0;
  player_xpos = 32;
  mirror_current_layer1_xpos = 0;
  PointU16 *pt = get_PointU16(misc_layer1_pos, 0);
  pt->x = 0;
  mirror_current_layer1_ypos = 0;
  pt->y = 0;
  mirror_m7_center_xpos = 128;
  mirror_m7_center_ypos = 160;
  BufferPalettesRoutines_ReznorAndMode7KoopaBosses();
  ProcessNormalSprites();
  uint8 v1 = -64;
  int8 v2 = -96;
  if (misc_nmito_use_flag & 1) {
    flag_layer1_horiz_scroll_level_setting = 0;
  } else {
    uint16 v3 = 704;
    int16 v4 = kPlayerState00_DATA_00F8E8[misc_currently_active_boss];
    if (v4 < 0)
      v3 = 0xfb80;
    if (v4 == 18)
      v3 = 800;
    uint16 r0w = v3;
    uint16 v5 = 0;
    int16 v6 = 0xc05a;
    do {
      *(uint16 *)&stripe_image_upload_data[v5] = v6;
      int8 v8 = v6;
      LOBYTE(v7) = HIBYTE(v6);
      HIBYTE(v7) = v8;
      v7 += 128;
      uint8 v9 = v7;
      LOBYTE(v7) = HIBYTE(v7);
      HIBYTE(v7) = v9;
      *(uint16 *)&stripe_image_upload_data[v5 + 132] = v7;
      v10 = __PAIR16__(v7, v9) - r0w;
      int8 v11 = v10;
      LOBYTE(v10) = HIBYTE(v10);
      HIBYTE(v10) = v11;
      *(uint16 *)&stripe_image_upload_data[v5 + 264] = v10;
      *(uint16 *)&stripe_image_upload_data[v5 + 2] = 0x7f00;
      *(uint16 *)&stripe_image_upload_data[v5 + 134] = 0x7f00;
      *(uint16 *)&stripe_image_upload_data[v5 + 266] = 0x7f00;
      int16 v12 = 16;
      do {
        *(uint16 *)&stripe_image_upload_data[v5 + 4] = 0x38a2;
        *(uint16 *)&stripe_image_upload_data[v5 + 6] = 0x38a3;
        *(uint16 *)&stripe_image_upload_data[v5 + 68] = 0x38b2;
        *(uint16 *)&stripe_image_upload_data[v5 + 70] = 0x38b3;
        *(uint16 *)&stripe_image_upload_data[v5 + 136] = 0x2c80;
        *(uint16 *)&stripe_image_upload_data[v5 + 138] = 0x2c81;
        *(uint16 *)&stripe_image_upload_data[v5 + 200] = 0x2c82;
        *(uint16 *)&stripe_image_upload_data[v5 + 202] = 0x2c83;
        *(uint16 *)&stripe_image_upload_data[v5 + 268] = 0x28a0;
        *(uint16 *)&stripe_image_upload_data[v5 + 270] = 0x28a1;
        *(uint16 *)&stripe_image_upload_data[v5 + 332] = 0x28b0;
        *(uint16 *)&stripe_image_upload_data[v5 + 334] = 0x28b1;
        v5 += 4;
        --v12;
      } while (v12);
      v5 += 332;
      v6 = 0xc05e;
    } while (v5 < 0x318);
    *(uint16 *)&stripe_image_upload_data[v5] = 255;
    LoadStripeImage();
    v1 = -80;
    v2 = -112;
  }
  LOBYTE(player_ypos) = v2;
  GameMode12_PrepareLevel_009A1F(v1);
  SetupHDMAWindowingEffects_ClearWindowTable();
  if (misc_nmito_use_flag & 1)
    SetupHDMAWindowingEffects_0092A0();
  else
    sub_9291(0x1BE);
}

void GameMode12_PrepareLevel_009A1F(uint8 k) {  // 009a1f
  int8 v1 = 16;
  do {
    blocks_map16_table_lo[k] = 50;
    blocks_map16_table_lo[k + 432] = 50;
    blocks_map16_table_hi[k] = 50;
    blocks_map16_table_hi[k++ + 432] = 50;
    --v1;
  } while (v1);
  if (k == 0xC0)
    GameMode12_PrepareLevel_009A3D(0xD0);
}

void GameMode12_PrepareLevel_009A3D(uint8 k) {  // 009a3d
  int8 v1 = 16;
  do {
    blocks_map16_table_lo[k] = 5;
    blocks_map16_table_lo[k++ + 432] = 5;
    --v1;
  } while (v1);
}

void CheckWhichControllersArePluggedIn() {  // 009a74
  uint8 v2 = my_flags & 3;
  if (v2)
    v2 += ((v2 == 3) ? 0x80 : 0) - 1;
  io_controllers_plugged_in = v2;
}

void GameMode04_PrepareTitleScreen() {  // 009a8b
  CheckWhichControllersArePluggedIn();
  GameMode12_PrepareLevel();
  counter_timer_hundreds = 0;
  ClearLayer3Tilemap();
  graphics_stripe_image_to_upload = 3;
  LoadStripeImage();
  BufferPalettesRoutines_TitleScreen();
  UpdateEntirePalette();
  LoadOverworldSprites();
  misc_nmito_use_flag = 1;
  mirror_bg1_and2_window_mask_settings = 51;
  mirror_bg3_and4_window_mask_settings = 0;
  mirror_object_and_color_window_settings = 35;
  mirror_color_math_initial_settings = 18;
  GameMode06_CircleEffect_009443();
  timer_title_screen_input_timer = 16;
}

uint8 HandleMenuCursor_Main_ReturnsTwice(uint8 j) {  // 009ad0
  ++counter_blinking_cursor_frame;
  HandleMenuCursor_009E82(j);
  uint8 result = misc_blinking_cursor_pos;
  if ((io_controller_press1 & 0x90) != 0 || (io_controller_press2 & 0x80) != 0) {
    io_sound_ch3 = 1;
    misc_blinking_cursor_pos = 0;
    return result;
  } else {
    uint8 what = (io_controller_press1 | ((io_controller_press1 & 0x20) >> 3)) & 0xC;
    if (what != 0) {
      io_sound_ch3 = 6;
      counter_blinking_cursor_frame = 0;
      uint8 v2 = misc_blinking_cursor_pos + kHandleMenuCursor_DATA_009AC8[(what >> 2) - 1];
      if ((int8)v2 < 0)
        v2 = player_collision_var8a - 1;
      if (v2 >= player_collision_var8a)
        misc_blinking_cursor_pos = 0;
      else
        misc_blinking_cursor_pos = v2;
    }
    return 0xff;
  }
}

void GameMode09_EraseFile() {  // 009b1a
  uint8 v0;
  uint16 v3;

  FileSelectColorMath(g_lunar_magic ? palettes_background_color : 0x39C9, 0x60);
  if (((io_controller_press2 | io_controller_press1) & 0x40) != 0) {
    Gamemode_9_A_Common();
  } else {
    if ((v0 = HandleMenuCursor_Main_ReturnsTwice(8)) == 0xff)
      return;
    if (v0 == 3) {
      for (uint8 i = 2; (i & 0x80) == 0; --i) {
        int8 v2 = misc_which_file_to_erase & 1;
        misc_which_file_to_erase >>= 1;
        if (v2) {
          SmwCollect_OnErase(i);
          SmwQol_OnErase(i);
          uint8 v6 = i;
          HIBYTE(v3) = kSaveFileLocations_Hi[i];
          LOBYTE(v3) = kSaveFileLocations_Lo[i];
          uint16 v4 = v3;
          int16 v5 = 143;
          do {
            g_sram[v4] = 0;
            g_sram[v4++ + 429] = 0;
            --v5;
          } while (v5);
          i = v6;
        }
      }
      RtlWriteSram();
      GameMode07_TitleScreenDemo_FadeOutToTitleScreen();
    } else {
      misc_blinking_cursor_pos = v0;
      misc_which_file_to_erase |= kGameMode09_EraseFile_DATA_009B17[v0];
      BufferFileSelectText_Entry3(0, misc_which_file_to_erase);
    }
  }
}

void Gamemode_9_A_Common() {  // 009b2c
  --misc_game_mode;
  --misc_game_mode;
  misc_blinking_cursor_pos = 0;
  GameMode07_TitleScreenDemo_InitializeSaveData();
}

void DisplayingContinueEnd(uint8 a) {  // 009b88
  uint8 t;

  int8 v1 = a - 1;
  if (v1) {
    if (v1 == 1) {
      if ((t = HandleMenuCursor_Main_ReturnsTwice(0)) == 0xff)
        return;
      if (t)
        GameMode07_TitleScreenDemo_FadeOutToTitleScreen();
      else
        GameMode0A_PlayerSelect_Entry2();
    } else {
      Unreachable();
    }
  } else {
    GameMode08_FileSelect_SetStripeImage(0xC);
    ++flag_show_continue_and_end;
  }
}

void OwPrompt07_DisplayingSavePrompt() {  // 009bb0
  uint8 t;
  if ((t = HandleMenuCursor_Main_ReturnsTwice(6)) == 0xff)
    return;
  if (!t) {
    io_sound_ch3 = 0;
    io_sound_ch1 = 5;
    SaveGame();
  }
  CloseOwPrompt();
}

void SaveGame() {  // 009bc9
  uint16 v0 = PAIR16(kSaveFileLocations_Hi[misc_current_save_file], kSaveFileLocations_Lo[misc_current_save_file]);
  for (int k = v0; ; k += 288) {
    uint16 j = 0;
    uint16 sum = 0;
    do {
      uint8 v3 = ow_save_buffer[j];
      g_sram[k++] = v3;
      sum += v3;
    } while (++j < 0x8D);
    WORD(g_sram[k]) = 0x5a5a - sum;
    if (k >= 0x1ad)
      break;
  }
  RtlWriteSram();
  SmwCollect_OnSave(misc_current_save_file);
  SmwQol_OnSave(misc_current_save_file);
}

void CloseOwPrompt() {  // 009c13
  ++pointer_display_overworld_prompt;
  ++flag_message_window_size_change_direction;
  GameMode08_FileSelect_SetStripeImage(0x1B);
}

void GameMode07_TitleScreenDemo() {  // 009c64
  CheckWhichControllersArePluggedIn();
  if (GameMode07_TitleScreenDemo_009CBE()) {
    GameMode07_TitleScreenDemo_InitializeFileSelect();
  } else {
    DamagePlayer_DisableButtons();

    if (HAS_LM_FEATURE(kLmFeature_CustomTitleScreenDemo)) {
      if (LmHook_CustomTitleScreenDemo())
        GameMode14_InLevel();
      else
        misc_game_mode = 2;
      return;
    }

    uint8 v0 = misc_title_screen_movement_data_index;
    if (!--timer_title_screen_input_timer) {
      timer_title_screen_input_timer = kGameMode07_TitleScreenDemo_ItrCntrlrSqnc[misc_title_screen_movement_data_index + 1];
      v0 = misc_title_screen_movement_data_index + 2;
      misc_title_screen_movement_data_index += 2;
    }
    assert(v0 != 0);
    if (kGameMode07_TitleScreenDemo_ItrCntrlrSqnc[v0 - 2] == 0xFF) {
      GameMode07_TitleScreenDemo_FadeOutToTitleScreen();
    } else {
      uint8 v1 = kGameMode07_TitleScreenDemo_ItrCntrlrSqnc[v0 - 2] & 0xDF;
      io_controller_hold1 = v1;
      if (v1 == kGameMode07_TitleScreenDemo_ItrCntrlrSqnc[v0 - 2])
        v1 &= 0x9F;
      io_controller_press1 = v1;
      GameMode14_InLevel();
    }
  }
}

void GameMode07_TitleScreenDemo_FadeOutToTitleScreen() {  // 009c89
  misc_game_mode = 2;
}

void GameMode07_TitleScreenDemo_InitializeFileSelect() {  // 009c9f
  ResetSpritesFunc(0);
  RtlPpuWrite(TM, 4);
  RtlPpuWrite(TS, 0x13);

  // Ensure the black thing goes away at the intro
  RtlPpuWrite(WH0, 0);
  RtlPpuWrite(WH1, 0xff);

  mirror_hdmaenable = 0;
  GameMode07_TitleScreenDemo_InitializeSaveData();
}

void GameMode07_TitleScreenDemo_InitializeSaveData() {  // 009cb0
  misc_intro_level_flag = -23;
  InitializeSaveData();
  BufferFileSelectText();
  ++misc_game_mode;
}

uint8 GameMode07_TitleScreenDemo_009CBE() {  // 009cbe
  bool v0 = (io_controller_hold2 & 0xC0) == 0;
  if ((io_controller_hold2 & 0xC0) == 0)
    v0 = (io_controller_hold1 & 0xF0) == 0;
  return !v0;
}

void GameMode08_FileSelect() {  // 009cd1
  uint8 v0;

  FileSelectColorMath(g_lunar_magic ? palettes_background_color : 0x7393, 0x20);
  CheckWhichControllersArePluggedIn();
  if ((v0 = HandleMenuCursor_Main_ReturnsTwice(2)) == 0xff)
    return;

  ++*(uint16 *)&misc_game_mode;
  if (v0 == 3) {
    misc_which_file_to_erase = 0;
    BufferFileSelectText_Entry3(0, 0);
  } else {
    GameMode08_FileSelect_LoadFile(v0);
    ++misc_game_mode;
    GameMode08_FileSelect_SetStripeImage(0x12);
  }
}

// The chosen file into the save buffer (also the Continue enhancement's load path).
// Returns false when the file holds no save.
bool GameMode08_FileSelect_LoadFile(uint8 v0) {
  misc_current_save_file = v0;
  PairU16 v1 = BufferFileSelectText_009DB5(v0);
  SmwCollect_OnFileChosen(v0, v1.first != 0xffff);
  SmwQol_OnFileChosen(v0, v1.first != 0xffff);
  uint16 first = v1.first;
  uint16 second = v1.second;
  if (first == 0xffff)
    return false;
  uint16 v6 = first;
  misc_intro_level_flag = 0;
  uint8 r0 = -113;
  do {
    g_sram[second++] = g_sram[first++];
    --r0;
  } while (r0);
  uint16 v4 = v6;
  for (uint16 i = 0; i < 0x8D; ++i)
    ow_save_buffer[i] = g_sram[v4++];

  RtlWriteSram();
  return true;
}

void GameMode08_FileSelect_SetStripeImage(uint8 j) {  // 009d29
  graphics_stripe_image_to_upload = j;
  HandleMenuCursor_009ED4(0);
}

void FileSelectColorMath(uint16 a, uint8 j) {  // 009d30
  palettes_background_color = a;
  mirror_color_math_select_and_enable = j;
}

void BufferFileSelectText() {  // 009d38
  BufferFileSelectText_Entry3(0xCB, 0);
}


void BufferFileSelectText_Entry3(uint8 k, uint8 r5) {  // 009d3c
  uint16 kk = k;

  int16 v1 = k;
  for (uint16 i = 0; i != 204; ++i) {
    stripe_image_upload_data[i] = kFileSelectText_EraseFile[kk];
    kk = kk + 1;
  }
  uint8 r0 = 0x84;
  uint8 v3 = 2;
  do {
    int8 v4 = r5 & 1;
    r5 >>= 1;
    if (!v4) {
      uint16 first = BufferFileSelectText_009DB5(v3).first;
      if (first != 0xffff) {
        uint8 v7, second;
        if (g_sram[first + 140] < 0x60) {
          PairU16 v8 = HexToDec(g_sram[first + 140]);
          v7 = v8.first;
          second = v8.second;
        } else {
          second = 0x87;
          v7 = 0x88;
        }
        uint8 v9 = r0;
        stripe_image_upload_data[r0 + 4] = v7;
        if (!second)
          second = 0xfc;
        stripe_image_upload_data[v9 + 2] = second;
        stripe_image_upload_data[v9 + 3] = 56;
        stripe_image_upload_data[v9 + 5] = 56;
        int8 v10 = 3;
        do {
          *(uint16 *)&stripe_image_upload_data[v9 + 6] = 0x38fc;
          v9 += 2;
          --v10;
        } while (v10);
      }
    }
    r0 -= 36;
  } while ((int8)--v3 >= 0);
}

PairU16 BufferFileSelectText_009DB5(uint8 k) {  // 009db5
  uint16 v1;

  HIBYTE(v1) = kSaveFileLocations_Hi[k];
  LOBYTE(v1) = kSaveFileLocations_Lo[k];
  uint16 v2 = v1;
  uint16 i = v1 + 429;
  for (;;) {
    uint16 v9 = v2;
    uint16 v8 = i;
    uint16 sum = WORD(g_sram[v2 + 141]);
    uint16 v4 = 141;
    do {
      sum += g_sram[v2++];
    } while (--v4);

    if (sum == 0x5A5A)
      return MakePairU16(v9, v8);
    if (v9 >= 428)
      return MakePairU16(v9 == 428 ? v9 : 0xffff, v8);
    v2 = v8;
    i = v9;
  }
}

void GameMode0A_PlayerSelect() {  // 009dfa
  uint8 t;
  if (((io_controller_press2 | io_controller_press1) & 0x40) != 0) {
    --misc_game_mode;
    Gamemode_9_A_Common();
  } else {
    CheckWhichControllersArePluggedIn();
    if ((t = HandleMenuCursor_Main_ReturnsTwice(4)) == 0xff)
      return;
    flag_two_player_game = g_coop_enabled ? 0 : t;
    LoadSaveBufferData();
    LoadOverworldLayer2AndEventsTilemaps();
    GameMode0A_PlayerSelect_Entry2();
  }
}

void GameMode0A_PlayerSelect_Entry2() {  // 009e17
  io_music_ch1 = 0x80;
  players_lives[1] = -1;
  uint8 v0 = flag_two_player_game;
  do
    players_lives[v0--] = 4;
  while ((v0 & 0x80) == 0);
  player_current_life_count = 4;
  player_current_coin_count = 0;
  yoshi_carry_over_levels_flag = 0;
  player_current_power_up = 0;
  flag_show_continue_and_end = 0;
  *(uint16 *)players_coins = 0;
  *(uint16 *)players_power_up = 0;
  *(uint16 *)players_has_yoshi = 0;
  *(uint16 *)&player_current_item_box = 0;
  *(uint16 *)&player_mario_bonus_stars = 0;
  *(uint16 *)&player_mario_score_lo = 0;
  *(uint16 *)&player_luigi_score_lo = 0;
  player_mario_score_hi = 0;
  player_luigi_score_hi = 0;
  misc_exit_level_action = 0;
  player_current_character = 0;
  GameMode0A_PlayerSelect_009E62();
}

void GameMode0A_PlayerSelect_009E62() {  // 009e62
  SetKeepGameModeActiveTimer_OneFrame();
  misc_game_mode = 11;
}

void HandleMenuCursor_009E82(uint8 j) {  // 009e82
  uint8 v1 = kHandleMenuCursor_DATA_009E7E[misc_blinking_cursor_pos];
  if (((counter_blinking_cursor_frame ^ 0x1F) & 0x18) == 0)
    v1 = 0;
  uint8 r0w = v1;
  uint8 v2 = stripe_image_upload;
  int v3 = j >> 1;
  *(uint16 *)&player_collision_var8a = kHandleMenuCursor_DATA_009E6A[v3];
  uint16 r2w = *(uint16 *)&player_collision_var8a;
  uint16 v4 = kHandleMenuCursor_DATA_009E74[v3];
  do {
    WORD(stripe_image_upload_data[v2]) = swap16(v4);
    uint16 v10 = v4 + 64;
    WORD(stripe_image_upload_data[v2 + 2]) = 256;
    int16 v8 = 0x38fc;
    int8 v9 = r0w & 1;
    r0w >>= 1;
    if (v9)
      v8 = 0x3d2e;
    WORD(stripe_image_upload_data[v2 + 4]) = v8;
    v4 = v10;
    v2 += 6;
    --r2w;
  } while (r2w);
  HandleMenuCursor_009ED4(v2);
}

void HandleMenuCursor_009ED4(uint8 k) {  // 009ed4
  LOBYTE(stripe_image_upload) = k;
  stripe_image_upload_data[k] = -1;
}

void InitializeSaveData() {  // 009f06
  memset(ow_save_buffer, 0, 141);
  for (uint8 i = 7; (i & 0x80) == 0; --i)
    ow_save_buffer[LOBYTE(kInitializeSaveData_InitialLevelFlags[i])] = HIBYTE(kInitializeSaveData_InitialLevelFlags[i]);
  LmHook_InitializeSaveData();
  for (uint8 j = 21; (j & 0x80) == 0; --j)
    ow_save_buffer[j + 111] = kInitializeSaveData_InitialOWPlayerPos[j];
}

void SetKeepGameModeActiveTimer_OneFrame() {  // 009f29
  SetKeepGameModeActiveTimer_VariableFrames(1);
}

void SetKeepGameModeActiveTimer_VariableFrames(uint8 a) {  // 009f2b
  timer_keep_game_mode_active = a;
}

void GameModeXX_FadeInOrOut_MosaicFade() {  // 009f37
  if ((--timer_keep_game_mode_active & 0x80) != 0) {
    SetKeepGameModeActiveTimer_OneFrame();
    mirror_mosaic_size_and_bgenable += kGameModeXX_FadeInOrOut_DATA_009F31[misc_mosaic_direction];
    sub_9F4C(misc_mosaic_direction);
  }
}

void sub_9F4C(uint8 j) {  // 009f4c
  mirror_screen_display_register += kGameModeXX_FadeInOrOut_DATA_009F2F[j];
  if (mirror_screen_display_register == kGameModeXX_FadeInOrOut_DATA_009F33[j])
    GameModeXX_FadeInOrOut_GMMosaic();
  else
    GameModeXX_FadeInOrOut_009F66();
}

void GameModeXX_FadeInOrOut_GMMosaic() {  // 009f5b
  ++misc_game_mode;
  misc_mosaic_direction ^= 1;
  GameModeXX_FadeInOrOut_009F66();
}

void GameModeXX_FadeInOrOut_009F66() {  // 009f66
  RtlPpuWrite(MOSAIC, mirror_mosaic_size_and_bgenable | 3);
}

void GameModeXX_FadeInOrOut() {  // 009f6f
  if ((--timer_keep_game_mode_active & 0x80) != 0) {
    SetKeepGameModeActiveTimer_OneFrame();
    GameModeXX_FadeInOrOut_009F77();
  }
}

void GameModeXX_FadeInOrOut_009F77() {  // 009f77
  sub_9F4C(misc_mosaic_direction);
}

void GameMode28_ShowTheEnd() {  // 009f7c
  if ((--timer_keep_game_mode_active & 0x80) != 0) {
    SetKeepGameModeActiveTimer_VariableFrames(8);
    GameModeXX_FadeInOrOut_009F77();
  }
}

const uint8 *GetLayer3ImagePtr(int i) {
  return kLayer3ImagePtrs(i).ptr;
}

void InitializeLevelLayer3() {  // 009fb8
  uint8 v4;
  uint8 r0 = 3 * misc_level_tileset_setting;
  if (misc_level_layer3_settings) {
    uint8 v0 = r0 + misc_level_layer3_settings - 1;
    int8 v1 = kInitializeLevelLayer3_DATA_009F88[v0];
    if (v1 >= 0) {
      flag_layer3_tide_level = kInitializeLevelLayer3_DATA_009F88[v0];
      InitializeLevelLayer3_GenerateInteractiveTideWater();
      mirror_layer3_ypos = (flag_layer3_tide_level & ~1) ? 64 : 112;
      ScrollSecondInteractiveLayer();
      goto LABEL_15;
    }
    int8 v3 = 2 * v1;
    if (v3 >= 0) {
      if (v3) {
        if (misc_level_tileset_setting != 1 && misc_level_tileset_setting != 3)
          goto LABEL_16;
        mirror_layer3_xpos = mirror_current_layer1_xpos >> 1;
        v4 = -64;
        goto LABEL_14;
      }
      for (uint8 i = 7; (i & 0x80) == 0; --i)
        *((uint8 *)&palettes_palette_mirror[12] + i) = *((uint8 *)kGlobalPalettes_Layer3Smasher + i);
    }
  }
  ++flag_disable_layer3_scroll;
  v4 = -48;
LABEL_14:
  mirror_layer3_ypos = v4;
LABEL_15:
  mirror_color_math_select_and_enable &= ~4;
LABEL_16:
  if (misc_level_layer3_settings) {
    uint8 v6 = r0 + misc_level_layer3_settings - 1;
    LoadStripeImage_UploadToVRAM(GetLayer3ImagePtr(v6));
  }
}

void InitializeLevelLayer3_GenerateInteractiveTideWater() {  // 00a045
  if (HAS_LM_FEATURE(kLmFeature_TideWaterTweak)) {
    LmHook_InitializeLevelLayer3_GenerateInteractiveTideWater();
    return;
  }
  for (uint16 i = 256; i < 0x1B00; i += 256) {
    int16 v1 = 88;
    do {
      *(uint16 *)&ow_byte_7EE000[i + 768] = 0;
      i += 2;
      --v1;
    } while (v1);
  }
  misc_level_layout_flags |= 0x80;
}

void GameMode0C_LoadOverworld() {  // 00a087
  TurnOffIO();
  if (ow_warping_on_pipe_or_star_flag)
    HandleOverworldStarPipeWarp_SetPlayerDestination();
  ClearOverworldAndCutsceneRAM();
  if (misc_intro_level_flag) {
    timer_title_screen_input_timer = -80;
    if (!HAS_LM_FEATURE(kLmFeature_DontResetOwPlayersMap))
      ow_players_map[0] = 0;
    mirror_mosaic_size_and_bgenable = -16;
    misc_game_mode = 16;
    return;
  }
  ClearLayer3Tilemap();
  HandleSPCUploads_UploadOverworldMusicBank();
  SetStandardPPUSettings();
  misc_music_register_backup = 0;
  uint8 v0 = player_current_character;
  if ((player_current_life_count & 0x80) != 0)
    ++pointer_display_overworld_prompt;
  players_lives[player_current_character] = player_current_life_count;
  players_power_up[v0] = player_current_power_up;
  players_coins[v0] = player_current_coin_count;
  uint8 v1 = yoshi_carry_over_levels_flag;
  if (yoshi_carry_over_levels_flag)
    v1 = yoshi_current_yoshi_color;
  players_has_yoshi[v0] = v1;
  players_item_box[v0] = player_current_item_box;
  mirror_color_math_initial_settings = 3;
  uint8 v2 = 48;
  uint8 v3 = 21;
  if (flag_show_continue_and_end) {
    LoadSaveBufferData();
    if (!counter_events_triggered) {
      GameMode07_TitleScreenDemo_FadeOutToTitleScreen();
      ++misc_game_mode;
      return;
    }
    LoadOverworldLayer2AndEventsTilemaps();
    palettes_background_color = 0x318c;
    mirror_object_and_color_window_settings = 48;
    mirror_color_math_initial_settings = 32;
    v2 = -77;
    v3 = 23;
  }
  SetVisibleLayers(v2, v3, 2);
  RtlPpuWrite(TMW, v3);
  RtlPpuWrite(TSW, 2);
  LoadOverworldLayer1AndEvents();
  int v4 = (uint8)(2 * ow_players_map[player_current_character]) >> 1;
  mirror_current_layer1_xpos = kGameMode0C_LoadOverworld_DATA_00A06B[v4];
  mirror_current_layer2_xpos = mirror_current_layer1_xpos;
  mirror_current_layer1_ypos = kGameMode0C_LoadOverworld_DATA_00A079[v4];
  mirror_current_layer2_ypos = mirror_current_layer1_ypos;
  if (g_lunar_magic)
    LmHook_GameMode0C_LoadOverworld(v4);
  UploadGraphicsFiles();
  LmHook_OwGraphicsDecompress();
  BufferPalettesRoutines_Overworld();
  UpdateEntirePalette();
  graphics_stripe_image_to_upload = 6;
  LoadStripeImage();
  LoadOverworldLifeCounter();
  LoadStripeImage();
  GameMode0C_LoadOverworld_048D91();
  InitializeOverworldTilemaps();
  mirror_oamaddress_lo = 0xf0;
  CompressOamEntExt();
  LoadStripeImage();
  pointer_current_overworld_process = 0;
  SetKeepGameModeActiveTimer_OneFrame();
  misc_nmito_use_flag = 2;
  for (uint16 i = 446; (i & 0x8000) == 0; i -= 2) {
    misc_hdmawindow_effect_table[i] = 0;
    misc_hdmawindow_effect_table[i + 1] = -1;
  }
  SetupHDMAWindowingEffects_0092A0();
  ++misc_game_mode;
}

void LoadSaveBufferData() {  // 00a195
  for (uint16 i = 140; (i & 0x8000) == 0; --i)
    ow_level_tile_settings[i] = ow_save_buffer[i];
}

void ClearOverworldAndCutsceneRAM() {  // 00a1a6
  for (int16 i = 189; i >= 0; --i)
    *((uint8 *)&mirror_current_layer1_xpos + (uint16)i) = 0;
  for (int16 j = 0x7ce; j >= 0; --j)
    *(&timer_prevent_pause + (uint16)j) = 0;
}

void GameMode0E_ShowOverworld() {  // 00a1be
  CheckWhichControllersArePluggedIn();
  ++counter_local_frames;
  ResetSpritesFunc(0);
  GameMode0E_ShowOverworld_Bank04();
  CompressOamEntExt();
}

void GameMode14_InLevel() {  // 00a1da
  if (misc_display_message) {
    DisplayMessage();
  } else {
    uint8 v0 = flag_active_bonus_game;
    if (flag_active_bonus_game) {
      v0 = timer_bonus_game_end;
      if (timer_bonus_game_end) {
        if (timer_bonus_game_end < 0x40) {
          DamagePlayer_DisableButtons();
          if (v0 < 0x1C) {
            PlayerState00_SetMarioPeaceImg();
            v0 = 13;
            player_current_state = 13;
          }
        }
      }
    }
    if (timer_end_level | (uint8)(player_current_state | v0)) {
      io_controller_hold1 &= ~4;
      io_controller_press1 &= ~0x40;
      io_controller_press2 &= ~0x40;
    }
    if (timer_prevent_pause) {
      --timer_prevent_pause;
    } else if ((io_controller_press1 & 0x10) != 0 && !timer_end_level && player_current_state < 9) {
      timer_prevent_pause = 60;
      uint8 v1 = 18;
      flag_pause ^= 1;
      if (flag_pause)
        v1 = 17;
      io_sound_ch1 = v1;
    }
    if (flag_pause) {
      if ((io_controller_hold1 & 0x20) != 0 && (ow_level_tile_settings[ow_level_number_lo] & 0x80) && (int8)misc_exit_level_action <= 0) {
        misc_exit_level_action = 0x80;
        ++counter_enemy_rollcall_screen;
        misc_game_mode = 11;
      }
    } else {
      if ((misc_nmito_use_flag & 0x80) == 0) {
        ResetSpritesFunc(0);
        Coop_Camera();
        HandleScrollSpriteAndLayer3Scrolling();
        CheckIfLevelTilemapsNeedScrollUpdate();
        if (HAS_HACK(kHack_Walljump))
          HackHandleWalljump();
        LmHook_LevelTileAnimations();
      } else {
        GameMode14_InLevel_InMode7Level();
      }
      uint16 v2 = mirror_current_layer1_ypos;
      shaking_layer1_disp_y = 0;
      uint8 v3 = timer_shake_layer1;
      if (timer_shake_layer1) {
        --timer_shake_layer1;
        LOBYTE(shaking_layer1_disp_y) = kGameMode14_InLevel_GrndShakeDispYLo[v3 & 3];
        HIBYTE(shaking_layer1_disp_y) = kGameMode14_InLevel_GrndShakeDispYHi[v3 & 3];
        mirror_current_layer1_ypos += shaking_layer1_disp_y;
      }
      UpdateStatusBarCounters();
      Coop_PrepareDraw();
      OamOwner_Begin();
      if (!Coop_Waiting()) PlayerDraw();
      OamOwner_EndAt(player_xpos, player_ypos);
      UpdateCurrentPlayerPositionRAM();
      GameMode14_InLevel_00C47E();
      ProcessNormalSprites();
      GameMode14_InLevel_Bank02();
      mirror_current_layer1_ypos = v2;
      CompressOamEntExt();
    }
  }
}

void UpdateCurrentPlayerPositionRAM() {  // 00a2f3
  player_current_xpos = player_xpos;
  player_current_ypos = player_ypos;
}

const uint16 *GetPlayerPalette() {
  return kPlayerPalettes + ((pointer_player_palette - 0xb2c8) >> 1);
}

void UploadPlayerGFX() {  // 00a300
  if (player_number_of_tiles_to_update) {
    RtlUpdatePalette(GetPlayerPalette(), 0x86, 10);
  }
  SmwCopyToVram(0x67f0, g_ram + (graphics_dynamic_sprite_tile7 ? graphics_dynamic_sprite_tile7 : 0x2000), 0x20);

  uint8 v0 = 0;
  do {
    uint16 t = *(uint16 *)&graphics_dynamic_sprite_pointers_top_lo[v0];
    SmwCopyToVram(0x6000 + v0 * 0x10, g_ram + (t ? t : 0x2000), 0x40);
    v0 += 2;
  } while (v0 < player_number_of_tiles_to_update);

  uint8 v1 = 0;
  do {
    uint16 t = *(uint16 *)&graphics_dynamic_sprite_pointers_bottom_lo[v1];
    // bugfix to make predictable behavior
    SmwCopyToVram(0x6100 + v1 * 0x10, g_ram + (t ? t : 0x2000), 0x40);
    v1 += 2;
  } while (v1 < player_number_of_tiles_to_update);
}

void UploadLevelExAnimationData() {  // 00a390
  if (graphics_tile_anim_vramaddress3)
    SmwCopyToVram(graphics_tile_anim_vramaddress3, g_ram + graphics_tile_anim_source_address3, 0x80);
  if (graphics_tile_anim_vramaddress2)
    SmwCopyToVram(graphics_tile_anim_vramaddress2, g_ram + graphics_tile_anim_source_address2, 0x80);
  uint16 v0 = graphics_tile_anim_vramaddress1;
  if (graphics_tile_anim_vramaddress1) {
    if (v0 == 0x800) {
      SmwCopyToVram(graphics_tile_anim_vramaddress1, g_ram + graphics_tile_anim_source_address1, 0x40);
      SmwCopyToVram(0x900, g_ram + graphics_tile_anim_source_address1 + 64, 0x40);
    } else {
      SmwCopyToVram(graphics_tile_anim_vramaddress1, g_ram + graphics_tile_anim_source_address1, 0x80);
    }
  }
  if (g_lunar_magic)
    LmHook_UploadLevelAnimations();
  UploadLevelAnimations_YellowFlash(0x64);
}

void UploadLevelAnimations_YellowFlash(uint8 a) {  // 00a41c
  UploadLevelAnimations_RedFlash(a, 0);
}

void UploadLevelAnimations_RedFlash(uint8 a, uint8 r0) {  // 00a41e
  RtlPpuWrite(CGADD, a);
  uint8 v1 = r0 + ((uint8)(counter_local_frames & 0x1C) >> 1);
  RtlPpuWrite(CGDATA, *((uint8 *)kGlobalPalettes_Flashing + v1));
  RtlPpuWrite(CGDATA, *((uint8 *)kGlobalPalettes_Flashing + v1 + 1));
}

void RestoreSP1AfterMarioStart() {  // 00a436
  if (flag_restoresp1_tiles_after_mario_start && !g_lunar_magic) {
    flag_restoresp1_tiles_after_mario_start = 0;
    SmwCopyToVram(0x64a0, g_ram + 0xbf6, 0xc0);
    SmwCopyToVram(0x65a0, g_ram + 0xcb6, 0xc0);
  }
}

static const uint16 kUpdatePaletteFromIndexedTable_DATA_00A47F[3] = {
  0x682, 0x0905, 0x0703
};

void UpdatePaletteFromIndexedTable() {  // 00a488
  if (palettes_palette_upload_table_index == 0xff)
    return;

  const uint8 *p = g_ram + kUpdatePaletteFromIndexedTable_DATA_00A47F[palettes_palette_upload_table_index / 3];
  int n;
  while ((n = p[0]) != 0) {
    RtlUpdatePalette((uint16 *)(p + 2), p[1], n >> 1);
    p += 2 + n;
  }
  UpdatePaletteFromIndexedTable_00AE47();
  if (!palettes_palette_upload_table_index) {
    palettes_dynamic_palette_upload_index = 0;
    palettes_dynamic_palette_bytes_to_upload = 0;
  }
  palettes_palette_upload_table_index = 0;
}

void UploadOverworldExAnimationData() {  // 00a4e3
  SmwCopyToVram(0x750, g_ram + 0xaf6, 0x160);
  if (pointer_current_overworld_process != 10) {
    UploadLevelAnimations_YellowFlash(0x6D);
    UploadLevelAnimations_RedFlash(0x7D, 16);
  }
}

void UploadOverworldLayer1And2Tilemaps(uint8 j) {  // 00a529
  uint32 ram = ow_players_map[(uint8)player_current_characterx4 >> 2] ? 0x16000 : 0x14000;
  ram += kUploadOverworldLayer1And2Tilemaps_DATA_00A525[j] << 8;
  SmwCopyToVram(
      (kUploadOverworldLayer1And2Tilemaps_DATA_00A521[j] + 48) << 8,
      g_ram + ram, 0x800);
  SmwCopyToVram((kUploadOverworldLayer1And2Tilemaps_DATA_00A521[j] + 32) << 8, g_ram + 0xe400, 0x800);
}

void GameMode12_PrepareLevel() {  // 00a59c
  ClearLayer3Tilemap();
  DamagePlayer_DisableButtons();
  flag_upload_load_screen_letters_tovram = 0;
  if (g_lunar_magic)
    LmHook_SetStandardPPUSettings();
  else
    SetStandardPPUSettings();
  InitializeStatusBarTilemap();
  InitializeLevelLayer1And2Tilemaps();
  if ((misc_nmito_use_flag & 0x80) == 0) {
    UploadGraphicsFiles();
    BufferPalettesRoutines_Levels();
    if (g_lunar_magic)
      LmHook_PrepareLevel();
    GameMode12_PrepareLevel_InitializeLayer3RAM();
    InitializeLevelLayer3();
    InitializeLevelTileAnimations();
    SetupHDMAWindowingEffects_EndHDMA();
    GameMode12_PrepareLevel_009860();
  } else {
    GameMode12_PrepareLevel_PrepareMode7Level();
  }
  UpdateEntirePalette();
  SetKeepGameModeActiveTimer_OneFrame();
  UpdateStatusBarCounters();
  uint8 *v0 = g_ram + 0x905;
  uint8 *v1 = g_ram + 0x703;
  if (HAS_LM_FEATURE(kLmFeature_Copy512colors) && misc_nmito_use_flag != 0x80)
    MemCpy(v0, v1, 0x200);
  else
    MemCpy(v0, v1, 0x1F0);
  palettes_copy_of_background_color = palettes_background_color;
  GameMode12_PrepareLevel_00919B();
  CompressOamEntExt();
  ++misc_game_mode;
}

void InitializeLevelTileAnimations() {  // 00a5f9
  counter_local_frames &= 0x18;
  do {
    LmHook_LevelTileAnimations();
    UploadLevelExAnimationData();
    ++counter_local_frames;
  } while ((counter_local_frames & 7) != 0);
}

void InitializeLevelRAM() {  // 00a635
  int8 v0 = 0;
  if (spr45_directional_coins_despawn_timer | timer_silver_pswitch | timer_blue_pswitch)
    goto LABEL_4;
  if (!timer_star_power)
    goto LABEL_6;
  v0 = misc_music_register_backup;
  if ((misc_music_register_backup & 0x80) != 0)
LABEL_4:
    v0 = misc_music_register_backup & 0x7F;
  misc_music_register_backup = v0 | 0x40;
  timer_blue_pswitch = 0;
  timer_silver_pswitch = 0;
  spr45_directional_coins_despawn_timer = 0;
  timer_star_power = 0;
LABEL_6:
  if (blocks_give_life_in_bonus_flags_row5 |
      blocks_give_life_in_bonus_flags_row4 | blocks_give_life_in_bonus_flags_row3 |
              blocks_give_life_in_bonus_flags_row2 | blocks_give_life_in_bonus_flags_row1)
    flag_prevent_coin_bonus_game_replay = blocks_give_life_in_bonus_flags_row5 | blocks_give_life_in_bonus_flags_row4 |
                                          blocks_give_life_in_bonus_flags_row3 | blocks_give_life_in_bonus_flags_row2 |
                                          blocks_give_life_in_bonus_flags_row1;
  uint8 v1 = 35;
  do
    g_ram[0x70 + v1--] = 0;
  while (v1);
  uint8 v2 = 55;
  do
    *(&pointer_current_overworld_process + v2--) = 0;
  while (v2);
  unusedram_got_invincible_star_from_goal *= 2;
  timer_display_player_kicking_pose = 0;
  timer_display_player_pick_up_pose = 0;
  timer_level_end_fade = 0;
  yoshi_in_pipe = 0;
  if (misc_level_tileset_setting < 0x10 && kInitializeLevelRAM_DATA_00A625[misc_level_tileset_setting] >> 1 &&
      !(flag_disable_no_yoshi_intro | (uint8)(counter_sublevels_entered | flag_show_player_start))) {
    if (flag_override_no_yoshi_intro_for_midway_entrance) {
      PlayerState0A_NoYoshiCutscene_00C90A();
      InitializeLevelRAM_00A6CC(1);
    } else {
      player_in_air_flag = 0;
      if (g_lunar_magic) {
        lm_var13CD = 0;
        flag_got_midpoint = 0;
        lunar_magic_FE = 0;
      }
      player_facing_direction = 1;
      player_pipe_action = 1;
      if (yoshi_carry_over_levels_flag)
        InitializeLevelRAM_00A6C7(0xA, 0xF);
      else
        InitializeLevelRAM_00A6C7(0xA, 0);
    }
  } else {
    InitializeLevelRAM_00A6CC(1);
  }
}

void InitializeLevelRAM_00A6C7(uint8 k, uint8 j) {  // 00a6c7
  player_current_state = k;
  player_timer_pipe_warping = j;
}

void InitializeLevelRAM_00A6CC(uint8 j) {  // 00a6cc
  uint8 v4;
  if ((uint8)mirror_current_layer1_ypos != 0xC0)
    ++flag_enable_vert_scroll;
  uint8 v1 = misc_level_header_entrance_settings;
  if (!misc_level_header_entrance_settings)
    goto LABEL_8;
  if (misc_level_header_entrance_settings == 5) {
    int8 v2 = 0;
    if (misc_level_header_entrance_settings >= 5)
      v2 = 0x80;
    flag_ice_level = (flag_ice_level >> 1) + v2;
LABEL_8:
    player_facing_direction = j;
    player_in_air_flag = 36;
    flag_sprites_locked = 0;
    if (timer_end_level_via_keyhole) {
      misc_music_register_backup |= 0x7F;
      LOBYTE(player_on_tilting_platform_xpos) = player_xpos | 4;
      LOBYTE(player_on_tilting_platform_ypos) = player_ypos + 16;
    }
    if (in_yoshi_wings_bonus_area) {
      player_current_state = 8;
      LOBYTE(player_ypos) = -96;
      player_yspeed = -112;
    }
    return;
  }
  if (misc_level_header_entrance_settings >= 6) {
    if (misc_level_header_entrance_settings == 6) {
      player_facing_direction = j;
      player_cape_image = j;
      yoshi_in_pipe = -1;
      LOBYTE(player_xpos) = player_xpos | 8;
      LOBYTE(player_ypos) = player_ypos | 2;
      InitializeLevelRAM_00A6C7(7, 0x20);
      return;
    }
    flag_underwater_level = j;
    if (timer_end_level_via_keyhole | flag_override_no_yoshi_intro_for_midway_entrance)
      goto LABEL_8;
    v1 = 4;
  }
  player_pipe_action = v1 + 3;
  yoshi_in_pipe = ((uint8)(v1 + 3) >> 1) - 1;
  player_facing_direction = kInitializeLevelRAM_DATA_00A60D[v1 - 1];
  uint8 v3 = 5;
  if ((uint8)(v1 + 3) < 6 ||
      (LOBYTE(player_xpos) = player_xpos | 8, v3 = 6, v4 = 30, (uint8)(v1 + 3) >= 7) && (v4 = 15, player_current_power_up)) {
    v4 = 28;
  }
  player_yspeed = v4;
  InitializeLevelRAM_00A6C7(v3, v4);
  if (player_riding_yoshi_flag) {
    player_timer_pipe_warping += kInitializeLevelRAM_DATA_00A621[player_pipe_action - 4];
    player_xpos += kInitializeLevelRAM_DATA_00A611[player_pipe_action - 4];
    player_ypos += kInitializeLevelRAM_DATA_00A619[player_pipe_action - 4];
  }
}

void GameMode11_LoadSublevel_00A796() {  // 00a796
  uint16 v0;
  if (flag_layer2_vert_scroll_level_setting) {
    if (flag_layer2_vert_scroll_level_setting == 1) {
      v0 = mirror_current_layer2_ypos - mirror_current_layer1_ypos;
    } else {
      int16 v1 = mirror_current_layer1_ypos >> 1;
      if (flag_layer2_vert_scroll_level_setting != 2)
        v1 = mirror_current_layer1_ypos >> 3;
      v0 = mirror_current_layer2_ypos - v1;
    }
    camera_layer2_ypos_relative_to_layer1 = v0;
  }
  player_relative_position_needed_to_scroll_screen = 128;
}

void UploadLoadingLettersTiles() {  // 00a7c2
  SmwCopyToVram(0x6000, g_ram + 0x1977b, 0xc0);
  SmwCopyToVram(0x6100, g_ram + 0x1983B, 0xc0);
  SmwCopyToVram(0x64a0, g_ram + 0x198fB, 0xc0);
  SmwCopyToVram(0x65a0, g_ram + 0x199bb, 0xc0);
}

void BufferLoadingLetterTiles() {  // 00a82d
  uint8 *p0 = LmHook_GraphicsDecompress(0xF);
  if (flag_active_bonus_game)
    p0 += 48;
  uint16 v0 = 0;
  do {
    int16 v1 = 8;
    do {
      *(uint16 *)&graphics_decompressed_loading_letters[v0] = WORD(*p0);
      v0 += 2;
      p0 += 2;
      --v1;
    } while (v1);
    int16 v2 = 8;
    do {
      *(uint16 *)&graphics_decompressed_loading_letters[v0] = p0[0];
      v0 += 2;
      p0 += 1;
      --v2;
    } while (v2);
  } while (v0 < 0x300);
  if (!g_lunar_magic) {
    LmHook_GraphicsDecompress(0);
    p0 = g_ram + 0xb3f0;
    uint16 v3 = 0;
    do {
      int16 v4 = 8;
      do {
        decompressed_gfx_plus_256[v3 >> 1] = WORD(p0[0]);
        v3 += 2;
        p0 += 2;
        --v4;
      } while (v4);
      int16 v5 = 8;
      do {
        decompressed_gfx_plus_256[v3 >> 1] = p0[0];
        v3 += 2;
        p0 += 1;
        --v5;
      } while (v5);
      if (v3 == 192)
        p0 = &g_ram[0xb570];
    } while (v3 < 0x180);
  }
  flag_upload_load_screen_letters_tovram = 1;
  flag_restoresp1_tiles_after_mario_start = 1;
}

void UploadGraphicsFiles_Layer3() {  // 00a993
  for(int i = 0; i < 4; i++) {
    const uint8 *p0 = GraphicsDecompress(40 + i);
    SmwCopyToVram(0x4000 + i * 0x400, p0, 0x800);
  }
  UploadGraphicsFiles_UploadGFXFile(0x6000, 0, 0);
}

void UploadGraphicsFiles() {  // 00a9da
  uint8 arr[4];

  bool lunar_magic_upload_hack = HAS_LM_FEATURE(kLmFeature_GfxUpload);

  for (int i = 0; i < 4; i++)
    arr[3 - i] = kUploadGraphicsFiles_SpriteGFXList[4 * graphics_level_sprite_graphics_setting + i];
  for(int i = 3; i >= 0; i--) {
    uint16 vmaddr = kUploadGraphicsFiles_DATA_00A9D2[i] << 8;
    if (lunar_magic_upload_hack || misc_currently_loaded_sprite_graphics_files[i] != arr[i])
      UploadGraphicsFiles_UploadGFXFile(vmaddr, arr[i], i + 8);
  }
  memcpy(misc_currently_loaded_sprite_graphics_files, arr, 4);
  if (misc_level_tileset_setting >= 0xFE) {
    if (misc_level_tileset_setting != 0xFE)
      ConvertGFX27IntoNormallFormat(RtlGetVramAddr());
    for(int i = 0; i < 4; i++)
      misc_currently_loaded_sprite_graphics_files[i + 4] = 0x80;
  } else {
    for (int i = 0; i < 4; i++)
      arr[3 - i] = kUploadGraphicsFiles_FGAndBGGFXList[4 * misc_level_tileset_setting + i];

    static const uint8 kBgVramAddrs[6] = { 0x28,0x20,0x18,0x10,   8,   0 };
    if (lunar_magic_upload_hack && lm_var9 == 0x42) {
      for(int i = 5; i >= 0; i--)
        UploadGraphicsFiles_UploadGFXFile(kBgVramAddrs[i] << 8, (i < 2) ? 0xff : arr[i - 2], i + 2);
    } else {
      for(int i = 3; i >= 0; i--) {
        if (lunar_magic_upload_hack || misc_currently_loaded_sprite_graphics_files[i + 4] != arr[i])
          UploadGraphicsFiles_UploadGFXFile(kBgVramAddrs[i + 2] << 8, arr[i], i + 4);
      }
    }
    memcpy(&misc_currently_loaded_sprite_graphics_files[4], arr, 4);
    if (lunar_magic_upload_hack)
      LmHook_UploadGraphicsFiles();
  }
}

void UploadGraphicsFiles_UploadGFXFile(uint16 dst_addr, uint8 j, uint8 index) {  // 00aa6b
  uint16 v4;
  uint16 v11;
  uint16 *dst = RtlGetVramAddr() + dst_addr;
  const uint8 *p0;

  bool lunar_magic_upload_hack = HAS_LM_FEATURE(kLmFeature_GfxUpload);

  p0 = lunar_magic_upload_hack ? LmHook_UploadGFXFile(j, index) : GraphicsDecompress(j);
  if (j == 1 && (ow_level_tile_settings[73] & 0x80) != 0) {
    p0 = GraphicsDecompress(0x31);
    j = 1;
  }

  bool lm_flag = HAS_LM_FEATURE(kLmFeature_4bppgfx);
  bool lm_flag2 = HAS_LM_FEATURE(kLmFeature_NonStdGfxAA8D);

  if (misc_level_tileset_setting >= 0x11 && j == (lm_flag2 ? 0x32 : 8) || j == (lm_flag2 ? 0x32 : 30)) {
    uint16 r10w = -256;
    for (int8 i = 127; i >= 0; --i) {
      for (int8 k = 7; k >= 0; --k) {
        v11 = WORD(*p0);
        *dst++ = v11;
        *(uint16 *)&graphics_3_bppto4_bppbuffer[(uint8)k] = WORD(p0[0]) | swap16(v11);
        p0 += 2;
      }
      int step = lm_flag ? 2 : 1;
      for (int8 m = 7; m >= 0; --m) {
        const uint8 *v14 = p0;
        uint16 r12w = *v14;
        *dst++ = r12w | r10w & (*(uint16 *)&graphics_3_bppto4_bppbuffer[(uint8)m] | swap16(*(uint16 *)v14));
        p0 += step;
      }
    }
  } else {
    uint16 r10w = 0;
    int16 v1 = -1;
    if (j != 1 && j != 23)
      v1 = 0;
    *(uint16 *)flag_alter3_bppto4_bppconversion = v1;
    for (int8 n = 127; n >= 0; --n) {
      if (*(uint16 *)flag_alter3_bppto4_bppconversion) {
        if ((uint8)n >= 0x7E || (uint8)n >= 0x6E && (uint8)n < 0x70)
          r10w = -256;
        else
          r10w = 0;
      }
      if (lm_flag) {
        for (int8 ii = 15; ii >= 0; --ii) {
          v4 = WORD(*p0);
          *dst++ = v4;
          p0 += 2;
        }
      } else {
        for (int8 ii = 7; ii >= 0; --ii) {
          v4 = WORD(*p0);
          *dst++ = v4;
          *(uint16 *)&graphics_3_bppto4_bppbuffer[(uint8)ii] = WORD(p0[0]) | swap16(v4);
          p0 += 2;
        }
        for (int8 jj = 7; jj >= 0; --jj) {
          uint16 r12w = p0[0];
          const uint8 *v7 = p0;
          *dst++ = r12w | r10w & (*(uint16 *)&graphics_3_bppto4_bppbuffer[(uint8)jj] | swap16(*(uint16 *)v7));
          ++p0;
        }
      }
    }
  }
}

