/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _FLOPPYKERNEL_H
#define _FLOPPYKERNEL_H

#include <linux/types.h>

enum fk_selinux_mode {
	FK_SELINUX_MODE_DEFAULT = 0,
	FK_SELINUX_MODE_ENFORCING = 1,
	FK_SELINUX_MODE_PERMISSIVE = 2,
};

int get_selinux_mode(void);

#endif /* _FLOPPYKERNEL_H */
