void ConvertGFX27IntoNormallFormat(uint16 *dst) {  // 00ab42
  const uint8 *p = GraphicsDecompress(0x27);
  for (int i = 0x3ff; i >= 0; --i) {
    uint32 d = p[0] << 16 | p[1] << 8 | p[2];
    HIBYTE(*dst++) = (d >> 21) & 7;
    HIBYTE(*dst++) = (d >> 18) & 7;
    HIBYTE(*dst++) = (d >> 15) & 7;
    HIBYTE(*dst++) = (d >> 12) & 7;
    HIBYTE(*dst++) = (d >> 9) & 7;
    HIBYTE(*dst++) = (d >> 6) & 7;
    HIBYTE(*dst++) = (d >> 3) & 7;
    HIBYTE(*dst++) = (d >> 0) & 7;
    p += 3;
  }
  int v11 = 0x2000;
  do {
    HIBYTE(*dst++) = 0;
  } while (--v11);
}


void BufferPalettesRoutines_Levels() {  // 00abed
  BufferPalettesRoutines_LoadColorInVerticalStrip(2, 0x7fdd);
  BufferPalettesRoutines_LoadColorInVerticalStrip(0x102, 0x7FFF);
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_Layer3, 16, 7, 1);
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_Objects, 132, 5, 9);
  palettes_background_color = kGlobalPalettes_Sky[misc_background_color_setting & 0xF];
  BufferPalettesRoutines_LoadColors((kBufferPalettesRoutines_DATA_00ABD3[misc_fgpalette_setting & 0xF] >> 1) + kGlobalPalettes_Foreground, 68, 5, 1);
  BufferPalettesRoutines_LoadColors((kBufferPalettesRoutines_DATA_00ABD3[misc_sprite_palette_setting & 0xF] >> 1) + kGlobalPalettes_Sprites, 452, 5, 1);
  BufferPalettesRoutines_LoadColors((kBufferPalettesRoutines_DATA_00ABD3[misc_bgpalette_setting & 0xF] >> 1) + kGlobalPalettes_Background, 4, 5, 1);
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_YoshiBerry, 82, 6, 2);
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_YoshiBerry, 306, 6, 2);
}

void BufferPalettesRoutines_LoadColorInVerticalStrip(uint16 k, uint16 r4) {  // 00aced
  for (int16 i = 7; i >= 0; --i) {
    palettes_palette_mirror[k >> 1] = r4;
    k += 32;
  }
}

void BufferPalettesRoutines_LoadColors(const uint16 *r0, uint16 r4, uint16 r6, uint16 r8) {  // 00acff
  do {
    uint16 v0 = r4;
    int16 v1 = r6;
    do {
      palettes_palette_mirror[v0 >> 1] = *r0++;
      v0 += 2;
    } while (--v1 >= 0);
    r4 += 32;
  } while ((--r8 & 0x8000) == 0);
}

void BufferPalettesRoutines_Overworld() {  // 00ad25
  if (HAS_LM_FEATURE(kLmFeature_OwPalette)) {
    LmHook_OverworldPalette();
    return;
  }

  int tt = kBufferPalettesRoutines_DATA_00AD1E[(misc_level_tileset_setting & 0xF) - 1];
  const uint16 *v0 = &kGlobalPalettes_OW_Areas[tt * 28];
  if (ow_level_tile_settings[73] & 0x80)
    v0 = &kGlobalPalettes_OW_AreasPassed[tt * 28];
  BufferPalettesRoutines_LoadColors(v0, 130, 6, 3);
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_OW_Objects, 82, 6, 5);
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_OW_Sprites, 258, 6, 7);
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_B5EC, 16, 7, 1);
}

static const uint16 kGlobalPalettes_TS_Layer3[] = {0x437F,     0,0x7F60,0x173F,0x437F,     0,0x1CFF, 0x320};
static const uint16 kGlobalPalettes_DATA_00B63C[] = {0x437F,     0, 0x320,0x7F60,0x437F,0x5BBF,0x327B, 0x8E7};

void BufferPalettesRoutines_TitleScreen() {  // 00ada6
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_DATA_00B63C, 16, 7, 0);
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_TS_Layer3, 48, 7, 0);
}

static const uint16 kGlobalPalettes_IggyLarryPlatform[] = {
  0x0, 0x1ce0, 0x3de8, 0x5ef0, 0x7ff8, 0x7fff, 0x1685, 0x2f4b,
};

void BufferPalettesRoutines_IggyLarryPlatform() {  // 00add9
  BufferPalettesRoutines_Levels();
  palettes_background_color = 23;
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_Layer3, 16, 7, 1);
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_IggyLarryPlatform, 0, 7, 0);
}

void BufferPalettesRoutines_ReznorAndMode7KoopaBosses() {  // 00ae15
  misc_sprite_palette_setting = 2;
  misc_fgpalette_setting = 7;
  BufferPalettesRoutines_Levels();
  palettes_background_color = 23;
  BufferPalettesRoutines_LoadColors(kGlobalPalettes_B5EC + 4, 24, 3, 0);
}

void UpdatePaletteFromIndexedTable_00AE47() {  // 00ae47
  for (uint8 i = 2; (i & 0x80) == 0; --i) {
    uint16 v1 = palettes_background_color;
    uint8 v2 = kUpdatePaletteFromIndexedTable_DATA_00AE41[i];
    while ((--v2 & 0x80) == 0)
      v1 >>= 1;
    RtlPpuWrite(COLDATA, kUpdatePaletteFromIndexedTable_DATA_00AE44[i] | v1 & 0x1F);
  }
}

void HandlePaletteFades() {  // 00af17
  uint8 v0 = timer_end_level;
  if (counter_global_frames & 1) {
    v0 = timer_end_level - 1;
    if (timer_end_level != 1)
      --timer_end_level;
  }
  if (v0 < 0xA0) {
    mirror_color_math_select_and_enable &= ~4;
    mirror_bgmode_and_tile_size_setting = 9;
    ProcessLevelEndRoutines();
  }
  HandlePaletteFades_00AF35(false);
}

