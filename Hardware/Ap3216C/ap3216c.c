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
#include <linux/atomic.h>
#include <linux/string.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/of_device.h>
#include <linux/input.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include "ap3216creg.h"

#define AP3216C_CNT 1
#define AP3216C_NAME "ap3216c"

struct ap3216c_dev{
    int major;
    int minor;
    dev_t devid; /* 设备号 */
    struct cdev cdev; 
    struct class *class;
    struct device *device;
    void *private_data;
    unsigned short ir, ps, als;
};
struct ap3216c_dev ap3216cdev;

/* 读取AP3216C的N个寄存器值 */
static int ap3216c_read_regs(struct ap3216c_dev *dev, u8 reg, void *val, int len){
    
    struct i2c_msg msg[2];
    struct i2c_client *client = (struct i2c_client *)dev->private_data;

    /* msg[0]发送要读取的寄存器首地址 */
    msg[0].addr = client->addr; /* 从机地址，也就是AP3216C地址 */
    msg[0].flags = 0; /* 表示为要发送的数据 */
    msg[0].buf = &reg; /* 要发送的数据，也就是寄存器地址 */
    msg[0].len = 1; /* 要发送的寄存器地址长度为1 */

    /* msg[1]读取数据 */
    msg[1].addr = client->addr; /* 从机地址，也就是AP3216C地址 */
    msg[1].flags = I2C_M_RD; /* 表示读数据 */
    msg[1].buf = val; /* 接收到的从机发送的数据 */
    msg[1].len = len; /* 要读取的寄存器长度 */

    return i2c_transfer(client->adapter, msg, 2);
}

/* 向AP3216C写N个寄存器的数据 */
static int ap3216c_write_regs(struct ap3216c_dev *dev, u8 reg, u8 *buf, int len){

    u8 b[256];
    struct i2c_msg msg;
    struct i2c_client *client = (struct i2c_client *)dev->private_data;

    /* 构建要发送的数据，也就是寄存器首地址+实际的数据 */
    b[0] = reg;
    memcpy(&b[1], buf, len);   

    msg.addr = client->addr; /* 从机地址，也就是AP3216C地址 */
    msg.flags = 0; /* 表示为要发送的数据 */
    msg.buf = b; /* 要发送的数据，寄存器地址+实际数据 */
    msg.len = len + 1; /* 要发送数据长度：寄存器地址长度 + 实际的数据长度 */

    return i2c_transfer(client->adapter, &msg, 1);
}

/* 读取AP3216C一个寄存器 */
static unsigned char ap3216c_read_reg(struct ap3216c_dev *dev, u8 reg){
    u8 data = 0;

    ap3216c_read_regs(dev, reg, &data, 1);
    return data;
}

/* 向AP3216C一个寄存器写数据 */
static void ap3216c_write_reg(struct ap3216c_dev *dev, u8 reg, u8 data){
    u8 buf =0;
    buf = data;
    ap3216c_write_regs(dev, reg, &buf, 1);
}

void ap3216c_readdata(struct ap3216c_dev *dev)
{
    unsigned char buf[6];
    unsigned char i = 0;

    /* 循环读取数据 */
    for(i = 0; i < 6; i++){
        buf[i] = ap3216c_read_reg(dev, AP3216C_IRDATALOW + i);        
    }

    if(buf[0] & 0x80) {
        dev -> ir = 0;
        dev -> ps = 0;
    } else {
        dev -> ir = ((unsigned char)buf[1] << 2) | (buf[0] & 0x03);
        dev -> ps = (((unsigned char)buf[5] & 0x3F) << 4) | (buf[4] & 0x0F);
    }

    dev->als = ((unsigned char)buf[3] << 8) | buf[2];
}


static int ap3216c_open(struct inode *inode, struct file *filp){
    int value;
    filp->private_data = &ap3216cdev;

    printk("ap3216c_open!\r\n");

    /* 初始化AP3216C */
    ap3216c_write_reg(&ap3216cdev, AP3216C_SYSTEMCONG, 0X4); /* 复位 */
    mdelay(50);
    ap3216c_write_reg(&ap3216cdev, AP3216C_SYSTEMCONG, 0X3); /* 退出复位 */

    value = ap3216c_read_reg(&ap3216cdev, AP3216C_SYSTEMCONG); 
    printk("ap3216c_read_reg: %#x\r\n", value);

    return 0;
}

static int ap3216c_release(struct inode *inode, struct file *file){
    printk("ap3216c_release!\r\n");
    return 0;
}

