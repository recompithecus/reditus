#include "consts.h"
#include "smw_oam_owner.h"
#include "smw_screen_shape.h"
#include "funcs.h"
#include "smw_rtl.h"
#include "variables.h"
#include "assets/smw_assets.h"

void (*kUnk_18137[13])(uint8) = {
    &SprStatus00_EmptySlot,   &SprStatus01_Init,         &SprStatus02_Dead,
    &SprStatus03_Smushed,     &SprStatus04_SpinJumpKill, &SprStatus02_Dead_Status05Entry,
    &SprStatus06_GoalCoins,   &SprStatus00_EmptySlot_Return,  &SprStatus08_Return,
    &SprStatus09_Stunned,     &SprStatus0A_Kicked,       &SprStatus0B_Carried,
    &SprStatus0C_GoalPowerUp,
};

void (*kUnk_1817d[201])(uint8) = {
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &Spr06F_DinoTorch_Init_01855D,
    &Spr00E_Keyhole_Init,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &Spr012_Unused_Init,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &SprXXX_FixedMovementCheepCheep_Init_Return,
    &Spr016_VerticalCheepCheep_Init,
    &Spr017_GeneratorCheepCheep_Init,
    &Spr017_GeneratorCheepCheep_Init,
    &Spr019_DisplayMessage_Init,
    &SprXXX_RegularPiranhaPlant_Init_ShiftSpriteDown,
    &SprStatus08_Return,
    &Spr01C_BulletBill_Init,
    &SprXXX_Generic_Init_StandardSpritesInit,
    &Spr01E_Lakitu_Init,
    &Spr01F_MagiKoopa_Init,
    &SprXXX_Generic_Init_Return,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &SprXXX_NetKoopas_Init_VerticalNetKoopaEntry,
    &SprXXX_NetKoopas_Init_VerticalNetKoopaEntry,
    &SprXXX_NetKoopas_Init_HorizontalNetKoopaEntry,
    &SprXXX_NetKoopas_Init_HorizontalNetKoopaEntry,
    &Spr026_Thwomp_Init,
    &Spr026_Thwomp_Init_Return,
    &SprXXX_Eeries_Init_SetInitialFrameCounter,
    &Spr029_KoopaKids_Init,
    &SprXXX_RegularPiranhaPlant_Init,
    &SprStatus08_Return,
    &Spr02C_YoshiEgg_Init,
    &Spr080_Key_Init,
    &SprXXX_WallFollowers_Init_SpikeTopEntry,
    &SprStatus08_Return,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &Spr033_Podoboo_Init,
    &SprStatus08_Return,
    &Spr035_Yoshi_Init,
    &SprStatus08_Return,
    &SprXXX_Eeries_Init_SetInitialFrameCounter,
    &SprXXX_Eeries_Init,
    &SprXXX_Eeries_Init,
    &SprXXX_WallFollowers_Init_01841B,
    &SprXXX_WallFollowers_Init_01841B,
    &SprXXX_WallFollowers_Init_WallFollowUrchinEntry,
    &SprXXX_WallFollowers_Init_RipVanFishEntry,
    &Spr03E_PSwitch_Init,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &Spr081_ChangingItem_Init_Return,
    &Spr081_ChangingItem_Init_Return,
    &Spr081_ChangingItem_Init_Return,
    &Spr081_ChangingItem_Init_Return,
    &SprStatus08_Return,
    &Spr095_ClappinChuck_Init_DigginChuckEntry,
    &Spr035_Yoshi_Init_Return,
    &Spr035_Yoshi_Init_Return,
    &Spr049_ShiftingPipe_Init,
    &Spr035_Yoshi_Init_Return,
    &SprXXX_RegularPiranhaPlant_Init_ShiftSpriteDown,
    &Spr04C_ExplodingBlock_Init_MainV,
    &Spr01E_Lakitu_Init_SetLakituType,
    &Spr01E_Lakitu_Init_SetLakituType,
    &SprXXX_RegularPiranhaPlant_Init_ShiftSpriteDown,
    &SprXXX_RegularPiranhaPlant_Init_ShiftSpriteDown,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &Spr052_MovingLedgeHole_Init,
    &SprStatus08_Return,
    &Spr054_ClimbingNetDoor_Init,
    &Spr057_VerticalCheckerboardPlatform_Init,
    &SprXXX_BuoyantPlatformsAndMine_Init_Return,
    &Spr057_VerticalCheckerboardPlatform_Init,
    &SprXXX_BuoyantPlatformsAndMine_Init_Return,
    &SprXXX_BuoyantPlatformsAndMine_Init_HorizontalTurnBlockBridgeEntry,
    &SprXXX_BuoyantPlatformsAndMine_Init_HorizontalTurnBlockBridgeEntry,
    &SprXXX_BuoyantPlatformsAndMine_Init_InitFloatingPlat,
    &SprXXX_BuoyantPlatformsAndMine_Init_BuoyantCheckboardPlatformEntry,
    &SprXXX_BuoyantPlatformsAndMine_Init_InitFloatingPlat,
    &SprXXX_BuoyantPlatformsAndMine_Init_FloatingOrangePlatformEntry,
    &Spr05F_BrownChainedPlatform_Init,
    &Spr060_FlatPalaceSwitch_Init,
    &Spr061_SkullRaft_Init,
    &SprXXX_LineGuided_Init_BrownLineGuidePlatformEntry,
    &SprXXX_LineGuided_Init_CheckerboardLineGuidePlatformEntry,
    &SprXXX_LineGuided_Init_LineGuideRopeEntry,
    &SprXXX_LineGuided_Init_ChainsawEntry,
    &SprXXX_LineGuided_Init_ChainsawEntry,
    &SprXXX_LineGuided_Init_ChainsawEntry,
    &SprXXX_LineGuided_Init_ChainsawEntry,
    &SprXXX_ParachutingEnemy_Return,
    &SprStatus08_Return,
    &Spr081_ChangingItem_Init_Return,
    &Spr06C_RightWallSpringboard_Init,
    &SprStatus08_Return,
    &Spr06E_DinoRhino_Init,
    &Spr06E_DinoRhino_Init,
    &Spr070_Pokey_Init,
    &Spr071_RedCapeSuperKoopa_Init,
    &Spr071_RedCapeSuperKoopa_Init,
    &Spr073_GroundSuperKoopa_Init,
    &Spr076_Star_Init,
    &Spr076_Star_Init,
    &Spr076_Star_Init,
    &Spr076_Star_Init,
    &Spr076_Star_Init,
    &SprXXX_Generic_Init_Return,
    &SprXXX_Generic_Init_Return,
    &Spr07B_GoalTape_Init,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &Spr080_Key_Init,
    &Spr081_ChangingItem_Init,
    &Spr082_BonusGame_Init,
    &Spr085_Unused,
    &Spr085_Unused,
    &SprStatus08_Return,
    &Spr086_Wiggler_Init,
    &SprStatus08_Return,
    &Spr088_WingedCage_Init,
    &Spr081_ChangingItem_Init_Return,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &Spr019_DisplayMessage_Init,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &Spr08F_ScalePlatform_Init,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &Spr091_CharginChuck_Init,
    &Spr095_ClappinChuck_Init_BouncinChuckEntry,
    &Spr095_ClappinChuck_Init_BouncinChuckEntry,
    &Spr095_ClappinChuck_Init_WhistlinChuckEntry,
    &Spr095_ClappinChuck_Init,
    &Spr091_CharginChuck_Init,
    &Spr095_ClappinChuck_Init_PuntinChuckEntry,
    &Spr095_ClappinChuck_Init_PitchinChuckEntry,
    &Spr035_Yoshi_Init_Return,
    &Spr09A_SumoBro_Init,
    &Spr09B_HammerBro_Init,
    &SprStatus08_Return,
    &Spr09D_BubbleWithSprite_Init,
    &Spr09E_BallNChain_Init,
    &Spr09F_BanzaiBill_Init,
    &Spr0A0_ActivateBowserBattle_Init,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &Spr09E_BallNChain_Init_GreyChainedPlatformEntry,
    &SprXXX_BuoyantPlatformsAndMine_Init_SpikeBallEntry,
    &SprXXX_WallFollowers_Init_SparkyEntry,
    &SprXXX_WallFollowers_Init_SparkyEntry,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &Spr0A9_Reznor_Init,
    &Spr0AA_Fishbone_Init,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &Spr0AC_DownFirstWoodenSpike_Init,
    &Spr0AD_UpDownFirstWoodenSpike_Init,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &SprXXX_ReflectingEnemy_Init,
    &Spr0B1_CreateEatBlock_Init,
    &SprStatus08_Return,
    &Spr0B3_BowserStatueFire_Init,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &SprStatus08_Return,
    &SprXXX_ReflectingEnemy_Init,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &SprStatus08_Return,
    &Spr0BA_TimedPlatform_Init,
    &SprStatus08_Return,
    &Spr0BC_BowserStatue_Init,
    &Spr0BD_SlidingNakedBlueKoopa_Init,
    &SprStatus08_Return,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &Spr0C0_SinkingLavaPlatform_Init,
    &Spr01E_Lakitu_Init_SetLakituType,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &SprStatus08_Return,
    &SprXXX_Generic_Init_MakeSpriteFacePlayerV,
    &Spr0C0_SinkingLavaPlatform_Init_Return,
    &SprStatus08_Return,
    &SprStatus08_Return,
};
void (*kSprStatus08SpriteNormalPtrs[201])(uint8 k) = {
    &SprXXX_Generic_NakedKoopaEntry,
    &SprXXX_Generic_NakedKoopaEntry,
    &SprXXX_Generic_NakedKoopaEntry,
    &SprXXX_Generic_NakedKoopaEntry,
    &SprXXX_Generic_SpinyEntry,
    &SprXXX_Generic_SpinyEntry,
    &SprXXX_Generic_SpinyEntry,
    &SprXXX_Generic_SpinyEntry,
    &SprXXX_Generic_GreenParaKoopaEntry,
    &SprXXX_Generic_GreenParaKoopaEntry,
    &SprXXX_Generic_VerticalRedParaKoopaEntry,
    &SprXXX_Generic_HorizontalRedParaKoopaEntry,
    &SprXXX_Generic_SpinyEntry,
    &SprXXX_Generic_BobOmbEntry,
    &Spr00E_Keyhole,
    &SprXXX_Generic_SpinyEntry,
    &Spr010_ParaGoomba,
    &SprXXX_Generic_SpinyEntry,
    &Spr012_Unused_Init_Return,
    &SprXXX_Generic_SpinyEntry,
    &Spr014_SpinyEgg,
    &Spr016_VerticalCheepCheep,
    &Spr016_VerticalCheepCheep,
    &Spr017_GeneratorCheepCheep,
    &Spr018_SurfaceJumpingCheepCheep,
    &Spr03E_PSwitch,
    &Spr01A_ClassicPiranhaPlant,
    &HandleExtraSprites,
    &Spr01C_BulletBill,
    &Spr01D_HoppingFlame,
    &Spr01E_Lakitu,
    &Spr01F_MagiKoopa,
    &Spr020_Magic,
    &SprXXX_PowerUps_StarEntry,
    &SprXXX_NetKoopas,
    &SprXXX_NetKoopas,
    &SprXXX_NetKoopas,
    &SprXXX_NetKoopas,
    &Spr026_Thwomp,
    &Spr027_Thwimp,
    &SprXXX_NonBossBoos_BigBooEntry,
    &Spr029_KoopaKids,
    &Spr01A_ClassicPiranhaPlant,
    &Spr02B_SumoLightning,
    &Spr02C_YoshiEgg,
    &SprStatus08_Return,
    &Spr0A5_Sparky,
    &Spr02F_PortableSpringboard,
    &Spr031_BonyBeetle,
    &Spr031_BonyBeetle,
    &Spr031_BonyBeetle,
    &Spr033_Podoboo,
    &Spr034_LudwigFireball,
    &Spr035_Yoshi,
    NULL,
    &SprXXX_NonBossBoos_BooEntry,
    &SprXXX_Eeries,
    &SprXXX_Eeries,
    &Spr0A5_Sparky,
    &Spr0A5_Sparky,
    &Spr0A5_Sparky,
    &Spr03D_RipVanFish,
    &Spr03E_PSwitch,
    &Spr03F_ParachuteGoomba,
    &Spr03F_ParachuteGoomba,
    &SprXXX_Dolphins,
    &SprXXX_Dolphins,
    &SprXXX_Dolphins,
    &Spr044_TorpedoTed,
    &Spr045_DirectionalCoins,
    &Spr046_DigginChuck,
    &Spr047_SwimmingAndJumpingCheepCheep,
    &Spr048_DigginChuckRock,
    &Spr049_ShiftingPipe,
    &Spr04A_GoalSphere,
    &Spr04B_PipeLakitu,
    &Spr04C_ExplodingBlock,
    &Spr04E_LedgeMontyMole,
    &Spr04E_LedgeMontyMole,
    &Spr04F_JumpingPiranhaPlant,
    &Spr04F_JumpingPiranhaPlant,
    &HandleExtraSprites,
    &Spr052_MovingLedgeHole,
    &SprStatus08_Return,
    &Spr054_ClimbingNetDoor,
    &Spr058_VerticalRockPlatform,
    &Spr058_VerticalRockPlatform,
    &Spr058_VerticalRockPlatform,
    &Spr058_VerticalRockPlatform,
    &SprXXX_TurnBlockBridge_HorizontalAndVerticalTurnBlockBridgeEntry,
    &SprXXX_TurnBlockBridge_HorizontalTurnBlockBridgeEntry,
    &SprXXX_BuoyantPlatformsAndMine_01B563,
    &SprXXX_BuoyantPlatformsAndMine_01B563,
    &SprXXX_BuoyantPlatformsAndMine_01B563,
    &SprXXX_BuoyantPlatformsAndMine_FloatingOrangePlatformEntry,
    &Spr05F_BrownChainedPlatform,
    &Spr060_FlatPalaceSwitch,
    &Spr061_SkullRaft,
    &SprXXX_LineGuided_LineFuzzyPlats,
    &SprXXX_LineGuided_LineFuzzyPlats,
    &SprXXX_LineGuided_ChainsawEntry,
    &SprXXX_LineGuided_ChainsawEntry,
    &SprXXX_LineGuided_ChainsawEntry,
    &SprXXX_LineGuided_LineGuideGrinderEntry,
    &SprXXX_LineGuided_LineFuzzyPlats,
    &SprXXX_ParachutingEnemy_Return,
    &Spr06A_CoinGameCloud,
    &SprXXX_WallSpringboard,
    &SprXXX_WallSpringboard,
    &Spr06E_DinoRhino,
    &Spr06E_DinoRhino,
    &Spr06E_DinoRhino,
    &Spr070_Pokey,
    &SprXXX_SuperKoopas,
    &SprXXX_SuperKoopas,
    &SprXXX_SuperKoopas,
    &SprXXX_PowerUps_StarEntry,
    &SprXXX_PowerUps_FireFlowerEntry,
    &SprXXX_PowerUps_StarEntry,
    &Spr077_Feather,
    &SprXXX_PowerUps_StarEntry,
    &Spr079_VineHead,
    &HandleExtraSprites,
    &Spr07B_GoalTape,
    &HandleExtraSprites,
    &Spr080_Key,
    &Spr080_Key,
    &Spr080_Key,
    &Spr080_Key,
    &SprXXX_PowerUps_ChangingItemEntry,
    &Spr082_BonusGame,
    &Spr083_LeftFlyingBlock,
    &Spr083_LeftFlyingBlock,
    &Spr085_Unused,
    &Spr086_Wiggler,
    &Spr087_LakituCloud,
    &Spr088_WingedCage,
    &Spr089_Layer3Smasher,
    &Spr08A_Bird,
    &Spr08B_FireplaceSmoke,
    &Spr08C_SideExitAndFireplace,
    &Spr08D_GhostHouseDoor,
    &Spr08E_WarpHole,
    &Spr08F_ScalePlatform,
    &Spr090_GreenGasBubble,
    &Spr046_DigginChuck,
    &Spr046_DigginChuck,
    &Spr046_DigginChuck,
    &Spr046_DigginChuck,
    &Spr046_DigginChuck,
    &Spr046_DigginChuck,
    &Spr046_DigginChuck,
    &Spr046_DigginChuck,
    &Spr099_VolcanoLotus,
    &Spr09A_SumoBro,
    &Spr09B_HammerBro,
    &Spr09C_HammerBroPlatform,
    &Spr09D_BubbleWithSprite,
    &Spr09E_BallNChain,
    &Spr09E_BallNChain,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &Spr09E_BallNChain,
    &SprXXX_BuoyantPlatformsAndMine_SpikeBallEntry,
    &Spr0A5_Sparky,
    &Spr0A5_Sparky,
    &Spr0A7_IggyBall,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &SprXXX_NonBossBoos_BooEntry,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &Spr0B4_NonLineGuideGrinder,
    &Spr033_Podoboo,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,
    &HandleExtraSprites,

};

