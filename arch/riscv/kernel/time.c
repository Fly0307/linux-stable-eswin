// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2012 Regents of the University of California
 * Copyright (C) 2017 SiFive
 */

#include <linux/acpi.h>
#include <linux/of_clk.h>
#include <linux/clockchips.h>
#include <linux/clocksource.h>
#include <linux/delay.h>
#include <asm/sbi.h>
#include <asm/processor.h>
#include <asm/timex.h>

unsigned long riscv_timebase __ro_after_init;
EXPORT_SYMBOL_GPL(riscv_timebase);

// 在文件的顶部声明和定义定时器
static struct timer_list my_timer;


#define SBI_ECALL(__eid, __fid, __a0, __a1, __a2)                             \
	({                                                                    \
		register unsigned long a0 asm("a0") = (unsigned long)(__a0);  \
		register unsigned long a1 asm("a1") = (unsigned long)(__a1);  \
		register unsigned long a2 asm("a2") = (unsigned long)(__a2);  \
		register unsigned long a6 asm("a6") = (unsigned long)(__fid); \
		register unsigned long a7 asm("a7") = (unsigned long)(__eid); \
		asm volatile("ecall"                                          \
			     : "+r"(a0)                                       \
			     : "r"(a1), "r"(a2), "r"(a6), "r"(a7)             \
			     : "memory");                                     \
		a0;                                                           \
	})

#define SBI_ECALL_0(__eid, __fid) SBI_ECALL(__eid, __fid, 0, 0, 0)
#define SBI_ECALL_1(__eid, __fid, __a0) SBI_ECALL(__eid, __fid, __a0, 0, 0)
#define SBI_ECALL_2(__eid, __fid, __a0, __a1) SBI_ECALL(__eid, __fid, __a0, __a1, 0)

#define sbi_ecall_console_putc(c) SBI_ECALL_1(SBI_EXT_0_1_CONSOLE_PUTCHAR, 0, (c))

#define MESSAGE "SBI Timer Hello, SBI User!\n"

static inline void sbi_ecall_console_puts(const char *str)
{
    while (str && *str)
        sbi_ecall_console_putc(*str++);
}

static inline void print_message(void) 
{
    sbi_ecall_console_puts(MESSAGE);
}

void timer_callback(struct timer_list *t) {
    printk(KERN_INFO "Kernel Timer: Hello from the timer!\n");
	
	print_message();
    // 重新设定定时器，每5秒调用一次
    mod_timer(&my_timer, jiffies + msecs_to_jiffies(5000));
}

void __init time_init(void)
{
	struct device_node *cpu;
	struct acpi_table_rhct *rhct;
	acpi_status status;
	u32 prop;

	if (acpi_disabled) {
		cpu = of_find_node_by_path("/cpus");
		if (!cpu || of_property_read_u32(cpu, "timebase-frequency", &prop))
			panic("RISC-V system with no 'timebase-frequency' in DTS\n");

		of_node_put(cpu);
		riscv_timebase = prop;
		of_clk_init(NULL);
	} else {
		status = acpi_get_table(ACPI_SIG_RHCT, 0, (struct acpi_table_header **)&rhct);
		if (ACPI_FAILURE(status))
			panic("RISC-V ACPI system with no RHCT table\n");

		riscv_timebase = rhct->time_base_freq;
		acpi_put_table((struct acpi_table_header *)rhct);
	}

	lpj_fine = riscv_timebase / HZ;

	timer_probe();

	tick_setup_hrtimer_broadcast();
	
	// // 初始化定时器
    // timer_setup(&my_timer, timer_callback, 0);
	// //print debug message
	// mod_timer(&my_timer, jiffies + msecs_to_jiffies(10000)); // 第一次启动定时器
}