void HandlePaletteFades_00AF35(bool run_code_at_end) {  // 00af35
  if ((counter_global_frames & 3) == 0 && timer_level_end_fade < 0x40) {
    uint8 a = timer_level_end_fade;
    timer_level_end_fade = a + 2;
    uint8 r12 = (a >> 4) & 2;
    uint16 r14 = kHandlePaletteFades_DATA_00AEF7[(a & 0x1E) >> 1];
    uint16 r2w;

    palettes_copy_of_palette_mirror[0] = 510;
    if (!g_lunar_magic) {
      for (uint16 i = 0xee; (i & 0x8000) == 0; i -= 18) {
        uint16 r0w = 7;
        do {
          int v1 = i >> 1;
          r2w = palettes_copy_of_palette_mirror[v1];
          palettes_copy_of_palette_mirror[v1] = HandlePaletteFades_00AFC0(palettes_palette_mirror[v1], r2w, r12, r14);
          i -= 2;
        } while (--r0w);
      }
      for (uint16 j = 4; (j & 0x8000) == 0; j -= 2) {
        int v3 = j >> 1;
        r2w = palettes_copy_of_palette_mirror[v3 + 13];
        palettes_copy_of_palette_mirror[v3 + 13] = HandlePaletteFades_00AFC0(palettes_palette_mirror[v3 + 13], r2w, r12, r14);
      }

    } else if (HAS_LM_FEATURE(kLmFeature_WeirdPalette)) {
      for (uint16 i = 0xfe; (i & 0x8000) == 0;) {
        uint16 r0w = 0xf;
        do {
          int v1 = i >> 1;
          r2w = palettes_copy_of_palette_mirror[v1];
          palettes_copy_of_palette_mirror[v1] = HandlePaletteFades_00AFC0(palettes_palette_mirror[v1], r2w, r12, r14);
          i -= 2;
        } while (--r0w);
        i -= 2;
      }
      palettes_copy_of_palette_mirror[9] = palettes_palette_mirror[9];
      palettes_copy_of_palette_mirror[10] = palettes_palette_mirror[10];
      palettes_copy_of_palette_mirror[11] = palettes_palette_mirror[11];
      palettes_copy_of_palette_mirror[25] = palettes_palette_mirror[25];
      palettes_copy_of_palette_mirror[26] = palettes_palette_mirror[26];
      palettes_copy_of_palette_mirror[27] = palettes_palette_mirror[27];
      palettes_copy_of_palette_mirror[29] = palettes_palette_mirror[29];
      palettes_copy_of_palette_mirror[30] = palettes_palette_mirror[30];
      palettes_copy_of_palette_mirror[31] = palettes_palette_mirror[31];
    } else {
      for (uint16 i = 0xfe; (i & 0x8000) == 0; ) {
        uint16 r0w = 1;
        do {
          int v1 = i >> 1;
          r2w = palettes_copy_of_palette_mirror[v1];
          palettes_copy_of_palette_mirror[v1] = HandlePaletteFades_00AFC0(palettes_palette_mirror[v1], r2w, r12, r14);
          i -= 2;
        } while (--r0w);
        if (i == 0x3e || i == 0x1e)
          i -= 16;
      }
    }
    r2w = palettes_background_color;
    palettes_background_color = HandlePaletteFades_00AFC0(palettes_copy_of_background_color, r2w, r12, r14);
    LOBYTE(palettes_copy_of_palette_mirror[128]) = 0;
    palettes_palette_upload_table_index = 3;

    if (run_code_at_end) {
      const uint8 *p0 = (const uint8 *)GetPlayerPalette();
      for (uint16 i = 20; (i & 0x8000) == 0; i -= 2)
        palettes_copy_of_palette_mirror[(i >> 1) + 134] = WORD(p0[i]);
      palettes_copy_of_palette_mirror[128] = 0x81ee;
      for (uint16 j = 206; (j & 0x8000) == 0; j -= 18) {
        uint16 r0w = 7;
        do {
          int v2 = j >> 1;
          r2w = palettes_copy_of_palette_mirror[v2 + 144];
          palettes_copy_of_palette_mirror[v2 + 144] = HandlePaletteFades_00AFC0(palettes_palette_mirror[v2 + 144], r2w, r12, r14);
          j -= 2;
        } while (--r0w);
      }
      unused_byte_7E0AF5 = 0;
    }
  }
}

uint16 HandlePaletteFades_00AFC0(uint16 a, uint16 r2w, uint16 r12, uint16 r14) {  // 00afc0
  uint16 arr[3] = {
    4 * (a & 0x1F),
    (a & 0x3E0) >> 3,
    (a >> 8) & 0x7C
  };
  uint16 r4w = 0;
  for (uint16 i = 4; (i & 0x8000) == 0; i -= 2) {
    uint16 t = r12 | arr[i >> 1];
    uint16 v2 = r14 & kHandlePaletteFades_DATA_00AE77[t >> 1];
    if (v2) {
      int v3 = i >> 1;
      v2 = kHandlePaletteFades_DATA_00AE6B[v3];
      if (*(int8 *)&palettes_level_end_color_fade_direction < 0)
        v2 = kHandlePaletteFades_DATA_00AE71[v3];
    }
    r4w |= kHandlePaletteFades_DATA_00AE65[i >> 1] & (uint16)(r2w + v2);
  }
  return r4w;
}

void OwEventProcess04_FadeInLayer2Tile_00B006(uint8 a) {  // 00b006
  timer_level_end_fade = a + 2;
  uint8 r12 = (a >> 4) & 2;
  uint16 r14 = kHandlePaletteFades_DATA_00AEF7[(a & 0x1E) >> 1];

  for (uint16 i = 110; (i & 0x8000) == 0; i -= 16) {
    int16 v2 = 8;
    int16 v4;
    do {
      int v3 = i >> 1;
      uint16 r2w = palettes_copy_of_palette_mirror[v3 + 1];
      v4 = v2;
      uint16 r4 = HandlePaletteFades_00AFC0(palettes_palette_mirror[v3 + 64], r2w, r12, r14);
      palettes_copy_of_palette_mirror[v3 + 1] = r4;
      palettes_copy_of_palette_mirror[v3 + 58] = palettes_palette_mirror[v3 + 64] - r4;
      i -= 2;
      --v2;
    } while (v4 != 1);
  }
}

void PlayerState00_00B03E() {  // 00b03e
  HandlePaletteFades_00AF35(true);
}

void GraphicsDecompressionRoutines_DecompressGFX32And33() {  // 00b888
  if (HAS_LM_FEATURE(kLmFeature_4bppgfx)) {
    memcpy(g_ram + 0x7d00, kGfx33, kGfx33_SIZE);
    memcpy(g_ram + 0x2000, kGfx32, kGfx32_SIZE);
  } else {
    memcpy(g_ram + 0x2000, kGfx33, kGfx33_SIZE);
    uint8 *t8d = g_ram + 0xacfe;
    int16 v0 = 0x23ff;
  LABEL_2:;
    int16 v1 = 8;
    do {
      WORD(t8d[0]) = graphics_decompressedgfx32[(uint16)v0--];
      t8d -= 2;
    } while (--v1);
    int16 v2 = 8;
    while (1) {
      uint16 v3 = v0 - 1;
      WORD(t8d[0]) = *(uint16 *)&graphics_decompressedgfx32[v3];
      v0 = v3 - 1;
      if (v0 < 0)
        break;
      t8d -= 2;
      if (!--v2)
        goto LABEL_2;
    }
    memcpy(g_ram + 0x2000, kGfx32, kGfx32_SIZE);
  }
}

int DecompressTo(const uint8 *src, uint8 *pdst) {  // 00b8de
  uint8 cmd;
  uint16 v0 = 0;
  while (1) {
    uint8 tag = *src++;
    if (tag == 0xFF)
      break;
    uint8 v2 = tag & 0xE0;
    int len;
    if (v2 == 0xe0) {
      cmd = (8 * tag) & 0xE0;
      len = ((tag & 3) << 8 | *src++) + 1;
    } else {
      cmd = v2;
      len = (tag & 0x1F) + 1;
    }
    if (cmd) {
      if (cmd & 0x80) {
        uint16 v18 = src[0] << 8 | src[1];
        src += 2;
        do {
          pdst[v0++] = pdst[v18];
          ++v18;
        } while (--len);
      } else if ((cmd & 0x40) != 0) {
        if ((cmd & 0x20) != 0) {
          uint8 v4 = *src++;
          do {
            pdst[v0++] = v4++;
          } while (--len);
        } else {
          uint8 v9 = *src++;
          uint8 v10 = *src++;
          do {
            pdst[v0++] = v9;
            if (len <= 1)
              break;
            pdst[v0++] = v10;
          } while (len -= 2);
        }
      } else {
        uint8 v7 = *src++;
        do {
          pdst[v0++] = v7;
        } while (--len);
      }
    } else {
      do {
        uint8 v6 = *src++;
        pdst[v0++] = v6;
      } while (--len);
    }
  }
  return v0;
}

