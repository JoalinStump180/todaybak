static int xenet_Send_internal(struct sk_buff *, struct net_device *);
/*@}*/
#ifdef DEBUG_VERBOSE
static void read_xgemac(unsigned int);
void disp_frag(unsigned char *, u32);
#endif

/** @name Our private per-device data. When a net_device is allocated we 
 * will ask for enough extra space for this.
 * @{
 */
 #ifdef X86_64
 struct net_local {
	struct list_head rcv;
	struct list_head xmit;

	struct net_device *ndev;	    /* This device instance */
	struct net_device_stats stats;	/* Statistics for this device */
	struct timer_list phy_timer;	/* PHY monitoring timer */

	u32 index;		                /* Which interface is this */
	u32 xgmii_addr;		            /* The XGMII address of the PHY */	
	u64 versionReg;                 /* User-specific version info */

	void * TxHandle;                /* Handle of TX DMA engine */
	void * RxHandle;                /* Handle of RX DMA engine */

	int DriverState;                /* State of driver */
#ifdef PM_SUPPORT
	int DriverState_beforeSusp;     /* State of driver before Suspend */
#endif
	/* The underlying OS independent code needs space as well.  A
	 * pointer to the following XXgEthernet structure will be passed to
	 * any XXgEthernet_ function that requires it.  However, we treat the
	 * data as an opaque object in this file (meaning that we never
	 * reference any of the fields inside this structure). */
	XXgEthernet Emac;

	unsigned int max_frame_size;
	/* buffer for one skb in case no room is available for transmission */
	struct sk_buff *deferred_skb;

	/* Stats which could not fit in net_device_stats */
    	int tx_pkts;
    	int rx_pkts;
    	int max_frags_in_a_packet;
    	unsigned long realignments;
	unsigned long local_features;
#if ! XXGE_AUTOSTRIPPING
	unsigned long stripping;
#endif
};
 #else
struct net_local {
	struct list_head rcv;
	struct list_head xmit;

	struct net_device *ndev;	    /* This device instance */
	struct net_device_stats stats;	/* Statistics for this device */
	struct timer_list phy_timer;	/* PHY monitoring timer */

	u32 index;		                /* Which interface is this */
	u32 xgmii_addr;		            /* The XGMII address of the PHY */	
	u32 versionReg;                 /* User-specific version info */

	void * TxHandle;                /* Handle of TX DMA engine */
	void * RxHandle;                /* Handle of RX DMA engine */

	int DriverState;                /* State of driver */
#ifdef PM_SUPPORT
	int DriverState_beforeSusp;     /* State of driver before Suspend */
#endif
	/* The underlying OS independent code needs space as well.  A
	 * pointer to the following XXgEthernet structure will be passed to
	 * any XXgEthernet_ function that requires it.  However, we treat the
	 * data as an opaque object in this file (meaning that we never
	 * reference any of the fields inside this structure). */
	XXgEthernet Emac;

	unsigned int max_frame_size;
	/* buffer for one skb in case no room is available for transmission */
	struct sk_buff *deferred_skb;

	/* Stats which could not fit in net_device_stats */
    	int tx_pkts;
    	int rx_pkts;
    	int max_frags_in_a_packet;
    	unsigned long realignments;
	unsigned long local_features;
#if ! XXGE_AUTOSTRIPPING
	unsigned long stripping;
#endif
};
#endif
/*@}*/

/** @name ethtool-related variables
 * ethtool has a status reporting feature where we can report any sort of
 * status information we'd like. This is the list of strings used for that
 * status reporting. ETH_GSTRING_LEN is defined in ethtool.h
 * @{
 */