void (*kSpr026_Thwomp_ThwompPtrs[3])(uint8 k) = {
    &Spr026_Thwomp_Waiting,
    &Spr026_Thwomp_Falling,
    &Spr026_Thwomp_Rising,
};
void (*kSpr01F_MagiKoopa_MagiKoopaPtrs[4])(uint8 k) = {
    &Spr01F_MagiKoopa_State00_FindOpenSpace,
    &Spr01F_MagiKoopa_State01_FadeIn,
    &Spr01F_MagiKoopa_State02_Shoot,
    &Spr01F_MagiKoopa_State03_FadeOut,
};
void (*kSprXXX_PowerUps_HandlePowerUpPtrs[6])(uint8 k) = {
    &SprXXX_PowerUps_GiveMarioMushroom, &SprXXX_PowerUps_01C56F,   &SprXXX_PowerUps_GiveMarioStar,
    &SprXXX_PowerUps_GiveMarioCape,     &SprXXX_PowerUps_GiveMarioFire, &SprXXX_PowerUps_GiveMario1Up,
};
void (*kSpr029_KoopaKid_MortonRoyLudwig_StatePtrs[6])(uint8 k) = {
    &Spr029_KoopaKid_MortonRoyLudwig_01CE1E,    &Spr029_KoopaKid_MortonRoyLudwig_01CE3E,
    &Spr029_KoopaKid_MortonRoyLudwig_State02, &Spr029_KoopaKid_MortonRoyLudwig_State03_Hurt,
    &Spr029_KoopaKid_MortonRoyLudwig_State04_Dying,  &Spr029_KoopaKid_MortonRoyLudwig_State05_ActivateLevelEnd,
};
void (*kSpr029_KoopaKid_MortonRoyLudwig_AttackRoutinePtrs[3])(uint8 k) = {
    &Spr029_KoopaKid_MortonRoyLudwig_ProcessRoysAttacks,
    &Spr029_KoopaKid_MortonRoyLudwig_ProcessRoysAttacks,
    &Spr029_KoopaKid_MortonRoyLudwig_ProcessLudwigsAttacks,
};
void (*kSprXXX_LineGuided_Ptrs01D762[3])(uint8 k) = {
    &SprXXX_LineGuided_State00_AtEndOfTile,
    &SprXXX_LineGuided_State01_OnLineGuide,
    &SprXXX_LineGuided_State02_Falling,
};
void (*kSprXXX_SmallMontyMole_GroundMontyMolePtrs[4])(uint8 k) = {
    &SprXXX_SmallMontyMole_State00_Invisible,
    &SprXXX_SmallMontyMole_State01_AboutToEmerge,
    &SprXXX_SmallMontyMole_State02_PopOutOfGround,
    &SprXXX_SmallMontyMole_State03_Walking,
};
void (*kSpr035_Yoshi_Ptrs01F0CB[4])(uint8 k) = {
    &Spr035_Yoshi_MouthState00,
    &Spr035_Yoshi_MouthState01_ExtendTongue,
    &Spr035_Yoshi_MouthState02_RetractTongue,
    &Spr035_Yoshi_MouthState03_Spitting,
};
void (*kSpr029_KoopaKids_KoopaKidPtrs[7])(uint8 k) = {
    &Spr029_KoopaKid_MortonRoyLudwig, &Spr029_KoopaKid_MortonRoyLudwig,
    &Spr029_KoopaKid_MortonRoyLudwig, &Spr029_KoopaKid_IggyLarry,
    &Spr029_KoopaKid_IggyLarry,       &Spr029_KoopaKid_WendyLemmy,
    &Spr029_KoopaKid_WendyLemmy,
};

