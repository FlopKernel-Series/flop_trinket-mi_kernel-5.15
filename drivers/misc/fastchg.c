// SPDX-License-Identifier: GPL-2.0-only
/*
 * Author: Chad Froebel <chadfroebel@gmail.com>
 *
 * Port to guacamole: engstk <eng.stk@sapo.pt>
 */

#include <linux/fastchg.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/sysfs.h>

int force_fast_charge;

static int __init get_fastcharge_opt(char *ffc)
{
	int val;

	if (kstrtoint(ffc, 10, &val) || val < 0 || val > 1)
		force_fast_charge = 0;
	else
		force_fast_charge = val;

	return 1;
}
__setup("ffc=", get_fastcharge_opt);

static ssize_t force_fast_charge_show(struct kobject *kobj,
				      struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", READ_ONCE(force_fast_charge));
}

static ssize_t force_fast_charge_store(struct kobject *kobj,
				       struct kobj_attribute *attr,
				       const char *buf, size_t count)
{
	int val, ret;

	ret = kstrtoint(buf, 10, &val);
	if (ret)
		return ret;
	if (val < 0 || val > 1)
		return -EINVAL;

	WRITE_ONCE(force_fast_charge, val);

	return count;
}

static struct kobj_attribute force_fast_charge_attribute =
	__ATTR(force_fast_charge, 0664, force_fast_charge_show,
	       force_fast_charge_store);

static struct attribute *force_fast_charge_attrs[] = {
	&force_fast_charge_attribute.attr,
	NULL,
};

static const struct attribute_group force_fast_charge_attr_group = {
	.attrs = force_fast_charge_attrs,
};

static struct kobject *force_fast_charge_kobj;

static int __init force_fast_charge_init(void)
{
	int ret;

	force_fast_charge_kobj = kobject_create_and_add("fast_charge",
							kernel_kobj);
	if (!force_fast_charge_kobj)
		return -ENOMEM;

	ret = sysfs_create_group(force_fast_charge_kobj,
				 &force_fast_charge_attr_group);
	if (ret) {
		kobject_put(force_fast_charge_kobj);
		force_fast_charge_kobj = NULL;
	}

	return ret;
}

static void __exit force_fast_charge_exit(void)
{
	if (!force_fast_charge_kobj)
		return;

	sysfs_remove_group(force_fast_charge_kobj,
			   &force_fast_charge_attr_group);
	kobject_put(force_fast_charge_kobj);
	force_fast_charge_kobj = NULL;
}

module_init(force_fast_charge_init);
module_exit(force_fast_charge_exit);