/** Strings displayed in ethtool statistics */
static char xenet_ethtool_gstrings_stats[][ETH_GSTRING_LEN] = 
{
    "txpkts",       /**< Total number of TX packets */
    "txbytes",      /**< Total number of TX bytes */
    "txundrerr",    /**< Total number of TX underrun errors */
    "rxpkts",       /**< Total number of RX packets */
    "rxbytes",      /**< Total number of RX bytes */
    "rxlenerr",     /**< Total number of RX packet length errors */
    "rxcrcerr",     /**< Total number of RX packet CRC errors */
    "max_frags",    /**< Maximum number of fragments in TX packets */
    
};

#define XENET_STATS_LEN sizeof(xenet_ethtool_gstrings_stats) / ETH_GSTRING_LEN

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 29)
static struct net_device_ops xenet_netdev_ops;
#endif

/*@}*/

/** @name For protection exclusion of all program flows
 * Calls from upper layer, and calls from DMA driver, and timer handlers.
 * Wrap certain temac routines with a lock, so access to the shared hard temac
 * interface is accessed mutually exclusive for dual channel temac support.
 * @{
 */
spinlock_t XTE_spinlock;

/* Queues with locks */
LIST_HEAD(receivedQueue);
static spinlock_t receivedQueueSpin;

LIST_HEAD(sentQueue);
static spinlock_t sentQueueSpin;
/*@}*/


/***************** Macros (Inline Functions) Definitions *********************/

/** @name Inline functions for programming the TEMAC. The underscore version
 * holds the spinlock and then calls the non-underscore version.
 * @{
 */
static inline void _XXgEthernet_Start(XXgEthernet *InstancePtr)
{
	spin_lock_bh(&XTE_spinlock);
	XXgEthernet_Start(InstancePtr);
	spin_unlock_bh(&XTE_spinlock);
}

static inline void _XXgEthernet_Stop(XXgEthernet *InstancePtr)
{
	spin_lock_bh(&XTE_spinlock);
	XXgEthernet_Stop(InstancePtr);
	spin_unlock_bh(&XTE_spinlock);
}

static inline void _XXgEthernet_Reset(XXgEthernet *InstancePtr)
{
	spin_lock_bh(&XTE_spinlock);
	XXgEthernet_Reset(InstancePtr);
	spin_unlock_bh(&XTE_spinlock);
}

static inline int _XXgEthernet_SetMacAddress(XXgEthernet *InstancePtr,
                                              void *AddressPtr)
{
	int status;

	spin_lock_bh(&XTE_spinlock);
	status = XXgEthernet_SetMacAddress(InstancePtr, AddressPtr);
	spin_unlock_bh(&XTE_spinlock);

	return	status;
}

static inline void _XXgEthernet_GetMacAddress(XXgEthernet *InstancePtr,
                                              void *AddressPtr)
{
	spin_lock_bh(&XTE_spinlock);
	XXgEthernet_GetMacAddress(InstancePtr, AddressPtr);
	spin_unlock_bh(&XTE_spinlock);
}

static inline int _XXgEthernet_SetOptions(XXgEthernet *InstancePtr, u32 Options)
{
	int status;

	spin_lock_bh(&XTE_spinlock);
	status = XXgEthernet_SetOptions(InstancePtr, Options);
	spin_unlock_bh(&XTE_spinlock);

	return status;
}

static inline int _XXgEthernet_ClearOptions(XXgEthernet *InstancePtr, u32 Options)
{
	int status;

	spin_lock_bh(&XTE_spinlock);
	status = XXgEthernet_ClearOptions(InstancePtr, Options);
	spin_unlock_bh(&XTE_spinlock);

	return status;
}

static inline void _XXgEthernet_PhyRead(XXgEthernet *InstancePtr, u32 PhyAddress,
                                     u32 RegisterNum, u16 *PhyDataPtr)
{
	spin_lock_bh(&XTE_spinlock);
	XXgEthernet_PhyRead(InstancePtr, PhyAddress, RegisterNum, PhyDataPtr);
	spin_unlock_bh(&XTE_spinlock);
}

