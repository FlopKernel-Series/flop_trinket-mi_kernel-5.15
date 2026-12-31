/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _FLOPPYKERNEL_H
#define _FLOPPYKERNEL_H

#include <linux/jump_label.h>
#include <linux/types.h>

enum fk_selinux_mode {
	FK_SELINUX_MODE_DEFAULT = 0,
	FK_SELINUX_MODE_ENFORCING = 1,
	FK_SELINUX_MODE_PERMISSIVE = 2,
};

int get_selinux_mode(void);
int is_bpf_spoof_enabled(void);
const char *get_bpf_spoof_version(void);
bool init_protection_enabled(void);
bool is_init_debug_enabled(void);
bool always_warm_reboot(void);
bool is_legacy_timestamp(void);
bool msm_perf_disabled(void);
bool is_using_legacy_ir_hal(void);
bool is_modem_dead(void);
bool is_dma_buf_env(void);
bool is_sdcardfs_enabled(void);

extern struct static_key_false legacy_timestamp_key;
static inline bool is_legacy_timestamp_fast(void)
{
	return static_branch_unlikely(&legacy_timestamp_key);
}

#endif /* _FLOPPYKERNEL_H */
