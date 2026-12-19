#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

KSYMTAB_FUNC(DmaRegister, "", "");
KSYMTAB_FUNC(DmaUnregister, "", "");
KSYMTAB_FUNC(DmaSendPkt, "", "");
KSYMTAB_FUNC(DmaSendPages, "", "");
KSYMTAB_FUNC(DmaSendPages_Tx, "", "");
KSYMTAB_FUNC(DmaBaseAddress, "", "");

SYMBOL_CRC(DmaRegister, 0x114e0c3f, "");
SYMBOL_CRC(DmaUnregister, 0xf45cbba3, "");
SYMBOL_CRC(DmaSendPkt, 0xaff7ed1d, "");
SYMBOL_CRC(DmaSendPages, 0x3c902f83, "");
SYMBOL_CRC(DmaSendPages_Tx, 0x5fdd1d99, "");
SYMBOL_CRC(DmaBaseAddress, 0x0796f3d0, "");

static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0xf5edea2e, "___ratelimit" },
	{ 0x8ddd8aad, "schedule_timeout" },
	{ 0x1000e51, "schedule" },
	{ 0x9cb986f2, "vmalloc_base" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0xb2fd5ceb, "__put_user_4" },
	{ 0x618911fc, "numa_node" },
	{ 0xaee45fff, "_dev_info" },
	{ 0x7cd8d75e, "page_offset_base" },
	{ 0xb3f985a8, "sg_alloc_table" },
	{ 0x5137fb21, "cdev_add" },
	{ 0xbcb36fe4, "hugetlb_optimize_vmemmap_key" },
	{ 0x903e68d6, "pci_find_capability" },
	{ 0xfe487975, "init_wait_entry" },
	{ 0x98378a1d, "cc_mkdec" },
	{ 0xd2393d1c, "pci_enable_msi" },
	{ 0x57bc19d2, "down_write" },
	{ 0xce807a25, "up_write" },
	{ 0x6091797f, "synchronize_rcu" },
	{ 0x92d5838e, "request_threaded_irq" },
	{ 0x545db108, "device_create" },
	{ 0x9cc4671d, "class_create" },
	{ 0x1b2fa1a9, "vmalloc_noprof" },
	{ 0xcee2f850, "finish_swait" },
	{ 0x4dfa8d4b, "mutex_lock" },
	{ 0xc4ac420b, "kmem_cache_free" },
	{ 0x5af5f528, "dma_alloc_attrs" },
	{ 0xeeaf2e63, "pci_read_config_word" },
	{ 0x4c9d28b0, "phys_base" },
	{ 0x950eb34e, "__list_del_entry_valid_or_report" },
	{ 0x95d1e89c, "pci_aer_clear_nonfatal_status" },
	{ 0x53a1e8d9, "_find_next_bit" },
	{ 0x5a5a2271, "__cpu_online_mask" },
	{ 0xbf379b4f, "__put_devmap_managed_folio_refs" },
	{ 0xa619b3ed, "kthread_stop" },
	{ 0xfef216eb, "_raw_spin_trylock" },
	{ 0xcefb0c9f, "__mutex_init" },
	{ 0x75ca79b5, "__fortify_panic" },
	{ 0xd35cce70, "_raw_spin_unlock_irqrestore" },
	{ 0xb955a325, "pci_iounmap" },
	{ 0x16fd8d2e, "pci_restore_state" },
	{ 0xfb578fc5, "memset" },
	{ 0x639e209, "_dev_warn" },
	{ 0xdd868751, "pci_set_master" },
	{ 0x5b8239ca, "__x86_return_thunk" },
	{ 0xfa3138b3, "kmem_cache_alloc_noprof" },
	{ 0x17de3d5, "nr_cpu_ids" },
	{ 0x6b10bee1, "_copy_to_user" },
	{ 0xd9a5ea54, "__init_waitqueue_head" },
	{ 0x5403e9a9, "kthread_bind" },
	{ 0x17b40086, "__kmem_cache_create_args" },
	{ 0xa98f6169, "pcie_capability_clear_and_set_word_unlocked" },
	{ 0x4b332a38, "USER_PTR_MAX" },
	{ 0x15ba50a6, "jiffies" },
	{ 0xd2644bd5, "kthread_create_on_node" },
	{ 0x5fe920ce, "dma_set_coherent_mask" },
	{ 0x3c3ff9fd, "sprintf" },
	{ 0x97651e6c, "vmemmap_base" },
	{ 0x323db2a0, "dma_free_attrs" },
	{ 0x999e8297, "vfree" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0x3213f038, "mutex_unlock" },
	{ 0xefce5318, "pci_release_regions" },
	{ 0xfbe215e4, "sg_next" },
	{ 0x6ef494d8, "__folio_put" },
	{ 0x6729d3df, "__get_user_4" },
	{ 0x87dadcb2, "kobject_set_name" },
	{ 0x2ac411c7, "device_destroy" },
	{ 0x2cf56265, "__dynamic_pr_debug" },
	{ 0xc25f21b, "__kmalloc_cache_noprof" },
	{ 0x6324bca6, "set_page_dirty_lock" },
	{ 0x33230acd, "pci_disable_msix" },
	{ 0xb7033269, "pci_disable_device" },
	{ 0x3426ac54, "boot_cpu_data" },
	{ 0xe9a1bcff, "pcie_set_readrq" },
	{ 0xe5a9718f, "dma_set_mask" },
	{ 0x49c3babd, "dma_unmap_sg_attrs" },
	{ 0x46cf10eb, "cachemode2protval" },
	{ 0x3fcca4a9, "pci_read_config_byte" },
	{ 0x57952634, "pci_write_config_word" },
	{ 0xb5b54b34, "_raw_spin_unlock" },
	{ 0x161c97f2, "cdev_init" },
	{ 0xe2c17b5d, "__SCT__might_resched" },
	{ 0x482ff4f, "kmalloc_caches" },
	{ 0x48928113, "cdev_del" },
	{ 0xb13a9e75, "kmem_cache_destroy" },
	{ 0x9dd1fd2b, "dma_map_sg_attrs" },
	{ 0x2d3385d3, "system_wq" },
	{ 0x587f22d7, "devmap_managed_key" },
	{ 0xe914e41e, "strcpy" },
	{ 0x2e21138f, "pci_save_state" },
	{ 0xc1514a3b, "free_irq" },
	{ 0xc80ab559, "swake_up_one" },
	{ 0x1f4e1271, "get_user_pages_fast" },
	{ 0xa78af5f3, "ioread32" },
	{ 0xe3ec2f2b, "alloc_chrdev_region" },
	{ 0x88db9f48, "__check_object_size" },
	{ 0x7696f8c7, "__list_add_valid_or_report" },
	{ 0x521f9d0d, "param_ops_uint" },
	{ 0x13c49cc2, "_copy_from_user" },
	{ 0x8ad6ea8e, "pci_enable_device" },
	{ 0x4a453f53, "iowrite32" },
	{ 0x7f02188f, "__msecs_to_jiffies" },
	{ 0x52c5c991, "__kmalloc_noprof" },
	{ 0x92116590, "pci_enable_device_mem" },
	{ 0x1673da05, "pci_iomap" },
	{ 0x8eaabc8e, "pci_alloc_irq_vectors" },
	{ 0x656e4a6e, "snprintf" },
	{ 0xc5b6f236, "queue_work_on" },
	{ 0xc8c85086, "sg_free_table" },
	{ 0x48d88a2c, "__SCT__preempt_schedule" },
	{ 0x608741b5, "__init_swait_queue_head" },
	{ 0x92540fbf, "finish_wait" },
	{ 0x415d02be, "class_destroy" },
	{ 0x5c4c6709, "__pci_register_driver" },
	{ 0x20eef303, "pci_disable_msi" },
	{ 0x6df1aaf1, "kernel_sigaction" },
	{ 0xd92e1c9f, "pci_request_regions" },
	{ 0xb953a4a2, "remap_pfn_range" },
	{ 0x37a0cba, "kfree" },
	{ 0x9c9539a2, "pcpu_hot" },
	{ 0x8c26d495, "prepare_to_wait_event" },
	{ 0xb3f7646e, "kthread_should_stop" },
	{ 0xe2964344, "__wake_up" },
	{ 0x169e3dcc, "pci_irq_vector" },
	{ 0x34db050b, "_raw_spin_lock_irqsave" },
	{ 0xb19a5453, "__per_cpu_offset" },
	{ 0xba8fbd64, "_raw_spin_lock" },
	{ 0x6a162b5e, "pci_unregister_driver" },
	{ 0xbdfb6dbb, "__fentry__" },
	{ 0x2a0b694c, "wake_up_process" },
	{ 0x65487097, "__x86_indirect_thunk_rax" },
	{ 0x92997ed8, "_printk" },
	{ 0x88ae440f, "prepare_to_swait_event" },
	{ 0x5002fa32, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("pci:v000010EEd00009048sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009044sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009042sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009041sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd0000903Fsv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009038sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009028sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009018sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009034sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009024sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009014sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009032sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009022sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009012sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009031sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009021sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00009011sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008011sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008012sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008014sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008018sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008021sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008022sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008024sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008028sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008031sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008032sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008034sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00008038sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007011sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007012sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007014sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007018sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007021sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007022sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007024sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007028sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007031sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007032sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007034sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00007038sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00006828sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00006830sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00006928sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00006930sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00006A28sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00006A30sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00006D30sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00004808sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00004828sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00004908sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00004A28sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00004B28sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd00002808sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v00001D0Fd0000F000sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v00001D0Fd0000F001sv*sd*bc*sc*i*");

MODULE_INFO(srcversion, "7C79D6C3637B09640EE8170");