static inline void _XXgEthernet_PhyWrite(XXgEthernet *InstancePtr, u32 PhyAddress,
                                     u32 RegisterNum, u16 PhyData)
{
	spin_lock_bh(&XTE_spinlock);
	XXgEthernet_PhyWrite(InstancePtr, PhyAddress, RegisterNum, PhyData);
	spin_unlock_bh(&XTE_spinlock);
}


/*
 * Helper function to reset the underlying hardware.  This is called
 * when we get into such deep trouble that we don't know how to handle
 * otherwise.
 */
static void reset(struct net_device *dev, u32 line_num)
{

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 28)
	struct net_local *lp = netdev_priv(dev);
#else	
	struct net_local *lp = (struct net_local *) dev->priv;	
#endif	
		
	u32 Options;
#if defined DEBUG_NORMAL || defined DEBUG_VERBOSE
	static u32 reset_cnt = 0;
#endif

	log_normal(KERN_INFO "%s: XXgEthernet: resets (#%u) from adapter code line %d\n",
	       dev->name, ++reset_cnt, line_num);

	/* Shouldn't really be necessary, but shouldn't hurt. */
	netif_stop_queue(dev);

	/* Stop device */
	_XXgEthernet_Stop(&lp->Emac);

	/*
	 * XXgEthernet_Reset puts the device back to the default state.  We need
	 * to save all the settings we don't already know, reset, restore
	 * the settings, and then restart the TEMAC.
	 */
	Options = XXgEthernet_GetOptions(&lp->Emac);

	/* now we can reset the device */
	_XXgEthernet_Reset(&lp->Emac);

	/* Reset on TEMAC also resets PHY. Give it some time to finish negotiation
	 * before we move on */
	mdelay(2000);

	/*
	 * The following four functions will return an error if the
	 * EMAC is already started.  We just stopped it by calling
	 * _XXgEthernet_Reset() so we can safely ignore the return values.
	 */
	(int) _XXgEthernet_SetMacAddress(&lp->Emac, dev->dev_addr);

	(int) _XXgEthernet_SetOptions(&lp->Emac, Options);
	(int) _XXgEthernet_ClearOptions(&lp->Emac, ~Options);
	Options = XXgEthernet_GetOptions(&lp->Emac);
	log_normal(KERN_INFO "%s: XXgEthernet: Options: 0x%x\n", dev->name, Options);


	if (lp->deferred_skb) {
		dev_kfree_skb_any(lp->deferred_skb);
		lp->deferred_skb = NULL;
		lp->stats.tx_errors++;
	}

	/*
	 * XXgEthernet_Start returns an error when: if configured for
	 * scatter-gather DMA and a descriptor list has not yet been created
	 * for the send or receive channel, or if no receive buffer descriptors
	 * have been initialized. Those are not happening. so ignore the returned
	 * result checking.
	 */
	_XXgEthernet_Start(&lp->Emac);

	/* We're all ready to go.  Start the queue in case it was stopped. */
	netif_wake_queue(dev);
}

#ifdef	MDIO_CHANGES
/*
 * The PHY registers read here should be standard registers in all PHY chips
 */
static int get_phy_status(struct net_device *dev, DUPLEX * duplex, int *linkup)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 28)
	struct net_local *lp = netdev_priv(dev);
#else	
	struct net_local *lp = (struct net_local *) dev->priv;	
#endif	

	u16 reg;

	*duplex = FULL_DUPLEX;

	_XXgEthernet_PhyRead(&lp->Emac, lp->xgmii_addr, XXGE_MDIO_REGISTER_ADDRESS, &reg);
#ifdef MDIO_CHANGES
	*linkup = reg & XXGE_MDIO_PHY_LINK_UP_MASK;
#else
//	 Forced this to 1 when there is no PHY
	*linkup = 1;
#endif

	return 0;
}
#endif

/*
 * This routine is used for two purposes.  The first is to keep the
 * EMAC's duplex setting in sync with the PHY's.  The second is to keep
 * the system appraised of the state of the link.  Note that this driver
 * does not configure the PHY.  Either the PHY should be configured for
 * auto-negotiation or it should be handled by something like mii-tool. */
