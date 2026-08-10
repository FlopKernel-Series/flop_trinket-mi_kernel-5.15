// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * kernel/configs.c
 * Echo the kernel .config file used to build the kernel
 *
 * Copyright (C) 2002 Khalid Aziz <khalid_aziz@hp.com>
 * Copyright (C) 2002 Randy Dunlap <rdunlap@xenotime.net>
 * Copyright (C) 2002 Al Stone <ahs3@fc.hp.com>
 * Copyright (C) 2002 Hewlett-Packard Company
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/init.h>
#include <linux/uaccess.h>
#include <linux/sched.h>
#include <linux/sched/task.h>
#include <linux/cred.h>
#include <linux/ratelimit.h>

/*
 * "IKCFG_ST" and "IKCFG_ED" are used to extract the config data from
 * a binary kernel image or a module. See scripts/extract-ikconfig.
 */
asm (
"	.pushsection .rodata, \"a\"		\n"
"	.ascii \"IKCFG_ST\"			\n"
"	.global kernel_config_data		\n"
"kernel_config_data:				\n"
"	.incbin \"kernel/config_data_real.gz\"	\n"
"	.global kernel_config_data_end		\n"
"kernel_config_data_end:			\n"
"	.ascii \"IKCFG_ED\"			\n"
"	.global kernel_config_data_fake		\n"
"kernel_config_data_fake:			\n"
"	.incbin \"kernel/config_data_fake.gz\"	\n"
"	.global kernel_config_data_fake_end	\n"
"kernel_config_data_fake_end:			\n"
"	.popsection				\n"
);

#ifdef CONFIG_IKCONFIG_PROC

extern char kernel_config_data;
extern char kernel_config_data_end;
extern char kernel_config_data_fake;
extern char kernel_config_data_fake_end;

#if defined(CONFIG_IKCONFIG_SPOOF_FRAMEWORK) || \
	defined(CONFIG_IKCONFIG_SPOOF_SYSTEM_SERVER_TREE)
static bool task_in_system_server_tree(struct task_struct *task)
{
	struct task_struct *t;

	rcu_read_lock();
	for (t = task; t && t != &init_task; t = rcu_dereference(t->real_parent)) {
		if (!strcmp(t->comm, "system_server")) {
			rcu_read_unlock();
			return true;
		}
	}
	rcu_read_unlock();

	return false;
}
#endif

static bool config_should_spoof(void)
{
#ifdef CONFIG_IKCONFIG_SPOOF_FRAMEWORK
	/* The Android framework runs as AID_SYSTEM (uid 1000). */
	if (current_uid().val == 1000)
		return true;

	return task_in_system_server_tree(current);
#elif defined(CONFIG_IKCONFIG_SPOOF_SYSTEM_SERVER_TREE)
	return task_in_system_server_tree(current);
#elif defined(CONFIG_IKCONFIG_SPOOF_SYSTEM_SERVER)
	return !strcmp(current->comm, "system_server");
#else
	return false;
#endif
}

static ssize_t
ikconfig_read_current(struct file *file, char __user *buf,
		      size_t len, loff_t * offset)
{
	const char *data;
	size_t size;

	if (config_should_spoof()) {
		pr_info_ratelimited("config.gz: serving fake config to %s (pid %d, uid %u)\n",
				    current->comm, current->pid, current_uid().val);
		data = &kernel_config_data_fake;
		size = &kernel_config_data_fake_end - &kernel_config_data_fake;
	} else {
		data = &kernel_config_data;
		size = &kernel_config_data_end - &kernel_config_data;
	}

	return simple_read_from_buffer(buf, len, offset, data, size);
}

static const struct proc_ops config_gz_proc_ops = {
	.proc_read	= ikconfig_read_current,
	.proc_lseek	= default_llseek,
};

static int __init ikconfig_init(void)
{
	struct proc_dir_entry *entry;

	/* create the current config file */
	entry = proc_create("config.gz", S_IFREG | S_IRUGO, NULL,
			    &config_gz_proc_ops);
	if (!entry)
		return -ENOMEM;

	proc_set_size(entry, max(&kernel_config_data_end - &kernel_config_data,
				 &kernel_config_data_fake_end -
				 &kernel_config_data_fake));

	return 0;
}

static void __exit ikconfig_cleanup(void)
{
	remove_proc_entry("config.gz", NULL);
}

module_init(ikconfig_init);
module_exit(ikconfig_cleanup);

#endif /* CONFIG_IKCONFIG_PROC */

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Randy Dunlap");
MODULE_DESCRIPTION("Echo the kernel .config file used to build the kernel");
