#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/ide.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/errno.h>
#include <linux/gpio.h>
#include <asm/mach/map.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/of_irq.h>
#include <linux/slab.h>	
#include <linux/of_address.h>
#include <linux/of_gpio.h>

#define GPIOLED_CNT 1
#define GPIOLED_NAME "gpioled"
#define LEDON 0
#define LEDOFF 1
/* gpioled设备结构体 */
struct gpioled_dev {
    dev_t devid;
    int major;
    int minor;
    struct cdev cdev;
    struct class *class;
    struct device *device;
    struct device_node *nd;
    int led_gpio;
};
struct gpioled_dev gpioled;

static int gpioled_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &gpioled;
    return 0;
}

static int gpioled_release(struct inode *inode, struct file *filp)
{
    
    return 0;
}

static ssize_t gpioled_write(struct file *filp, char __user *buf, size_t count, loff_t *ppos)
{
    unsigned int ret;
    unsigned char databuf[1];
    struct gpioled_dev *dev  = filp->private_data;
    ret = copy_from_user(databuf, buf, count);
	if(ret < 0){
        return -EINVAL;
    }
    if(databuf[0] == LEDON){
        gpio_set_value(dev->led_gpio, 0);
    }else if(databuf[0] == LEDOFF){
        gpio_set_value(dev->led_gpio, 1);
    }

    return 0;
}

static const struct file_operations gpioled_fops = {
    .owner = THIS_MODULE,
    .write = gpioled_write,
    .open = gpioled_open,
    .release = gpioled_release,
};
  


/* 驱动入口函数 */
static int __init gpioled_init(void){

    unsigned int ret;

    /* 注册字符设备驱动 */
    gpioled.major = 0;
    if(gpioled.major){ /* 给定主设备号 */
        gpioled.devid = MKDEV(gpioled.major, 0);
        register_chrdev_region(gpioled.devid, GPIOLED_CNT, GPIOLED_NAME);
    }else{
        alloc_chrdev_region(&gpioled.devid, 0, GPIOLED_CNT, GPIOLED_NAME);
        gpioled.major = MAJOR(gpioled.devid);
        gpioled.minor = MINOR(gpioled.devid);
    }
    printk("gpioled major: %d minor: %d\n", gpioled.major, gpioled.minor);

    /* 1、初始化cdev */
    gpioled.cdev.owner = THIS_MODULE;
    cdev_init(&gpioled.cdev, &gpioled_fops);    

    /* 2、添加cdev */
    cdev_add(&gpioled.cdev, gpioled.devid, GPIOLED_CNT);

    /* 3、创建类 */
    gpioled.class = class_create(THIS_MODULE, GPIOLED_NAME);
    if(IS_ERR(gpioled.class)){
        return PTR_ERR(gpioled.class);
    }
    /* 4、创建设备 */
    gpioled.device =device_create(gpioled.class,NULL, gpioled.devid,NULL, GPIOLED_NAME);
    if(IS_ERR(gpioled.device)){
        return PTR_ERR(gpioled.device);
    }

    /* 1、获取设备节点 */
    gpioled.nd = of_find_node_by_path("/gpioled");
    if(gpioled.nd == NULL){
        ret = -EINVAL;
        goto fail_findnode;
    }

    /* 2、获取LED所对应的GPIO*/
    gpioled.led_gpio = of_get_named_gpio(gpioled.nd, "led-gpios", 0);
    if (gpioled.led_gpio < 0){
        printk("can't find led gpio \r\n");
        ret = -EINVAL;
        goto fail_findnode;
    }
    printk("led gpio num = %d\r\n",  gpioled.led_gpio);

    /* 3、申请GPIO */
    ret = gpio_request(gpioled.led_gpio, "led-gpios");
    if(ret){
        printk("can't request led gpio \r\n");
        ret = -EINVAL;
        goto fail_findnode;
    }

    /* 4、使用IO,设置为输出 */
    ret = gpio_direction_output(gpioled.led_gpio, 1);
    if (ret) {
        printk("can't set led gpio direction \r\n");
        ret = -EINVAL;
        goto fail_setoutput;
    }
    /* 5、输出为低电平，点亮LED */
    gpio_set_value(gpioled.led_gpio, 1);

    return 0;

fail_setoutput:
    gpio_free(gpioled.led_gpio);
fail_findnode:
    return ret;
}

/* 驱动出口函数 */
static void __exit gpioled_exit(void) {

    gpio_set_value(gpioled.led_gpio, 1);

    /* 注销字符设备驱动 */
    cdev_del(&gpioled.cdev);
    unregister_chrdev_region(gpioled.devid, GPIOLED_CNT);

    device_destroy(gpioled.class, gpioled.devid);
    class_destroy(gpioled.class);

    gpio_free(gpioled.led_gpio);
}

/* 驱动入口和出口 */
module_init(gpioled_init);
module_exit(gpioled_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("SHANGLINA");