uint8 *GraphicsDecompress(uint8 j) {  // 00ba28
  MemBlk blk = kGraphicsPtrs(j);
  DecompressTo(blk.ptr, g_ram + 0xad00);
  return g_ram + 0xad00;
}

uint8 *GetPtrToLevelDataLayout() {
  const uint16 *rp = GetLayerLayoutPtr(misc_current_layer_being_processed, misc_level_mode_setting);
  return g_ram + rp[HIBYTE(blocks_xpos)];
}

void GenerateTile() {  // 00beb0
  if (blocks_map16_to_generate) {
    GenTileArgs gta;

    gta.r12 = blocks_xpos;
    gta.r14 = blocks_ypos;
    uint8 r9 = misc_level_layout_flags;
    if ((uint8)misc_current_layer_being_processed)
      r9 >>= 1;
    uint16 v1 = gta.r14;
    if ((r9 & 1) != 0) {
      uint8 r0 = HIBYTE(blocks_xpos);
      HIBYTE(blocks_xpos) = HIBYTE(blocks_ypos);
      HIBYTE(blocks_ypos) = r0;
      v1 = gta.r12;
    }
    if (v1 < 0x200) {
      ptr_lo_map16_data = NULL;
      gta.ptr_lo_map16_data = GetPtrToLevelDataLayout();
      // @25: Write to 0x6 = 0x25: 0xbf67: r18=0x4100: r20=0xc19e: a = 0x25, x = 0x0, y = 0xd, c = 0, r4 = 24, r5 = 40, r6 = 25, r9=1, blocks_ypos = 482/15e
      uint8 v3, v4, r4;
      if (g_lunar_magic) {
        if ((r9 & 1) != 0) {
          v3 = HIBYTE(blocks_ypos) & 1;
          v4 = HIBYTE(blocks_xpos);
        } else {
          v3 = HIBYTE(blocks_xpos) & 1;
          v4 = HIBYTE(blocks_ypos);
        }
        r4 = (4 * (2 * v4 + v3)) & 0xc | 0x20;
      } else {
        if ((r9 & 1) != 0) {
          v3 = HIBYTE(blocks_ypos) & 1;
          v4 = HIBYTE(blocks_xpos) & 1;
        } else {
          v3 = HIBYTE(blocks_xpos) & 1;
          v4 = HIBYTE(blocks_ypos);
        }
        r4 = (4 * (2 * v4 + v3)) | 0x20;
      }
      if (misc_current_layer_being_processed)
        r4 += 16;
      bool v6 = __CFSHL__(blocks_ypos & 0xF0, 1);
      uint8 r5 = 4 * (blocks_ypos & 0xF0) + v6;
      // todo: understand this
      gta.r6 = r4 | (2 * (4 * (blocks_ypos & 0xF0) + v6) + __CFSHL__(2 * (blocks_ypos & 0xF0), 1)) & 3;
      r4 = (blocks_xpos & 0xF0) >> 3;
      gta.r7 = r4 | r5 & 0xC0;
      uint16 v7, v8;
      if ((r9 & 1) != 0) {
        v7 = mirror_current_layer1_xpos;
        v8 = mirror_current_layer1_ypos - 128;
        if (misc_current_layer_being_processed) {
          v7 = mirror_current_layer2_xpos - 128;
          v8 = mirror_current_layer2_ypos;
        }
      } else {
        if (g_lunar_magic) {
          v7 = mirror_current_layer1_xpos;
          v8 = mirror_current_layer1_ypos;
          if (misc_current_layer_being_processed) {
            v7 = mirror_current_layer2_xpos;
            v8 = mirror_current_layer2_ypos;
          }
          v7 -= 0x80;
          v8 -= 0x80;
        } else {
          v7 = mirror_current_layer1_xpos - 128;
          v8 = mirror_current_layer1_ypos;
          if (misc_current_layer_being_processed) {
            v7 = mirror_current_layer2_xpos;
            v8 = mirror_current_layer2_ypos - 128;
          }
        }
      }
      gta.r8 = v7;
//      r10w = v8;
      gta.r10 = v8;
      kGenerateTile_TileGenerationPtr[blocks_map16_to_generate - 1](&gta);
    }
  }
}

void SetItemMemoryBit() {  // 00c00d
  uint16 r4 = (uint16)(blocks_xpos & 0xFF00) >> 6;
  r4 |= (uint8)(blocks_xpos & 0x80) >> 7;
  if ((blocks_ypos & 0x100) != 0)
    r4 |= 2;
  r4 += kSetItemMemoryBit_DATA_00BFFF[(uint16)(2 * (misc_item_memory_setting & 0xF)) >> 1];
  misc_item_memory_bits[r4] |= kSetItemMemoryBit_DATA_00C005[(uint8)(blocks_xpos & 0x70) >> 4];
}

void sub_C074(GenTileArgs *gta) {  // 00c074
  SetItemMemoryBit();
  sub_C077(gta);
}

void sub_C077(GenTileArgs *gta) {  // 00c077
  uint16 v0 = blocks_ypos & 0x1F0 | ((uint8)blocks_xpos >> 4);
  uint16 v1 = blocks_map16_to_generate;
  uint8 *v2 = gta->ptr_lo_map16_data + v0;
  if (g_lunar_magic)
    v2[0x10000] = 0;
  else
    v2[0x10000] &= ~1;
  uint8 v3 = kGenericPage00Tile_Map16Page00TileLo[v1];
  v2[0] = v3;
  GenericPage01Tile_00C0FB(gta, 2 * v3);
}

void GenericPage01Tile_SetItemMemory(GenTileArgs *gta) {  // 00c0c1
  SetItemMemoryBit();
  GenericPage01Tile(gta);
}

void GenericPage01Tile(GenTileArgs *gta) {  // 00c0c4
  uint16 v0 = blocks_ypos & 0x1F0 | ((uint8)blocks_xpos >> 4);
  uint16 v1 = (uint8)(blocks_map16_to_generate - 9);
  uint8 *v2 = gta->ptr_lo_map16_data + v0;
  if (g_lunar_magic)
    v2[0x10000] = 1;
  else
    v2[0x10000] |= 1;
  uint8 v3 = kGenericPage01Tile_Map16Page01TileLo[v1];
  v2[0] = v3;
  GenericPage01Tile_00C0FB(gta, 2 * (v3 | 0x100));
}

