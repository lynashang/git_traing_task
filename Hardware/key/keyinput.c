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

#define KEYINPUT_CNT 1
#define KEYINPUT_NAME "keyinput"
#define KEY_NUM 1
#define KEY0VALUE 0X01
#define INVAKEY   0XFF

/* key结构体 */
struct irq_keydev{
    int gpio;                    /* io编号*/
    int irqnum;                     /* 中断号 */
    int value;          /*键值   */
    char name[10];              /* 名字*/
    irqreturn_t (*handler) (int, void*);   /* 中断处理函数 */            
};

/* keyinput设备结构体 */
struct keyinput_dev {
    struct device_node *nd;
    struct irq_keydev irqkey[KEY_NUM];

    struct timer_list timer;  /* 定时器消抖 */

    struct input_dev *inputdev; /* 输入设备 */
};
struct keyinput_dev keyinputdev;


/* 按键中断处理函数 */
static irqreturn_t key0_handler(int irqnum, void *dev_id){

    struct keyinput_dev *dev = dev_id;

    dev->timer.data = (volatile unsigned long)dev_id;
    mod_timer(&dev->timer, jiffies + msecs_to_jiffies(20)); // 10ms定时 定时器消抖
    return IRQ_HANDLED;
}

static void timer_func(unsigned long arg){
    int value = 0;
    struct keyinput_dev *dev = (struct keyinput_dev *)arg;

    value = gpio_get_value(dev->irqkey[0].gpio);
    if(value == 0){ /* 按下 */
        input_event(dev->inputdev, EV_KEY, BTN_0, 1);
        input_sync(dev->inputdev);
    }else if(value == 1){/* 释放 */
        input_event(dev->inputdev, EV_KEY, BTN_0, 0);
        input_sync(dev->inputdev);
    }

}
/* 按键初始化 */
static int keyio_init(struct keyinput_dev *dev){

    unsigned int ret = 0;
    int i = 0;

    /* 获取设备节点 */
    dev->nd = of_find_node_by_path("/key");
    if(dev->nd == NULL){
        ret = -EINVAL;
        goto fail_findnode;
    }

    /* 获取设备gpio */
    for(i = 0; i < KEY_NUM; i++){
        dev->irqkey[i].gpio = of_get_named_gpio(dev->nd, "key-gpios", i);
    }

    /* 申请gpio *//* 设置gpio为输入 */
    for(i = 0; i < KEY_NUM; i++)
    {
        memset(dev->irqkey[i].name, 0, sizeof(dev->irqkey[i].name));
        sprintf(dev->irqkey[i].name, "key%d", i);
        gpio_request(dev->irqkey[i].gpio, dev->irqkey[i].name);
        gpio_direction_input(dev->irqkey[i].gpio);      

        dev->irqkey[i].irqnum = gpio_to_irq(dev->irqkey[i].gpio); /* 获取中断号 */

    }

    dev->irqkey[0].handler = key0_handler;
    dev->irqkey[0].value = BTN_0; 

    /* 按键中断初始化 */
    for (i = 0; i < KEY_NUM; i++){
        ret = request_irq(dev->irqkey[i].irqnum, dev->irqkey[i].handler, 
                        IRQF_TRIGGER_FALLING|IRQF_TRIGGER_RISING, 
                        dev->irqkey[i].name, &keyinputdev);
        if(ret){
            ret = -EINVAL;
            printk("irq %d request failed!\r\n",dev->irqkey[i].irqnum);
            goto fail_request_irq;
        }
    }

    /* 定时器初始化 */
    init_timer(&keyinputdev.timer);
    keyinputdev.timer.function = timer_func;

    return 0;

fail_request_irq:
    for(i = 0; i< KEY_NUM; i++){
        gpio_free(keyinputdev.irqkey[i].gpio);
    }
fail_findnode:
    return ret;

}
/*  驱动入口函数 */
static int __init keyinput_init(void){

    unsigned int ret;
 
    /* 1、初始化io */
    ret = keyio_init(&keyinputdev);
    if (ret < 0)
        goto fail_keyinit;

    /* 2、注册input_dev */
    keyinputdev.inputdev = input_allocate_device();
    if(keyinputdev.inputdev == NULL){
        ret = -EINVAL;
        goto fail_keyinit;
    }

    keyinputdev.inputdev->name = KEYINPUT_NAME;
    __set_bit(EV_KEY, keyinputdev.inputdev->evbit); /* 按键事件 */
    __set_bit(EV_REP, keyinputdev.inputdev->evbit); /* 重复事件 */
    __set_bit(BTN_0, keyinputdev.inputdev->keybit); /* 哪一个按键 */

    ret = input_register_device(keyinputdev.inputdev);
    if(ret){
        goto fail_input_register;
    }

    return 0;

fail_input_register:
    input_free_device(keyinputdev.inputdev);
fail_keyinit:
    return ret;
}

/* 驱动出口函数 */
static void __exit keyinput_exit(void){
    int i = 0;
    /* 释放中断 */
    for(i = 0; i< KEY_NUM; i++){
        free_irq(keyinputdev.irqkey[i].irqnum, &keyinputdev);
    }

    /* 释放IO */
    for(i = 0; i< KEY_NUM; i++){
        gpio_free(keyinputdev.irqkey[i].gpio);
    }
    /* 删除定时器 */    
    del_timer_sync(&keyinputdev.timer);

    /* 注销input_dev */
    input_unregister_device(keyinputdev.inputdev);
    input_free_device(keyinputdev.inputdev);

}
/* 驱动入口和出口 */
module_init(keyinput_init);
module_exit(keyinput_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("SHANGLINA");
