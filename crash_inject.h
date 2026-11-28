#ifndef __PARFS_CRASH_INJECT_H_
#define __PARFS_CRASH_INJECT_H_

#include <linux/types.h>

enum parfs_crash_point {
	PARFS_CP_NONE = 0,
	PARFS_CP_AFTER_D_BEFORE_CK = 1,      /* CP1: D persisted, before ck and Jm */
	PARFS_CP_AFTER_CK_BEFORE_JM = 2,     /* CP2: D + ck persisted, before Jm */
	PARFS_CP_JM_PARTIAL = 3,             /* CP3: partial Jm entry written */
	PARFS_CP_AFTER_JM_BEFORE_JC = 4,     /* CP4: D + Jm persisted, before Jc (log_tail) */
	PARFS_CP_AFTER_JC_DROP_D = 5,        /* CP5: ck + Jm + Jc persisted, D dropped */
	PARFS_CP_AFTER_JC_PARTIAL_D = 6,     /* CP6: ck + Jm + Jc persisted, partial D */
	PARFS_CP_AFTER_ALL_BEFORE_CKPT = 7,  /* CP7: D + ck + Jm + Jc persisted, before ckpt */
	PARFS_CP_AFTER_CKPT = 8,             /* CP8: after ckpt entry persisted */
	PARFS_CP_FALLBACK_ORDERED = 9,       /* CP9: fallback ordered small write */
	PARFS_CP_COW_CONCURRENT_DROP_D = 10, /* CP10: CoW overwrite drop D under concurrency */
};

#ifdef PARFS_CRASH_INJECT

bool parfs_crash_should_fire(int cp);
void parfs_crash_trigger(int cp);
bool parfs_crash_should_drop_data(void);
size_t parfs_crash_limit_data_len(size_t bytes);

#else

static inline bool parfs_crash_should_fire(int cp) { return false; }
static inline void parfs_crash_trigger(int cp) {}
static inline bool parfs_crash_should_drop_data(void) { return false; }
static inline size_t parfs_crash_limit_data_len(size_t bytes) { return bytes; }

#endif /* PARFS_CRASH_INJECT */

#endif /* __PARFS_CRASH_INJECT_H_ */