static ssize_t ap3216c_read(struct file *filp, char __user *buf, size_t cnt, loff_t *off){

    short data[3];
    long err  = 0;

    struct ap3216c_dev *dev = (struct ap3216c_dev *) filp->private_data;
    ap3216c_readdata(dev);

    data[0] = dev->ir;
    data[1] = dev->als;
    data[2] = dev->ps;

    err = copy_to_user(buf, data, sizeof(data));

    return 0;
}

static struct file_operations ap3216cdev_fops = {
    .owner = THIS_MODULE,
    .read = ap3216c_read,
    .release = ap3216c_release,
    .open = ap3216c_open,
};

static int ap3216c_probe(struct i2c_client *client, 
                     const struct i2c_device_id *id)
{
    int ret = 0;
    printk("ap3216c_probe!\r\n");
    
    /* 注册字符设备驱动框架 */
    /* 1、创建设备号 */
    ap3216cdev.major = 0;
    if (ap3216cdev.major) { /* 定义了设备号 */
        ap3216cdev.devid = MKDEV(ap3216cdev.major, 0);
        ret = register_chrdev_region(ap3216cdev.devid, AP3216C_CNT, AP3216C_NAME);
    }   else{ /* 没有定义设备号 */
        ret = alloc_chrdev_region(&ap3216cdev.devid, 0, AP3216C_CNT, AP3216C_NAME); /* 申请设备号 */
        ap3216cdev.major = MAJOR(ap3216cdev.devid);
        ap3216cdev.minor = MINOR(ap3216cdev.devid);
    }
    if(ret < 0){
        printk("alloc_chrdev_region failed!\r\n");
        goto fail_devid;
    }

    /* 2、注册字符设备 */
    ap3216cdev.cdev.owner = THIS_MODULE;
    cdev_init( &ap3216cdev.cdev, &ap3216cdev_fops);
    ret = cdev_add(&ap3216cdev.cdev, ap3216cdev.devid, AP3216C_CNT);
    if(ret < 0){
        printk("alloc_chrdev_region failed!\r\n");
        goto fail_cdev;
    }
    /* 3、自动创建设备节点  */
    ap3216cdev.class = class_create(THIS_MODULE, AP3216C_NAME);
    if(IS_ERR(ap3216cdev.class)){
        ret = PTR_ERR(ap3216cdev.class);
        goto fail_class;
    }

    ap3216cdev.device = device_create(ap3216cdev.class, NULL, ap3216cdev.devid, NULL, AP3216C_NAME);
    if(IS_ERR(ap3216cdev.device)){
        ret = PTR_ERR(ap3216cdev.device);
        goto fail_device;
    }

    ap3216cdev.private_data = client;
    return 0;

fail_device:
    class_destroy(ap3216cdev.class);
fail_class:
    cdev_del(&ap3216cdev.cdev);
fail_cdev:
    unregister_chrdev_region(ap3216cdev.devid, AP3216C_CNT);
fail_devid:
    return ret;
}

static int ap3216c_remove(struct i2c_client *client){

    printk("ap3216c_remove!\r\n");

    cdev_del(&ap3216cdev.cdev);/* 删除 cdev */
    unregister_chrdev_region(ap3216cdev.devid, AP3216C_CNT);
    device_destroy(ap3216cdev.class, ap3216cdev.devid);
    class_destroy(ap3216cdev.class);
    return 0;
}

/* 传统匹配表 */
static struct i2c_device_id ap3216c_id[] = {
    {"alientek,ap3216c", 0},
    {}
};

/* 设备树匹配表 */
static struct of_device_id ap3216c_of_match[] = {
    {.compatible = "alientek,ap3216c"}, /* 一定要与设备树节点的属性一致，否则匹配失败 */
    {}
};

/* I2C driver */
static struct i2c_driver ap3216c_driver = {
    .probe = ap3216c_probe,
    .remove = ap3216c_remove,
    .driver = {
        .name = "ap3216c",
        .owner = THIS_MODULE,
        .of_match_table = of_match_ptr(ap3216c_of_match),
    },
    .id_table = ap3216c_id,
};

/*  驱动入口函数 */
static int __init ap3216c_init(void){

    unsigned int ret = 0;  

    ret = i2c_add_driver(&ap3216c_driver);

    return ret;
}

/* 驱动出口函数 */
static void __exit ap3216c_exit(void){

    i2c_del_driver(&ap3216c_driver);

}

/* 驱动入口和出口 */
module_init(ap3216c_init);
module_exit(ap3216c_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("SHANGLINA");
