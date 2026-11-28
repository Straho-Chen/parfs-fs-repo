#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/atomic.h>
#include <linux/reboot.h>
#include "nova.h"
#include "crash_inject.h"

#ifdef PARFS_CRASH_INJECT

static int crash_point = 0;
static int crash_countdown = 0;
static int crash_partial_bytes = 2048;
static int crash_mode = 1; /* 1 = emergency_restart(), 0 = log only */

static atomic_t parfs_crash_cd = ATOMIC_INIT(0);
static atomic_t parfs_partial_rem = ATOMIC_INIT(0);

module_param(crash_point, int, 0644);
MODULE_PARM_DESC(crash_point, "ParFS deterministic crash point (0=off, 1..10)");

static int crash_countdown_set(const char *val, const struct kernel_param *kp)
{
	int ret = param_set_int(val, kp);
	if (!ret) {
		atomic_set(&parfs_crash_cd, crash_countdown);
		atomic_set(&parfs_partial_rem, crash_partial_bytes);
	}
	return ret;
}

static const struct kernel_param_ops crash_countdown_ops = {
	.set = crash_countdown_set,
	.get = param_get_int,
};

module_param_cb(crash_countdown, &crash_countdown_ops, &crash_countdown, 0644);
MODULE_PARM_DESC(crash_countdown, "Hit countdown before triggering crash");

module_param(crash_partial_bytes, int, 0644);
MODULE_PARM_DESC(crash_partial_bytes, "Bytes allowed in CP6 partial data write");

module_param(crash_mode, int, 0644);
MODULE_PARM_DESC(crash_mode, "Crash action: 1=emergency_restart, 0=log only");

bool parfs_crash_should_fire(int cp)
{
	int prev;

	if (READ_ONCE(crash_point) != cp)
		return false;

	prev = atomic_fetch_add_unless(&parfs_crash_cd, -1, 0);
	if (prev == 1) {
		WRITE_ONCE(crash_countdown, 0);
		return true;
	}
	return false;
}

void parfs_crash_trigger(int cp)
{
	pr_emerg("parfs_crash_inject: TRIGGERING CRASH at CP%d (mode=%d)\n",
		 cp, READ_ONCE(crash_mode));
	PERSISTENT_BARRIER();
	if (READ_ONCE(crash_mode) == 1) {
		emergency_restart();
	}
}

bool parfs_crash_should_drop_data(void)
{
	int cp = READ_ONCE(crash_point);
	if ((cp == PARFS_CP_AFTER_JC_DROP_D ||
	     cp == PARFS_CP_COW_CONCURRENT_DROP_D) &&
	    atomic_read(&parfs_crash_cd) > 0)
		return true;
	return false;
}

size_t parfs_crash_limit_data_len(size_t bytes)
{
	int cur, next, take;

	if (READ_ONCE(crash_point) != PARFS_CP_AFTER_JC_PARTIAL_D ||
	    atomic_read(&parfs_crash_cd) <= 0)
		return bytes;

	do {
		cur = atomic_read(&parfs_partial_rem);
		if (cur <= 0)
			return 0;
		take = (bytes < (size_t)cur) ? (int)bytes : cur;
		next = cur - take;
	} while (atomic_cmpxchg(&parfs_partial_rem, cur, next) != cur);

	return (size_t)take;
}

#endif /* PARFS_CRASH_INJECT */
