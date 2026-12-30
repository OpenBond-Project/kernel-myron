// SPDX-License-Identifier: GPL-2.0
/*
 * Xiaomi F2FS hybrid UFS support.
 */
#include <linux/blkdev.h>
#include <linux/f2fs_fs.h>
#include <linux/string.h>
#include "f2fs.h"
#include <trace/hooks/f2fs.h>

bool f2fs_hw_support_hybrid(struct f2fs_sb_info *sbi)
{
	struct block_device *bdev = sbi->sb ? sbi->sb->s_bdev : NULL;
	unsigned int val = 0;
	long ret;

	if (!bdev || !bdev->bd_queue)
		return false;
	if (blk_queue_hybrid_capable(bdev->bd_queue))
		return true;
	ret = __blkdev_query_disk(bdev, 0xfffc0000u, (unsigned long)&val);
	if (ret == 0 && val != 0)
		return true;
	return false;
}

void f2fs_hw_hybrid_get_avail(struct f2fs_sb_info *sbi,
			      unsigned int *main_avail,
			      unsigned int *ext_avail)
{
	struct block_device *bdev = sbi->sb ? sbi->sb->s_bdev : NULL;
	unsigned int vmain = 0, vext = 0;
	long ret;

	*main_avail = 0;
	*ext_avail = 0;
	if (!bdev)
		return;
	ret = __blkdev_query_disk(bdev, 0xffff0000u, (unsigned long)&vmain);
	if (ret < 0)
		return;
	ret = __blkdev_query_disk(bdev, 0xfffe0000u, (unsigned long)&vext);
	if (ret < 0)
		return;
	*main_avail = vmain << 18;
	*ext_avail = vext << 18;
}

int f2fs_disable_hybrid(struct f2fs_sb_info *sbi)
{
	sbi->hybrid_enabled = 0;
	memset(&sbi->hi, 0, sizeof(sbi->hi));
	f2fs_info(sbi, "disable hybrid");
	return 0;
}

int f2fs_init_hybrid(struct f2fs_sb_info *sbi)
{
	struct f2fs_hybrid_info *hi = &sbi->hi;
	unsigned int main_avail = 0, ext_avail = 0;

	if (!sbi->hybrid_enabled)
		return 0;
	if (!f2fs_hw_support_hybrid(sbi)) {
		f2fs_info(sbi, "hybrid not support");
		sbi->hybrid_enabled = 0;
		return 0;
	}
	hi->free_ratio = 50;
	hi->gc_threshold = 20;
	hi->large_file_threshold = 0;
	hi->main_new_seg_ratio = 50;
	hi->ext_new_seg_ratio = 50;
	f2fs_hw_hybrid_get_avail(sbi, &main_avail, &ext_avail);
	hi->main.free = main_avail;
	hi->ext.free = ext_avail;
	f2fs_info(sbi, "hybrid initialized: main_avail=%u ext_avail=%u",
		  main_avail, ext_avail);
	return 0;
}

void f2fs_inode_set_task_flag(struct f2fs_sb_info *sbi, struct inode *inode)
{
	struct f2fs_inode_info *fi;
	int ret = -EAGAIN;

	if (!sbi || !inode || !sbi->hybrid_enabled)
		return;
	fi = F2FS_I(inode);
	if (atomic_read(&fi->task_flag))
		return;
	trace_android_vh_f2fs_is_hiprio_task(&ret);
	if (ret == -EAGAIN) {
		if (strncmp(current->comm, "background", TASK_COMM_LEN) == 0)
			ret = 1;
		else
			ret = 2;
		trace_android_vh_f2fs_is_usr_task(&ret);
	}
	if (ret > 0)
		atomic_cmpxchg(&fi->task_flag, 0, ret);
}

void f2fs_update_die_usage(struct f2fs_sb_info *sbi, int ops,
			   unsigned int start_blkaddr, unsigned int nr_blks)
{
	struct f2fs_hybrid_info *hi;
	unsigned int ext_start, end, main_blks = 0, ext_blks = 0;
	atomic64_t *main_cnt, *ext_cnt;

	if (!sbi->hybrid_enabled || !nr_blks)
		return;
	hi = &sbi->hi;
	ext_start = hi->ext.start;
	end = start_blkaddr + nr_blks;
	if (ext_start > start_blkaddr) {
		main_blks = min(end, ext_start) - start_blkaddr;
		if (end > ext_start)
			ext_blks = end - ext_start;
	} else {
		ext_blks = nr_blks;
	}
	switch (ops) {
	case 0:
		main_cnt = &hi->main.rbt;
		ext_cnt = &hi->ext.rbt;
		break;
	case 1:
		main_cnt = &hi->main.wbt;
		ext_cnt = &hi->ext.wbt;
		break;
	case 2:
		main_cnt = &hi->main.dbt;
		ext_cnt = &hi->ext.dbt;
		break;
	default:
		return;
	}
	if (main_blks)
		atomic64_add(main_blks, main_cnt);
	if (ext_blks)
		atomic64_add(ext_blks, ext_cnt);
}
