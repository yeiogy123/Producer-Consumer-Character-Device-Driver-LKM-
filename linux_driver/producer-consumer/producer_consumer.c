#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>          
#include <linux/uaccess.h>     
#include <linux/atomic.h>
#include <linux/time.h>
#include <linux/sched.h>
#include <linux/slab.h>
#define DEVICE_NAME "producer_consumer"
#define BUF_SIZE 16
#define BUF_MASK (BUF_SIZE - 1)
static int Major;
static atomic_t device_open_count = ATOMIC_INIT(0);
static atomic_t total_num_of_process_produced = ATOMIC_INIT(0);
static atomic_t total_num_of_process_comsumed = ATOMIC_INIT(0);
static char shared_buffer[BUF_SIZE];
static unsigned int buf_head = 0, buf_tail = 0;
static DEFINE_MUTEX(buf_lock);
static struct semaphore full;
static struct semaphore empty;
struct my_state {
    int pid;
    char data[32];
};

static int dev_open(struct inode *inode, struct file *file)
{
    struct my_state *state = kmalloc(sizeof(*state), GFP_KERNEL);
    if (!state) return -ENOMEM;

    file->private_data = state;
    atomic_inc(&device_open_count);
    printk(KERN_INFO "Device opened, total = %d\n", atomic_read(&device_open_count));
    return 0;
}

static int dev_release(struct inode *inode, struct file *file)
{
    kfree(file->private_data);
    atomic_dec(&device_open_count);
    printk(KERN_INFO "Device closed, remaining = %d\n", atomic_read(&device_open_count));
    return 0;
}

static ssize_t dev_write(struct file *file, const char __user *buffer, size_t len, loff_t *offset)
{
    char c;
    
    ktime_t start_time, end_time;
    u64 delta_ns;
    unsigned long long total_usec;
    
    if (copy_from_user(&c, buffer, 1))
        return -EFAULT;

    start_time = ktime_get();

    if(down_interruptible(&empty))
        return -ERESTARTSYS;


    mutex_lock(&buf_lock);
    shared_buffer[buf_head] = c;
    buf_head = (buf_head + 1) & BUF_MASK;
    atomic_inc(&total_num_of_process_produced);
    
    end_time = ktime_get();
    delta_ns = ktime_to_ns(ktime_sub(end_time, start_time));
    total_usec = div_u64(delta_ns, 1000ULL);

    printk(KERN_INFO "[%s] Produced Item #%d successfully \
        at buffer index:%d \
        , for PID:%d \
        , Elapsed: %lluus\n",
        current->comm,
        atomic_read(&total_num_of_process_produced),
        (buf_head - 1)&BUF_MASK,
        current->pid,
        total_usec);
    
    mutex_unlock(&buf_lock);
    up(&full);

    return 1;
}

static ssize_t dev_read(struct file *file, char __user *buffer, size_t len, loff_t *offset)
{
    char c;
    ktime_t start_time, end_time;
    u64 delta_ns;
    unsigned long long total_usec;
    start_time = ktime_get();
    
    if(down_interruptible(&full))
        return -ERESTARTSYS;

    mutex_lock(&buf_lock);
    c = shared_buffer[buf_tail];
    buf_tail = (buf_tail + 1)&BUF_MASK;
    atomic_inc(&total_num_of_process_comsumed);
    
    end_time = ktime_get();
    delta_ns = ktime_to_ns(ktime_sub(end_time, start_time));
    total_usec = div_u64(delta_ns, 1000ULL);

    printk(KERN_INFO "[%s] Consumed Item #%d successfully \
        at buffer index:%d \
        , for PID:%lu \
        , Elapsed: %lluus\n",
           current->comm,
           atomic_read(&total_num_of_process_comsumed),
           (buf_tail - 1)&BUF_MASK,
           (unsigned long)current->pid,
           total_usec);
    
    mutex_unlock(&buf_lock);
    up(&empty);

    if (copy_to_user(buffer, &c, 1))
        return -EFAULT;
    
    return 1;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,   
    .open = dev_open,
    .release = dev_release,
    .read = dev_read,
    .write = dev_write
};

static int __init simple_init(void)
{
    Major = register_chrdev(0, DEVICE_NAME, &fops);
    if (Major < 0) {
        printk(KERN_ALERT "producer_consumer: failed to register device\n");
        return Major;
    }
    sema_init(&empty, BUF_SIZE);
    sema_init(&full, 0);
    printk(KERN_INFO "producer_consumer: registered with major number %d\n", Major);
    return 0;
}

static void __exit simple_exit(void)
{
    unregister_chrdev(Major, DEVICE_NAME);
    printk(KERN_INFO "producer_consumer: unregistered, goodbye!\n");
}

module_init(simple_init);
module_exit(simple_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kerwin");
MODULE_DESCRIPTION("Simple char device with module_ref counting example");
