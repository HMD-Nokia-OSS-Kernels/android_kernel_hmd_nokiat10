/*通常会用到头文件*/
#include <linux/module.h>

#include <linux/init.h>
#include <linux/fs.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/sched.h>
#include <linux/pm.h>
#include <linux/slab.h>
#include <linux/sysctl.h>
#include <linux/proc_fs.h>
#include <linux/delay.h>
#include <linux/platform_device.h>
#include <linux/input.h>
#include <linux/gpio_keys.h>
#include <linux/workqueue.h>
#include <linux/gpio.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/of_gpio.h>
#include <linux/of_irq.h>
#include <linux/spinlock.h>

/*中断函数头文件*/
#include <linux/interrupt.h>
#include <linux/irq.h>

#define INPUT_DEV_NAME "hall_event"

static int pick_up_hall;
static int put_down_hall;
static struct input_dev *input_dev = NULL;
static int IRQ_HALL;
static struct work_struct work;
static struct workqueue_struct *wq = NULL;


static void hall_key_work_func(struct work_struct *work)
{
	unsigned int hall_trigger = irqd_get_trigger_type(irq_get_irq_data(IRQ_HALL));
  if(hall_trigger == IRQF_TRIGGER_LOW)
	{
		input_report_key(input_dev, put_down_hall, 1); //139 (144 145) :01
		msleep(10);
		input_report_key(input_dev, put_down_hall, 0);
		input_sync(input_dev);
		irq_set_irq_type(IRQ_HALL,IRQF_TRIGGER_HIGH);
	}
	else
	{
		input_report_key(input_dev, pick_up_hall, 1); //140 (144 145) :11
		msleep(10);
		input_report_key(input_dev, pick_up_hall, 0);
		input_sync(input_dev);
		irq_set_irq_type(IRQ_HALL,IRQF_TRIGGER_LOW);
	}
 	enable_irq(IRQ_HALL);
}

static irqreturn_t hall_trigger_irq_handler(int irq, void *dev_id)
{
	disable_irq_nosync(IRQ_HALL);
  queue_work(wq, &work);
  return IRQ_HANDLED;
}

static const struct of_device_id hall_of_match[] = {
	{ .compatible = "hall_report", },
	{ },
};

static int hall_report_probe(struct platform_device *pdev)
{
	 int hall_gpio;
   int ret;
   int irq;  
   int state;  
   struct device_node *gpio_node = pdev->dev.of_node; //用于接收传入的设备树结点
	 hall_gpio = of_get_named_gpio(gpio_node, "hall-gpio", 0); 
	 of_property_read_u32(gpio_node, "pick_up",&pick_up_hall);
	 of_property_read_u32(gpio_node, "put_down",&put_down_hall);
	 printk("[xbx]pick_up_hall %d,put_down_hall %d\n", pick_up_hall,put_down_hall);
   ret = gpio_request(hall_gpio, "HALL");
   if (ret < 0) 
   {
   	printk("failed to request hall GPIO_%d,error %d\n", hall_gpio,ret);
   	goto failed_to_request_gpio;            
   }
 
   wq= create_singlethread_workqueue("hall_wq");

	 if (!wq) {
		 printk("Creat hall_wq workqueue failed.");
		 ret = -ENOMEM;
		 goto failed_to_create_singlethread_workqueue;    
	 }
   state = gpio_get_value(hall_gpio);
	 irq = gpio_to_irq(hall_gpio);
 	 IRQ_HALL = irq;
   input_dev = input_allocate_device();
   if (!input_dev) 
   {
   	printk("input_allocate_device for input_dev failed!\n");
   	ret = -ENOMEM;
   	goto failed_to_allocate_input_device;
   }

	input_dev->name = INPUT_DEV_NAME;
    ret = input_register_device(input_dev);
    if (ret)
    {
    	printk("input_register_device for input_dev failed!\n");
   	  goto failed_to_register_input_device;
    }
    
   INIT_WORK(&work, hall_key_work_func);
   
   if(state)
   {
 		ret = request_irq(IRQ_HALL,hall_trigger_irq_handler,
		IRQF_TRIGGER_LOW | IRQF_NO_SUSPEND,
		"hall_key_irq",
		pdev);
   }
   else
   {
   	ret = request_irq(IRQ_HALL,hall_trigger_irq_handler,
		IRQF_TRIGGER_HIGH | IRQF_NO_SUSPEND,
		"hall_key_irq",
		pdev);
   }
	if(ret)
	{
			printk("Request IRQ failed!ERRNO:%d\n", ret);
			goto exit;       
	}
	
	__set_bit(pick_up_hall, input_dev->keybit);
  __set_bit(put_down_hall,input_dev->keybit);

	__set_bit(EV_KEY,input_dev->evbit);	
	return 0;
		
exit:     	
failed_to_register_input_device:
				input_free_device(input_dev);
failed_to_allocate_input_device:
			  kfree(input_dev);
failed_to_create_singlethread_workqueue:
				destroy_workqueue(wq);		
failed_to_request_gpio:
				gpio_free(hall_gpio);	
				return -1;

}

static struct platform_driver hall_report_driver = {
        .driver = {
                .name = "hall_report",
                .owner = THIS_MODULE,
                .of_match_table = hall_of_match,
        },
        .probe = hall_report_probe,
};

static int __init hall_driver_init(void)
{
		int ret;
		printk("[xbx] hall_driver_init\n");
		ret = platform_driver_register(&hall_report_driver);
		return ret;
}

static void __exit hall_driver_exit(void)
{
        platform_driver_unregister(&hall_report_driver);
}

module_init(hall_driver_init);
module_exit(hall_driver_exit);

MODULE_DESCRIPTION("hall_key_driver");
MODULE_AUTHOR("Boxian Xu ");
MODULE_LICENSE("GPL");