void GenericPage01Tile_00C0FB(GenTileArgs *gta, uint16 j) {  // 00c0fb
  uint16 r0w = *(uint16 *)&misc_level_layout_flags;
  if (misc_current_layer_being_processed)
    r0w >>= 1;
  if ((r0w & 1) == 0) {
    uint16 v1 = gta->r8 & 0xFFF0;
    if ((gta->r8 & 0x8000) == 0) {
      if (v1 == gta->r12)
        goto LABEL_X;
      if (v1 >= gta->r12)
        return;
    }
    uint16 v2 = v1 + 512;
    if (v2 <= gta->r12)
      return;
LABEL_X:
    if (g_lunar_magic)
      goto LABEL_11;
  } else {
LABEL_11:;
    uint16 v3 = gta->r10 & 0xFFF0;
    if ((gta->r10 & 0x8000) == 0) {
      if (v3 == gta->r14)
        goto LABEL_15;
      if (v3 >= gta->r14)
        return;
    }
    uint16 v4 = v3 + 512;
    if (v4 <= gta->r14)
      return;
  }

LABEL_15:;
  uint16 v5 = stripe_image_upload;
  uint8 v6 = gta->r6;
  stripe_image_upload_data[v5] = v6;
  stripe_image_upload_data[v5 + 8] = v6;
  uint8 v8 = gta->r7;
  stripe_image_upload_data[v5 + 1] = v8;
  stripe_image_upload_data[v5 + 9] = v8 + 32;
  stripe_image_upload_data[v5 + 2] = 0;
  stripe_image_upload_data[v5 + 10] = 0;
  stripe_image_upload_data[v5 + 3] = 3;
  stripe_image_upload_data[v5 + 11] = 3;
  stripe_image_upload_data[v5 + 16] = -1;
  const uint16 *rp = Lm_GetMap16RomAddr(j >> 1);
  *(uint16 *)&stripe_image_upload_data[v5 + 4] = rp[0];
  *(uint16 *)&stripe_image_upload_data[v5 + 12] = rp[1];
  *(uint16 *)&stripe_image_upload_data[v5 + 6] = rp[2];
  *(uint16 *)&stripe_image_upload_data[v5 + 14] = rp[3];
  stripe_image_upload = v5 + 16;
  return;
}

void EraseYoshiCoin(GenTileArgs *gta) {  // 00c1ac
  SetItemMemoryBit();
  uint16 v0 = blocks_ypos & 0x1F0 | ((uint8)blocks_xpos >> 4);
  gta->ptr_lo_map16_data[v0] = gta->ptr_lo_map16_data[v0 + 16] = 0x25;
  uint16 r0w = *(uint16 *)&misc_level_layout_flags;
  if (misc_current_layer_being_processed)
    r0w >>= 1;
  if ((r0w & 1) == 0) {
    uint16 v1 = gta->r8 & 0xFFF0;
    if ((gta->r8 & 0x8000) != 0)
      goto LABEL_7;
    if (v1 != gta->r12) {
      if (v1 >= gta->r12)
        return;
LABEL_7:
      if ((uint16)(v1 + 512) <= gta->r12)
        return;
    }
LABEL_14:;
    uint16 v4 = stripe_image_upload;
    uint8 v5 = gta->r6;
    int v6 = stripe_image_upload;
    stripe_image_upload_data[stripe_image_upload] = v5;
    stripe_image_upload_data[v6 + 12] = v5;
    uint8 v7 = gta->r7;
    stripe_image_upload_data[v4 + 1] = v7;
    stripe_image_upload_data[v4 + 13] = v7 + 1;
    stripe_image_upload_data[v4 + 2] = 0x80;
    stripe_image_upload_data[v4 + 14] = 0x80;
    stripe_image_upload_data[v4 + 3] = 7;
    stripe_image_upload_data[v4 + 15] = 7;
    stripe_image_upload_data[v4 + 24] = -1;
    g_ram[6] = 13;
    const uint16 *rp = Lm_GetMap16RomAddr(37);
    uint16 v9 = rp[0];
    *(uint16 *)&stripe_image_upload_data[v4 + 4] = v9;
    *(uint16 *)&stripe_image_upload_data[v4 + 8] = v9;
    uint16 v11 = rp[1];
    *(uint16 *)&stripe_image_upload_data[v4 + 16] = v11;
    *(uint16 *)&stripe_image_upload_data[v4 + 20] = v11;
    uint16 v13 = rp[2];
    *(uint16 *)&stripe_image_upload_data[v4 + 6] = v13;
    *(uint16 *)&stripe_image_upload_data[v4 + 10] = v13;
    uint16 v15 = rp[3];
    *(uint16 *)&stripe_image_upload_data[v4 + 18] = v15;
    *(uint16 *)&stripe_image_upload_data[v4 + 22] = v15;
    stripe_image_upload = v4 + 24;
    return;
  }
  uint16 v2 = gta->r10 & 0xFFF0;
  if ((gta->r10 & 0x8000) == 0) {
    if (v2 == gta->r14)
      goto LABEL_14;
    if (v2 >= gta->r14)
      return;
  }
  uint16 v3 = v2 + 512;
  if (v3 > gta->r14)
    goto LABEL_14;
}

static const uint16 kChangeNetDoorTiles_Open[72] = { 0x9c99, 0x1c8b, 0x1c8b, 0x1c8b, 0x1c8b, 0xdc99, 0x1c9b, 0x1cf8, 0x1cf8, 0x1cf8, 0x1cf8, 0x5c9b, 0x1c9b, 0x1cf8, 0x1cf8, 0x1cf8, 0x1cf8, 0x5c9b, 0x1c9b, 0x1cf8, 0x1cf8, 0x1cf8, 0x1cf8, 0x5c9b, 0x1c9b, 0x1cf8, 0x1cf8, 0x1cf8, 0x1cf8, 0x5c9b, 0x1c99, 0x9c8b, 0x9c8b, 0x9c8b, 0x9c8b, 0x5c99,  };
static const uint16 kChangeNetDoorTiles_Closed[72] = { 0x9cba, 0x1cab, 0x1cab, 0x1cab, 0x1cab, 0xdcba, 0x1caa, 0x1c82, 0x1c82, 0x1c82, 0x1c82, 0x5caa, 0x1caa, 0x1c82, 0x1c82, 0x1c82, 0x1c82, 0x5caa, 0x1caa, 0x1c82, 0x1c82, 0x1c82, 0x1c82, 0x5caa, 0x1caa, 0x1c82, 0x1c82, 0x1c82, 0x1c82, 0x5caa, 0x1cba, 0x9cab, 0x9cab, 0x9cab, 0x9cab, 0x5cba,  };

void ChangeNetDoorTiles(GenTileArgs *gta) {  // 00c334
  ++gta->r7;
  AddHiLo(&gta->r6, &gta->r7, 32);
  const uint8 *p2 = (uint8*)((blocks_map16_to_generate == 25) ? kChangeNetDoorTiles_Open : kChangeNetDoorTiles_Closed);
  uint16 v1 = stripe_image_upload;
  for (int16 i = 5; i >= 0; --i) {
    stripe_image_upload_data[v1] = gta->r6;
    stripe_image_upload_data[v1 + 1] = gta->r7;
    stripe_image_upload_data[v1 + 2] = 0;
    stripe_image_upload_data[v1 + 3] = 11;
    AddHiLo(&gta->r6, &gta->r7, 32);
    v1 += 16;
  }
  uint16 v3 = stripe_image_upload;
  uint16 v4 = 0;
  do {
    uint16 r0w = 5;
    do {
      *(uint16 *)&stripe_image_upload_data[v3 + 4] = WORD(p2[v4]);
      v4 += 2;
      v3 += 2;
    } while ((--r0w & 0x8000) == 0);
    v3 += 4;
  } while (v4 != 72);
  *(uint16 *)&stripe_image_upload_data[v3] = 255;
  stripe_image_upload += 96;
}

