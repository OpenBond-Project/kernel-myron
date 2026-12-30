// SPDX-License-Identifier: GPL-2.0
/*
 * Xiaomi sched_ext helper API compatibility layer.
 */
#include <linux/sched.h>
#include <linux/cpumask.h>
#include <linux/kernel.h>

enum mi_scx_cpu_masks_type {
	SCX_CPU_ISO_MASK = 0,
	SCX_CPU_BACKUP_MASK,
	MAX_SCX_CPU_TYPE,
};

enum mi_scx_core_ctl_policy {
	CORE_CTL_DISABLE = 0,
	CORE_CTL_BKP_ISO,
	CORE_CTL_LTT_BIG,
	MAX_CORE_CTL_POLICY,
};

enum mi_sched_ext_ops {
	SCX_MQHD = 0,
	MAX_SCX_OPS,
};

struct mi_scx_task_struct {
	u64 task_prop;
	cpumask_t cpus_mask;
};

struct scx_disp_zone;

typedef struct mi_scx_task_struct *(*mi_get_scx_task_fn)(struct task_struct *p);

static struct scx_disp_zone *mi_scx_disp_zone;
static int mi_scx_disp_nr;
static mi_get_scx_task_fn mi_scx_task_cb;
static unsigned int mi_scx_cpu_mask_val[MAX_SCX_CPU_TYPE];
static int mi_scx_core_ctl_policy = CORE_CTL_DISABLE;
static int mi_scx_backup_thresh[2];
static bool mi_scx_krn_ops[MAX_SCX_OPS];
static int mi_scx_perfetto_state;

void mi_sched_ext_register_krn_ops(int idx, bool reg)
{
	if (idx < 0 || idx >= MAX_SCX_OPS)
		return;
	mi_scx_krn_ops[idx] = reg;
}

void register_mi_scx_disp_zone(struct scx_disp_zone *dz, int nr)
{
	if (dz)
		mi_scx_disp_zone = dz;
	if (nr > 0 && nr <= 6)
		mi_scx_disp_nr = nr;
}

void register_mi_get_scx_task_struct(mi_get_scx_task_fn func)
{
	mi_scx_task_cb = func;
}

void parse_scx_task_prop(struct task_struct *p, int *dsq, int *cpu,
			 int *slice, int *preempt)
{
	struct mi_scx_task_struct *prop;
	u64 tp;

	if (!mi_scx_task_cb || !p)
		return;
	prop = mi_scx_task_cb(p);
	if (!prop)
		return;
	tp = prop->task_prop;
	if (dsq && (tp & BIT_ULL(17)))
		*dsq = tp & 0xf;
	if (cpu && (tp & BIT_ULL(18)))
		*cpu = (tp >> 4) & 0xf;
	if (slice)
		*slice = (tp >> 8) & 0xff;
	if (preempt)
		*preempt = tp & BIT_ULL(16);
}

struct cpumask mi_get_scx_cpu_masks(enum mi_scx_cpu_masks_type type)
{
	cpumask_t mask;
	int i;

	cpumask_clear(&mask);
	if (type < 0 || type >= MAX_SCX_CPU_TYPE)
		return mask;
	for (i = 0; i < nr_cpu_ids && i < 32; i++) {
		if (mi_scx_cpu_mask_val[type] & BIT(i))
			cpumask_set_cpu(i, &mask);
	}
	return mask;
}

void mi_set_scx_cpu_masks(enum mi_scx_cpu_masks_type type, int mask)
{
	if (type >= 0 && type < MAX_SCX_CPU_TYPE)
		mi_scx_cpu_mask_val[type] = (unsigned int)mask;
}

void mi_set_scx_core_ctl_policy(int policy)
{
	if (policy >= 0 && policy < MAX_CORE_CTL_POLICY)
		mi_scx_core_ctl_policy = policy;
}

void mi_set_scx_masks_backup_thresh(int l, int h)
{
	mi_scx_backup_thresh[0] = l;
	mi_scx_backup_thresh[1] = h;
}

#ifdef CONFIG_MI_SCX_PERFETTO_TRACK
void perfetto_show_scx_ops_state(int state)
{
	mi_scx_perfetto_state = state;
	pr_info_ratelimited("mi_scx_ops_state=%d\n", state);
}
#endif

typedef int (*mi_get_cpu_usage_fn)(int cpu);
static mi_get_cpu_usage_fn mi_cpu_usage_cb;

void register_mi_get_sched_cpu_usage(mi_get_cpu_usage_fn func)
{
	mi_cpu_usage_cb = func;
}

#ifdef CONFIG_MI_SCX_PERFETTO_TRACK
void perfetto_show_cpu_util_usage(int cpu)
{
	int usage = mi_cpu_usage_cb ? mi_cpu_usage_cb(cpu) : 0;

	pr_info_ratelimited("cpu_util cpu=%d usage=%d\n", cpu, usage);
}
#endif
