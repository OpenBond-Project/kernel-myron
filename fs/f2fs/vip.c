// SPDX-License-Identifier: GPL-2.0
/*
 * Xiaomi-compatible F2FS VIP file I/O priority support.
 *
 * Maintains a sorted list of VIP inode numbers; VIP files are tagged with
 * FI_VIP_FILE and their read bios use the realtime I/O priority class.
 */
#include <linux/blkdev.h>
#include <linux/f2fs_fs.h>
#include <linux/slab.h>
#include <linux/ioprio.h>
#include "f2fs.h"

#define F2FS_VIP_CAPACITY		1000U
#define F2FS_VIP_UNSORTED_BUF_SIZE	2000U
#define F2FS_VIP_MIN_PART_BYTES		(30ULL << 30)

int f2fs_vip_init(struct f2fs_sb_info *sbi)
{
	struct f2fs_nm_info *nm_i = NM_I(sbi);
	struct f2fs_vip_manager *vip = &nm_i->vip;

	spin_lock_init(&vip->lock);
	vip->sorted = NULL;
	vip->unsorted = NULL;
	vip->count = 0;
	vip->capacity = 0;
	vip->unsorted_buf_size = 0;
	vip->unsorted_head = 0;
	vip->unsorted_tail = 0;
	vip->enabled = 0;

	if (!sbi->sb || !sbi->sb->s_bdev ||
	    bdev_nr_bytes(sbi->sb->s_bdev) < F2FS_VIP_MIN_PART_BYTES) {
		f2fs_info(sbi, "VIP feature disabled (not data partition)");
		return 0;
	}

	vip->capacity = F2FS_VIP_CAPACITY;
	vip->sorted = kvcalloc(vip->capacity, sizeof(struct vip_inode_sorted),
			       GFP_KERNEL);
	vip->unsorted = kvmalloc_array(F2FS_VIP_UNSORTED_BUF_SIZE,
				       sizeof(struct vip_inode_unsorted),
				       GFP_KERNEL);
	if (!vip->sorted || !vip->unsorted) {
		kvfree(vip->sorted);
		kvfree(vip->unsorted);
		vip->sorted = NULL;
		vip->unsorted = NULL;
		vip->capacity = 0;
		f2fs_info(sbi, "VIP: alloc failed, feature disabled");
		return 0;
	}

	memset(vip->unsorted, 0xff,
	       F2FS_VIP_UNSORTED_BUF_SIZE * sizeof(struct vip_inode_unsorted));
	vip->unsorted_buf_size = F2FS_VIP_UNSORTED_BUF_SIZE;
	f2fs_info(sbi, "VIP: initialized, capacity=%u", vip->capacity);
	return 0;
}

void f2fs_vip_destroy(struct f2fs_sb_info *sbi)
{
	struct f2fs_vip_manager *vip;

	if (!sbi->nm_info)
		return;
	vip = &NM_I(sbi)->vip;
	kvfree(vip->sorted);
	kvfree(vip->unsorted);
	vip->sorted = NULL;
	vip->unsorted = NULL;
	vip->count = 0;
	vip->capacity = 0;
	vip->enabled = 0;
}

int f2fs_vip_bsearch(struct f2fs_sb_info *sbi, nid_t ino, bool *found)
{
	struct f2fs_vip_manager *vip = &NM_I(sbi)->vip;
	int left = 0, right;

	*found = false;
	if (!vip->enabled || !vip->sorted)
		return 0;

	spin_lock(&vip->lock);
	right = (int)vip->count - 1;
	while (left <= right) {
		int mid = left + (right - left) / 2;

		if (vip->sorted[mid].ino == ino) {
			*found = true;
			break;
		}
		if (vip->sorted[mid].ino < ino)
			left = mid + 1;
		else
			right = mid - 1;
	}
	spin_unlock(&vip->lock);
	return 0;
}

int f2fs_vip_insert(struct f2fs_sb_info *sbi, nid_t ino)
{
	struct f2fs_vip_manager *vip = &NM_I(sbi)->vip;
	int left, right;

	if (!vip->enabled || !vip->sorted)
		return -EOPNOTSUPP;

	spin_lock(&vip->lock);
	left = 0;
	right = (int)vip->count;
	while (left < right) {
		int mid = left + (right - left) / 2;

		if (vip->sorted[mid].ino < ino)
			left = mid + 1;
		else
			right = mid;
	}
	if (left < (int)vip->count && vip->sorted[left].ino == ino) {
		spin_unlock(&vip->lock);
		return -EEXIST;
	}
	if (vip->count >= vip->capacity) {
		spin_unlock(&vip->lock);
		return -ENOSPC;
	}
	memmove(&vip->sorted[left + 1], &vip->sorted[left],
		(vip->count - left) * sizeof(struct vip_inode_sorted));
	vip->sorted[left].ino = ino;
	vip->sorted[left].unsorted_idx = 0;
	vip->count++;
	spin_unlock(&vip->lock);
	return 0;
}

int f2fs_vip_remove(struct f2fs_sb_info *sbi, nid_t ino)
{
	struct f2fs_vip_manager *vip = &NM_I(sbi)->vip;
	int left, right;

	if (!vip->sorted)
		return -EOPNOTSUPP;

	spin_lock(&vip->lock);
	left = 0;
	right = (int)vip->count - 1;
	while (left <= right) {
		int mid = left + (right - left) / 2;

		if (vip->sorted[mid].ino == ino) {
			memmove(&vip->sorted[mid], &vip->sorted[mid + 1],
				(vip->count - mid - 1) * sizeof(struct vip_inode_sorted));
			vip->count--;
			spin_unlock(&vip->lock);
			return 0;
		}
		if (vip->sorted[mid].ino < ino)
			left = mid + 1;
		else
			right = mid - 1;
	}
	spin_unlock(&vip->lock);
	return -ENOENT;
}