void EraseLargeSwitch(GenTileArgs *gta) {  // 00c3d1
  uint16 v0 = blocks_ypos & 0x1F0 | ((uint8)blocks_xpos >> 4);
  uint16 v1 = stripe_image_upload;
  uint8 *p = gta->ptr_lo_map16_data;
  p[v0] = 0x25;
  p[v0 + 1] = 0x25;
  p[v0 + 16] = 0x25;
  p[v0 + 17] = 0x25;
  for (int16 i = 3; i >= 0; --i) {
    stripe_image_upload_data[v1] = gta->r6;
    stripe_image_upload_data[v1 + 1] = gta->r7;
    stripe_image_upload_data[v1 + 2] = 64;
    stripe_image_upload_data[v1 + 3] = 6;
    *(uint16 *)&stripe_image_upload_data[v1 + 4] = 0x18f8;
    v1 += 6;
    AddHiLo(&gta->r6, &gta->r7, 32);
  }
  stripe_image_upload_data[v1] = -1;
  stripe_image_upload = v1;
}

void GameMode14_InLevel_00C47E() {  // 00c47e
  player_hide_player_tile_flags = 0;
  if ((unusedram_got_invincible_star_from_goal & 0x80) != 0) {
    GivePlayerStarPower();
    unusedram_got_invincible_star_from_goal = 0;
  }
  if (timer_end_level_via_keyhole) {
    player_freeze_player_flag = timer_end_level_via_keyhole;
    flag_sprites_locked = timer_end_level_via_keyhole;
    uint8 v0 = flag_keyhole_anim_phase;
    if (timer_hdmawindow_scaling_factor == kGameMode14_InLevel_DATA_00C470[flag_keyhole_anim_phase]) {
      uint8 v1 = timer_end_level_via_keyhole - 1;
      if (timer_end_level_via_keyhole == 1) {
        ++flag_keyhole_anim_phase;
        if (!(v0 & 1))
          goto LABEL_11;
        ClearOutNormalSpriteSlots();
        PlayerState00_LevelFinished(0xB, 2);
        v1 = 0;
      }
      timer_end_level_via_keyhole = v1;
    } else {
      timer_hdmawindow_scaling_factor += kGameMode14_InLevel_DATA_00C474[flag_keyhole_anim_phase];
      mirror_bg1_and2_window_mask_settings = 34;
      mirror_bg3_and4_window_mask_settings = 2;
      mirror_object_and_color_window_settings = kGameMode14_InLevel_DATA_00C478[flag_keyhole_anim_phase];
      mirror_color_math_initial_settings = 18;
      uint8 r0 = player_on_tilting_platform_xpos - mirror_current_layer1_xpos + 4;
      uint8 r1 = player_on_tilting_platform_ypos - mirror_current_layer1_ypos + 16;
      UpdateHDMAWindowBuffer_KeyholeEntry((HdmaPtrs) {.r4 = kUpdateHDMAWindowBuffer_KeyholeHDMAData, .r6 = 0}, r0, r1);
    }
  }
LABEL_11:
  if (!player_freeze_player_flag) {
    if (!flag_sprites_locked) {
      ++counter_local_frames;
      uint8 v2 = 19;
      do {
        if (*(&timer_level_end_fade + v2))
          --*(&timer_level_end_fade + v2);
      } while (--v2);
      if ((counter_local_frames & 3) == 0) {
        if (flag_active_bonus_game) {
          if (timer_bonus_game_end == 68)
            io_music_ch1 = 20;
          if (timer_bonus_game_end == 1)
            misc_game_mode = 11;
        }
        uint8 v3 = timer_blue_pswitch;
        if (timer_blue_pswitch < timer_silver_pswitch)
          v3 = timer_silver_pswitch;
        if ((misc_music_register_backup & 0x80) == 0 && v3 == 1) {
          v3 = spr45_directional_coins_despawn_timer;
          if (!spr45_directional_coins_despawn_timer)
            io_music_ch1 = misc_music_register_backup;
        }
        if (misc_music_register_backup != 0xFF && v3 == 30)
          io_sound_ch3 = 36;
        uint8 v4 = 6;
        do {
          if (*(&unusedram_7e14a8 + v4))
            --*(&unusedram_7e14a8 + v4);
        } while (--v4);
      }
    }
    GameMode14_InLevel_HandlePlayerState();
    if ((io_controller_press1 & 0x20) != 0)
      DropReservedItem();
  }
  blocks_note_block_bounce_flag = 0;
}

void GameMode14_InLevel_Return00C592() {  // 00c592
  ;
}

void GameMode14_InLevel_HandlePlayerState() {  // 00c593
  kGameMode14_InLevel_PlayerStatePtrs[player_current_state]();
}

void PlayerState0B_RescuedPeach() {  // 00c5b5
  player_override_walking_frames = 0;
  player_sliding_on_ground = 0;
  if (timer_end_level) {
    CreditsFadeOut();
    if (misc_game_mode != 20) {
      PlayerState00_00C95B();
      return;
    }
  } else {
    mirror_hdmaenable = 0;
  }
  flag_message_window_size_change_direction = 1;
  blocks_screen_to_place_current_object = 7;
  DamagePlayer_DisableButtons();
  PlayerState00_00CD24();
}

