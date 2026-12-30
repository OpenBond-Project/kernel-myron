/* SPDX-License-Identifier: GPL-2.0 */
#undef TRACE_SYSTEM
#define TRACE_SYSTEM f2fs
#define TRACE_INCLUDE_PATH trace/hooks

#if !defined(_TRACE_HOOK_F2FS_H) || defined(TRACE_HEADER_MULTI_READ)
#define _TRACE_HOOK_F2FS_H

#include <trace/hooks/vendor_hooks.h>

DECLARE_HOOK(android_vh_f2fs_is_hiprio_task,
	TP_PROTO(int *ret),
	TP_ARGS(ret));
DECLARE_HOOK(android_vh_f2fs_is_usr_task,
	TP_PROTO(int *ret),
	TP_ARGS(ret));

#endif /* _TRACE_HOOK_F2FS_H */
#include <trace/define_trace.h>