static void poll_gmii(unsigned long data)
{
#ifdef	MDIO_CHANGES
	struct net_device *dev;
	struct net_local *lp;
	DUPLEX phy_duplex;
	int phy_carrier;
	int netif_carrier;

	dev = (struct net_device *) data;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 28) 
	lp = netdev_priv(dev);
#else	
	lp = (struct net_local *) dev->priv;	
#endif	

	

/* First, find out what's going on with the PHY. */
    log_verbose(KERN_ERR "poll_gmii\n");
	if (get_phy_status(dev, &phy_duplex, &phy_carrier)) {
		log_normal(KERN_ERR "%s: XXgEthernet: terminating link monitoring.\n",
		       dev->name);
		return;
	}
	netif_carrier = netif_carrier_ok(dev) != 0;
	if (phy_carrier != netif_carrier) {
		if (phy_carrier) {
			log_normal(KERN_INFO
			       "%s: XXgEthernet: PHY Link carrier restored.\n",
			       dev->name);
			netif_carrier_on(dev);
/*!!            set_mac_speed(lp);	*/
		}
		else {
			log_normal(KERN_INFO "%s: XXgEthernet: PHY Link carrier lost.\n",
			       dev->name);
			netif_carrier_off(dev);
		}
	}

	/* Set up the timer so we'll get called again in 2 seconds. */
	lp->phy_timer.expires = jiffies + 2 * HZ;
	add_timer(&lp->phy_timer);
#endif
}