void PlayerState0C_CastleDestructionMoves() {  // 00c6e7
  int8 v0;
  uint8 v1, v2;

  DamagePlayer_DisableButtons();
  player_override_walking_frames = 0;
  UpdatePlayerSpritePosition();
  if ((player_yspeed & 0x80) == 0) {
    if ((uint8)player_ypos >= 0x58) {
      player_in_air_flag = 0;
      v0 = 88;
      goto LABEL_14;
    }
    if ((uint8)player_xpos >= 0x40) {
      if ((uint8)player_xpos < 0x60) {
        if ((uint8)player_ypos >= 0x4C) {
          io_sound_ch3 = 27;
          ++l1_l2_scroll_spr_spriteid[0];
          v0 = 76;
          v2 = -12;
          v1 = -64;
          goto LABEL_11;
        }
      } else if ((uint8)mirror_current_layer1_ypos && !sign8(mirror_current_layer1_ypos + player_ypos - 28)) {
        v0 = player_ypos;
        v1 = -48;
        if (!player_facing_direction) {
LABEL_12:
          player_yspeed = v1;
          io_sound_ch1 = 1;
LABEL_14:
          LOBYTE(player_ypos) = v0;
          goto LABEL_15;
        }
        v2 = 0;
LABEL_11:
        player_xspeed = v2;
        goto LABEL_12;
      }
    }
  }
LABEL_15:;
  uint8 v3 = *(kPlayerState0C_CastleDestructionMoves_UNK_00C6DF + misc_currently_active_boss_end_cutscene) + temp8f;
  if (!player_timer_pipe_warping) {
    temp8f += 2;
    v3 += 2;
    player_timer_pipe_warping = kPlayerState0C_CastleDestructionMoves_CastleDestructionMovementData[v3 + 1];
    if (*(kPlayerState0C_CastleDestructionMoves_CastleDestructionMovementData + v3) == 45)
      io_sound_ch1 = 30;
  }
  if (*(kPlayerState0C_CastleDestructionMoves_CastleDestructionMovementData + v3) != 0xFF) {
    uint8 v10 = *(kPlayerState0C_CastleDestructionMoves_CastleDestructionMovementData + v3);
    if ((v10 & 0x10) != 0)
      DrawQuestionMark();
    if ((v10 & 0x20) != 0) {
      uint8 v4 = v10 & 0xF;
      if ((v10 & 0xF) >= 7) {
        player_current_pose = kPlayerState0C_CastleDestructionMoves_DATA_00C5E1[v4 - 7];
        player_carrying_something_flag2 = 0;
        HandlePlayerPhysics_InAir();
        goto LABEL_40;
      }
      int8 v5 = v4 - 1;
      if (v5 >= 0) {
        if (!v5) {
          ++l1_l2_scroll_spr_timer[1];
          goto LABEL_40;
        }
        int8 v6 = v5 - 1;
        if (!v6) {
          io_sound_ch1 = 14;
          PointU16 *pt = get_PointU16(l1_l2_scroll_spr_speed, 0);
          ++LOBYTE(pt->x);
          goto LABEL_40;
        }
        int8 v8 = v6 - 1;
        if (!v8) {
          l1_l2_scroll_spr_timer[1] = -120;
          goto LABEL_40;
        }
        int8 v9 = v8 - 1;
        if (!v9) {
          LOBYTE(get_PointU16(l1_l2_scroll_spr_speed, 0)->x) = 56;
          LOBYTE(player_xpos) = player_xpos & 0xF8;
          goto LABEL_40;
        }
        if (v9 != 1) {
          timer_display_player_pick_up_pose = 32;
          ++player_carrying_something_flag2;
          goto LABEL_40;
        }
        io_sound_ch3 = 9;
        player_xspeed = -40;
        ++l1_l2_scroll_spr_spriteid[0];
      } else if (timer_display_player_pick_up_pose) {
        io_sound_ch1 = 9;
      }
      ++l1_l2_scroll_spr_spriteid[0];
    } else {
      io_controller_hold1 = v10;
      io_controller_press1 = v10 & 0xBF;
      PlayerState00_00CD39();
    }
LABEL_40:
    --player_timer_pipe_warping;
  }
}

void PlayerState08_WarpToYoshiWingsBonus() {  // 00c7fd
  DamagePlayer_DisableButtons();
  player_in_air_flag = 11;
  HandlePlayerPhysics_InAir();
  if ((int8)player_yspeed >= -112)
    player_yspeed -= 13;
  int8 v0 = 2;
  if (player_xspeed) {
    if ((player_xspeed & 0x80) == 0)
      v0 = -2;
    uint8 old_speed = player_xspeed;
    player_xspeed += v0;
    if ((old_speed & 0x80) == (v0 & 0x80) && (v0 & 0x80) != (player_xspeed & 0x80))  // ovf
      player_xspeed = 0;
  }
  UpdatePlayerSpritePosition();
  if ((int16)(player_on_screen_pos_y - kPlayerState08_WarpToYoshiWingsBonus_DATA_00C7F9[in_yoshi_wings_bonus_area >> 1]) < 0) {
    player_current_state = 0;
    if (!in_yoshi_wings_bonus_area) {
      in_yoshi_wings_bonus_area = 2;
      IncrementSublevelsEnteredAndPrepareToLoadSublevel();
    }
  }
  PlayerState08_WarpToYoshiWingsBonus_00C845();
}

void PlayerState08_WarpToYoshiWingsBonus_00C845() {  // 00c845
  PlayerState00_00CD8F();
}

void PlayerState0A_NoYoshiCutscene() {  // 00c870
  player_spinjump_fireball_timer = 0;
  int8 v0 = kInitializeLevelRAM_DATA_00A625[misc_level_tileset_setting];
  if (v0 < 0) {
    DrawBigCastleGate();
  } else if ((v0 & 0x40) != 0) {
    DrawNoYoshiSign();
  } else {
    DrawGhostHouseEntranceDoor();
  }
  uint8 v1 = player_timer_pipe_warping;
  int8 v2 = io_controller_press2 | io_controller_press1;
  DamagePlayer_DisableButtons();
  if (v2 < 0)
    goto LABEL_23;
  player_override_walking_frames = 0;
  if (!--player_pipe_action) {
    v1 += 2;
    player_timer_pipe_warping = v1;
    player_pipe_action = kPlayerState0A_NoYoshiCutscene_DATA_00C848[v1 - 1];
  }
  if (kPlayerState0A_NoYoshiCutscene_DATA_00C848[v1 - 2] == 0xFF) {
LABEL_23:
    ++flag_show_player_start;
    misc_game_mode = 15;
    if (v1 >= 0x11)
      ++yoshi_carry_over_levels_flag;
    PlayerState0A_NoYoshiCutscene_00C90A();
  } else {
    uint8 v3 = kPlayerState0A_NoYoshiCutscene_DATA_00C848[v1 - 2] & 0xDF;
    io_controller_hold1 = v3;
    if (v3 != kPlayerState0A_NoYoshiCutscene_DATA_00C848[v1 - 2])
      io_controller_press2 = 0x80;
    if ((v3 & 0x40) != 0) {
      DamagePlayer_DisableButtons();
      uint8 v4 = -80;
      if ((kInitializeLevelRAM_DATA_00A625[misc_level_tileset_setting] & 0x80) == 0)
        v4 = 127;
      timer_no_yoshi_intro_door_timer = v4;
    }
    UpdatePlayerSpritePosition();
    player_in_air_flag = 36;
    uint8 v5 = player_riding_yoshi_flag ? 95 : 111;
    if ((kInitializeLevelRAM_DATA_00A625[misc_level_tileset_setting] & 0x40) != 0)
      v5 -= 16;
    if (v5 < (uint8)player_ypos) {
      LOBYTE(player_ypos) = v5 + 1;
      player_in_air_flag = 0;
      player_spin_jump_flag = 0;
    }
    PlayerState00_00CD82();
  }
}

void PlayerState0A_NoYoshiCutscene_00C90A() {  // 00c90a
  flag_prevent_yoshi_carry_over = 1;
  io_sound_ch2 = 3;
}

void PlayerState00_HandleEndOfLevel() {  // 00c915
  DamagePlayer_DisableButtons();
  flag_player_in_lakitus_cloud = 0;
  player_override_walking_frames = 0;
  player_sliding_on_ground = 0;
  if (!(misc_level_layout_flags & 1)) {
    if (!(misc_color_of_palace_switch_pressed1 | misc_currently_active_boss_end_cutscene)) {
      PlayerState00_00C96B();
      return;
    }
    if (player_in_air_flag)
      PlayerState00_00CCE0();
    if (misc_color_of_palace_switch_pressed1)
      goto LABEL_9;
    PlayerState00_00B03E();
    if (timer_level_end_fade < 0x40)
      return;
  }
  ProcessLevelEndRoutines();
LABEL_9:
  flag_sprites_locked = 1;
  if ((counter_global_frames & 1) && !--timer_end_level) {
    if (misc_color_of_palace_switch_pressed1)
      PlayerState00_00C962();
    else
      PlayerState00_00C95B();
  }
}

