#ifndef SMW_SMW_TEST_LEVEL_H_
#define SMW_SMW_TEST_LEVEL_H_

#include "types.h"

// Test aids, off unless set (smw_test_level.c): SMW_TEST_LEVEL, SMW_TEST_CUTSCENE,
// SMW_TEST_LIST_LEVELS.
// The level number LoadLevel loads from the overworld, or the aid's replacement.
uint16 SmwTest_LevelOverride(uint16 level);
// Before each logic frame (SMW_TEST_CUTSCENE).
void SmwTest_BeforeFrame(void);

#endif  // SMW_SMW_TEST_LEVEL_H_