#ifdef DEBUG_VERBOSE
static void read_xgemac(unsigned int IoAddrTemac)
{
    printk("RCW0 = 0x%x\t", XXgEthernet_ReadReg(IoAddrTemac,XXGE_RCW0_OFFSET));
    printk("RCW1 = 0x%x\t", XXgEthernet_ReadReg(IoAddrTemac,XXGE_RCW1_OFFSET));
    printk("TC   = 0x%x\t", XXgEthernet_ReadReg(IoAddrTemac,XXGE_TC_OFFSET));
    printk("CAP  = 0x%x\t", XXgEthernet_ReadReg(IoAddrTemac,XXGE_CAP_OFFSET));
    printk("MC0  = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_MDIO_CFG0_OFFSET));
    printk("MC1  = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_MDIO_CFG1_OFFSET));
    printk("MTX  = 0x%x\t", XXgEthernet_ReadReg(IoAddrTemac,XXGE_MDIO_TX_DATA_OFFSET));
    printk("MRX  = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_MDIO_RX_DATA_OFFSET));
        //-Read Stats
    printk("RcvdBytesLower = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_RXBL_OFFSET));
    printk("RcvdBytesUpper = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_RXBU_OFFSET));
    printk("SentBytesLower = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_TXBL_OFFSET));
    printk("SentBytesUpper = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_TXBU_OFFSET));
    printk("FCS ErrorLower = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_RXFCSERL_OFFSET));
    printk("FCS ErrorUpper = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_RXFCSERU_OFFSET));
    printk("L/T ErrorLower = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_RXLTERL_OFFSET));
    printk("L/T ErrorUpper = 0x%x\n", XXgEthernet_ReadReg(IoAddrTemac,XXGE_RXLTERU_OFFSET));
}
#endif



/* Gets called when ifconfig opens the interface */
static int xenet_open(struct net_device *dev)
{
    struct net_local *lp;
	u32 Options;

    log_normal(KERN_INFO "calling xenet_open\n");

	/*
	 * Just to be safe, stop TX queue and the device first.  If the device is
	 * already stopped, an error will be returned.  In this case, we don't
	 * really care.
	 */
	netif_stop_queue(dev);

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 28)
    lp = netdev_priv(dev);
#else		
    lp = (struct net_local *) dev->priv;	
#endif	

	_XXgEthernet_Stop(&lp->Emac);
	/* Set the MAC address each time opened. */
	if (_XXgEthernet_SetMacAddress(&lp->Emac, dev->dev_addr) != XST_SUCCESS) {
		printk(KERN_ERR "%s: xgbeth_axi: could not set MAC address.\n",
		       dev->name);
		return -EIO;
	}

	/*
	 * If the device is not configured for polled mode, connect to the
	 * interrupt controller and enable interrupts.  Currently, there
	 * isn't any code to set polled mode, so this check is probably
	 * superfluous.
	 */
	Options = XXgEthernet_GetOptions(&lp->Emac);
	Options |= XXGE_FLOW_CONTROL_OPTION;
#ifdef ENABLE_JUMBO    
	Options |= XXGE_JUMBO_OPTION;
#endif    
	Options |= XXGE_TRANSMITTER_ENABLE_OPTION;
	Options |= XXGE_RECEIVER_ENABLE_OPTION;
#if XXGE_AUTOSTRIPPING
	Options |= XXGE_FCS_STRIP_OPTION;
#endif

	(int) _XXgEthernet_SetOptions(&lp->Emac, Options);
	Options = XXgEthernet_GetOptions(&lp->Emac);
	log_normal(KERN_INFO "%s: XXgEthernet: Options: 0x%x\n", dev->name, Options);
	/* give the system enough time to establish a link */
	mdelay(2000);

    /* Start TEMAC device */
    _XXgEthernet_Start(&lp->Emac);

	/* We're ready to go. */
	netif_start_queue(dev);
	/* Set up the PHY monitoring timer. */
	lp->phy_timer.expires = jiffies + 2 * HZ;
	lp->phy_timer.data = (unsigned long) dev;
	lp->phy_timer.function = &poll_gmii;
	init_timer(&lp->phy_timer);
	add_timer(&lp->phy_timer);

	INIT_LIST_HEAD(&sentQueue);
	INIT_LIST_HEAD(&receivedQueue);

	spin_lock_init(&sentQueueSpin);
	spin_lock_init(&receivedQueueSpin);


	return 0;
}

static int xenet_close(struct net_device *dev)
{
	struct net_local *lp;

    log_normal(KERN_INFO "xenet_close:\n");

       #if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 28)
       	    lp = netdev_priv(dev);
       #else
       	    lp = (struct net_local *) dev->priv;	
       #endif	
				
	/* Shut down the PHY monitoring timer. */
	del_timer_sync(&lp->phy_timer);
	/* Stop Send queue */
	netif_stop_queue(dev);
	/* Now we could stop the device */
	_XXgEthernet_Stop(&lp->Emac);

    return 0;
}

static struct net_device_stats *xenet_get_stats(struct net_device *dev)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 28)
    struct net_local *lp = netdev_priv(dev);
#else    		
    struct net_local *lp = (struct net_local *) dev->priv;	
#endif	


    log_normal(KERN_INFO "xenet_get_stats: \n");

    return &(lp->stats);
}

static int xenet_change_mtu(struct net_device *dev, int new_mtu)
{
        u32 SetMtu=0; 
#ifdef CONFIG_XILINX_GIGE_VLAN
	int head_size = XXGE_HDR_VLAN_SIZE;
#else
	int head_size = XXGE_HDR_SIZE;
#endif

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 28)
    struct net_local *lp = netdev_priv(dev);
#else			
    struct net_local *lp = (struct net_local *) dev->priv;	
#endif	


	int max_frame = new_mtu + head_size + XXGE_TRL_SIZE;
	int min_frame = 1 + head_size + XXGE_TRL_SIZE;

    log_verbose(KERN_INFO "xenet_change_mtu:\n");

	if ((max_frame < min_frame) || (max_frame > lp->max_frame_size))
		return -EINVAL;

    dev->mtu = new_mtu;	/* change mtu in net_device structure */
	//- XGEMAC provides MTU configuration registers but Jumbo bit takes precendence over them
//    SetMtu = lp->max_frame_size;
//    SetMtu = SetMtu | XXGE_RMTU_FI_MASK ;

//    XXgEthernet_WriteReg((lp->Emac.Config.BaseAddress),XXGE_TMTU_OFFSET, SetMtu);
//    XXgEthernet_WriteReg((lp->Emac.Config.BaseAddress),XXGE_RMTU_OFFSET, SetMtu);

    return 0;
}

static int xenet_set_mac_address(struct net_device *dev, void * ptr)
{

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 28)
    struct net_local *lp = netdev_priv(dev);
#else		
    struct net_local *lp = (struct net_local *) dev->priv;	
#endif	

	struct sockaddr *addr = ptr;

	if (netif_running(dev))
    {
        log_normal(KERN_INFO "set_mac_address: Interface should be down\n");
		return -EBUSY;
    }

    if (!is_valid_ether_addr(addr->sa_data))
    {
        log_normal(KERN_INFO "set_mac_address: Invalid Ethernet address\n");
        return -EADDRNOTAVAIL;
    }

    memcpy(dev->dev_addr, addr->sa_data, dev->addr_len);

#ifdef DEBUG_VERBOSE
    {
        int i;
        log_verbose(KERN_INFO "Setting MAC address: ");
        for(i=0; i<6; i++)
            printk("%x ", dev->dev_addr[i]);
        printk("\n");
    }
#endif

	if (_XXgEthernet_SetMacAddress(&lp->Emac, dev->dev_addr) != XST_SUCCESS) {
		printk(KERN_ERR "xgbeth_axi: could not set MAC address.\n");
		return -EIO;
	}

    return 0;
}


#ifdef DEBUG_VERBOSE
void disp_frag(unsigned char * addr, u32 len)
{
	int i;

	for(i=0; i<len; i++)
	{
		printk("%02x ", addr[i]);
		if(!((i+1)%4))
			printk(", ");
		if(!((i+1)%16))
			printk("\n");
	}
	printk("\n");
}
#endif

#ifdef DEBUG_VERBOSE
static void read_skb_info(struct sk_buff *skb)
{
    printk("Reading skb %x\n", (u32) skb);
    //printk("Transport layer header %x\n", (u32)(skb->transport_header));
    //printk("Network layer header %x\n", (u32)(skb->network_header));
    //printk("MAC layer header %x\n", (u32)(skb->mac_header));
    printk("Actual data length %d\n", (u32)(skb->len));
    printk("Data length %d\n", (u32)(skb->data_len));
    printk("Link layer header length %d\n", (u32)(skb->mac_len));
    printk("csum field %x\n", (u32)(skb->csum));
    //printk("csum_start field %x\n", (u32)(skb->csum_start));
    //printk("csum_offset field %x\n", (u32)(skb->csum_offset));
    printk("Packet type %x\n", (u32)(skb->pkt_type));
    printk("ip_summed %d\n", (u32)(skb->ip_summed));
    printk("Protocol %x\n", (u32)(skb->protocol));
    printk("Truesize %d\n", (u32)(skb->truesize));
    printk("Buffer head ptr %x\n", (u32)(skb->head));
    printk("Buffer data ptr %x\n", (u32)(skb->data));
    printk("Buffer tail ptr %x\n", (u32)(skb->tail));
    printk("Buffer end pr %x\n", (u32)(skb->end));
}
#endif

/*
 * xenet_Send_internal is an internal use, send routine.
 * Any locks that need to be acquired, should be acquired
 * prior to calling this routine.
 */
static int xenet_Send_internal(struct sk_buff *skb, struct net_device *dev)
{
	struct net_local *lp;
	int result;
	int total_frags;
	size_t len;
	skb_frag_t *frag;
    void * virt_addr;
    int i;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 28)
    lp = netdev_priv(dev);
#else	    	
    lp = (struct net_local *) dev->priv;	
#endif    

    if(lp->DriverState != READY) return XST_FAILURE;
    log_verbose(KERN_INFO "Came in with skb %x skb->data %x\n", (u32) skb, (u32) skb->data);
#ifdef DEBUG_VERBOSE
    read_xgemac(lp->Emac.Config.BaseAddress);
#endif

	/* get skb_shinfo(skb)->nr_frags + 1 buffer descriptors */
	total_frags = skb_shinfo(skb)->nr_frags + 1;
    log_verbose(KERN_INFO "Sending %d fragments\n", total_frags);

    /* Update stats */
    if (lp->max_frags_in_a_packet < total_frags) {
        lp->max_frags_in_a_packet = total_frags;
    }
    lp->stats.tx_packets++;

    /* First, send the first fragment */
    len = skb_headlen(skb);
    lp->stats.tx_bytes += skb->len;

    Pkt[0].pktBuf = skb->data;
    Pkt[0].bufInfo = (unsigned char *)skb;
    Pkt[0].size = len;
    Pkt[0].flags = PKT_SOP;
    Pkt[0].userInfo = skb->len;     // Required for packet FIFO 

#ifdef DEBUG_VERBOSE
    read_skb_info(skb);
#endif
    log_normal("TX pkt csum field contains %02x %02x\n", 
                (u8)(skb->data[0x32]), (u8)(skb->data[0x33]));

    
#ifdef DEBUG_VERBOSE
    log_verbose("TX frag 0 pkt len is %d, flags %x\n", Pkt[0].size, Pkt[0].flags);
    log_verbose(KERN_INFO "Fragment 0: len is %d, buf is %x\n", 
                                            len, (u32) (skb->data));
    disp_frag(skb->data, len);
#endif

    if(total_frags == 1) 
    {
        Pkt[0].flags |= PKT_EOP;
        result = DmaSendPkt(lp->TxHandle, Pkt, 1);
        if(result)
            lp->tx_pkts += 1;
        if(!result)
        {
            /* Should stop the queue and defer skb sending. */
            if(!netif_queue_stopped(dev))
                netif_stop_queue(dev);
            //lp->deferred_skb = skb;
            return XST_FAILURE;
        }
    }
    else
    {
        Pkt[0].flags |= PKT_ALL;
        frag = &skb_shinfo(skb)->frags[0];
        i = 1;                      // First iteration, skip the first fragment.
        while(total_frags)
        {
            int max;

            max = (total_frags >= MAX_SKB_FRAGS) ? MAX_SKB_FRAGS : total_frags;
            for(; i<max; i++, frag++)
            {
#if LINUX_VERSION_CODE <= KERNEL_VERSION(3, 1, 0)
                virt_addr =
                    (void *) page_address(frag->page) + frag->page_offset;
#else
                virt_addr =
                    (void *) page_address(skb_frag_page(frag)) + frag->page_offset;
#endif


		log_verbose("packet length is %d\n", skb->len);
		Pkt[i].pktBuf = virt_addr;
		Pkt[i].bufInfo = NULL;
		Pkt[i].size = frag->size;
		Pkt[i].userInfo = skb->len;     // Required for packet FIFO
		log_verbose("userInfo is %llx\n", Pkt[i].userInfo);
		Pkt[i].flags = PKT_ALL;
	    }

            if(total_frags == max)
                Pkt[i - 1].flags = PKT_EOP; 

            result = DmaSendPkt(lp->TxHandle, Pkt, i);
            if(result)
                lp->tx_pkts += result;

            if(result != i)
            {
                /* Should stop the queue and defer skb sending. */
                if(!netif_queue_stopped(dev))
                    netif_stop_queue(dev);
                //lp->deferred_skb = skb;
                return XST_FAILURE;
            }
            i = 0;              // Prepare for next iteration.
            total_frags -= max;
        }
    }

	dev->trans_start = jiffies;

	return XST_SUCCESS;
}

