#include<zephyr/kernel.h>
#include<zephyr/sys/printk.h>

#define STACK_SIZE 1024


void staticthread(void *a,void *b,void *c){

for(int i=0;i<3;i++)
printk("hello from static\n");


}

void dynamicthread(void *a,void *b,void *c){


for(int i=0;i<3;i++)
printk("hello from dynamic\n");

}

K_thread_create(





