void PlayerState00_00C95B() {  // 00c95b
  PlayerState00_LevelFinished(0xB, 1);
}

void PlayerState00_00C962() {  // 00c962
  timer_title_screen_input_timer = -96;
  ++misc_display_message;
}

void PlayerState00_00C96B() {  // 00c96b
  HandlePaletteFades();
  if (flag_show_victory_pose_during_level_end) {
    PlayerState00_SetMarioPeaceImg();
    if (timer_show_victory_pose) {
      if (!--timer_show_victory_pose)
        io_music_ch1 = 17;
    } else {
      PlayerState00_00CA44();
      io_controller_hold1 = 1;
      PlayerState00_00CD24();
      if (!timer_hdmawindow_scaling_factor) {
        uint8 v0 = flag_secret_goal_sprite + 1;
        if (flag_secret_goal_sprite == 2 && !g_lunar_magic) {
          ow_players_map[0] = 1;
          v0 = 0;
        }
        uint8 v1 = 12;
        if (flag_active_bonus_game) {
          flag_active_bonus_game = -1;
          mirror_mosaic_size_and_bgenable = -16;
          timer_end_level = 0;
          misc_music_register_backup = 0;
          v1 = 16;
        }
        mirror_screen_display_register = 0;
        misc_mosaic_direction = 0;
        PlayerState00_LevelFinished(v1, v0);
      }
    }
  } else {
    if (timer_end_level >= (g_lunar_magic ? 0x38 : 0x28)) {
      player_facing_direction = 1;
      io_controller_hold1 = 1;
      player_xspeed = 5;
    }
    if (player_in_air_flag)
      HandlePlayerPhysics_00D76B();
    if (!player_xspeed) {
      flag_layer1_horiz_scroll_level_setting = 0;
      PlayerState00_00CA3E();
      ++flag_show_victory_pose_during_level_end;
      timer_show_victory_pose = 64;
      palettes_level_end_color_fade_direction = 0x80;
      timer_level_end_fade = 0;
    }
    PlayerState00_00CD24();
  }
}

void PlayerState00_LevelFinished(uint8 j, uint8 a) {  // 00c9fe
  g_did_finish_level_hook = true;
  misc_exit_level_action = a;
  if (misc_currently_active_boss_end_cutscene) {
    uint8 v2 = 8;
    if (ow_level_number_lo == kLevelsThatTriggerCutscenes[8])
      ++misc_exit_level_action;
    if (ow_level_number_lo != kLevelsThatTriggerCutscenes[9]) {
      while (ow_level_number_lo != kLevelsThatTriggerCutscenes[v2 - 1]) {
        if (!--v2)
          goto LABEL_9;
      }
    }
    misc_currently_active_boss_end_cutscene = v2;
    j = 24;
  }
LABEL_9:
  misc_game_mode = j;
  ++counter_enemy_rollcall_screen;
  PlayerState00_SetMidpointFlag();
}

void PlayerState00_SetMidpointFlag() {  // 00ca2b
  flag_got_midpoint = 1;
}

void PlayerState00_SetMarioPeaceImg() {  // 00ca31
  player_current_pose = player_riding_yoshi_flag ? 20 : 38;
}

void PlayerState00_00CA3E() {  // 00ca3e
  timer_hdmawindow_scaling_factor = -16;
}

void PlayerState00_00CA44() {  // 00ca44
  if (timer_hdmawindow_scaling_factor) {
    UpdateHDMAWindowBuffer_IrisInOnPlayerEntry(0xFC, UpdateHDMAWindowBuffer_SetCircleHDMAPointer());
    mirror_bg1_and2_window_mask_settings = 51;
    mirror_object_and_color_window_settings = 51;
    mirror_bg3_and4_window_mask_settings = 3;
    mirror_color_math_initial_settings = 34;
  }
}

HdmaPtrs UpdateHDMAWindowBuffer_SetCircleHDMAPointer() {  // 00ca61
  return (HdmaPtrs) { .r4 = kUpdateHDMAWindowBuffer_CircleHDMAData, .r6 = kUpdateHDMAWindowBuffer_CircleHDMAData };
}

void UpdateHDMAWindowBuffer_IrisInOnPlayerEntry(uint8 a, HdmaPtrs hptr) {  // 00ca6d
  timer_hdmawindow_scaling_factor += a;
  uint8 r0 = player_on_screen_pos_x + 8;
  uint8 v1 = player_current_power_up ? 16 : 24;
  uint8 r1 = player_on_screen_pos_y + v1;
  if (r1 == 255 || r1 == 0)
    r1 = 1;
  UpdateHDMAWindowBuffer_KeyholeEntry(hptr, r0, r1);
}

void UpdateHDMAWindowBuffer_KeyholeEntry(HdmaPtrs hptr, uint8 r0, uint8 r1) {  // 00ca88
  SmwScreenShape_RecordIris(hptr, r0, r1);  // the wide picture draws the same iris unclamped
  uint16 v1 = 2 * (2 * r1 - 1);
  uint16 v2 = 0;
  while (r1 >= timer_hdmawindow_scaling_factor) {
    if (v2 < 0x1E0) {
      misc_hdmawindow_effect_table[v2] = 255;
      misc_hdmawindow_effect_table[v2 + 1] = 0;
    }
    if (v1 < 0x1C0) {
      misc_hdmawindow_effect_table[v1] = 255;
      misc_hdmawindow_effect_table[v1 + 1] = 0;
    }
    v2 += 2;
    v1 -= 2;
    if (!r1)
      goto LABEL_21;
    --r1;
  }
  do {
    PairU8 pair = UpdateHDMAWindowBuffer_00CC14(v1, hptr, r1);
    if (v2 < 0x1e0) {
      misc_hdmawindow_effect_table[v2 + 1] = r0 + pair.first < 255 ? r0 + pair.first : 255;
      misc_hdmawindow_effect_table[v2] = r0 >= pair.first ? r0 - pair.first : 0;
    }
    if (v1 < 0x1E0) {
      if (hptr.r6) {
        misc_hdmawindow_effect_table[v1 + 1] = r0 + pair.second < 255 ? r0 + pair.second : 255;
        misc_hdmawindow_effect_table[v1] = r0 >= pair.second ? r0 - pair.second : 0;
      } else {
        misc_hdmawindow_effect_table[v1 + 1] = 0;
        misc_hdmawindow_effect_table[v1] = 255;
      }
    }
    v2 += 2;
    v1 -= 2;
    if (!r1)
      break;
  } while (--r1);
LABEL_21:
  mirror_hdmaenable = 0x80;
}