static const uint8 kSprXXX_LineGuided_DATA_018000[8] = { 0x80, 0x40, 0x20, 0x10, 0x8, 0x4, 0x2, 0x1,  };
static const uint8 kSpr02C_YoshiEgg_Init_EggPalette[4] = { 0x9, 0x7, 0x5, 0x7,  };
static const uint8 kSprXXX_ReflectingEnemy_Init_InitYSpeed[2] = { 0x10, 0xf0,  };
static const uint8 kSpr04C_ExplodingBlock_Init_ExplodingBlkSpr[4] = { 0x15, 0xf, 0x0, 0x4,  };
static const uint8 kSpr08F_ScalePlatform_Init_ScalePlatWidth[2] = { 0x80, 0x40,  };
static const uint8 kSprXXX_WallFollowers_Init_DATA_0183EF[3] = { 0x8, 0x0, 0x8,  };
static const uint8 kSpr03E_PSwitch_Init_PSwitchPal[2] = { 0x6, 0x2,  };
static const uint8 kSpr095_ClappinChuck_Init_DATA_018526[2] = { 0x0, 0x4,  };
static const uint8 kSprXXX_Generic_Spr0to13SpeedX[4] = { 0x8, 0xf8, 0xc, 0xf4,  };
static const uint8 kSprXXX_Generic_Spr0to13Prop[20] = { 0x0, 0x2, 0x3, 0xd, 0x40, 0x42, 0x43, 0x45, 0x50, 0x50, 0x50, 0x5c, 0xdd, 0x5, 0x0, 0x20, 0x20, 0x0, 0x0, 0x0,  };
static const uint8 kSprXXX_Generic_DATA_018CBA[2] = { 0xff, 0x1,  };
static const uint8 kSprXXX_Generic_DATA_018CBC[2] = { 0xf0, 0x10,  };
static const uint8 kSpr010_ParaGoomba_WingXDisp[16] = { 0xf7, 0xb, 0xf6, 0xd, 0xfd, 0xc, 0xfc, 0xd, 0xb, 0xf5, 0xa, 0xf3, 0xb, 0xfc, 0xc, 0xfb,  };
static const uint8 kSpr010_ParaGoomba_WingYDisp[8] = { 0xf7, 0xf7, 0xf8, 0xf8, 0x1, 0x1, 0x2, 0x2,  };
static const uint8 kSpr010_ParaGoomba_WingProp[2] = { 0x46, 0x6,  };
static const uint8 kSpr010_ParaGoomba_WingTiles[4] = { 0xc6, 0xc6, 0x5d, 0x5d,  };
static const uint8 kSpr010_ParaGoomba_WingTileSize[4] = { 0x2, 0x2, 0x0, 0x0,  };
static const uint8 kSprXXX_RegularPiranhaPlant_YSpeed[4] = { 0x0, 0xf0, 0x0, 0x10,  };
static const uint8 kSprXXX_RegularPiranhaPlant_PhaseTimers[4] = { 0x20, 0x30, 0x20, 0x30,  };
static const uint8 kSpr01C_BulletBill_Prop[8] = { 0x42, 0x2, 0x3, 0x83, 0x3, 0x43, 0x3, 0x43,  };
static const uint8 kSpr01C_BulletBill_AnimationFrame[8] = { 0x0, 0x0, 0x1, 0x1, 0x2, 0x3, 0x3, 0x2,  };
static const uint8 kSpr01C_BulletBill_XSpeed[8] = { 0x20, 0xe0, 0x0, 0x0, 0x18, 0x18, 0xe8, 0xe8,  };
static const uint8 kSpr01C_BulletBill_YSpeed[8] = { 0x0, 0x0, 0xe0, 0x20, 0xe8, 0x18, 0x18, 0xe8,  };
static const uint8 kHandleNormalSpriteGravity_MaxYSpeed[2] = { 0x40, 0x10,  };
static const uint8 kHandleNormalSpriteGravity_YAcceleration[2] = { 0x3, 0x1,  };
static const uint8 kHandleNormalSpriteLevelColl_SpriteObjClippingX[61] = { 0xe, 0x2, 0x8, 0x8, 0xe, 0x2, 0x7, 0x7, 0x7, 0x7, 0x7, 0x7, 0xe, 0x2, 0x8, 0x8, 0x10, 0x0, 0x8, 0x8, 0xd, 0x2, 0x8, 0x8, 0x7, 0x0, 0x4, 0x4, 0x1f, 0x1, 0x10, 0x10, 0xf, 0x0, 0x8, 0x8, 0x10, 0x0, 0x8, 0x8, 0xd, 0x2, 0x8, 0x8, 0xe, 0x2, 0x8, 0x8, 0xd, 0x2, 0x8, 0x8, 0x10, 0x0, 0x8, 0x8, 0x1f, 0x0, 0x10, 0x10, 0x8,  };
static const uint8 kHandleNormalSpriteLevelColl_SpriteObjClippingY[61] = { 0x8, 0x8, 0x10, 0x2, 0x12, 0x12, 0x20, 0x2, 0x7, 0x7, 0x7, 0x7, 0x10, 0x10, 0x20, 0xb, 0x12, 0x12, 0x20, 0x2, 0x18, 0x18, 0x20, 0x10, 0x4, 0x4, 0x8, 0x0, 0x10, 0x10, 0x1f, 0x1, 0x8, 0x8, 0xf, 0x0, 0x8, 0x8, 0x10, 0x0, 0x48, 0x48, 0x50, 0x42, 0x4, 0x4, 0x8, 0x0, 0x0, 0x0, 0x0, 0x0, 0x8, 0x8, 0x10, 0x0, 0x8, 0x8, 0x10, 0x0, 0x4,  };
static const uint8 kHandleNormalSpriteLevelColl_DATA_019134[4] = { 0x1, 0x2, 0x4, 0x8,  };
static const uint8 kHandleNormalSpriteLevelColl_DATA_019284[2] = { 0xfc, 0x4,  };
static const uint8 kHandleNormalSpriteLevelColl_DATA_019286[2] = { 0xff, 0x0,  };
static const uint8 kHandleNormalSpriteLevelColl_DATA_0192C5[2] = { 0x1, 0xff,  };
static const uint8 kHandleNormalSpriteLevelColl_DATA_0192C7[2] = { 0x0, 0xff,  };
static const uint8 kSprStatus09_Stunned_SpriteKoopasSpawn[8] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x2, 0x3,  };
static const uint8 kSprStatus09_Stunned_DATA_0197AD[2] = { 0xc0, 0x40,  };
static const uint8 kMakeStunnedSpriteBounceOrSlowDownOnGround_DATA_0197AF[38] = { 0x0, 0x0, 0x0, 0xf8, 0xf8, 0xf8, 0xf8, 0xf8, 0xf8, 0xf7, 0xf6, 0xf5, 0xf4, 0xf3, 0xf2, 0xe8, 0xe8, 0xe8, 0xe8, 0x0, 0x0, 0x0, 0x0, 0xfe, 0xfc, 0xf8, 0xec, 0xec, 0xec, 0xe8, 0xe4, 0xe0, 0xdc, 0xd8, 0xd4, 0xd0, 0xcc, 0xc8,  };
static const uint8 kSprStatus0A_Kicked_XSpeed[2] = { 0xe0, 0x20,  };
static const uint8 kKickedShellGFXRt_ShellAniTiles[4] = { 0x6, 0x7, 0x8, 0x7,  };
static const uint8 kKickedShellGFXRt_Prop[4] = { 0x0, 0x0, 0x0, 0x40,  };
static const uint8 kSprStatus04_SpinJumpKill_SmokeTiles[4] = { 0x64, 0x62, 0x60, 0x62,  };
static const uint16 kGenericSpriteOAMData_Tiles[126] = { 0xa082, 0xa282, 0xa484, 0x8a8c, 0xc88e, 0xcaca, 0xccce, 0x4e86, 0xe2e0, 0xcee2, 0xe0e4, 0xa3e0, 0xb3a3, 0xe9b3, 0xf9e8, 0xe8f8, 0xf8e9, 0xe2f9, 0xaae6, 0xa8a8, 0xa2aa, 0xb2a2, 0xc3b2, 0xd3c2, 0xc2d2, 0xd2c3, 0xe2d3, 0xcae6, 0xcacc, 0xceac, 0xceae, 0x8383, 0xc4c4, 0x8383, 0xc5c5, 0xa68a, 0xa6a4, 0x80a8, 0x8082, 0x8484, 0x8484, 0x9494, 0x9494, 0xb0a0, 0xd0a0, 0x8082, 0x82, 0x0, 0x8486, 0xec88, 0xa88c, 0x8eaa, 0xaeac, 0xec8e, 0xceee, 0xa8ee, 0x40ee, 0xa040, 0xa0c0, 0xa4c0, 0xa4c4, 0xa0c4, 0xa0c0, 0x40c0, 0x2707, 0x294c, 0x2b4e, 0xa082, 0xa484, 0x6967, 0xce88, 0xae8e, 0xa2a2, 0xb2b2, 0x4000, 0x4244, 0x422c, 0x2828, 0x2828, 0x4c4c, 0x4c4c, 0x8383, 0x6f6f, 0xbcac, 0xa6ac, 0xaa8c, 0x8486, 0xecdc, 0xeede, 0x606, 0x1616, 0x707, 0x1717, 0x1616, 0x606, 0x1717, 0x707, 0x8684, 0x0, 0xe00, 0x242a, 0x602, 0x200a, 0x2822, 0x2e26, 0x4240, 0x40c, 0x6a2b, 0x88ed, 0xa88c, 0xaa8e, 0x8cae, 0xa888, 0xacae, 0x8e8c, 0xeece, 0xc6c4, 0x8482, 0x8c86, 0xcece, 0x8988, 0xcece, 0x8889, 0xcef3, 0xcef3, 0xa9a7,  };
static const uint8 kGenericSpriteOAMData_TilesOffset[84] = { 0x9, 0x9, 0x10, 0x9, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x37, 0x0, 0x25, 0x25, 0x5a, 0x0, 0x4b, 0x4e, 0x8a, 0x8a, 0x8a, 0x8a, 0x56, 0x3a, 0x46, 0x47, 0x69, 0x6b, 0x73, 0x0, 0x0, 0x80, 0x80, 0x80, 0x80, 0x8e, 0x90, 0x0, 0x0, 0x3a, 0xf6, 0x94, 0x95, 0x63, 0x9a, 0xa6, 0xaa, 0xae, 0xb2, 0xc2, 0xc4, 0xd5, 0xd9, 0xd7, 0xd7, 0xe6, 0xe6, 0xe6, 0xe2, 0x99, 0x17, 0x29, 0xe6, 0xe6, 0xe6, 0x0, 0xe8, 0x0, 0x8a, 0xe8, 0x0, 0xed, 0xea, 0x7f, 0xea, 0xea, 0x3a, 0x3a, 0xfa, 0x71, 0x7f,  };
static const uint8 kGenericSpriteOAMData_XDisp[4] = { 0x0, 0x8, 0x0, 0x8,  };
static const uint8 kGenericSpriteOAMData_YDisp[4] = { 0x0, 0x0, 0x8, 0x8,  };
static const uint8 kGenericSpriteOAMData_Prop[24] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x40, 0x0, 0x40, 0x0, 0x40, 0x80, 0xc0, 0x40, 0x40, 0x0, 0x0, 0x40, 0x0, 0xc0, 0x80, 0x40, 0x40, 0x40, 0x40,  };
static const uint8 kDrawWingTiles_XDispLo[4] = { 0xff, 0xf7, 0x9, 0x9,  };
static const uint8 kDrawWingTiles_XDispHi[4] = { 0xff, 0xff, 0x0, 0x0,  };
static const uint8 kDrawWingTiles_YDisp[4] = { 0xfc, 0xf4, 0xfc, 0xf4,  };
static const uint8 kDrawWingTiles_Tiles[4] = { 0x5d, 0xc6, 0x5d, 0xc6,  };
static const uint8 kDrawWingTiles_Prop[4] = { 0x46, 0x46, 0x6, 0x6,  };
static const uint8 kDrawWingTiles_TileSize[4] = { 0x0, 0x2, 0x0, 0x2,  };
static const uint8 kSprStatus0B_Carried_CarriedSpriteXOffsetLo[6] = { 0xb, 0xf5, 0x4, 0xfc, 0x4, 0x0,  };
static const uint8 kSprStatus0B_Carried_CarriedSpriteXOffsetHi[6] = { 0x0, 0xff, 0x0, 0xff, 0x0, 0x0,  };
static const uint8 kSprStatus0B_Carried_PlacedSpriteInitialXPosLo[2] = { 0xf3, 0xd,  };
static const uint8 kSprStatus0B_Carried_PlacedSpriteInitialXPosHi[2] = { 0xff, 0x0,  };
static const uint8 kSprStatus0B_Carried_ShellXSpeed[4] = { 0xd2, 0x2e, 0xcc, 0x34,  };
static const uint8 kSprStatus0B_Carried_PlacedSpriteInitiaXSpeed[2] = { 0xfc, 0x4,  };
static const uint8 kProcessStunnedNormalSprite_StunnedBabyYoshi_DATA_01A35A[7] = { 0x0, 0x3, 0x2, 0x2, 0x1, 0x1, 0x1,  };
static const uint8 kGetDrawInfo_DATA_01A361[2] = { 0x10, 0x20,  };
static const uint8 kGetDrawInfo_DATA_01A363[2] = { 0x1, 0x2,  };
static const uint8 kCheckNormalSpriteToNormalSpriteColl_DATA_01A40B[2] = { 0x2, 0xa,  };
static const uint8 kStompSoundTable_Bank01[7] = { 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19,  };
static const uint8 kCheckNormalSpriteToNormalSpriteColl_DATA_01A6D7[2] = { 0x30, 0xd0,  };
static const uint8 kCheckNormalSpriteToNormalSpriteColl_DATA_01A778[2] = { 0x10, 0xf0,  };
static const uint8 kCheckNormalSpriteToNormalSpriteColl_DATA_01A77A[2] = { 0x0, 0xff,  };
const uint8 kGenericSpriteToSpawnTable[19] = { 0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x4, 0x4, 0x5, 0x5, 0x7, 0x0, 0x0, 0xf, 0xf, 0xf, 0xd,  };
static const uint8 kCheckPlayerToNormalSpriteColl_DATA_01A839[2] = { 0xf0, 0x10,  };
static const uint16 kCheckPlayerToNormalSpriteColl_DATA_01AB2D[2] = { 0x1, 0xffff,  };
static const uint8 kSubOffscreen_Bank01_SpriteOffScreen1_Lo[2] = { 0x40, 0xb0,  };
static const uint8 kSubOffscreen_Bank01_SpriteOffScreen1_Hi[2] = { 0x1, 0xff,  };
static const uint8 kSubOffscreen_Bank01_SpriteOffScreen2_Lo[8] = { 0x30, 0xc0, 0xa0, 0xc0, 0xa0, 0xf0, 0x60, 0x90,  };
static const uint8 kSubOffscreen_Bank01_SpriteOffScreen2_Hi[8] = { 0x1, 0xff, 0x1, 0xff, 0x1, 0xff, 0x1, 0xff,  };
static const uint8 kSpr083_LeftFlyingBlock_Acceleration[2] = { 0xff, 0x1,  };
static const uint8 kSpr083_LeftFlyingBlock_MaxYSpeed[2] = { 0xf4, 0xc,  };
static const uint8 kSpr083_LeftFlyingBlock_MaxXSpeed[2] = { 0xf0, 0x10,  };
static const uint8 kSpr083_LeftFlyingBlock_DATA_01AE7F[9] = { 0x0, 0x3, 0x5, 0x7, 0x8, 0x8, 0x7, 0x5, 0x3,  };
static const uint8 kSpr083_LeftFlyingBlock_DATA_01AE88[8] = { 0x6, 0x2, 0x4, 0x5, 0x6, 0x1, 0x1, 0x5,  };
static const uint8 kSpr026_Thwomp_XDisp[5] = { 0xfc, 0x4, 0xfc, 0x4, 0x0,  };
static const uint8 kSpr026_Thwomp_YDisp[5] = { 0x0, 0x0, 0x10, 0x10, 0x8,  };
static const uint8 kSpr026_Thwomp_Tiles[5] = { 0x8e, 0x8e, 0xae, 0xae, 0xc8,  };
static const uint8 kSpr026_Thwomp_Prop[5] = { 0x3, 0x43, 0x3, 0x43, 0x3,  };
static const uint8 kSpr017_GeneratorCheepCheep_Init_InitXSpeed[2] = { 0x10, 0xf0,  };
static const uint8 kSprXXX_FixedMovementCheepCheep_SwimmingXSpeed[2] = { 0x8, 0xf8,  };
static const uint8 kSprXXX_FixedMovementCheepCheep_SwimmingYSpeed[4] = { 0x0, 0x0, 0x8, 0xf8,  };
static const uint8 kSprXXX_FixedMovementCheepCheep_KickedXSpeed[2] = { 0xf0, 0x10,  };
static const uint8 kSprXXX_FixedMovementCheepCheep_FloppingYSpeed[4] = { 0xe0, 0xe8, 0xd0, 0xd8,  };
static const uint8 kSprXXX_FixedMovementCheepCheep_FloppingXSpeed[8] = { 0x8, 0xf8, 0x10, 0xf0, 0x4, 0xfc, 0x14, 0xec,  };
static const uint8 kSprXXX_FixedMovementCheepCheep_DATA_01B031[2] = { 0x3, 0xc,  };
static const uint8 kSpr018_SurfaceJumpingCheepCheep_YSpeed[3] = { 0xd0, 0xd0, 0xb0,  };
static const uint8 kSprXXX_BuoyantPlatformsAndMine_Init_InitialXSpeed[4] = { 0x8, 0xf8, 0x10, 0xf0,  };
static const uint8 kSpr055_HorizontalCheckerboardPlatform_DATA_01B268[2] = { 0xff, 0x1,  };
static const uint8 kSpr055_HorizontalCheckerboardPlatform_DATA_01B26A[2] = { 0xf0, 0x10,  };
static const uint8 kNormalSpritePlatformGFXRt_DATA_01B2C3[14] = { 0x0, 0x1, 0x0, 0x1, 0x0, 0x0, 0x0, 0x0, 0x1, 0x1, 0x0, 0x0, 0x0, 0x0,  };
static const uint8 kNormalSpritePlatformGFXRt_DiagPlatTiles[9] = { 0xcb, 0xe4, 0xcc, 0xe5, 0xcc, 0xe5, 0xcc, 0xe4, 0xcb,  };
static const uint8 kSolidSpriteBlock_DATA_01B4F9[6] = { 0xe, 0xf1, 0x10, 0xe0, 0x1f, 0xf1,  };
static const uint8 kSolidSpriteBlock_DATA_01B4FF[6] = { 0x0, 0xff, 0x0, 0xff, 0x0, 0xff,  };
static const uint8 kSprXXX_BuoyantPlatformsAndMine_SpikeBallXDisp[4] = { 0xf8, 0x8, 0xf8, 0x8,  };
static const uint8 kSprXXX_BuoyantPlatformsAndMine_SpikeBallYDisp[4] = { 0xf8, 0xf8, 0x8, 0x8,  };
static const uint8 kSprXXX_BuoyantPlatformsAndMine_SpikeBallProp[4] = { 0x31, 0x71, 0xa1, 0xf1,  };
static const uint8 kSprXXX_TurnBlockBridge_BlkBridgeLength[2] = { 0x20, 0x0,  };
static const uint8 kSprXXX_TurnBlockBridge_TurnBlkBridgeSpeed[2] = { 0x1, 0xff,  };
static const uint8 kSprXXX_TurnBlockBridge_BlkBridgeTiming[2] = { 0x40, 0x40,  };
static const uint8 kSprXXX_NetKoopas_Init_InitXSpeed[2] = { 0x8, 0xf8,  };
static const uint8 kSprXXX_NetKoopas_DATA_01B969[10] = { 0x2, 0x2, 0x3, 0x4, 0x3, 0x2, 0x2, 0x2, 0x1, 0x2,  };
static const uint8 kSprXXX_NetKoopas_DATA_01B973[10] = { 0x1, 0x1, 0x0, 0x0, 0x0, 0x1, 0x1, 0x1, 0x1, 0x1,  };
static const uint8 kSprXXX_NetKoopas_DATA_01B97D[2] = { 0x3, 0xc,  };
static const uint8 kSpr054_ClimbingNetDoor_XDisp[16] = { 0x0, 0x1, 0x2, 0x4, 0x6, 0x9, 0xc, 0xd, 0x14, 0xd, 0xc, 0x9, 0x6, 0x4, 0x2, 0x1,  };
static const uint8 kSpr054_ClimbingNetDoor_AnimationFrame[16] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x1, 0x1, 0x2, 0x1, 0x1, 0x1, 0x0, 0x0, 0x0, 0x0,  };
static const uint8 kSpr054_ClimbingNetDoor_Tiles[21] = { 0x0, 0x10, 0x0, 0x0, 0x10, 0x0, 0x1, 0x11, 0x1, 0x5, 0x15, 0x5, 0x5, 0x15, 0x5, 0x0, 0x0, 0x0, 0x3, 0x13, 0x3,  };
static const uint8 kSpr020_Magic_Palettes[4] = { 0x5, 0x7, 0x9, 0xb,  };
static const uint8 kSpr020_Magic_Disp[16] = { 0x0, 0x1, 0x2, 0x5, 0x8, 0xb, 0xe, 0xf, 0x10, 0xf, 0xe, 0xb, 0x8, 0x5, 0x2, 0x1,  };
static const uint8 kSpr01F_MagiKoopa_DATA_01BE69[3] = { 0x4, 0x2, 0x0,  };
static const uint8 kSpr01F_MagiKoopa_WandXDisp[2] = { 0x10, 0xf8,  };
static const uint8 kSpr07B_GoalTape_YSpeed[2] = { 0x10, 0xf0,  };
static const uint8 kSprXXX_FlyingItems_YAcceleration[2] = { 0xff, 0x1,  };
static const uint8 kSprXXX_FlyingItems_MaxYSpeed[2] = { 0xf0, 0x10,  };
static const uint8 kSprXXX_PowerUps_ChangingItemSprite[4] = { 0x74, 0x75, 0x77, 0x76,  };
static const uint8 kSprXXX_PowerUps_EatenBerryGfxProp[4] = { 0x2, 0x2, 0x4, 0x6,  };
static const uint8 kSprXXX_PowerUps_ItemBoxSprite[20] = { 0x0, 0x1, 0x1, 0x1, 0x0, 0x1, 0x4, 0x2, 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x4, 0x2, 0x0, 0x0, 0x0, 0x0,  };
static const uint8 kSprXXX_PowerUps_GivePowerPtrIndex[20] = { 0x0, 0x1, 0x1, 0x1, 0x4, 0x4, 0x4, 0x1, 0x2, 0x2, 0x2, 0x2, 0x3, 0x3, 0x1, 0x3, 0x5, 0x5, 0x5, 0x5,  };
static const uint8 kPowerUpAndItemGFXRt_PowerUpTiles[13] = { 0x24, 0x26, 0x48, 0xe, 0x24, 0x0, 0x0, 0x0, 0x0, 0xe4, 0xe8, 0x24, 0xec,  };
static const uint8 kPowerUpAndItemGFXRt_StarPalValues[4] = { 0x0, 0x4, 0x8, 0x4,  };
static const uint8 kPowerUpAndItemGFXRt_DrawCoinSprite_Tiles[3] = { 0xea, 0xfa, 0xea,  };
static const uint8 kSpr077_Feather_XAccelerarion[2] = { 0x2, 0xfe,  };
static const uint8 kSpr077_Feather_MaxXSpeed[2] = { 0x20, 0xe0,  };
static const uint8 kSpr077_Feather_YSpeed[3] = { 0xa, 0xf6, 0x8,  };
static const uint8 kSpr05F_BrownChainedPlatform_PlatformXDisp[4] = { 0xe0, 0xf0, 0x0, 0x10,  };
static const uint8 kSpr05F_BrownChainedPlatform_PlatformTiles[4] = { 0x60, 0x61, 0x61, 0x62,  };
static const uint8 kSpr05F_BrownChainedPlatform_DATA_01C9D6[2] = { 0x1, 0xff,  };
static const uint8 kSpr05F_BrownChainedPlatform_DATA_01C9D8[2] = { 0x40, 0xc0,  };
static const uint8 kSpr029_KoopaKids_Init_DATA_01CD92[3] = { 0x1, 0x1, 0x0,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01CD99[3] = { 0x0, 0x9, 0x12,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01CD9C[9] = { 0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01CDA5[2] = { 0x0, 0x80,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_LudwigMaxXSpeed[2] = { 0x30, 0xd0,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01CEB0[4] = { 0x1b, 0x1c, 0x1d, 0x1b,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01CEB4[2] = { 0x14, 0xec,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D057[2] = { 0xff, 0xf1,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D0BE[2] = { 0x20, 0xe0,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D0DE[56] = { 0x80, 0x83, 0x85, 0x88, 0x8a, 0x8b, 0x8d, 0x8f, 0x90, 0x91, 0x91, 0x92, 0x92, 0x93, 0x93, 0x94, 0x94, 0x95, 0x95, 0x96, 0x96, 0x97, 0x97, 0x98, 0x98, 0x98, 0x99, 0x99, 0x9a, 0x9a, 0x9b, 0x9b, 0x9c, 0x9c, 0x9c, 0x9c, 0x9d, 0x9d, 0x9d, 0x9d, 0x9e, 0x9e, 0x9e, 0x9e, 0x9e, 0x9f, 0x9f, 0x9f, 0x9f, 0x9f, 0x9f, 0x9f, 0x9f, 0x9f, 0x9f, 0x9f,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D122[12] = { 0xf0, 0x0, 0x10, 0x0, 0xf0, 0x0, 0x10, 0x0, 0xe8, 0x0, 0x18, 0x0,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D12E[16] = { 0x0, 0xf0, 0x0, 0x10, 0x0, 0xf0, 0x0, 0x10, 0x0, 0xe8, 0x0, 0x18, 0x26, 0x26, 0xd8, 0xd8,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D13E[4] = { 0x90, 0x30, 0x30, 0x90,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D142[4] = { 0x0, 0x1, 0x2, 0x1,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D239[2] = { 0xfc, 0x4,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D23B[2] = { 0xff, 0x0,  };
static const uint8 kSpr029_KoopaKid_MortonRoyLudwig_DATA_01D23D[2] = { 0xff, 0x1,  };
static const uint8 kSpr034_LudwigFireball_OAMIndexes[5] = { 0xa8, 0xb0, 0xb8, 0xc0, 0xc8,  };
static const uint8 kSpr034_LudwigFireball_XDisp[4] = { 0x0, 0xf0, 0x0, 0x10,  };
static const uint8 kSpr034_LudwigFireball_Tiles[4] = { 0x4a, 0x4c, 0x6a, 0x6c,  };
static const uint8 kSpr034_LudwigFireball_Prop[4] = { 0x45, 0x45, 0x5, 0x5,  };
static const uint8 kSprXXX_ParachutingEnemy_DATA_01D4E7[2] = { 0x1, 0xff,  };
static const uint8 kSprXXX_ParachutingEnemy_DATA_01D4E9[2] = { 0xf, 0x0,  };
static const uint8 kSprXXX_ParachutingEnemy_DATA_01D4EB[16] = { 0x0, 0x2, 0x4, 0x6, 0x8, 0xa, 0xc, 0xe, 0xe, 0xc, 0xa, 0x8, 0x6, 0x4, 0x2, 0x0,  };
static const uint8 kSprXXX_ParachutingEnemy_DATA_01D55E[16] = { 0xd, 0xd, 0xd, 0xd, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xd, 0xd, 0xd, 0xd,  };
static const uint8 kSprXXX_ParachutingEnemy_DATA_01D56E[16] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x1, 0x1, 0x1, 0x1, 0x1, 0x1, 0x1,  };
static const uint8 kSprXXX_ParachutingEnemy_DATA_01D57E[16] = { 0xf8, 0xf8, 0xfa, 0xfa, 0xfc, 0xfc, 0xfe, 0xfe, 0x2, 0x2, 0x4, 0x4, 0x6, 0x6, 0x8, 0x8,  };
static const uint8 kSprXXX_ParachutingEnemy_DATA_01D58E[16] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,  };
static const uint8 kSprXXX_ParachutingEnemy_DATA_01D59E[16] = { 0xe, 0xe, 0xf, 0xf, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0xf, 0xf, 0xe, 0xe,  };
static const uint8 kSprXXX_ParachutingEnemy_DATA_01D5AE[2] = { 0xf, 0xd,  };
static const uint8 kSprXXX_ParachutingEnemy_DATA_01D5B0[3] = { 0x1, 0x5, 0x0,  };
static const uint8 kSprXXX_LineGuided_DATA_01D717[2] = { 0xf8, 0x0,  };
static const uint8 kSprXXX_LineGuided_DATA_01D7E1[4] = { 0xfc, 0x4, 0xfc, 0x4,  };
static const uint8 kSprXXX_LineGuided_DATA_01D7E5[4] = { 0xff, 0x0, 0xff, 0x0,  };
static const uint8 kSprXXX_LineGuided_DATA_01D7E9[4] = { 0xfc, 0xfc, 0x4, 0x4,  };
static const uint8 kSprXXX_LineGuided_DATA_01D7ED[4] = { 0xff, 0xff, 0x0, 0x0,  };
static const uint8 kSpr0B4_NonLineGuideGrinder_XSpeed[2] = { 0x18, 0xe8,  };
static const uint8 kSpr0B4_NonLineGuideGrinder_XDisp[4] = { 0xf8, 0x8, 0xf8, 0x8,  };
static const uint8 kSpr0B4_NonLineGuideGrinder_YDisp[4] = { 0x0, 0x0, 0x10, 0x10,  };
static const uint8 kSpr0B4_NonLineGuideGrinder_Prop[4] = { 0x3, 0x43, 0x83, 0xc3,  };
static const uint8 kSprXXX_LineGuided_DATA_01DC09[2] = { 0x5, 0x45,  };
static const uint8 kSprXXX_LineGuided_DATA_01DC3B[4] = { 0xf0, 0x0, 0xf0, 0x0,  };
static const uint8 kSprXXX_LineGuided_DATA_01DC3F[4] = { 0xf0, 0xf0, 0x0, 0x0,  };
static const uint8 kSprXXX_LineGuided_DATA_01DC43[4] = { 0x33, 0x73, 0xb3, 0xf3,  };
static const uint8 kSprXXX_LineGuided_RopeMotorTiles[4] = { 0xc0, 0xc2, 0xe0, 0xc2,  };
static const uint8 kSprXXX_LineGuided_LineGuideRopeTiles[9] = { 0xc0, 0xce, 0xce, 0xce, 0xce, 0xce, 0xce, 0xce, 0xce,  };
static const uint8 kSprXXX_LineGuided_DATA_01DCD1[32] = { 0x15, 0x15, 0x15, 0x15, 0xc, 0x10, 0x10, 0x10, 0x10, 0xc, 0xc, 0x10, 0x10, 0x10, 0x10, 0xc, 0x15, 0x15, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x15, 0x15,  };
static const uint8 kSprXXX_LineGuided_DATA_01DCF1[32] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x2, 0x0, 0x0, 0x0, 0x0, 0x2, 0x1, 0x0, 0x0, 0x0, 0x0, 0x1, 0x2, 0x1, 0x2, 0x0, 0x0, 0x0, 0x0, 0x2, 0x2, 0x0, 0x0, 0x0, 0x0,  };
static const uint8 kSprXXX_LineGuided_DATA_01DD11[64] = { 0x0, 0x10, 0x0, 0xf0, 0xf4, 0xfc, 0xf0, 0x10, 0x4, 0xc, 0xc, 0x0, 0x10, 0xf0, 0xfc, 0xf4, 0xf0, 0x10, 0xf0, 0x10, 0xf0, 0x10, 0xf8, 0xf8, 0x8, 0x8, 0x10, 0x10, 0x0, 0x0, 0xf0, 0x10, 0x10, 0x0, 0xf0, 0xf0, 0xc, 0x4, 0x10, 0xf0, 0x0, 0xf4, 0xf4, 0xfc, 0xf0, 0x10, 0x0, 0xc, 0x10, 0xf0, 0x10, 0x0, 0x10, 0xf0, 0x8, 0x8, 0xf8, 0xf8, 0xf0, 0xf0, 0x0, 0x0, 0x10, 0xf0,  };
static const uint8 kSprXXX_LineGuided_DATA_01DD51[64] = { 0x10, 0x0, 0x10, 0x0, 0xc, 0x10, 0x4, 0x0, 0x10, 0xc, 0xc, 0x10, 0x4, 0x0, 0x10, 0xc, 0x10, 0x10, 0x8, 0x8, 0x8, 0x8, 0x10, 0x10, 0x10, 0x10, 0x0, 0x0, 0x10, 0x10, 0x10, 0x10, 0x0, 0xf0, 0x0, 0xf0, 0xf4, 0xf0, 0x0, 0xfc, 0xf0, 0xf4, 0xf4, 0xf0, 0x0, 0xfc, 0xf0, 0xf4, 0xf0, 0xf0, 0xf8, 0xf8, 0xf8, 0xf8, 0xf0, 0xf0, 0xf0, 0xf0, 0x0, 0x0, 0xf0, 0xf0, 0xf0, 0xf0 };
static const uint8 kSpr082_BonusGame_Init_DATA_01DD90[9] = { 0x50, 0x78, 0xa0, 0xa0, 0xa0, 0x78, 0x50, 0x50, 0x78, };
static const uint8 kSpr082_BonusGame_Init_DATA_01DD99[9] = { 0xf0, 0xf0, 0xf0, 0x18, 0x40, 0x40, 0x40, 0x18, 0x18, };
static const uint8 kSpr082_BonusGame_Init_DATA_01DDA2[9] = { 0x3, 0x0, 0x0, 0x1, 0x1, 0x2, 0x2, 0x3, 0xff,  };
static const uint8 kSpr082_BonusGame_DATA_01DE11[4] = { 0x10, 0x0, 0xf0, 0x0,  };
static const uint8 kSpr082_BonusGame_DATA_01DE15[4] = { 0x0, 0x10, 0x0, 0xf0,  };
static const uint8 kSpr082_BonusGame_DATA_01DE19[4] = { 0xa0, 0xa0, 0x50, 0x50,  };
static const uint8 kSpr082_BonusGame_DATA_01DE1D[4] = { 0xf0, 0x40, 0x40, 0xf0,  };
static const uint8 kSpr082_BonusGame_DATA_01DE21[9] = { 0x1, 0x1, 0x1, 0x4, 0x4, 0x4, 0x7, 0x7, 0x7,  };
static const uint8 kSpr082_BonusGame_DATA_01DEE3[36] = { 0x58, 0x59, 0x83, 0x83, 0x48, 0x49, 0x58, 0x59, 0x83, 0x83, 0x48, 0x49, 0x34, 0x35, 0x83, 0x83, 0x24, 0x25, 0x34, 0x35, 0x83, 0x83, 0x24, 0x25, 0x36, 0x37, 0x83, 0x83, 0x26, 0x27, 0x36, 0x37, 0x83, 0x83, 0x26, 0x27,  };
static const uint8 kSpr082_BonusGame_DATA_01DF07[9] = { 0x4, 0x4, 0x4, 0x8, 0x8, 0x8, 0xa, 0xa, 0xa,  };
static const uint8 kSpr082_BonusGame_DATA_01DF10[9] = { 0x0, 0x3, 0x5, 0x7, 0x8, 0x8, 0x7, 0x5, 0x3,  };
static const uint8 kSpr082_BonusGame_DATA_01DFC1[24] = { 0x0, 0x1, 0x2, 0x2, 0x3, 0x4, 0x4, 0x5, 0x6, 0x6, 0x7, 0x0, 0x0, 0x8, 0x4, 0x2, 0x8, 0x6, 0x3, 0x8, 0x7, 0x1, 0x8, 0x5,  };
static const uint8 kSpr033_Podoboo_DATA_01E07B[22] = { 0xf0, 0xdc, 0xd0, 0xc8, 0xc0, 0xb8, 0xb2, 0xac, 0xa6, 0xa0, 0x9a, 0x96, 0x92, 0x8c, 0x88, 0x84, 0x80, 0x4, 0x8, 0xc, 0x10, 0x14,  };
static const uint8 kSpr033_Podoboo_DATA_01E091[2] = { 0x70, 0x20,  };
static const uint8 kSpr033_Podoboo_BowserFlameTiles[4] = { 0x2a, 0x2c, 0x2a, 0x2c,  };
static const uint8 kSpr033_Podoboo_BowserFlameProp[4] = { 0x5, 0x5, 0x45, 0x45,  };
static const uint8 kSprXXX_SmallMontyMole_DATA_01E35F[2] = { 0x1, 0x2,  };
static const uint8 kSprXXX_SmallMontyMole_DATA_01E361[2] = { 0x0, 0x5,  };
static const uint8 kSprXXX_SmallMontyMole_NoFollowXSpeed[2] = { 0x10, 0xf0,  };
static const uint8 kSprXXX_SmallMontyMole_FollowMaxXSpeed[2] = { 0x18, 0xe8,  };
static const uint8 kSpr030_ThrowingDryBones_XSpeed[2] = { 0x8, 0xf8,  };
static const uint8 kSpr030_ThrowingDryBones_DATA_01E43C[2] = { 0x8, 0xf8,  };
static const uint8 kSpr02F_PortableSpringboard_AnimationFrames[9] = { 0x0, 0x1, 0x2, 0x2, 0x2, 0x1, 0x1, 0x0, 0x0,  };
static const uint8 kSpr02F_PortableSpringboard_PlayerYDisp[9] = { 0x1e, 0x1b, 0x18, 0x18, 0x18, 0x1a, 0x1c, 0x1d, 0x1e,  };
static const uint8 kSpr02F_PortableSpringboard_YDispOffset[3] = { 0x0, 0x2, 0x0,  };
static const uint8 kSpr087_LakituCloud_XDisp[16] = { 0xfc, 0x4, 0xfe, 0x2, 0xfb, 0x5, 0xfd, 0x3, 0xfa, 0x6, 0xfc, 0x4, 0xfb, 0x5, 0xfd, 0x3,  };
static const uint8 kSpr087_LakituCloud_YDisp[20] = { 0x0, 0xff, 0x3, 0x4, 0xff, 0xfe, 0x4, 0x3, 0xfe, 0xff, 0x3, 0x3, 0xff, 0x0, 0x3, 0x3, 0xf8, 0xfc, 0x0, 0x4,  };
static const uint8 kSpr087_LakituCloud_CloudYPosOffset[17] = { 0xe, 0xf, 0x10, 0x11, 0x12, 0x11, 0x10, 0xf, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1d, 0x1c, 0x1b, 0x1a,  };
static const uint8 kSpr087_LakituCloud_EvaporatingCloudTiles[4] = { 0x66, 0x64, 0x62, 0x60,  };
static const uint8 kSpr087_LakituCloud_MaxLakituXSpeed[2] = { 0x20, 0xe0,  };
static const uint8 kSpr087_LakituCloud_MaxLakituYSpeed[2] = { 0x10, 0xf0,  };
static const uint8 kMakeLakituThrowSpiny_InitialXSpeed[2] = { 0x10, 0xf0,  };
static const uint8 kGenericNormalSpriteAccelerationTable[2] = { 0x1, 0xff,  };
static const uint8 kSpr035_Yoshi_PanicXSpeed[2] = { 0xe8, 0x18,  };
static const uint8 kSpr035_Yoshi_DismountXSpeed[2] = { 0x10, 0xf0,  };
static const uint8 kSpr035_Yoshi_GrowingAniSequence[8] = { 0xc, 0xb, 0xc, 0xb, 0xa, 0xb, 0xa, 0xb,  };
static const uint8 kSpr035_Yoshi_YoshiEggInitialXSpeed[2] = { 0xf0, 0x10,  };
static const uint8 kSpr035_Yoshi_YoshiEggInitialXOffsetLo[2] = { 0xfa, 0x6,  };
static const uint8 kSpr035_Yoshi_YoshiEggInitialXOffsetHi[2] = { 0xff, 0x0,  };
static const uint8 kSpr035_Yoshi_DATA_01EDE2[2] = { 0x4, 0x10,  };
static const uint8 kSpr035_Yoshi_DATA_01EDE4[10] = { 0x6, 0x5, 0x5, 0x5, 0xa, 0x5, 0x5, 0xa, 0xa, 0xb,  };
static const uint8 kSpr035_Yoshi_YoshiWalkFrames[3] = { 0x2, 0x1, 0x0,  };
static const uint8 kSpr035_Yoshi_YoshiPositionX[2] = { 0x2, 0xfe,  };
static const uint8 kSpr035_Yoshi_DATA_01EDF3[2] = { 0x0, 0xff,  };
// oob
static const uint8 kSpr035_Yoshi_DATA_01EDF5[5] = { 0x3, 0x2, 0x1, 0x0, 0x0 };
static const uint8 kSpr035_Yoshi_YoshiHeadTiles[13] = { 0x0, 0x1, 0x2, 0x3, 0x2, 0x10, 0x4, 0x5, 0x0, 0x0, 0xff, 0xff, 0x0,  };
static const uint8 kSpr035_Yoshi_YoshiBodyTiles[13] = { 0x6, 0x7, 0x8, 0x9, 0xa, 0xb, 0x6, 0xc, 0xa, 0xd, 0xe, 0xf, 0xc,  };
static const uint8 kSpr035_Yoshi_YoshiHeadXDisp[26] = { 0xa, 0x9, 0xa, 0x6, 0xa, 0xa, 0xa, 0x10, 0xa, 0xa, 0x0, 0x0, 0xa, 0xf6, 0xf7, 0xf6, 0xfa, 0xf6, 0xf6, 0xf6, 0xf0, 0xf6, 0xf6, 0x0, 0x0, 0xf6,  };
static const uint8 kSpr035_Yoshi_DATA_01EE2D[26] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x0, 0x0, 0xff,  };
static const uint8 kSpr035_Yoshi_YoshiPositionY[13] = { 0x0, 0x1, 0x1, 0x0, 0x4, 0x0, 0x0, 0x4, 0x3, 0x3, 0x0, 0x0, 0x4,  };
static const uint8 kSpr035_Yoshi_YoshiHeadYDisp[13] = { 0x0, 0x0, 0x1, 0x0, 0x0, 0x0, 0x0, 0x8, 0x0, 0x0, 0x0, 0x0, 0x5,  };
static const uint8 kSpr035_Yoshi_YoshiShellAbility[14] = { 0x0, 0x0, 0x1, 0x2, 0x0, 0x0, 0x1, 0x2, 0x1, 0x1, 0x1, 0x3, 0x2, 0x2,  };
static const uint8 kSpr035_Yoshi_YoshiAbilityIndex[6] = { 0x3, 0x2, 0x2, 0x3, 0x1, 0x0,  };
static const uint8 kSpr035_Yoshi_YoshiFireballInitialXSpeed[3] = { 0x28, 0x24, 0x24,  };
static const uint8 kSpr035_Yoshi_YoshiFireballInitialYSpeed[3] = { 0x0, 0xf8, 0x8,  };
static const uint8 kSpr035_Yoshi_SpatOutSpriteXSpeed[4] = { 0x30, 0xd0, 0x10, 0xf0,  };
static const uint8 kSpr035_Yoshi_DATA_01F305[2] = { 0x10, 0xf0,  };
static const uint8 kSpr035_Yoshi_DATA_01F307[2] = { 0x0, 0xff,  };
static const uint8 kSpr035_Yoshi_DATA_01F3D9[2] = { 0x0, 0x4,  };
static const uint8 kSpr035_Yoshi_DATA_01F60A[16] = { 0xf5, 0xf5, 0xf5, 0xf5, 0xf5, 0xf5, 0xf5, 0xf0, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x18,  };
static const uint8 kSpr035_Yoshi_DATA_01F61A[8] = { 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x13,  };
static const uint8 kSpr02C_YoshiEgg_DATA_01F75C[4] = { 0x0, 0x1, 0x1, 0x1,  };
static const uint8 kSpr02C_YoshiEgg_YoshiEggTiles[4] = { 0x62, 0x2, 0x2, 0x0,  };
static const uint8 kSpr02C_YoshiEgg_EggShellInitialYPosLo[4] = { 0x0, 0x0, 0x8, 0x8,  };
static const uint8 kSpr02C_YoshiEgg_EggShellInitialXPosLo[4] = { 0x0, 0x8, 0x0, 0x8,  };
static const uint8 kSpr02C_YoshiEgg_EggShellInitialYSpeed[4] = { 0xe8, 0xe8, 0xf4, 0xf4,  };
static const uint8 kSpr02C_YoshiEgg_EggShellInitialXSpeed[4] = { 0xfa, 0x6, 0xfd, 0x3,  };
static const uint8 kSprXXX_Eeries_Init_XSpeed[2] = { 0x10, 0xf0,  };
static const uint8 kSprXXX_Eeries_YSpeed[2] = { 0x18, 0xe8,  };
static const uint8 kSprXXX_NonBossBoos_MaxSpeed[2] = { 0x8, 0xf8,  };
static const uint8 kSprXXX_NonBossBoos_DATA_01F8D1[4] = { 0x1, 0x2, 0x2, 0x1,  };
static const uint8 kSprXXX_NonBossBoos_BooBlockTiles[3] = { 0x8c, 0xc8, 0xca,  };
static const uint8 kSprXXX_NonBossBoos_BooBlockProp[3] = { 0xe, 0x2, 0x2,  };
static const uint8 kSpr0A7_IggyBall_XFlip[2] = { 0x40, 0x0,  };
static const uint8 kSpr0A7_IggyBall_Tiles[4] = { 0x4a, 0x4c, 0x4a, 0x4c,  };
static const uint8 kSpr0A7_IggyBall_Prop[4] = { 0x35, 0x35, 0xf5, 0xf5,  };
static const uint8 kSpr0A7_IggyBall_XSpeed[2] = { 0x10, 0xf0,  };
static const uint8 kSpr029_KoopaKid_IggyLarry_HurtXSpeed[16] = { 0x0, 0xfc, 0xf8, 0xf8, 0xf8, 0xf8, 0xf8, 0xf8, 0xf8, 0xf8, 0xf8, 0xf4, 0xf0, 0xf0, 0xec, 0xec,  };
static const uint8 kSpr029_KoopaKid_IggyLarry_WalkingAnimationFrames[16] = { 0x0, 0x1, 0x2, 0x0, 0x1, 0x2, 0x0, 0x1, 0x2, 0x0, 0x1, 0x2, 0x0, 0x1, 0x2, 0x1,  };
static const uint8 kSpr029_KoopaKid_IggyLarry_ThrowingAnimationFrames[16] = { 0x4, 0xb, 0xb, 0xb, 0xb, 0xa, 0xa, 0x9, 0x9, 0x8, 0x8, 0x7, 0x4, 0x5, 0x5, 0x5,  };
static const uint8 kSpr029_KoopaKid_IggyLarry_BallXDisp[2] = { 0x8, 0xf8,  };
static const uint8 kSpr029_KoopaKid_IggyLarry_XDisp[96] = { 0xf7, 0xff, 0x0, 0xf8, 0xf7, 0xff, 0x0, 0xf8, 0xf8, 0x0, 0x0, 0xf8, 0xfb, 0x3, 0x0, 0xf8, 0xf8, 0x0, 0x0, 0xf8, 0xfa, 0x2, 0x0, 0xf8, 0x0, 0x0, 0xf8, 0x0, 0x0, 0xf8, 0x0, 0xf8, 0x0, 0x0, 0x0, 0x0, 0xfb, 0xf8, 0x0, 0xf8, 0xf4, 0xf8, 0x0, 0xf8, 0x0, 0xf8, 0x0, 0xf8, 0x9, 0x9, 0x0, 0x10, 0x9, 0x9, 0x0, 0x10, 0x8, 0x8, 0x0, 0x10, 0x5, 0x5, 0x0, 0x10, 0x8, 0x8, 0x0, 0x10, 0x6, 0x6, 0x0, 0x10, 0x0, 0x8, 0x8, 0x8, 0x0, 0x10, 0x0, 0x10, 0x0, 0x8, 0x0, 0x8, 0x5, 0x10, 0x0, 0x10, 0xc, 0x10, 0x0, 0x10, 0x0, 0x10, 0x0, 0x10,  };
static const uint8 kSpr029_KoopaKid_IggyLarry_YDisp[48] = { 0xfa, 0xf2, 0x0, 0x9, 0xf9, 0xf1, 0x0, 0x8, 0xf8, 0xf0, 0x0, 0x8, 0xfe, 0xf6, 0x0, 0x8, 0xfc, 0xf4, 0x0, 0x8, 0xff, 0xf7, 0x0, 0x8, 0x0, 0xf0, 0xf8, 0xf0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0xfc, 0x0, 0x0, 0x0, 0xf9, 0x0, 0x0, 0x0, 0x0, 0x8, 0x0, 0x8,  };
static const uint8 kSpr029_KoopaKid_IggyLarry_Tiles[48] = { 0x0, 0xc, 0x2, 0xa, 0x0, 0xc, 0x22, 0xa, 0x0, 0xc, 0x20, 0xa, 0x0, 0xc, 0x20, 0xa, 0x0, 0xc, 0x20, 0xa, 0x0, 0xc, 0x20, 0xa, 0x24, 0x1c, 0x4, 0x1c, 0xe, 0xd, 0xe, 0xd, 0xe, 0x1d, 0xe, 0x1d, 0x4a, 0xd, 0xe, 0xd, 0x4a, 0xd, 0xe, 0xd, 0x20, 0xa, 0x20, 0xa,  };
static const uint8 kSpr029_KoopaKid_IggyLarry_IggyTiles[3] = { 0x6, 0x2, 0x8,  };
static const uint16 kSpr029_KoopaKid_IggyLarry_TileSize[3] = { 0x2, 0x2, 0x3b37 };
static const uint8 kSpr029_KoopaKid_IggyLarry_InShellTiles[4] = { 0x2c, 0x2e, 0x2c, 0x2e,  };
static const uint8 kSpr029_KoopaKid_IggyLarry_InShellProp[4] = { 0x0, 0x0, 0x40, 0x0,  };

uint8 CheckNormalSpriteLevelColl_Wall(uint8 k) {  // 018008
  return spr_table1588[k] & 3;
}

uint8 CheckNormalSpriteLevelColl_Floor(uint8 k) {  // 01800e
  return spr_table1588[k] & 4;
}

uint8 CheckNormalSpriteLevelColl_Ceiling(uint8 k) {  // 018014
  return spr_table1588[k] & 8;
}

void SpawnNormalSpriteTurnAroundSmoke(uint8 k) {  // 01804e
  if (spr_table1588[k]) {
    if (!(flag_ice_level | counter_global_frames & 3)) {
      SpawnNormalSpriteTurnAroundSmoke_Entry2(k, 4, 10);
    }
  }
}

void SpawnNormalSpriteTurnAroundSmoke_Entry2(uint8 k, uint8 r0, uint8 r1) {  // 018063
  if (!CheckIfNormalSpriteOffScreen(k)) {
    uint8 j = 3;
    while (smoke_spr_spriteid[j]) {
      if ((--j & 0x80) != 0)
        return;
    }
    smoke_spr_spriteid[j] = 3;
    smoke_spr_xpos_lo[j] = r0 + spr_xpos_lo[k];
    smoke_spr_ypos_lo[j] = r1 + spr_ypos_lo[k];
    smoke_spr_timer[j] = 19;
  }
}

void ProcessNormalSprites() {  // 01808c
  player_carrying_something_flag1 = player_carrying_something_flag2;
  player_carrying_something_flag2 = 0;
  misc_player_on_solid_sprite = 0;
  flag_player_in_lakitus_cloud = 0;
  yoshi_stray_yoshi_flag = sprites_yoshi_slot_index;
  sprites_yoshi_slot_index = 0;
  for (int8 i = 11; i >= 0; --i) {
    spr_current_slotid = i;
    ProcessNormalSprites_GetNormalSpriteOAMIndexAndDecrementTimers(i);
    OamOwner_Begin();
    ProcessNormalSprites_HandleSprite(i);
    OamOwner_EndAt(GetSprXPos(i), GetSprYPos(i));
  }
  if (flag_run_cluster_sprites)
    ProcessClusterSprites();
  if (!sprites_yoshi_slot_index) {
    player_riding_yoshi_flag = 0;
    player_relative_yposition_during_screen_shake = 0;
  }
}

uint8 CheckIfNormalSpriteOffScreen(uint8 k) {  // 0180cb
  return spr_yoffscreen_flag[k] | spr_xoffscreen_flag[k];
}

static const uint8 kProcessNormalSpritesSpriteOAMIndexes[180] = { 0x30, 0x44, 0x58, 0x6c, 0x80, 0x94, 0xa8, 0xbc, 0xd0, 0xe4, 0x28, 0x2c, 0x80, 0x94, 0xa8, 0xbc, 0xd0, 0xe4, 0x30, 0x58, 0x0, 0x0, 0x28, 0x2c, 0x30, 0x54, 0x64, 0x74, 0x84, 0x94, 0xa4, 0xb4, 0x0, 0x0, 0x28, 0x2c, 0x30, 0x54, 0x78, 0x8c, 0xa0, 0xb4, 0xc8, 0xdc, 0xf0, 0xf8, 0x28, 0x2c, 0x30, 0x74, 0x88, 0x9c, 0xb0, 0xc4, 0xd8, 0xec, 0xf8, 0xfc, 0x28, 0x2c, 0x30, 0x84, 0xd8, 0xe0, 0xe8, 0xf0, 0xf8, 0x0, 0x0, 0x0, 0x28, 0x2c, 0x0, 0x60, 0x74, 0x88, 0x9c, 0xb0, 0xc4, 0x0, 0x0, 0x0, 0x28, 0x2c, 0x30, 0x44, 0x58, 0x6c, 0x80, 0x94, 0xa8, 0x0, 0x0, 0x0, 0x28, 0x2c, 0xa0, 0x30, 0x34, 0x38, 0x3c, 0x40, 0x44, 0x48, 0x4c, 0x50, 0x28, 0x2c, 0x30, 0x48, 0x60, 0x78, 0x8c, 0xa0, 0xb4, 0xc8, 0xdc, 0x0, 0x28, 0x2c, 0x58, 0xac, 0xc0, 0xd4, 0xe8, 0x0, 0x0, 0x0, 0x0, 0x0, 0x28, 0x2c, 0x58, 0x6c, 0x80, 0x94, 0xa8, 0xbc, 0xd0, 0xe4, 0x0, 0x0, 0x28, 0x2c, 0x30, 0x74, 0xb8, 0xc4, 0xd0, 0xdc, 0xe8, 0xf4, 0x0, 0x0, 0x28, 0x2c, 0x30, 0x48, 0x60, 0x78, 0x90, 0xa8, 0xc0, 0xd8, 0x0, 0x0, 0x28, 0x2c, 0x30, 0x44, 0x58, 0x5c, 0x60, 0x64, 0x68, 0x6c, 0x70, 0x0, 0x28, 0x2c,  };
static const uint8 kProcessNormalSprites_DATA_07F0B4[20] = { 0x0, 0xc, 0x18, 0x24, 0x30, 0x3c, 0x0, 0x48, 0x54, 0x60, 0x6c, 0x78, 0x84, 0x90, 0x9c, 0x0, 0xa8, 0xc, 0x0, 0xb4,  };

void ProcessNormalSprites_GetNormalSpriteOAMIndexAndDecrementTimers(uint8 k) {  // 0180d2
  spr_oamindex[k] =
      kProcessNormalSpritesSpriteOAMIndexes[(uint8)(kProcessNormalSprites_DATA_07F0B4[sprites_sprite_memory_setting] + k)];
  if (spr_current_status[k] && !flag_sprites_locked) {
    if (spr_decrementing_table1540[k])
      --spr_decrementing_table1540[k];
    if (spr_decrementing_table154c[k])
      --spr_decrementing_table154c[k];
    if (spr_decrementing_table1558[k])
      --spr_decrementing_table1558[k];
    if (spr_decrementing_table1564[k])
      --spr_decrementing_table1564[k];
    if (spr_decrementing_table1fe2[k])
      --spr_decrementing_table1fe2[k];
    if (spr_decrementing_table15ac[k])
      --spr_decrementing_table15ac[k];
    if (spr_decrementing_table163e[k])
      --spr_decrementing_table163e[k];
  }
}

void ProcessNormalSprites_HandleSprite(uint8 k) {  // 018127
  uint8 v1 = spr_current_status[k];
  if (v1) {
    if (v1 == 8)
      SprStatus08(k);
    else
      kUnk_18137[v1](k);
  } else {
    SprStatus00_EmptySlot(k);
  }
}

void SprStatus00_EmptySlot(uint8 k) {  // 018151
  spr_load_status_table_index[k] = -1;
}

void SprStatus00_EmptySlot_Return(uint8 k) {  // 018156
  ;
}

void SprStatus0C_GoalPowerUp(uint8 k) {  // 018157
  SprStatus08(k);
  SubOffscreen_Bank01_Entry1(k);
  HandleNormalSpriteGravity(k);
  spr_yspeed[k] -= 2;
  if (CheckNormalSpriteLevelColl_Floor(k))
    SetNormalSpriteYSpeedBasedOnSlope(k);
}

void SprStatus01_Init(uint8 k) {  // 018172
  spr_current_status[k] = 8;
  kUnk_1817d[spr_spriteid[k]](k);
}

void Spr0C0_SinkingLavaPlatform_Init(uint8 k) {  // 01830f
  spr_ypos_lo[k] += 2;
}

void Spr0C0_SinkingLavaPlatform_Init_Return(uint8 k) {  // 018313
  ;
}

void Spr0BC_BowserStatue_Init(uint8 k) {  // 018314
  ++spr_table157c[k];
  uint8 v1 = Spr04C_ExplodingBlock_Init(k);
  spr_table00c2[k] = v1;
  if (v1 == 2)
    spr_table15f6[k] = 1;
}

void Spr0BA_TimedPlatform_Init(uint8 k) {  // 018326
  spr_table1570[k] = (spr_xpos_lo[k] & 0x10) == 0 ? -1 : 63;
}

void Spr02C_YoshiEgg_Init(uint8 k) {  // 018339
  spr_table15f6[k] = kSpr02C_YoshiEgg_Init_EggPalette[(spr_xpos_lo[k] >> 4) & 3];
  ++spr_table187b[k];
}

void SprXXX_ReflectingEnemy_Init(uint8 k) {  // 01834e
  spr_xspeed[k] = kSprXXX_ReflectingEnemy_Init_InitYSpeed[SprXXX_Generic_Init_MakeSpriteFacePlayer(k)];
  spr_yspeed[k] = -16;
}

void Spr0AC_DownFirstWoodenSpike_Init(uint8 k) {  // 01835b
  AddSprYPos(k, -64);
}

void Spr0AD_UpDownFirstWoodenSpike_Init(uint8 k) {  // 01836b
  Spr01E_Lakitu_Init_SetLakituType(k);
}

void Spr09A_SumoBro_Init(uint8 k) {  // 018373
  spr_table00c2[k] = 3;
  spr_decrementing_table1540[k] = 112;
}

void Spr0BD_SlidingNakedBlueKoopa_Init(uint8 k) {  // 01837d
  spr_decrementing_table1540[k] = 4;
}

void Spr049_ShiftingPipe_Init(uint8 k) {  // 018381
  spr_table1534[k] = 64;
}

void Spr09F_BanzaiBill_Init(uint8 k) {  // 018387
  if (CheckPlayerPositionRelativeToSprite_Bank01_X(k))
    io_sound_ch3 = 9;
  else
    SubOffscreen_Bank01_EraseSprite(k);
}

void Spr09E_BallNChain_Init(uint8 k) {  // 018396
  spr_table187b[k] = 56;
}

void Spr09E_BallNChain_Init_GreyChainedPlatformEntry(uint8 k) {  // 01839a
  spr_table187b[k] = 48;
}

uint8 Spr04C_ExplodingBlock_Init(uint8 k) {  // 0183a4
  uint8 result = (spr_xpos_lo[k] >> 4) & 3;
  spr_table00c2[k] = kSpr04C_ExplodingBlock_Init_ExplodingBlkSpr[result];
  return result;
}

void Spr04C_ExplodingBlock_Init_MainV(uint8 k) {
  Spr04C_ExplodingBlock_Init(k);
}

void Spr08F_ScalePlatform_Init(uint8 k) {  // 0183b5
  SetHiLo(&spr_table151c[k], &spr_table1534[k], GetSprYPos(k));
  uint8 v1 = (uint8)(spr_xpos_lo[k] & 0x10) >> 4;
  SetHiLo(&spr_table1602[k], &spr_table00c2[k], GetSprXPos(k) + kSpr08F_ScalePlatform_Init_ScalePlatWidth[v1]);
}

void Spr019_DisplayMessage_Init(uint8 k) {  // 0183da
  spr_decrementing_table1564[k] = 40;
}

void Spr035_Yoshi_Init(uint8 k) {  // 0183e0
  --spr_table160e[k];
  ++spr_table157c[k];
  if (yoshi_carry_over_levels_flag)
    spr_current_status[k] = 0;
}

void Spr035_Yoshi_Init_Return(uint8 k) {  // 0183ee
  ;
}

void SprXXX_WallFollowers_Init_SpikeTopEntry(uint8 k) {  // 0183f2
  uint8 v1 = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
  SprXXX_WallFollowers_Init_01841D(k, 16 * (v1 ^ 1));
  spr_table164a[k] = 0;
  SprXXX_WallFollowers_Init_SparkyEntry2(k);
}

void SprXXX_WallFollowers_Init_WallFollowUrchinEntry(uint8 k) {  // 018404
  AddSprYPos(k, 1);
  SprXXX_WallFollowers_Init_SparkyEntry(k);
}

void SprXXX_WallFollowers_Init_SparkyEntry(uint8 k) {  // 01840b
  SprXXX_WallFollowers_Init_01841B(k);
  SprXXX_WallFollowers_Init_SparkyEntry2(k);
}

void SprXXX_WallFollowers_Init_SparkyEntry2(uint8 k) {  // 01840e
  uint8 v1 = spr_table151c[k] ^ 0x10;
  spr_table151c[k] = v1;
  spr_table00c2[k] = v1 >> 2;
}

void SprXXX_WallFollowers_Init_01841B(uint8 k) {  // 01841b
  SprXXX_WallFollowers_Init_01841D(k, spr_xpos_lo[k]);
}

void SprXXX_WallFollowers_Init_01841D(uint8 k, uint8 a) {  // 01841d
  uint8 v2 = 0;
  uint8 v3 = a & 0x10;
  spr_table151c[k] = v3;
  if (!v3)
    v2 = 1;
  spr_xspeed[k] = kSprXXX_WallFollowers_Init_DATA_0183EF[v2];
  spr_yspeed[k] = kSprXXX_WallFollowers_Init_DATA_0183EF[v2 + 1];
  SprXXX_WallFollowers_Init_RipVanFishEntry(k);
}

void SprXXX_WallFollowers_Init_RipVanFishEntry(uint8 k) {  // 018431
  ++spr_table164a[k];
}

void Spr080_Key_Init(uint8 k) {  // 018435
  spr_current_status[k] = 9;
}

void Spr081_ChangingItem_Init(uint8 k) {  // 01843b
  ++spr_table00c2[k];
}

void Spr081_ChangingItem_Init_Return(uint8 k) {  // 01843d
  ;
}

void Spr06C_RightWallSpringboard_Init(uint8 k) {  // 01843e
  AddSprXPos(k, -8);
}

void Spr03E_PSwitch_Init(uint8 k) {  // 01844e
  bool v1 = (spr_xpos_lo[k] & 0x10) != 0;
  spr_table151c[k] = v1;
  spr_table15f6[k] = kSpr03E_PSwitch_Init_PSwitchPal[v1];
  spr_current_status[k] = 9;
}

void Spr01E_Lakitu_Init(uint8 k) {  // 01846b
  for (uint8 i = 9; (i & 0x80) == 0; --i) {
    if (i != spr_current_slotid && spr_current_status[i] == 8 && (spr_spriteid[i] == 0x87 || spr_spriteid[i] == 30)) {
      SubOffscreen_Bank01_EraseSprite(k);
      return;
    }
  }
  timer_respawn_sprite = 0;
  timer_disappearing_sprite = 0;
  gen_spr_spriteid = 0;
  sprites_ypos_of_respawning_sprite = GetSprYPos(k);
  uint8 j = FindFreeNormalSpriteSlot_HighPriority();
  if ((j & 0x80) == 0) {
    sprites_lakitu_cloud_slot_index = j;
    spr_spriteid[j] = -121;
    spr_current_status[j] = 8;
    SetSprXPos(j, GetSprXPos(k));
    SetSprYPos(j, GetSprYPos(k));
    InitializeNormalSpriteRAMTables(j);
    timer_despawn_lakitu_cloud = 0;
  }
  Spr01E_Lakitu_Init_SetLakituType(k);
}

void Spr01E_Lakitu_Init_SetLakituType(uint8 k) {  // 0184ce
  spr_table151c[k] = spr_xpos_lo[k] & 0x10;
}

void Spr0B1_CreateEatBlock_Init(uint8 k) {  // 0184d6
  flag_active_create_eat_block = -1;
  Spr01E_Lakitu_Init_SetLakituType(k);
}

void Spr01C_BulletBill_Init(uint8 k) {  // 0184dd
  spr_table00c2[k] = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
  spr_decrementing_table1540[k] = 16;
}

void Spr095_ClappinChuck_Init(uint8 k) {  // 0184e9
  Spr095_ClappinChuck_Init_ChuckEntry_Comon(k, 8);
}

void Spr095_ClappinChuck_Init_PitchinChuckEntry(uint8 k) {  // 0184ed
  spr_table187b[k] = (uint8)(spr_xpos_lo[k] & 0x30) >> 4;
  Spr095_ClappinChuck_Init_ChuckEntry_Comon(k, 0xA);
}

void Spr095_ClappinChuck_Init_PuntinChuckEntry(uint8 k) {  // 0184fc
  Spr095_ClappinChuck_Init_ChuckEntry_Comon(k, 9);
}

void Spr095_ClappinChuck_Init_WhistlinChuckEntry(uint8 k) {  // 018500
  Spr095_ClappinChuck_Init_ChuckEntry_Comon(k, 0xB);
}

void Spr095_ClappinChuck_Init_BouncinChuckEntry(uint8 k) {  // 018504
  Spr095_ClappinChuck_Init_ChuckEntry_Comon(k, 5);
}

void Spr095_ClappinChuck_Init_DigginChuckEntry(uint8 k) {  // 018508
  spr_decrementing_table1540[k] = 48;
  spr_table157c[k] = (uint8)(spr_xpos_lo[k] & 0x10) >> 4;
  Spr095_ClappinChuck_Init_ChuckEntry_Comon(k, 4);
}

void Spr095_ClappinChuck_Init_ChuckEntry_Comon(uint8 k, uint8 a) {  // 01851a
  spr_table00c2[k] = a;
  spr_table151c[k] = kSpr095_ClappinChuck_Init_DATA_018526[SprXXX_Generic_Init_MakeSpriteFacePlayer(k)];
}

void Spr071_RedCapeSuperKoopa_Init(uint8 k) {  // 018528
  spr_yspeed[k] = 40;
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
}

void Spr073_GroundSuperKoopa_Init(uint8 k) {  // 01852e
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
  if ((spr_xpos_lo[k] & 0x10) != 0) {
    spr_property_bits1656[k] = 16;
    spr_property_bits1662[k] = 0x80;
    spr_property_bits1686[k] = 16;
  } else {
    ++spr_table1534[k];
  }
}

void Spr070_Pokey_Init(uint8 k) {  // 01854b
  spr_table00c2[k] = player_riding_yoshi_flag ? 31 : 7;
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
}

void Spr06E_DinoRhino_Init(uint8 k) {  // 018558
  spr_table151c[k] = 4;
  Spr06F_DinoTorch_Init_01855D(k);
}

void Spr06F_DinoTorch_Init_01855D(uint8 k) {  // 01855d
  spr_decrementing_table1540[k] = -1;
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
}

void Spr09D_BubbleWithSprite_Init(uint8 k) {  // 018564
  spr_table00c2[k] = Spr04C_ExplodingBlock_Init(k);
  --spr_table1534[k];
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
}

void SprXXX_Generic_Init(uint8 k) {  // 01856e
  spr_table160e[k] = spr_ypos_lo[k] & 0x10;
  SprXXX_Generic_Init_StandardSpritesInit(k);
}

void SprXXX_Generic_Init_StandardSpritesInit(uint8 k) {  // 018575
  spr_table1570[k] = GetRand();
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
}

uint8 SprXXX_Generic_Init_MakeSpriteFacePlayer(uint8 k) {  // 01857c
  uint8 result = CheckPlayerPositionRelativeToSprite_Bank01_X(k);
  spr_table157c[k] = result;
  return result;
}

void SprXXX_Generic_Init_MakeSpriteFacePlayerV(uint8 k) {
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
}

void SprXXX_Generic_Init_Return(uint8 k) {  // 018583
  ;
}

void Spr0B3_BowserStatueFire_Init(uint8 k) {  // 018584
  io_sound_ch3 = 23;
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
}

void Spr076_Star_Init(uint8 k) {  // 01858b
  ++spr_table00c2[k];
}

void Spr0AA_Fishbone_Init(uint8 k) {  // 01858e
  spr_decrementing_table1540[k] = GetRand() & 0x1F;
  SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
}

void SprXXX_RegularPiranhaPlant_Init(uint8 k) {  // 01859a
  spr_table15f6[k] |= 0x80;
  AddSprYPos(k, -16);
  SprXXX_RegularPiranhaPlant_Init_ShiftSpriteDown(k);
}

void SprXXX_RegularPiranhaPlant_Init_ShiftSpriteDown(uint8 k) {  // 0185b0
  spr_xpos_lo[k] += 8;
  AddSprYPos(k, -1);
}

void SprStatus08_Return(uint8 k) {  // 0185c2
  ;
}

void SprStatus08(uint8 k) {  // 0185c3
  sprites_position_disp = 0;
  kSprStatus08SpriteNormalPtrs[spr_spriteid[k]](k);
}

void Spr06E_DinoRhino(uint8 k) {  // 01875e
  Spr06F_DinoTorch(k);
}

void Spr04A_GoalSphere(uint8 k) {  // 018763
  GenericGFXRtDraw1Tile16x16(k);
  if (!flag_sprites_locked) {
    SpawnSparkles_GoalSphereEntry(k, flag_sprites_locked | counter_global_frames & 0x1F);
    if (CheckPlayerToNormalSpriteCollision(k) & 1) {
      spr_current_status[k] = 0;
      timer_end_level = -1;
      misc_music_register_backup = -1;
      io_music_ch1 = 11;
    }
  }
}

void Spr091_CharginChuck_Init(uint8 k) {  // 018869
}

void Spr052_MovingLedgeHole_Init(uint8 k) {  // 018890
  --spr_ypos_lo[k];
}

void SprXXX_Generic_JumpOverKickedObject(uint8 k) {  // 018898
  if (((counter_global_frames ^ k) & 3) == 0) {
    uint8 v1 = 9;
    while (1) {
      if (spr_current_status[v1] == 10) {
        CollInfo ci;
        SetHiLo(&ci.r8, &ci.r0, GetSprXPos(v1) - 26);
        ci.r2 = 68;
        SetHiLo(&ci.r9, &ci.r1, GetSprYPos(v1));
        ci.r3 = 16;
        StandardSpriteToSpriteCollisionChecks_GetSpriteClippingA(k, &ci);
        if (StandardSpriteToSpriteCollisionChecks_CheckContact(&ci)) {
          if (CheckNormalSpriteLevelColl_Floor(k))
            break;
        }
      }
      if ((--v1 & 0x80) != 0)
        return;
    }
    if (spr_table157c[v1] != spr_table157c[k]) {
      spr_yspeed[k] = -64;
      spr_decrementing_table163e[k] = 0;
    }
  }
}

void SprXXX_Generic_NakedKoopaEntry(uint8 k) {  // 018904
  if (flag_sprites_locked)
    SprXXX_Generic_018908(k);
  else
    SprXXX_Generic_018952(k);
}

void SprXXX_Generic_018908(uint8 k) {  // 018908
  if (spr_decrementing_table163e[k] < 0x80 || flag_sprites_locked)
    sub_1891F(k);
  else
    SprXXX_Generic_018913(k);
}

void SprXXX_Generic_018913(uint8 k) {  // 018913
  SetNormalSpriteAnimationFrame(k);
  spr_table1602[k] += 5;
  sub_1891F(k);
}

void sub_1891F(uint8 k) {  // 01891f
  SprXXX_Generic_018931(k);
  HandleNormalSpriteGravity(k);
  spr_xspeed[k] = 0;
  if (CheckNormalSpriteLevelColl_Floor(k))
    spr_yspeed[k] = 0;
  CheckNormalSpriteToNormalSpriteCollision(k);
  SprXXX_Generic_Spr0to13Gfx(k);
}

void SprXXX_Generic_018931(uint8 k) {  // 018931
  if (spr_spriteid[k] == 2) {
    CheckPlayerToNormalSpriteCollision(k);
  } else {
    spr_property_bits167a[k] |= 0x80;
    if (CheckPlayerToNormalSpriteCollision(k) & 1)
      KickHelplessSprite(k);
    spr_property_bits167a[k] &= ~0x80;
  }
}

void SprXXX_Generic_018952(uint8 k) {  // 018952
  uint8 v2;

  uint8 v1 = spr_decrementing_table163e[k];
  if (v1) {
    if (v1 == 0x80) {
      SprXXX_Generic_Init_MakeSpriteFacePlayer(k);
      v1 = spr_spriteid[k];
      if (v1 != 2) {
        v1 = -32; // bug?
        spr_yspeed[k] = -32;
      }
      spr_decrementing_table163e[k] = 0;
    }
    if (v1 != 1 || (v2 = spr_table160e[k], spr_current_status[v2] != 9) || (uint8)(spr_xpos_lo[k] - spr_xpos_lo[v2] + 18) >= 0x24) {
      SprXXX_Generic_018908(k);
      return;
    }
    CheckNormalSpriteToNormalSpriteColl_PlayKickSfx();
    CheckNormalSpriteToNormalSpriteColl_01A755(k);
    uint8 v3 = spr_table160e[k];
    spr_xspeed[v3] = kCheckNormalSpriteToNormalSpriteColl_DATA_01A6D7[spr_table157c[k]];
    spr_current_status[v3] = 10;
    spr_table00c2[v3] = spr_decrementing_table1540[v3];
    spr_decrementing_table1564[v3] = 8;
    if ((spr_property_bits167a[v3] & 0x10) != 0)
      spr_yspeed[v3] = -32;
  }
  if (!spr_table1528[k]) {
    if (spr_table1534[k]) {
      uint8 v8 = spr_table160e[k];
      if (spr_current_status[v8] != 10) {
        spr_table1534[k] = 0;
LABEL_43:
        spr_table1570[k] = 0;
        SprXXX_Generic_018B43(k);
        return;
      }
      spr_table1528[v8] = 10;
      if (CheckNormalSpriteLevelColl_Wall(k)) {
        spr_xspeed[v8] = 0;
        spr_xspeed[k] = 0;
      }
      if (!CheckNormalSpriteLevelColl_Floor(k))
        goto LABEL_43;
      uint8 r0 = flag_ice_level ? 1 : 2;
      uint8 v10 = spr_xspeed[v8];
      if (v10 >= 2) {
        if ((int8)(v10 - 2) < 0)
          v10 += 2 * r0;
        uint8 v11 = v10 - r0;
        spr_xspeed[v8] = v11;
        spr_xspeed[k] = v11;
        SpawnNormalSpriteTurnAroundSmoke(k);
        goto LABEL_43;
      }
      spr_xspeed[k] = 0;
      spr_xspeed[v8] = 0;
      spr_table1534[k] = 0;
      spr_current_status[v8] = 9;
      CheckPlayerToNormalSpriteColl_01AA0B(v8);
      if (spr_decrementing_table1540[v8])
        spr_decrementing_table1540[v8] = -1;
    }
    uint8 t0 = spr_table00c2[k];
    if (t0) {
      --spr_table00c2[k];
      spr_table1602[k] = (t0 < 8) ? 0 : 4;
      CheckPlayerToNormalSpriteCollision(k);
      CheckNormalSpriteToNormalSpriteCollision(k);
      SprXXX_Generic_Spr0to13Gfx(k);
    } else if (spr_decrementing_table1558[k] == 1) {
      uint8 v13 = spr_table1594[k];
      if (spr_current_status[v13] >= 8 && (spr_yspeed[v13] & 0x80) == 0 && spr_spriteid[v13] != 33) {
        CollInfo ci;
        StandardSpriteToSpriteCollisionChecks_GetSpriteClippingA(k, &ci);
        StandardSpriteToSpriteCollisionChecks_GetSpriteClippingB(v13, &ci);
        if (StandardSpriteToSpriteCollisionChecks_CheckContact(&ci)) {
          SubOffscreen_Bank01_EraseSprite(k);
          uint8 v14 = spr_table1594[k];
          spr_decrementing_table1558[v14] = 16;
          spr_table160e[v14] = spr_spriteid[k];
        }
      }
    } else {
      SprXXX_Generic_Spr0to13Main(k);
    }
    return;
  }
  if (CheckNormalSpriteLevelColl_Wall(k))
    spr_xspeed[k] = 0;
  if (!CheckNormalSpriteLevelColl_Floor(k))
    goto LABEL_23;
  uint8 v4 = 2;
  if (flag_ice_level)
    v4 = 1;
  uint8 r0 = v4;
  uint8 v5 = spr_xspeed[k];
  if (v5 >= 2) {
    if ((int8)(v5 - 2) < 0)
      v5 += r0 + r0;
    spr_xspeed[k] = v5 - r0;
    SpawnNormalSpriteTurnAroundSmoke(k);
LABEL_23:
    spr_table1570[k] = 0;
    SprXXX_Generic_018B43(k);
    get_OamEnt(oam_buf, spr_oamindex[k])[64].charnum = (spr_spriteid[k] != 2) ? 0x86 : 0xE6;
    return;
  }
  if (CheckNormalSpriteLevelColl_Floor(k)) {
    spr_decrementing_table163e[k] = (spr_spriteid[k] == 2) ? -96 : -1;
  }
  spr_table1528[k] = 0;
  SprXXX_Generic_018913(k);
}

void SprXXX_Generic_ExplodeBomb(uint8 k) {  // 018ada
  BobOmbExplosion(k);
}

