#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>
static int __init hello_2_init(void)
{
    pr_info("Hello world with new version\n");
    return 0;
}
static void __exit hello_2_exit(void)
{
    pr_info("Goodbye world with new version\n");
}
module_init(hello_2_init);
module_exit(hello_2_exit);
MODULE_LICENSE("GPL");