PairU8 UpdateHDMAWindowBuffer_00CC14(uint16 j, HdmaPtrs hptr, uint8 r1) {  // 00cc14
  uint16 v1 = SnesDivide(r1 << 8, timer_hdmawindow_scaling_factor) >> 1;
  uint8 t = hptr.r6 ? hptr.r6[v1] : 0;
  uint8 r3 = (t * timer_hdmawindow_scaling_factor) >> 8;
  const uint8 *v3 = hptr.r4;
  uint8 result = (v3[v1] * timer_hdmawindow_scaling_factor) >> 8;
  uint8 r2 = result;
  return (PairU8) { .first = r2, .second = r3 };
}

void PlayerState00() {  // 00cc68
  if ((io_controller_hold2 & 0x20) != 0 && io_controller_press2 == 0x80 && ++debug_free_movement >= 3)
    debug_free_movement = 0;
  if (timer_end_level) {
    PlayerState00_HandleEndOfLevel();
  } else {
    PlayerState00_HandleLRScrolling();
    if (!flag_sprites_locked) {
      flag_cape_to_sprite_interaction = 0;
      player_override_walking_frames = 0;
      if (timer_stun_player) {
        --timer_stun_player;
        player_xspeed = 0;
        player_current_pose = 15;
      } else {
        PlayerState00_00CCE0();
      }
    }
  }
}

void PlayerState00_00CCE0() {  // 00cce0
  if ((misc_nmito_use_flag & 0x80) == 0 || misc_nmito_use_flag & 1) {
    PlayerState00_00CD24();
  } else {
    if ((misc_nmito_use_flag & 0x40) != 0 || player_in_air_flag) {
      UpdatePlayerSpritePosition();
    } else {
      player_xpos = player_on_tilting_platform_xpos;
      player_ypos = player_on_tilting_platform_ypos;
      UpdatePlayerSpritePosition();
      player_on_tilting_platform_xpos = player_xpos;
      player_on_tilting_platform_ypos = player_ypos & 0xFFF0;
      PlayerState00_00F9C9(player_on_tilting_platform_xpos, player_on_tilting_platform_ypos, (PointU16) {.x = 0, .y = 0});
    }
    PlayerState00_00F8F2();
    PlayerState00_00CD36();
  }
}

void PlayerState00_00CD24() {  // 00cd24
  if ((player_yspeed & 0x80) != 0 && (player_blocked_flags & 8) != 0)
    player_yspeed = 0;
  UpdatePlayerSpritePosition();
  HandlePlayerLevelCollision();
  PlayerState00_00CD36();
}

void PlayerState00_00CD36() {  // 00cd36
  PlayerState00_CheckPlayerPitFall();
  PlayerState00_00CD39();
}

void PlayerState00_00CD39() {  // 00cd39
  player_turning_around_flag = 0;
  if (timer_inflate_from_pballoon) {
    PlayerState00_00CD95(timer_inflate_from_pballoon);
  } else {
    if (flag_player_climb_on_air)
      player_collision_var8b = 31;
    if (player_climbing_flag || !(player_riding_yoshi_flag | player_carrying_something_flag2) && (player_collision_var8b & 0x1B) == 27 &&
                                    (io_controller_hold1 & 0xC) != 0 &&
                                    (player_in_air_flag || (io_controller_hold1 & 8) != 0 || (player_collision_var8b & 4) != 0)) {
      player_climbing_flag = player_collision_var8b;
      HandlePlayerPhysics_Climbing();
    } else if (player_swimming_flag) {
      HandlePlayerPhysics_Swimming();
      PlayerState00_00CD8F();
    } else {
      PlayerState00_00CD82();
    }
  }
}

void PlayerState00_00CD82() {  // 00cd82
  HandlePlayerPhysics();
  CheckPowerUpSpecificPlayerAttacks();
  HandlePlayerPhysics_InAir();
  PlayerState00_00CD8B();
}

void PlayerState00_00CD8B() {  // 00cd8b
  SetPlayerPose();
  PlayerState00_00CD8F();
}

void PlayerState00_00CD8F() {  // 00cd8f
  uint8 v0 = player_riding_yoshi_flag;
  if (player_riding_yoshi_flag) {
    if (timer_yoshi_tongue_is_out) {
      v0 = 3;
      if (timer_yoshi_tongue_is_out < 0xC)
        v0 = 4;
    }
    uint8 v1 = kPlayerState_OnYoshiAnimations[v0 - 1];
    if (v0 == 1 && player_ducking_flag)
      v1 = 29;
    player_current_pose = v1;
    if (yoshi_yoshi_has_wings == 1 && (io_controller_press1 & 0x40) != 0) {
      unusedram_7e18db = 8;
      SpawnPlayerFireball();
    }
  }
}

void PlayerState00_00CD95(uint8 j) {  // 00cd95
  uint8 v1 = player_current_power_up ? 67 : 66;
  uint8 v2 = j - 1;
  if (v2) {
    timer_inflate_from_pballoon = v2;
    v1 = 15;
  }
  player_current_pose = v1;
}

void PlayerState00_HandleLRScrolling() {  // 00cddd
  uint8 v4;

  if (flag_layer1_horiz_scroll_level_setting) {
    uint8 v0 = misc_lrscroll_direction;
    flag_sprites_locked = flag_lrscroll_flag;
    if (flag_lrscroll_flag)
      goto LABEL_17;
    uint8 v1 = camera_lrscroll_move_flag;
    if (camera_lrscroll_move_flag) {
      misc_lrscroll_direction = 0;
    } else {
      if (io_controller_hold1 | io_controller_hold2 & 0xCF)
        goto LABEL_16;
      uint8 v2 = io_controller_hold2 & 0x30;
      if ((io_controller_hold2 & 0x30) == 0 || v2 == 48)
        goto LABEL_16;
      uint8 v3 = v2 >> 3;
      if (++timer_time_before_lrscroll < 0x10 ||
          (v4 = v3, player_relative_position_needed_to_scroll_screen == kHandleStandardLevelCameraScroll_DATA_00F6CB[v3 >> 1])) {
LABEL_17:
        player_facing_directionx2 = 2 * player_facing_direction;
        uint16 v8 = player_relative_position_needed_to_scroll_screen;
        int v9 = v0 >> 1;
        if (player_relative_position_needed_to_scroll_screen != kHandleStandardLevelCameraScroll_DATA_00F6CB[v9]) {
          v8 = kHandleStandardLevelCameraScroll_DATA_00F6BF[v9] + player_relative_position_needed_to_scroll_screen;
          if (v8 != kHandleStandardLevelCameraScroll_DATA_00F6B3[player_facing_directionx2 >> 1]) {
LABEL_21:
            player_relative_position_needed_to_scroll_screen = v8;
            camera_lrscroll_move_flag = 0;
            return;
          }
          misc_lrscroll_direction = 0;
        }
        flag_lrscroll_flag = 0;
        goto LABEL_21;
      }
      player_relative_position_needed_to_scroll_screen &= ~1;
      ++flag_lrscroll_flag;
      uint8 v5 = (v4 == 2) ? camera_last_screen_horiz - 1 : 0;
      if ((v5 << 8) != mirror_current_layer1_xpos)
        io_sound_ch3 = 14;
      v1 = v4;
      misc_lrscroll_direction = v4;
    }
    v0 = v1;
LABEL_16:
    timer_time_before_lrscroll = 0;
    goto LABEL_17;
  }
}

