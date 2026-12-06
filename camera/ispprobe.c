// SPDX-License-Identifier: GPL-2.0-only
#include <linux/module.h>
#include <linux/io.h>
#include <linux/delay.h>
#include <linux/firmware.h>
#include <linux/platform_device.h>
#include <linux/dma-mapping.h>
#include <linux/slab.h>
#include <linux/iopoll.h>
#include <linux/bitfield.h>
#include <linux/fs.h>
#include <linux/vmalloc.h>
#include <linux/power_supply.h>
#include <linux/thermal.h>

#define PMGR_BASE 0x232000000ULL
#define PMGR_SIZE 0x90000
#define ISP_BASE  0x20f000000ULL

static int step = 1;
module_param(step, int, 0444);
static int keep;
module_param(keep, int, 0444);
static int rtmux_on;
module_param(rtmux_on, int, 0444);
static int wait_ms = 2000;
module_param(wait_ms, int, 0444);
static int reflector = 1;
module_param(reflector, int, 0444);
static int pfdart;
module_param(pfdart, int, 0444);
static int fwbuf = 0xb00000;
module_param(fwbuf, int, 0444);
static int platform = 0xa0;
module_param(platform, int, 0444);
static int periph = 1;
module_param(periph, int, 0444);
static int sens = 1;
module_param(sens, int, 0444);
static int cam;
module_param(cam, int, 0444);
static int preset = -1;
module_param(preset, int, 0444);
static int cfgsz = 0xdc;
module_param(cfgsz, int, 0444);
static int stream_ms = 8000;
module_param(stream_ms, int, 0444);
static int save_at = 20;
module_param(save_at, int, 0444);
static int v4l2;
module_param(v4l2, int, 0444);
static int idle_off = 1;
module_param(idle_off, int, 0444);
static int fps_min = 24, fps_max = 30;
module_param(fps_min, int, 0644);
module_param(fps_max, int, 0644);
static bool vcam_ok, vprep_ok, isp_live;
static u8 *vstage;
static int vframe_ready, vstreaming;
static int lpdp = -1;
static int startmask = 1;
static int extramask;
module_param(extramask, int, 0644);
static int pmubase = 1;
static int dsid = 1;
module_param(dsid, int, 0444);
#define DSID_IOVA	0x0ff04000u
module_param(pmubase, int, 0444);
#define PMU_PA		0x232084000ULL
#define PMU_IOVA	0x0ff00000u
module_param(startmask, int, 0444);
static int p5a0 = 1;
module_param(p5a0, int, 0444);
module_param(lpdp, int, 0444);
static int lpdp1 = -1;
static int pixfreq = -1;
static int ispclk = -1;
module_param(ispclk, int, 0444);
module_param(pixfreq, int, 0444);
module_param(lpdp1, int, 0444);
static char *fwname = "isp-t8015.bin";
module_param(fwname, charp, 0444);

struct pd { const char *name; u32 off; };
static const struct pd pds[] = {
	{ "rtmux", 0x802b0 }, { "isp_sys", 0x80350 },
	{ "isp_rsts0", 0x84000 }, { "isp_rsts1", 0x84008 }, { "isp_vis", 0x84010 },
	{ "isp_be", 0x84018 }, { "isp_pearl", 0x84020 }, { "dprx", 0x84028 },
	{ "isp_cnv", 0x84030 }, { "ispsens0", 0x80130 }, { "ispsens1", 0x80138 },
	{ "ispsens2", 0x80140 },
};
static bool turned_on[ARRAY_SIZE(pds)];
static u32 orig[ARRAY_SIZE(pds)];
static void __iomem *pmgr;

#define CPU_FWBASE	0x2000008
#define CPU_WIN		0x2000010
#define CPU_CTRL	0x2000044
#define ISP_VER		0x3000000
#define ISP_GPIO(n)	(0x32a8100 + 4 * (n))
#define ISP_MBOX	0x3298100
#define ISP_MAGIC_WAKE	0x8042006
#define ISP_MAGIC_ARGS	0xf7fbdff9
#define IPC_IOVA	0xb00000
#define IPC_SIZE	0x1c000
#define HEAP_IOVA	0x1000000
#define ARGS_SIZE	0xa8
#define MSG_SIZE	0x40
#define DESC_SIZE	0x100
#define ISP_MBOX_EN	0x3298104
#define ISP_DOORBELL	0x32a8500
#define ISP_MBOX_ACK	0x32a850c
#define SM_IOVA		0x4800000
#define SM_MAX		64
#define CMD_SIZE	0x400

#define DART0_PA	0x212288000ULL
#define SMMU_PA		0x21228c000ULL
#define DART1_PA	0x212290000ULL
#define DART_STREAM_CMD		0x20
#define DART_STREAM_CMD_INVAL	0x1002
#define DART_STREAM_PENDING	GENMASK(31, 12)
#define DART_STREAM_BUSY	BIT(3)
#define DART_STREAM_SELECT	0x34
#define DART_ERROR		0x40
#define DART_ERROR_ADDR		0x50
#define DART_ERROR_ADDR_HI	0x54
#define DART_DIAG		0x60
#define DART_REFLECT		0x64
#define DART_FETCH		0x68
#define DART_TCR(s)		(0x100 + 4 * (s))
#define DART_TTBR(s, i)		(0x200 + 0x10 * (s) + 4 * (i))
#define DART_TTBR_VALID		BIT(31)
#define DART_PTE_VALID		0x3
#define DART_PTE_PA		GENMASK_ULL(35, 12)
#define REFLECT_PA		0x233ffc000ULL
#define DART_FETCH_IOS		0x000e0303
#define DART_DIAG_IOS		0x80000100
#define NSID			4

#define FW_TEXT_OFF	0x4000
#define FW_TEXT_SIZE	0x828000
#define FW_DATA_OFF	0x82c000
#define FW_DATA_FSIZE	0x5c000
#define FW_DATA_VSIZE	0x7c000
#define FW_SPAN		(FW_TEXT_SIZE + FW_DATA_VSIZE)

static struct platform_device *pdev;
static struct device *dev;
static char *setfile;
module_param(setfile, charp, 0644);
static int setfile_size;
module_param(setfile_size, int, 0644);
static int sbs;
module_param(sbs, int, 0644);
#define SF_IOVA 0x0ff10000
#define SF_MAX 0xc000
static void *sf_buf;
static dma_addr_t sf_dma;
static int sf_mapped;

static void __iomem *isp;
static void __iomem *dart[2];
static void __iomem *smmu;
static u64 *l1; static dma_addr_t l1_dma;
static u64 *l2[512]; static dma_addr_t l2_dma[512];
static struct page **fwpages; static dma_addr_t *fwdma; static int nfw;
static void *ipc; static dma_addr_t ipc_dma; static u32 pool_used;
static struct page **hpages; static dma_addr_t *hdma; static int nheap;
struct chan { char name[65]; u32 type, src, num, iova, idx; };
struct surf { u32 iova, size, tag; int n, busy; struct page **pg; dma_addr_t *dma; };
static struct surf sms[SM_MAX]; static int nsm; static u32 sm_next = SM_IOVA;
static int cmd_off; static int term_lines;
static struct chan chans[32]; static u32 nch;
#define PIN_PA		0x233100000ULL
static void __iomem *pins;
static const struct { const char *name; u32 pin; int kind; } spins[] = {
	{ "anselpmu_reset", 0xcf, 0 },
	{ "sensor_reset0", 0xc6, 1 }, { "sensor_reset1", 0xca, 1 }, { "sensor_reset2", 0xb9, 1 },
	{ "sensor_reset3", 0xba, 1 }, { "sensor_reset4", 0xbb, 1 },
	{ "sensor_extclk", 0xc7, 2 }, { "sensor_extclk2", 0xcb, 2 }, { "sensor_extclk3", 0xcd, 2 },
};
static u32 pin_old[ARRAY_SIZE(spins)]; static bool pin_saved; static bool isp_regs_set;
static bool cpu_started;
static u32 old_tcr[2][NSID], old_reflect[2], old_diag[2], old_fetch[2];
static int smmu_en = 1;
module_param(smmu_en, int, 0444);
static u32 smmu_old[4];
static bool smmu_set;

static int pd_on(int i)
{
	u32 v = readl(pmgr + pds[i].off);
	int t;

	orig[i] = v;
	pr_info("ispprobe: %-9s +0x%05x = 0x%08x\n", pds[i].name, pds[i].off, v);
	if (((v >> 4) & 0xf) == 0xf)
		return 0;
	if ((v & BIT(28)) && (v & 0xf) == 0xf)
		return 0;
	writel((v & ~0xfu) | 0xf, pmgr + pds[i].off);
	turned_on[i] = true;
	for (t = 0; t < 100; t++) {
		v = readl(pmgr + pds[i].off);
		if (((v >> 4) & 0xf) == 0xf)
			return 0;
		mdelay(1);
	}
	pr_err("ispprobe: %-9s did not turn on: 0x%08x\n", pds[i].name, v);
	return -ETIMEDOUT;
}

static void pd_restore(void)
{
	int i;

	for (i = ARRAY_SIZE(pds) - 1; i >= 0; i--) {
		u32 v;

		if (!turned_on[i])
			continue;
		v = readl(pmgr + pds[i].off);
		writel((v & ~0xfu) | (orig[i] & 0xf), pmgr + pds[i].off);
		mdelay(1);
		turned_on[i] = false;
	}
	pr_info("ispprobe: power restored\n");
}

static inline u32 ird(u32 off) { return readl(isp + off); }
static inline void iwr(u32 off, u32 v) { writel(v, isp + off); }

static void dart_log(const char *when)
{
	int d;

	for (d = 0; d < 2; d++) {
		if (!dart[d])
			continue;
		pr_info("ispprobe: dart%d %s: cmd %08x sel %08x err %08x addr %08x:%08x diag %08x refl %08x fetch %08x tcr0 %08x ttbr0 %08x\n",
			d, when, readl(dart[d] + DART_STREAM_CMD), readl(dart[d] + DART_STREAM_SELECT),
			readl(dart[d] + DART_ERROR), readl(dart[d] + DART_ERROR_ADDR_HI),
			readl(dart[d] + DART_ERROR_ADDR), readl(dart[d] + DART_DIAG),
			readl(dart[d] + DART_REFLECT), readl(dart[d] + DART_FETCH),
			readl(dart[d] + DART_TCR(0)), readl(dart[d] + DART_TTBR(0, 0)));
	}
	pr_info("ispprobe: smmu %s: %08x %08x %08x %08x %08x %08x %08x %08x\n", when,
		readl(smmu + 0x0), readl(smmu + 0x4), readl(smmu + 0x8), readl(smmu + 0xc),
		readl(smmu + 0x10), readl(smmu + 0x1c), readl(smmu + 0x24), readl(smmu + 0x2c));
}

static bool dart_fault(void)
{
	bool f = false;
	int d;

	if (smmu) {
		u32 e = readl(smmu + 0x10);

		if (e & BIT(31)) {
			pr_err("ispprobe: SMMU fault 0x%08x axi %08x %08x addr 0x%08x\n", e,
			       readl(smmu + 0x14), readl(smmu + 0x18), readl(smmu + 0x1c));
			writel(e & 0x0c00006c, smmu + 0x10);
			f = true;
		}
	}

	for (d = 0; d < 2; d++) {
		u32 e;

		if (!dart[d])
			continue;
		e = readl(dart[d] + DART_ERROR);
		if (e & BIT(31)) {
			pr_err("ispprobe: DART%d fault 0x%08x addr 0x%08x:%08x\n", d, e,
			       readl(dart[d] + DART_ERROR_ADDR_HI), readl(dart[d] + DART_ERROR_ADDR));
			writel(e, dart[d] + DART_ERROR);
			f = true;
		}
	}
	return f;
}

static void dart_flush(void)
{
	int d;
	u32 v;

	dma_wmb();
	for (d = 0; d < 2; d++) {
		if (!dart[d] || (d == 1 && !pfdart))
			continue;
		writel((1 << NSID) - 1, dart[d] + DART_STREAM_SELECT);
		writel(DART_STREAM_CMD_INVAL, dart[d] + DART_STREAM_CMD);
		if (readl_poll_timeout_atomic(dart[d] + DART_STREAM_CMD, v,
					      !(v & DART_STREAM_PENDING) || !(v & DART_STREAM_BUSY),
					      1, 1000))
			pr_err("ispprobe: dart%d flush timeout 0x%08x\n", d, v);
	}
}

static int dart_map4k(u32 iova, u64 pa)
{
	unsigned int i1 = (iova >> 21) & 511, i2 = (iova >> 12) & 511;

	if (!l2[i1]) {
		l2[i1] = dma_alloc_coherent(dev, SZ_4K, &l2_dma[i1], GFP_KERNEL);
		if (!l2[i1])
			return -ENOMEM;
		dma_wmb();
		l1[i1] = (l2_dma[i1] & DART_PTE_PA) | DART_PTE_VALID;
	}
	l2[i1][i2] = (pa & DART_PTE_PA) | DART_PTE_VALID;
	return 0;
}

static int dart_init(void)
{
	int d, i;

	l1 = dma_alloc_coherent(dev, SZ_4K, &l1_dma, GFP_KERNEL);
	if (!l1)
		return -ENOMEM;
	if (l1_dma >= BIT_ULL(36))
		return -EIO;
	dart_log("before");
	for (d = 0; d < 2; d++) {
		if (!dart[d] || (d == 1 && !pfdart))
			continue;
		for (i = 0; i < NSID; i++) {
			old_tcr[d][i] = readl(dart[d] + DART_TCR(i));
			writel(0, dart[d] + DART_TCR(i));
		}
		old_reflect[d] = readl(dart[d] + DART_REFLECT);
		old_diag[d] = readl(dart[d] + DART_DIAG);
		old_fetch[d] = readl(dart[d] + DART_FETCH);
		if (reflector)
			writel((u32)(REFLECT_PA >> 12), dart[d] + DART_REFLECT);
		writel(DART_DIAG_IOS, dart[d] + DART_DIAG);
		writel(DART_FETCH_IOS, dart[d] + DART_FETCH);
		writel(readl(dart[d] + DART_ERROR), dart[d] + DART_ERROR);
		for (i = 0; i < NSID; i++) {
			writel(DART_TTBR_VALID | (u32)(l1_dma >> 12), dart[d] + DART_TTBR(i, 0));
			writel(0, dart[d] + DART_TTBR(i, 1));
			writel(0, dart[d] + DART_TTBR(i, 2));
			writel(0, dart[d] + DART_TTBR(i, 3));
		}
	}
	return 0;
}

static void dart_enable(void)
{
	int d, i;

	dart_flush();
	for (d = 0; d < 2; d++)
		if (dart[d] && (d == 0 || pfdart))
			for (i = 0; i < NSID; i++)
				writel(0x80, dart[d] + DART_TCR(i));
	dart_flush();
	if (smmu_en && smmu) {
		u32 v;

		smmu_old[0] = readl(smmu + 0x0c);
		smmu_old[1] = readl(smmu + 0x20);
		smmu_old[2] = readl(smmu + 0x24);
		smmu_old[3] = readl(smmu + 0x2c);
		smmu_set = true;
		writel(0, smmu + 0x20);
		writel(0, smmu + 0x2c);
		if (reflector)
			writel((u32)(REFLECT_PA >> 12), smmu + 0x24);
		writel(readl(smmu + 0x10), smmu + 0x10);
		writel(smmu_old[0] | 0x80808080u, smmu + 0x0c);
		v = readl(smmu + 0x0c);
		pr_info("ispprobe: smmu_en: 0x%08x -> 0x%08x%s\n", smmu_old[0], v,
			(v & 0x80808080u) == 0x80808080u ? "" : " (bits did not stick)");
	}
	dart_log("after");
}

static void dart_fini(void)
{
	int d, i;

	if (!l1)
		return;
	dart_fault();
	if (smmu_set && smmu) {
		writel(smmu_old[0], smmu + 0x0c);
		writel(smmu_old[1], smmu + 0x20);
		writel(smmu_old[2], smmu + 0x24);
		writel(smmu_old[3], smmu + 0x2c);
		smmu_set = false;
	}
	for (d = 0; d < 2; d++) {
		if (!dart[d] || (d == 1 && !pfdart))
			continue;
		for (i = 0; i < NSID; i++) {
			writel(old_tcr[d][i], dart[d] + DART_TCR(i));
			writel(0, dart[d] + DART_TTBR(i, 0));
		}
		writel(old_reflect[d], dart[d] + DART_REFLECT);
		writel(old_diag[d], dart[d] + DART_DIAG);
		writel(old_fetch[d], dart[d] + DART_FETCH);
	}
	dart_flush();
}

static const struct firmware *fw_keep;

static int fw_load(void)
{
	const struct firmware *fw;
	int ret = 0, i;

	if (!fw_keep) {
		ret = request_firmware(&fw_keep, fwname, dev);
		if (ret) {
			pr_err("ispprobe: request_firmware(%s) = %d\n", fwname, ret);
			fw_keep = NULL;
			return ret;
		}
	}
	fw = fw_keep;
	if (fw->size < FW_DATA_OFF + FW_DATA_FSIZE || *(u32 *)fw->data != 0xfeedfacf) {
		pr_err("ispprobe: bad fw size 0x%zx magic 0x%08x\n", fw->size, *(u32 *)fw->data);

		return -EINVAL;
	}
	nfw = DIV_ROUND_UP(max_t(u32, fwbuf, FW_SPAN), PAGE_SIZE);
	fwpages = kcalloc(nfw, sizeof(*fwpages), GFP_KERNEL);
	fwdma = kcalloc(nfw, sizeof(*fwdma), GFP_KERNEL);
	if (!fwpages || !fwdma) {

		return -ENOMEM;
	}
	for (i = 0; i < nfw; i++) {
		u32 iova = i * PAGE_SIZE, k;
		u8 *va;

		fwpages[i] = alloc_page(GFP_KERNEL | __GFP_ZERO);
		if (!fwpages[i]) {
			ret = -ENOMEM;
			break;
		}
		va = page_address(fwpages[i]);
		for (k = 0; k < PAGE_SIZE; k += 4) {
			u32 a = iova + k, src;

			if (a < FW_TEXT_SIZE)
				src = FW_TEXT_OFF + a;
			else if (a - FW_TEXT_SIZE < FW_DATA_FSIZE)
				src = FW_DATA_OFF + (a - FW_TEXT_SIZE);
			else
				continue;
			*(u32 *)(va + k) = *(const u32 *)(fw->data + src);
		}
		fwdma[i] = dma_map_page(dev, fwpages[i], 0, PAGE_SIZE, DMA_BIDIRECTIONAL);
		if (dma_mapping_error(dev, fwdma[i]) || fwdma[i] >= BIT_ULL(36)) {
			fwdma[i] = 0;
			ret = -EIO;
			break;
		}
		for (k = 0; k < PAGE_SIZE; k += SZ_4K) {
			ret = dart_map4k(iova + k, fwdma[i] + k);
			if (ret)
				break;
		}
		if (ret)
			break;
	}

	if (!ret)
		pr_info("ispprobe: fw mapped: %d pages, iova 0..0x%x, word0 0x%08x, page0 pa %pad\n",
			nfw, nfw * (u32)PAGE_SIZE, *(u32 *)page_address(fwpages[0]), &fwdma[0]);
	return ret;
}

static void fw_free(void)
{
	int i;

	for (i = 0; fwpages && i < nfw; i++) {
		if (!fwpages[i])
			continue;
		if (fwdma && fwdma[i])
			dma_unmap_page(dev, fwdma[i], PAGE_SIZE, DMA_BIDIRECTIONAL);
		__free_page(fwpages[i]);
	}
	kfree(fwpages);
	kfree(fwdma);
	fwpages = NULL;
	fwdma = NULL;
	for (i = 0; i < 512; i++)
		if (l2[i]) {
			dma_free_coherent(dev, SZ_4K, l2[i], l2_dma[i]);
			l2[i] = NULL;
		}
	if (l1)
		dma_free_coherent(dev, SZ_4K, l1, l1_dma);
	l1 = NULL;
}

static void gpio_log(const char *when)
{
	pr_info("ispprobe: gpio %s: %08x %08x %08x %08x %08x %08x %08x %08x ctrl %08x mbox %08x %08x\n",
		when, ird(ISP_GPIO(0)), ird(ISP_GPIO(1)), ird(ISP_GPIO(2)), ird(ISP_GPIO(3)),
		ird(ISP_GPIO(4)), ird(ISP_GPIO(5)), ird(ISP_GPIO(6)), ird(ISP_GPIO(7)),
		ird(CPU_CTRL), ird(ISP_MBOX), ird(ISP_MBOX + 4));
}

static int pool_alloc(u32 size)
{
	u32 off = pool_used;

	size = ALIGN(size, 64);
	if (off + size > IPC_SIZE)
		return -1;
	pool_used += size;
	return off;
}

static int iova_page(u32 iova, struct page **pg, dma_addr_t *da)
{
	u32 i = iova / PAGE_SIZE;

	if (fwpages && i < nfw) {
		*pg = fwpages[i];
		*da = fwdma[i];
		return 0;
	}
	if (hpages && iova >= HEAP_IOVA && (iova - HEAP_IOVA) / PAGE_SIZE < nheap) {
		i = (iova - HEAP_IOVA) / PAGE_SIZE;
		*pg = hpages[i];
		*da = hdma[i];
		return 0;
	}
	for (i = 0; i < nsm; i++) {
		struct surf *sf = &sms[i];

		if (iova >= sf->iova && iova - sf->iova < sf->n * PAGE_SIZE) {
			u32 k = (iova - sf->iova) / PAGE_SIZE;

			*pg = sf->pg[k];
			*da = sf->dma[k];
			return 0;
		}
	}
	return -EFAULT;
}

static int iova_rw(u32 iova, void *buf, u32 len, bool wr)
{
	u8 *b = buf;

	while (len) {
		u32 o = iova & (PAGE_SIZE - 1), n = min_t(u32, len, PAGE_SIZE - o);
		struct page *pg;
		dma_addr_t da;

		if (ipc && iova >= IPC_IOVA && iova + n <= IPC_IOVA + IPC_SIZE) {
			if (wr)
				memcpy(ipc + iova - IPC_IOVA, b, n);
			else
				memcpy(b, ipc + iova - IPC_IOVA, n);
		} else {
			if (iova_page(iova, &pg, &da))
				return -EFAULT;
			dma_sync_single_for_cpu(dev, da, PAGE_SIZE, DMA_BIDIRECTIONAL);
			if (wr) {
				memcpy(page_address(pg) + o, b, n);
				dma_sync_single_for_device(dev, da, PAGE_SIZE, DMA_BIDIRECTIONAL);
			} else {
				memcpy(b, page_address(pg) + o, n);
			}
		}
		iova += n;
		b += n;
		len -= n;
	}
	return 0;
}

static int heap_alloc(u32 size)
{
	int i, k, ret = 0;

	nheap = DIV_ROUND_UP(size, PAGE_SIZE);
	hpages = kvcalloc(nheap, sizeof(*hpages), GFP_KERNEL);
	hdma = kvcalloc(nheap, sizeof(*hdma), GFP_KERNEL);
	if (!hpages || !hdma)
		return -ENOMEM;
	for (i = 0; i < nheap; i++) {
		hpages[i] = alloc_page(GFP_KERNEL | __GFP_ZERO);
		if (!hpages[i])
			return -ENOMEM;
		hdma[i] = dma_map_page(dev, hpages[i], 0, PAGE_SIZE, DMA_BIDIRECTIONAL);
		if (dma_mapping_error(dev, hdma[i])) {
			hdma[i] = 0;
			return -EIO;
		}
		for (k = 0; k < PAGE_SIZE; k += SZ_4K) {
			ret = dart_map4k(HEAP_IOVA + i * PAGE_SIZE + k, hdma[i] + k);
			if (ret)
				return ret;
		}
	}
	return 0;
}

static void ipc_free(void)
{
	int i;

	for (i = 0; hpages && i < nheap; i++) {
		if (!hpages[i])
			continue;
		if (hdma && hdma[i])
			dma_unmap_page(dev, hdma[i], PAGE_SIZE, DMA_BIDIRECTIONAL);
		__free_page(hpages[i]);
	}
	kvfree(hpages);
	kvfree(hdma);
	hpages = NULL;
	hdma = NULL;
	nheap = 0;
	for (i = 0; i < nsm; i++) {
		int k;

		for (k = 0; k < sms[i].n; k++) {
			if (!sms[i].pg[k])
				continue;
			if (sms[i].dma[k])
				dma_unmap_page(dev, sms[i].dma[k], PAGE_SIZE, DMA_BIDIRECTIONAL);
			__free_page(sms[i].pg[k]);
		}
		kvfree(sms[i].pg);
		kvfree(sms[i].dma);
	}
	nsm = 0;
	sm_next = SM_IOVA;
	if (ipc)
		dma_free_coherent(dev, IPC_SIZE, ipc, ipc_dma);
	ipc = NULL;
	if (sf_buf)
		dma_free_coherent(dev, SF_MAX, sf_buf, sf_dma);
	sf_buf = NULL;
	sf_mapped = 0;
	pool_used = 0;
}

static int wait_gpio(int n, u32 want, const char *what)
{
	int t;
	u32 v = 0;

	for (t = 0; t < wait_ms; t += 10) {
		v = ird(ISP_GPIO(n));
		if (v == want) {
			pr_info("ispprobe: *** %s after %d ms ***\n", what, t);
			gpio_log(what);
			return 0;
		}
		if (dart_fault())
			gpio_log("on fault");
		msleep(10);
	}
	pr_err("ispprobe: no %s after %d ms (gpio%d 0x%08x)\n", what, wait_ms, n, v);
	gpio_log("timeout");
	dart_log("timeout");
	return -ETIMEDOUT;
}

static int stage_args(void)
{
	u32 qsize = ird(ISP_GPIO(1)) + 1, hreq = ird(ISP_GPIO(3)), ut = ird(ISP_GPIO(4)), hsize;
	int q, a, c, i, k, ret;
	u32 *args;

	nch = ird(ISP_GPIO(0));
	pr_info("ispprobe: fw asks: %u channels, queue 0x%x, heap 0x%x, unit-test %u\n", nch, qsize, hreq, ut);
	if (!nch || nch > ARRAY_SIZE(chans) || qsize > 0x18000 || hreq > SZ_128M)
		return -EIO;
	ipc = dma_alloc_coherent(dev, IPC_SIZE, &ipc_dma, GFP_KERNEL);
	if (!ipc)
		return -ENOMEM;
	for (k = 0; k < IPC_SIZE; k += SZ_4K) {
		ret = dart_map4k(IPC_IOVA + k, ipc_dma + k);
		if (ret)
			return ret;
	}
	hsize = ALIGN(max_t(u32, hreq, PAGE_SIZE), PAGE_SIZE);
	ret = heap_alloc(hsize);
	if (ret) {
		pr_err("ispprobe: heap alloc 0x%x failed %d\n", hsize, ret);
		return ret;
	}
	dart_flush();
	q = pool_alloc(qsize);
	a = pool_alloc(ARGS_SIZE);
	c = pool_alloc(CMD_SIZE);
	if (q < 0 || a < 0 || c < 0)
		return -ENOMEM;
	cmd_off = c;
	args = ipc + a;
	args[0] = 0;
	args[1] = IPC_IOVA + q;
	args[2] = fwbuf;
	args[3] = 0x10000000 - fwbuf;
	args[4] = HEAP_IOVA;
	args[5] = hsize;
	args[6] = platform;
	args[10] = qsize;
	args[15] = 0x14;
	for (i = 0; i < ARGS_SIZE / 4; i += 8)
		pr_info("ispprobe: args[%02x]: %08x %08x %08x %08x %08x %08x %08x %08x\n", i,
			args[i], args[i + 1], args[i + 2], args[i + 3], args[i + 4], args[i + 5],
			i + 6 < ARGS_SIZE / 4 ? args[i + 6] : 0, i + 7 < ARGS_SIZE / 4 ? args[i + 7] : 0);
	pr_info("ispprobe: ipc pa %pad iova 0x%x, heap 0x%x @ 0x%x, args @ 0x%x\n",
		&ipc_dma, IPC_IOVA, hsize, HEAP_IOVA, IPC_IOVA + a);
	dma_wmb();
	iwr(ISP_GPIO(0), IPC_IOVA + a);
	iwr(ISP_GPIO(7), ISP_MAGIC_ARGS);
	return wait_gpio(7, ISP_MAGIC_WAKE, "second magic");
}

static int stage_chans(void)
{
	u32 tbl = ird(ISP_GPIO(0)), n, j;
	u8 d[DESC_SIZE];
	u32 *w = (u32 *)(d + 0x40);

	pr_info("ispprobe: channel table at 0x%08x\n", tbl);
	for (n = 0; n < nch; n++) {
		struct chan *ch = &chans[n];

		if (iova_rw(tbl + n * DESC_SIZE, d, DESC_SIZE, false)) {
			pr_err("ispprobe: table 0x%x not in any surface\n", tbl);
			return -EFAULT;
		}
		memcpy(ch->name, d, 64);
		ch->name[64] = 0;
		ch->type = w[0];
		ch->src = w[1];
		ch->num = w[2];
		ch->iova = w[4] ? w[4] : w[3];
		ch->idx = 0;
		pr_info("ispprobe: chan %u '%s' type %u src %u num %u w3 %08x w4 %08x w5 %08x\n",
			n, ch->name, ch->type, ch->src, ch->num, w[3], w[4], w[5]);
		if (!ch->num || ch->num > 1024)
			return -EIO;
		if (ch->type != 0)
			continue;
		for (j = 0; j < ch->num; j++) {
			u64 m[MSG_SIZE / 8] = { 1 };

			if (iova_rw(ch->iova + j * MSG_SIZE, m, MSG_SIZE, true)) {
				pr_err("ispprobe: ring 0x%x not in any surface\n", ch->iova);
				return -EFAULT;
			}
		}
	}
	dma_wmb();
	iwr(ISP_GPIO(3), ISP_MAGIC_WAKE);
	return wait_gpio(3, 0, "third magic (gpio3 -> 0)");
}

static void chans_dump(void)
{
	u32 n, j;

	for (n = 0; n < nch; n++) {
		struct chan *ch = &chans[n];

		for (j = 0; j < ch->num && j < 4; j++) {
			u32 m[MSG_SIZE / 4];

			if (iova_rw(ch->iova + j * MSG_SIZE, m, MSG_SIZE, false))
				break;
			pr_info("ispprobe: %s[%u]: %08x%08x %08x%08x %08x%08x %08x%08x\n", ch->name, j,
				m[1], m[0], m[3], m[2], m[5], m[4], m[7], m[6]);
		}
	}
}

static u32 sm_alloc(u32 size, u32 tag)
{
	struct surf *sf;
	int i, k;

	size = max_t(u32, size, 0x1000);
	for (i = 0; i < nsm; i++) {
		sf = &sms[i];
		if (sf->busy || sf->n != DIV_ROUND_UP(size, PAGE_SIZE))
			continue;
		for (k = 0; k < sf->n; k++) {
			memset(page_address(sf->pg[k]), 0, PAGE_SIZE);
			dma_sync_single_for_device(dev, sf->dma[k], PAGE_SIZE, DMA_BIDIRECTIONAL);
		}
		sf->busy = 1;
		sf->size = size;
		sf->tag = tag;
		return sf->iova | 1;
	}
	if (nsm >= SM_MAX || size > SZ_64M)
		return 1;
	sf = &sms[nsm];
	memset(sf, 0, sizeof(*sf));
	if (sm_next < PMU_IOVA + SZ_64K &&
	    sm_next + DIV_ROUND_UP(size, PAGE_SIZE) * PAGE_SIZE + PAGE_SIZE > PMU_IOVA)
		sm_next = PMU_IOVA + SZ_64K;
	sf->n = DIV_ROUND_UP(size, PAGE_SIZE);
	sf->pg = kvcalloc(sf->n, sizeof(*sf->pg), GFP_KERNEL);
	sf->dma = kvcalloc(sf->n, sizeof(*sf->dma), GFP_KERNEL);
	if (!sf->pg || !sf->dma)
		goto fail;
	nsm++;
	for (i = 0; i < sf->n; i++) {
		sf->pg[i] = alloc_page(GFP_KERNEL | __GFP_ZERO);
		if (!sf->pg[i])
			return 1;
		sf->dma[i] = dma_map_page(dev, sf->pg[i], 0, PAGE_SIZE, DMA_BIDIRECTIONAL);
		if (dma_mapping_error(dev, sf->dma[i])) {
			sf->dma[i] = 0;
			return 1;
		}
		for (k = 0; k < PAGE_SIZE; k += SZ_4K)
			if (dart_map4k(sm_next + i * PAGE_SIZE + k, sf->dma[i] + k))
				return 1;
	}
	dart_flush();
	sf->iova = sm_next;
	sf->size = size;
	sf->tag = tag;
	sf->busy = 1;
	sm_next += sf->n * PAGE_SIZE + PAGE_SIZE;
	return sf->iova | 1;
fail:
	kvfree(sf->pg);
	kvfree(sf->dma);
	return 1;
}

static void terminal(u32 rel, u32 len)
{
	char buf[257];
	u32 i;

	if (!len)
		return;
	len = min_t(u32, len, 256);
	if (iova_rw(rel, buf, len, false)) {
		pr_info("ispprobe: TERMINAL: string 0x%x len %u outside surfaces\n", rel, len);
		return;
	}
	buf[len] = 0;
	len = strnlen(buf, len);
	while (len && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
		buf[--len] = 0;
	for (i = 0; i < len; i++)
		if (buf[i] < 0x20 || buf[i] > 0x7e)
			buf[i] = '.';
	if (strstr(buf, "CAM0_SHUTDOWN: 0x") || strstr(buf, "CSMBusController") || strstr(buf, "ISPCPU:     00"))
		return;
	if (term_lines++ < 3000)
		pr_info("ispprobe: ISPCPU: %s\n", buf);
}

struct sbuf { u32 iova, size; };
#define NBUF 8
static struct sbuf fbuf[NBUF], mbuf[NBUF];
static u32 s_vmul = 2;
static int half_w = 1;
module_param(half_w, int, 0444);
static int out_w = 1928;
module_param(out_w, int, 0444);
static u32 s_w, s_h, s_stride, pool_meta = 1, pool_frame = 2, meta_size;
static int nframes, nt2h, saved, streaming;
static u32 ret_mask;
static void save_frame(u32 iova);

static void bt_handle(u32 list, u32 len, u32 w2)
{
	u32 hdr[2], e[12], i;

	nt2h++;
	if (iova_rw(list, hdr, 8, false)) {
		pr_info("ispprobe: T2H list 0x%x outside surfaces (len 0x%x w2 %08x)\n", list, len, w2);
		return;
	}
	if (nt2h <= 8)
		pr_info("ispprobe: T2H #%d list 0x%x len 0x%x w2 %08x: type %u count %u\n",
			nt2h, list, len, w2, hdr[0], hdr[1]);
	for (i = 0; i < hdr[1] && i < 8; i++) {
		iova_rw(list + 8 + i * 0x30, e, 0x30, false);
		if (nt2h <= 8)
			pr_info("ispprobe:   e%u: addr %08x %08x %08x %08x flags %08x %08x %08x %08x planes %u pool %08x tag %08x%08x\n",
				i, e[0], e[1], e[2], e[3], e[4], e[5], e[6], e[7], e[8], e[9], e[11], e[10]);
		if ((e[9] & 0x0fffffff) == pool_frame && streaming) {
			nframes++;
			if (v4l2) {
				if (vstreaming && vstage && !vframe_ready &&
				    !iova_rw(e[0], vstage, s_stride * s_h * 3 / 2, false))
					vframe_ready = 1;
			} else {
				u8 px[64];
				u32 sum = 0, k;

				if (!iova_rw(e[0] + s_stride * (s_h / 2) + s_w / 2 - 32, px, 64, false)) {
					for (k = 0; k < 64; k++)
						sum += px[k];
					pr_info("ispprobe: frame %d center Y avg %u\n", nframes, sum / 64);
				}
			}
			if (!v4l2 && (nframes == save_at || nframes == 1))
				save_frame(e[0]);
		}
		if (streaming && (e[10] & 0xfffc) == 0x2000)
			ret_mask |= BIT(e[10] & (NBUF - 1));
	}
}

static int drain(struct chan *ch)
{
	int done = 0;
	u32 n;

	for (n = 0; n < ch->num; n++) {
		u32 m[3], reply, z[2] = { 0, 0 };
		u32 slot = ch->iova + ch->idx * MSG_SIZE;

		if (iova_rw(slot, m, 12, false))
			break;
		if (m[0] & 1)
			break;
		if (!m[0] && !m[1] && !m[2])
			break;
		done++;
		if (ch->type == 2) {
			if (!strcmp(ch->name, "TERMINAL"))
				terminal(m[0] & ~3U, m[1]);
			else
				pr_info("ispprobe: report %s[%u]: %08x %08x %08x\n", ch->name, ch->idx, m[0], m[1], m[2]);
			reply = 1;
			iova_rw(slot, &reply, 4, true);
		} else {
			if (!strcmp(ch->name, "SHAREDMALLOC")) {
				char t[5];

				memcpy(t, &m[2], 4);
				t[4] = 0;
				if (!(m[0] & ~3U)) {
					reply = sm_alloc(m[1], m[2]);
					pr_info("ispprobe: SHAREDMALLOC alloc 0x%x '%s' -> 0x%08x\n", m[1], t, reply);
				} else {
					int f;

					for (f = 0; f < nsm; f++)
						if (sms[f].iova == (m[0] & ~3U))
							sms[f].busy = 0;
					reply = 1;
					pr_info("ispprobe: SHAREDMALLOC free 0x%08x\n", m[0]);
				}
				iova_rw(slot + 4, z, 8, true);
			} else if (!strcmp(ch->name, "BUF_T2H")) {
				u32 z2[2] = { 0, 0x80000000 };

				bt_handle(m[0] & ~3U, m[1], m[2]);
				reply = (m[2] & 0x10000000) ? ((m[0] & ~3U) | 1) : 1;
				iova_rw(slot + 4, z2, 8, true);
			} else {
				pr_info("ispprobe: request %s[%u]: %08x %08x %08x (acked)\n", ch->name, ch->idx, m[0], m[1], m[2]);
				reply = m[0] | 1;
			}
			dma_wmb();
			iova_rw(slot, &reply, 4, true);
			dma_wmb();
			iwr(ISP_DOORBELL, BIT(ch->src));
		}
		ch->idx = (ch->idx + 1) % ch->num;
	}
	return done;
}

static int service(void)
{
	u32 pend = ird(ISP_MBOX), i;
	int n = 0;

	if (pend)
		iwr(ISP_MBOX_ACK, pend);
	for (i = 0; i < nch; i++)
		if (chans[i].type == 1 || chans[i].type == 2)
			n += drain(&chans[i]);
	return n;
}

static struct chan *chan_find(const char *name)
{
	u32 i;

	for (i = 0; i < nch; i++)
		if (!strcmp(chans[i].name, name))
			return &chans[i];
	return NULL;
}

static int cmd_send_ch(const char *chn, const char *what, void *pkt, u32 in, u32 out, u16 *status)
{
	struct chan *c = chan_find(chn);
	u32 slot, m[3], rel = IPC_IOVA + cmd_off;
	u8 *buf = ipc + cmd_off;
	int t;

	if (!c || in > CMD_SIZE || out > CMD_SIZE)
		return -EINVAL;
	slot = c->iova + c->idx * MSG_SIZE;
	iova_rw(slot, m, 12, false);
	if (!(m[0] & 1)) {
		pr_err("ispprobe: %s: IO slot %u busy (%08x)\n", what, c->idx, m[0]);
		return -EBUSY;
	}
	memset(buf, 0, max(in, out));
	memcpy(buf, pkt, in);
	m[1] = in;
	m[2] = out;
	iova_rw(slot + 4, &m[1], 8, true);
	dma_wmb();
	m[0] = rel;
	iova_rw(slot, &m[0], 4, true);
	dma_wmb();
	iwr(ISP_DOORBELL, BIT(c->src));
	c->idx = (c->idx + 1) % c->num;
	for (t = 0; t < 2000; t++) {
		iova_rw(slot, m, 12, false);
		if (m[0] & 1)
			break;
		service();
		if (dart_fault())
			pr_err("ispprobe: %s: DART fault while waiting (continuing)\n", what);
		usleep_range(1000, 2000);
	}
	if (!(m[0] & 1)) {
		pr_err("ispprobe: %s: TIMEOUT (w0 %08x mbox %08x)\n", what, m[0], ird(ISP_MBOX));
		gpio_log("cmd timeout");
		return -ETIMEDOUT;
	}
	dma_rmb();
	memcpy(pkt, buf, out);
	*status = ((u16 *)buf)[3];
	pr_info("ispprobe: %s: done in ~%d ms, status 0x%04x, w0 %08x w1 %x w2 %x\n",
		what, t, *status, m[0], m[1], m[2]);
	service();
	return 0;
}

static int cmd_send(const char *what, void *pkt, u32 in, u32 out, u16 *status)
{
	return cmd_send_ch("IO", what, pkt, in, out, status);
}

static int dbglvl = -1;
module_param(dbglvl, int, 0644);
static void dbg_level_set(const char *when)
{
	u32 pkt[0x40 / 4] = { 0 };
	u16 st = 0xffff;

	if (dbglvl < 0)
		return;
	pkt[1] = 0xd;
	pkt[2] = 1;
	pkt[3] = 0;
	pkt[4] = dbglvl;
	if (!cmd_send_ch("DEBUG", "DBG_LEVEL", pkt, sizeof(pkt), sizeof(pkt), &st))
		pr_info("ispprobe: debug level %d (%s): status 0x%x old %u\n", dbglvl, when, st, pkt[4]);
}

static void save_frame(u32 iova)
{
	u32 size = s_stride * s_h * 3 / 2;
	struct file *f;
	loff_t pos = 0;
	void *buf;

	buf = vmalloc(size);
	if (!buf)
		return;
	if (iova_rw(iova, buf, size, false)) {
		pr_info("ispprobe: frame 0x%x outside surfaces\n", iova);
		vfree(buf);
		return;
	}
	pr_info("ispprobe: frame bytes: %*ph\n", 32, buf);
	pr_info("ispprobe: frame mid: %*ph\n", 32, (u8 *)buf + s_stride * (s_h / 2) + s_w / 2);
	f = filp_open("/data/local/tmp/cam.nv12", O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (IS_ERR(f)) {
		pr_info("ispprobe: open file failed %ld\n", PTR_ERR(f));
	} else {
		kernel_write(f, buf, size, &pos);
		filp_close(f, NULL);
		pr_info("ispprobe: *** saved frame #%d %ux%u stride %u (%u bytes) to /data/local/tmp/cam.nv12 ***\n",
			nframes, s_w, s_h, s_stride, size);
		saved = nframes;
	}
	vfree(buf);
}

static int ccmd(const char *what, void *pkt, u32 size)
{
	u16 st = 0xffff;
	int ret = cmd_send(what, pkt, size, size, &st);

	if (ret)
		return ret;
	if (st)
		pr_info("ispprobe: %s -> fw status 0x%04x\n", what, st);
	return st ? -EIO : 0;
}

static int h2t_post_list(u32 lrel, void *lvirt, u32 mask);

static int h2t_post_mask(u32 lrel, void *lvirt, u32 mask)
{
	int ret = 0;

	if (mask & 0x0f)
		ret = h2t_post_list(lrel, lvirt, mask & 0x0f);
	if (!ret && (mask & 0xf0))
		ret = h2t_post_list(lrel, lvirt, mask & 0xf0);
	return ret;
}

static int h2t_post_list(u32 lrel, void *lvirt, u32 mask)
{
	struct chan *c = chan_find("BUF_H2T");
	u32 *bl = lvirt, n = 0, i, slot, m[3];
	int t;

	if (!c)
		return -ENODEV;
	memset(bl, 0, 0x400);
	bl[0] = 1;
	for (i = 0; i < NBUF; i++) {
		u32 *e;

		if (!(mask & BIT(i)))
			continue;

		if (meta_size && mbuf[i].iova) {
			e = &bl[2 + n * 12];
			e[0] = mbuf[i].iova;
			e[4] = 0x40000000;
			e[8] = 1;
			e[9] = pool_meta;
			e[10] = 0x1000 + i;
			n++;
		}
		e = &bl[2 + n * 12];
		e[0] = fbuf[i].iova;
		e[1] = fbuf[i].iova + s_stride * s_h;
		e[4] = e[5] = 0x40000000;
		e[8] = 2;
		e[9] = pool_frame;
		e[10] = 0x2000 + i;
		n++;
	}
	bl[1] = n;
	slot = c->iova + c->idx * MSG_SIZE;
	iova_rw(slot, m, 12, false);
	if (!(m[0] & 1)) {
		pr_info("ispprobe: H2T slot busy %08x\n", m[0]);
		return -EBUSY;
	}
	m[1] = 0x1c0;
	m[2] = 0x30000000;
	iova_rw(slot + 4, &m[1], 8, true);
	dma_wmb();
	m[0] = lrel;
	iova_rw(slot, &m[0], 4, true);
	dma_wmb();
	iwr(ISP_DOORBELL, BIT(c->src));
	c->idx = (c->idx + 1) % c->num;
	for (t = 0; t < 500; t++) {
		iova_rw(slot, m, 12, false);
		if (m[0] & 1)
			break;
		service();
		usleep_range(1000, 2000);
	}
	if (nt2h <= 8)
		pr_info("ispprobe: H2T posted %u buffers, list 0x%x, slot word0 %08x w1 %x w2 %x\n", n, lrel, m[0], m[1], m[2]);
	return (m[0] & 1) ? 0 : -ETIMEDOUT;
}

static int h2t_post(u32 lrel, void *lvirt)
{
	return h2t_post_mask(lrel, lvirt, BIT(NBUF) - 1);
}

static int s_lst = -1;

static void setfile_load(u32 ch)
{
	const struct firmware *fw;
	u32 pkt[8] = { 0 }, sz;
	int k, r;

	if (!setfile || !*setfile)
		return;
	r = request_firmware(&fw, setfile, dev);
	if (r) {
		pr_info("ispprobe: setfile %s: request failed %d\n", setfile, r);
		return;
	}
	sz = setfile_size > 0 ? setfile_size : fw->size;
	if (sz > fw->size || sz > SF_MAX) {
		pr_info("ispprobe: setfile size 0x%x bad\n", sz);
		goto out;
	}
	if (!sf_buf) {
		sf_buf = dma_alloc_coherent(dev, SF_MAX, &sf_dma, GFP_KERNEL);
		if (!sf_buf)
			goto out;
		sf_mapped = 0;
	}
	if (!sf_mapped) {
		for (k = 0; k < SF_MAX; k += SZ_4K)
			if (dart_map4k(SF_IOVA + k, sf_dma + k))
				goto out;
		dart_flush();
		sf_mapped = 1;
	}
	memset(sf_buf, 0, SF_MAX);
	memcpy(sf_buf, fw->data, sz);
	pr_info("ispprobe: setfile %s magic %08x size 0x%x\n", setfile, be32_to_cpup((__be32 *)fw->data), sz);
	pkt[1] = 0x111; pkt[2] = ch; pkt[3] = SF_IOVA; pkt[4] = sz;
	ccmd("CH_SET_FILE_LOAD", pkt, 0x14);
out:
	release_firmware(fw);
}

static int stream_prepare(void)
{
	u32 ch = cam, ci[0x118 / 4] = { 0, 0x10d, ch }, np, p, best = ~0u, barea = ~0u;
	u32 cfg[0x100 / 4], in_w = 0, in_h = 0, ow[16] = {}, oh[16] = {}, iw[16] = {}, ih[16] = {};
	u32 pkt[0x110 / 4], i, size;
	int t __maybe_unused;
	u16 st;

	memset(pkt, 0, sizeof(pkt));
	pkt[1] = 0x0;
	if (startmask)
		pkt[2] = (((0x10u << ch) & 0xfff0) | 1) | extramask;
	if (cmd_send("START", pkt, 0xc, 0xc, &st) == 0)
		pr_info("ispprobe: START 0x%x status 0x%x\n", pkt[2], st);
	if (p5a0) {
		memset(pkt, 0, sizeof(pkt));
		pkt[1] = 0x122; pkt[2] = ch; pkt[3] = 0x5a0; pkt[4] = 1;
		if (cmd_send("PROP_5A0", pkt, 0x14, 0x14, &st) == 0)
			pr_info("ispprobe: PROP 0x5a0 status 0x%x\n", st);
	}
	if (cmd_send("CH_INFO_GET", ci, sizeof(ci), sizeof(ci), &st) || st)
		return -EIO;
	dbg_level_set("after info");
	np = min_t(u32, ci[0x60 / 4], 16);
	pr_info("ispprobe: === stream test ch %u sensor 0x%x, %u presets ===\n", ch, ci[0x20 / 4], np);
	for (p = 0; p < np; p++) {
		memset(cfg, 0, sizeof(cfg));
		cfg[1] = 0x106;
		cfg[2] = ch;
		cfg[3] = p;
		if (cmd_send("CAMERA_CONFIG_GET", cfg, cfgsz, cfgsz, &st))
			return -EIO;
		iw[p] = cfg[4] & 0xffff;
		ih[p] = cfg[4] >> 16;
		ow[p] = cfg[5] & 0xffff;
		oh[p] = cfg[5] >> 16;
		pr_info("ispprobe: preset %u: status %x in %ux%u out %ux%u | %08x %08x %08x %08x\n", p, st,
			iw[p], ih[p], ow[p], oh[p], cfg[6], cfg[7], cfg[8], cfg[9]);
		if (!st && ow[p] >= 640 && oh[p] >= 480 && ow[p] <= 4096 && oh[p] <= 4096 &&
		    ow[p] * oh[p] < barea) {
			barea = ow[p] * oh[p];
			best = p;
		}
	}
	if (preset >= 0)
		best = preset;
	if (best >= np) {
		pr_info("ispprobe: no usable preset\n");
		return -EIO;
	}
	in_w = iw[best];
	in_h = ih[best];
	s_w = ow[best];
	s_h = oh[best];
	s_vmul = (s_h * 3 < s_w) ? 2 : 1;
	if (half_w && s_vmul == 2) {
		s_w = ALIGN(s_w / 2, 8);
		s_vmul = 1;
	} else if (out_w && out_w < s_w) {
		s_h = ALIGN(s_h * out_w / s_w, 2);
		s_w = ALIGN(out_w, 8);
	}
	s_stride = ALIGN(s_w, 64);
	pr_info("ispprobe: using preset %u: in %ux%u out %ux%u stride %u\n", best, in_w, in_h, s_w, s_h, s_stride);

	setfile_load(ch);
	if (sbs) {
		memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x13b; pkt[2] = ch; pkt[3] = 1;
		ccmd("SBS_ENABLE", pkt, 0x10);
	}
	if (lpdp >= 0) {
		memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x51b; pkt[2] = ch;
		pkt[3] = lpdp1 >= 0 ? 2 : 1; pkt[4] = lpdp; pkt[5] = lpdp1 >= 0 ? lpdp1 : 0;
		ccmd("LPDP_HS_RECEIVER_TUNING_SET", pkt, lpdp1 >= 0 ? 0x18 : 0x14);
	}
	memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x107; pkt[2] = ch; pkt[3] = best;
	if (ccmd("CAMERA_CONFIG_SELECT", pkt, 0x10)) return -EIO;
	{
		u32 k;

		memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x11e; pkt[2] = ch;
		if (!ccmd("PIX_FREQ_CURRENT_GET", pkt, 0x10))
			pr_info("ispprobe: pixfreq current idx %u (%08x %08x)\n", pkt[3], pkt[4], pkt[5]);
		for (k = 0; k < 8; k++) {
			memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x11f; pkt[2] = ch; pkt[3] = k;
			if (ccmd("PIX_FREQUENCY_GET", pkt, 0x14))
				break;
			pr_info("ispprobe: pixfreq idx %u = %u (%08x)\n", k, pkt[4], pkt[3]);
		}
		memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x160; pkt[2] = ch;
		if (!ccmd("LPDP_FREQUENCY_GET", pkt, 0x20))
			pr_info("ispprobe: lpdp freq %08x %08x %08x %08x %08x\n", pkt[3], pkt[4], pkt[5], pkt[6], pkt[7]);
		if (ispclk >= 0) {
			memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x20; pkt[2] = ispclk;
			ccmd("ISP_CLOCK_SET", pkt, 0xc);
		}
		if (pixfreq >= 0) {
			memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x120; pkt[2] = ch; pkt[3] = pixfreq;
			ccmd("PIX_FREQ_SELECT", pkt, 0x10);
		}
	}
	memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x10e; pkt[2] = ch; pkt[3] = 1;
	ccmd("RECYCLE_MODE_SET", pkt, 0x10);
	memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x10f; pkt[2] = ch;
	ccmd("RECYCLE_START", pkt, 0xc);
	memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x801; pkt[2] = ch; pkt[5] = in_w; pkt[6] = in_h;
	ccmd("CROP_SET", pkt, 0x1c);
	memset(pkt, 0, sizeof(pkt)); pkt[1] = 0xb01; pkt[2] = ch; pkt[3] = s_w; pkt[4] = s_h;
	pkt[5] = 1; pkt[6] = 0; pkt[7] = s_stride; pkt[8] = s_stride;
	if (ccmd("OUTPUT_CONFIG_SET", pkt, 0x38)) return -EIO;
	memset(pkt, 0, sizeof(pkt)); pkt[1] = 0xb0d; pkt[2] = ch; pkt[3] = 1;
	ccmd("PREVIEW_STREAM_SET", pkt, 0x10);
	if (fps_max) {
		memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x208; pkt[2] = ch; pkt[3] = fps_max * 256;
		ccmd("AE_FRAME_RATE_MAX_SET", pkt, 0x10);
	}
	if (fps_min) {
		memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x20a; pkt[2] = ch; pkt[3] = fps_min * 256;
		ccmd("AE_FRAME_RATE_MIN_SET", pkt, 0x10);
	}
	memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x115; pkt[2] = ch; pkt[3] = 3 | (1 << 8);
	ccmd("SIF_PIXEL_FORMAT_SET", pkt, 0x14);
	memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x116; pkt[2] = ch; pkt[3] = 15;
	if (!ccmd("POOL_CONFIG_GET", pkt, 0x110)) {
		for (i = 0; i < 15; i++) {
			u32 *r = &pkt[(0x10 + i * 0x10) / 4];

			if (!r[0] && !r[1] && !r[2])
				continue;
			pr_info("ispprobe: pool %u: type %u id %u %04x count %u size 0x%x %08x\n", i,
				r[0] & 0xffff, r[0] >> 16, r[1] & 0xffff, r[1] >> 16, r[2], r[3]);
			if ((r[0] & 0xffff) == 0 && r[2] <= SZ_1M) {
				meta_size = r[2];
				pool_meta = r[0] >> 16;
			}
			if ((r[0] & 0xffff) == 1)
				pool_frame = r[0] >> 16;
		}
	}
	pr_info("ispprobe: pool ids meta %u frame %u, meta size 0x%x\n", pool_meta, pool_frame, meta_size);
	if (meta_size) {
		memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x117; pkt[2] = ch; pkt[3] = 0 | (4 << 16);
		pkt[4] = meta_size; pkt[5] = meta_size;
		ccmd("POOL_CONFIG_SET(META)", pkt, 0x9c);
	}
	size = s_stride * s_h * 3 / 2;
	for (i = 0; i < NBUF; i++) {
		u32 r = sm_alloc(size, 0x304d5246 + (i << 24));

		if (r == 1) {
			pr_info("ispprobe: frame alloc failed\n");
			return -EIO;
		}
		fbuf[i].iova = r & ~1u;
		fbuf[i].size = size;
		pr_info("ispprobe: frame buf %u at 0x%x size 0x%x\n", i, fbuf[i].iova, size);
		if (meta_size) {
			r = sm_alloc(meta_size, 0x3041544d + (i << 24));
			mbuf[i].iova = r == 1 ? 0 : r & ~1u;
		}
	}
	s_lst = pool_alloc(0x400);
	if (s_lst < 0)
		return -ENOMEM;
	return 0;
}

static int stream_start(void)
{
	u32 pkt[4] = { 0, 0x100, cam, 0 };

	ret_mask = 0;
	if (h2t_post(IPC_IOVA + s_lst, ipc + s_lst))
		return -EIO;
	streaming = 1;
	dbg_level_set("before start");
	if (ccmd("CH_START", pkt, 0xc)) {
		streaming = 0;
		return -EIO;
	}
	return 0;
}

static void stream_recycle(void)
{
	if (ret_mask) {
		u32 mk = ret_mask;

		ret_mask = 0;
		h2t_post_mask(IPC_IOVA + s_lst, ipc + s_lst, mk);
	}
}

static void stream_stop(void)
{
	u32 pkt[4];
	int t;

	streaming = 0;
	memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x101; pkt[2] = cam;
	ccmd("CH_STOP", pkt, 0xc);
	memset(pkt, 0, sizeof(pkt)); pkt[1] = 0x104; pkt[2] = cam;
	ccmd("CH_BUFFER_RETURN", pkt, 0xc);
	for (t = 0; t < 30; t++) {
		service();
		msleep(10);
	}
	ret_mask = 0;
}

static void stream_test(void)
{
	int t;

	if (stream_prepare() || stream_start())
		return;
	for (t = 0; t < stream_ms; t += 10) {
		service();
		if (dart_fault())
			pr_info("ispprobe: DART fault during stream\n");
		if (nframes >= save_at)
			break;
		stream_recycle();
		msleep(10);
	}
	pr_info("ispprobe: === stream: %d T2H lists, %d frames, saved %d ===\n", nt2h, nframes, saved);
	stream_stop();
}

static int dprx_rst;
module_param(dprx_rst, int, 0644);
static void dprx_reset(void)
{
	void __iomem *r = pmgr + 0x84028;
	u32 v = readl(r);

	if (!dprx_rst)
		return;
	pr_info("ispprobe: dprx reset: before 0x%08x\n", v);
	writel(v | BIT(10), r);
	udelay(10);
	writel(v | BIT(10) | BIT(31), r);
	udelay(10);
	writel(v | BIT(10), r);
	udelay(10);
	writel(v, r);
	udelay(10);
	pr_info("ispprobe: dprx reset: after 0x%08x\n", readl(r));
}

static int isp_bringup(void);
static void isp_shutdown(void);
#include "jpegenc.c"
#include "ip8v4l2.c"

static int wait1, wait2, wait3;
module_param(wait1, int, 0644);
module_param(wait2, int, 0644);
module_param(wait3, int, 0644);

static void first_cmds(void)
{
	u32 pe[3] = { 0, 4, 1 };
	u32 cfg[7] = { 0, 3 };
	u32 bi[0x20] = { 0, 6 };
	u16 st;
	int t;

	for (t = 0; t < wait1; t++) {
		service();
		msleep(10);
	}
	if (pmubase) {
		u32 pb[4] = { 0, 0x11, PMU_IOVA, 0 };
		if (cmd_send("SET_ISP_PMU_BASE", pb, sizeof(pb), sizeof(pb), &st) == 0)
			pr_info("ispprobe: SET_ISP_PMU_BASE status 0x%x\n", st);
	}
	if (dsid) {
		u32 db[10] = { 0, 0x3203, DSID_IOVA, DSID_IOVA + 0x1000, DSID_IOVA + 0x2000, DSID_IOVA + 0x3000,
			       0x1000, 0x1000, 0x1000, 0x1000 };
		if (cmd_send("SET_DSID_CLR_REG_BASE", db, sizeof(db), sizeof(db), &st) == 0)
			pr_info("ispprobe: SET_DSID_CLR_REG_BASE status 0x%x\n", st);
	}
	if (cmd_send("PRINT_ENABLE", pe, sizeof(pe), sizeof(pe), &st))
		return;
	for (t = 0; t < wait2; t++) {
		service();
		msleep(10);
	}
	if (cmd_send("CONFIG_GET", cfg, sizeof(cfg), sizeof(cfg), &st))
		return;
	pr_info("ispprobe: CONFIG_GET: %08x %08x %08x %08x %08x\n", cfg[2], cfg[3], cfg[4], cfg[5], cfg[6]);
	if (cmd_send("BUILDINFO", bi, 8, sizeof(bi), &st))
		return;
	if (!st)
		pr_info("ispprobe: BUILDINFO: %*ph\n", 0x40, (u8 *)bi + 8);
	if (step == 7) {
		u32 ch;

		for (ch = 0; ch < 4; ch++) {
			u32 ci[0x118 / 4] = { 0, 0x10d, ch };
			char sn[21];
			int k;

			if (cmd_send("CH_INFO_GET", ci, sizeof(ci), sizeof(ci), &st))
				return;
			memcpy(sn, (u8 *)ci + 0x9e, 20);
			sn[20] = 0;
			for (k = 0; k < 20; k++)
				if (sn[k] && (sn[k] < 0x20 || sn[k] > 0x7e))
					sn[k] = '.';
			pr_info("ispprobe: ch %u: status 0x%x, version/sensor 0x%08x, presets %u, ts %u, module '%s'\n",
				ch, st, ci[0x20 / 4], ci[0x60 / 4], ci[0x98 / 4], sn);
			for (k = 0; k < 0x118 / 4; k += 8)
				pr_info("ispprobe:  ci[%02x] %08x %08x %08x %08x %08x %08x %08x %08x\n", k * 4,
					ci[k], ci[k + 1], ci[k + 2], ci[k + 3], ci[k + 4], ci[k + 5],
					k + 6 < 0x118 / 4 ? ci[k + 6] : 0, k + 7 < 0x118 / 4 ? ci[k + 7] : 0);
		}
	}
	if (step >= 8 && !v4l2)
		stream_test();
	if (step >= 8 && v4l2) {
		vprep_ok = !stream_prepare();
		if (vprep_ok && !vcam_ok)
			vcam_ok = !vcam_register();
	}
	for (t = 0; t < wait3; t++) {
		service();
		msleep(10);
	}
}

static void pins_log(const char *when)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(spins); i++)
		pr_info("ispprobe: pin %s %s (0x%x) = 0x%08x\n", when, spins[i].name, spins[i].pin,
			readl(pins + 4 * spins[i].pin));
}

static int sensor_power(void)
{
	int i;

	pins = ioremap(PIN_PA, 0x1000);
	if (!pins)
		return -ENOMEM;
	pins_log("before");
	for (i = 0; i < ARRAY_SIZE(spins); i++)
		pin_old[i] = readl(pins + 4 * spins[i].pin);
	pin_saved = true;
	iwr(0x3280080, 1);
	isp_regs_set = true;
	pr_info("ispprobe: isp +0x3280080 = 1 (read 0x%08x)\n", ird(0x3280080));
	if (!sens)
		return 0;
	writel((pin_old[0] & ~(GENMASK(6, 5) | GENMASK(3, 0))) | (1 << 1) | 1, pins + 4 * spins[0].pin);
	msleep(1);
	for (i = 1; i <= 5; i++) {
		iwr(0x32a8204 + 0x20 * (i - 1), 0);
		ird(0x32a8204 + 0x20 * (i - 1));
		writel((pin_old[i] & ~GENMASK(6, 5)) | FIELD_PREP(GENMASK(6, 5), periph) | BIT(9),
		       pins + 4 * spins[i].pin);
	}
	for (i = 6; i <= 8; i++) {
		iwr(0x32a8214 + 0x20 * (i - 6), 1);
		writel((pin_old[i] & ~GENMASK(6, 5)) | FIELD_PREP(GENMASK(6, 5), periph),
		       pins + 4 * spins[i].pin);
	}
	msleep(5);
	pins_log("after");
	pr_info("ispprobe: isp gpio block: %08x %08x %08x %08x | %08x %08x %08x %08x\n",
		ird(0x32a8200), ird(0x32a8204), ird(0x32a8214), ird(0x32a8224),
		ird(0x32a8234), ird(0x32a8244), ird(0x32a8254), ird(0x32a8264));
	return 0;
}

static void sensor_unpower(void)
{
	int i;

	if (pins && pin_saved) {
		for (i = ARRAY_SIZE(spins) - 1; i >= 0; i--)
			writel(pin_old[i], pins + 4 * spins[i].pin);
		pins_log("restored");
	}
	pin_saved = false;
	if (pins)
		iounmap(pins);
	pins = NULL;
}

static int cpu_start(void)
{
	int i, t;
	u32 v = 0;

	for (i = 0; i < 8; i++)
		iwr(ISP_GPIO(i), 0);
	iwr(CPU_FWBASE, 0);
	iwr(CPU_WIN + 0x00, 0);
	iwr(CPU_WIN + 0x08, 0);
	iwr(CPU_WIN + 0x10, 0);
	iwr(CPU_WIN + 0x18, 0xfffff000);
	iwr(CPU_WIN + 0x20, 0);
	iwr(CPU_WIN + 0x2c, 0);
	gpio_log("before run");
	wmb();
	cpu_started = true;
	iwr(CPU_CTRL, 0x10);
	pr_info("ispprobe: CTRL = 0x10 (read 0x%08x), waiting for 0x%08x in gpio7\n",
		ird(CPU_CTRL), ISP_MAGIC_WAKE);
	for (t = 0; t < wait_ms; t += 10) {
		v = ird(ISP_GPIO(7));
		if (v == ISP_MAGIC_WAKE) {
			pr_info("ispprobe: *** WAKE MAGIC after %d ms ***\n", t);
			gpio_log("at wake");
			return 0;
		}
		if (dart_fault())
			gpio_log("on fault");
		msleep(10);
	}
	pr_err("ispprobe: no wake magic after %d ms (gpio7 0x%08x)\n", wait_ms, v);
	gpio_log("timeout");
	dart_log("timeout");
	return -ETIMEDOUT;
}

static void cpu_stop(void)
{
	if (!cpu_started)
		return;
	iwr(CPU_CTRL, 0);
	msleep(20);
	cpu_started = false;
	pr_info("ispprobe: cpu stopped (ctrl 0x%08x)\n", ird(CPU_CTRL));
}

static void isp_shutdown(void)
{
	if (isp) {
		cpu_stop();
		if (dart[0] && smmu)
			dart_fini();
	}
	sensor_unpower();
	pd_restore();
	ipc_free();
	fw_free();
	if (isp)
		iounmap(isp);
	isp = NULL;
	if (dart[0])
		iounmap(dart[0]);
	if (dart[1])
		iounmap(dart[1]);
	if (smmu)
		iounmap(smmu);
	dart[0] = dart[1] = smmu = NULL;
	nframes = nt2h = saved = streaming = 0;
	ret_mask = 0;
	s_lst = -1;
	term_lines = 0;
	vprep_ok = false;
	isp_live = false;
}

static void teardown(void)
{
	isp_shutdown();
	if (pdev)
		platform_device_unregister(pdev);
	pdev = NULL;
}

static int isp_bringup(void)
{
	int i, ret;

	for (i = 0; i < ARRAY_SIZE(pds); i++) {
		ret = pd_on(i);
		if (ret)
			goto fail;
	}
	dprx_reset();
	isp = ioremap(ISP_BASE, 0x3681000);
	dart[0] = ioremap(DART0_PA, 0x4000);
	smmu = ioremap(SMMU_PA, 0x4000);
	if (pfdart)
		dart[1] = ioremap(DART1_PA, 0x4000);
	ret = -ENOMEM;
	if (!isp || !dart[0] || !smmu)
		goto fail;
	ret = dart_init();
	if (ret)
		goto fail;
	ret = fw_load();
	if (ret)
		goto fail;
	ret = sensor_power();
	if (ret)
		goto fail;
	if (pmubase) {
		u32 k;

		for (k = 0; k < 0x4000; k += SZ_4K)
			dart_map4k(PMU_IOVA + k, PMU_PA + k);
	}
	if (dsid) {
		static const u64 dpa[4] = { 0x200014000ULL, 0x200014000ULL, 0x200014000ULL, 0x2000d4000ULL };
		int n;

		for (n = 0; n < 4; n++)
			dart_map4k(DSID_IOVA + n * SZ_4K, dpa[n]);
	}
	dart_enable();
	ret = cpu_start();
	if (ret)
		goto fail;
	ret = stage_args();
	if (ret)
		goto fail;
	ret = stage_chans();
	if (ret)
		goto fail;
	iwr(ISP_MBOX_EN, ird(ISP_MBOX_EN));
	first_cmds();
	ret = vprep_ok ? 0 : -EIO;
	if (ret)
		goto fail;
	isp_live = true;
	return 0;
fail:
	pr_err("ispprobe: bringup failed %d\n", ret);
	isp_shutdown();
	return ret;
}


static int torch_ch;
module_param(torch_ch, int, 0644);
static int torch_up;

static void torch_log(const char *what, u32 *pkt, int n, u16 st, int r)
{
	pr_info("ispprobe: %s ret %d st 0x%x: %08x %08x %08x %08x %08x %08x %08x %08x\n", what, r, st,
		pkt[0], pkt[1], pkt[2], pkt[3], pkt[4], pkt[5], pkt[6], pkt[7]);
}

static int torch_cmd(const char *what, u32 *pkt, u32 sz)
{
	u16 st = 0xffff;
	int r;

	if (!isp_live) {
		r = isp_bringup();
		if (r)
			return r;
		torch_up = 1;
	}
	r = cmd_send(what, pkt, sz, sz, &st);
	torch_log(what, pkt, 8, st, r);
	return r ? r : (st ? -EIO : 0);
}

static int torch_ma = 100;
module_param(torch_ma, int, 0644);
static int torch_level = 216;
module_param(torch_level, int, 0644);

static int torch_keep = 60;
module_param(torch_keep, int, 0644);

static void torch_idle_fn(struct work_struct *w)
{
	mutex_lock(&vc_isp);
	if (torch_up && !torch_on && !vstreaming && idle_off && isp_live) {
		isp_shutdown();
		torch_up = 0;
	}
	mutex_unlock(&vc_isp);
}
static DECLARE_DELAYED_WORK(torch_idle_work, torch_idle_fn);

static void torch_release(void)
{
	if (torch_up && !torch_on && !vstreaming && idle_off && isp_live)
		mod_delayed_work(system_wq, &torch_idle_work, max(torch_keep, 0) * HZ);
}

static int torch_bat_hot = 450, torch_bat_cut = 550;
static int torch_soc_hot = 95000, torch_soc_cut = 105000;
static int torch_low_cap = 5, torch_low_level = 63;
module_param(torch_bat_hot, int, 0644);
module_param(torch_bat_cut, int, 0644);
module_param(torch_soc_hot, int, 0644);
module_param(torch_soc_cut, int, 0644);
module_param(torch_low_cap, int, 0644);
module_param(torch_low_level, int, 0644);
static int torch_cap = 255, torch_sent, torch_hot;
module_param(torch_cap, int, 0444);

static int torch_limit(void)
{
	struct power_supply *ps = power_supply_get_by_name("macsmc-battery");
	union power_supply_propval v;
	int bt = 0, cap = 100, chg = 0, st = 0, lim = 255, hot, cut;
	struct thermal_zone_device *tz = thermal_zone_get_zone_by_name("soc-thermal");

	if (ps) {
		if (!power_supply_get_property(ps, POWER_SUPPLY_PROP_TEMP, &v))
			bt = v.intval;
		if (!power_supply_get_property(ps, POWER_SUPPLY_PROP_CAPACITY, &v))
			cap = v.intval;
		if (!power_supply_get_property(ps, POWER_SUPPLY_PROP_STATUS, &v))
			chg = v.intval == POWER_SUPPLY_STATUS_CHARGING || v.intval == POWER_SUPPLY_STATUS_FULL;
		power_supply_put(ps);
	}
	if (!IS_ERR_OR_NULL(tz) && thermal_zone_get_temp(tz, &st))
		st = 0;
	cut = bt >= torch_bat_cut || st >= torch_soc_cut;
	hot = bt >= torch_bat_hot || st >= torch_soc_hot;
	if (torch_hot && bt < torch_bat_hot - 30 && st < torch_soc_hot - 5000)
		torch_hot = 0;
	if (hot || cut)
		torch_hot = 1;
	if (torch_hot || (!chg && cap <= torch_low_cap))
		lim = torch_low_level;
	if (cut)
		lim = 0;
	return lim;
}

static int torch_apply(void)
{
	u32 pkt[0x40 / 4] = { 0, 0x603, torch_ch };
	int want;

	torch_cap = torch_limit();
	want = min(clamp(torch_level, 1, 255), torch_cap);
	if (want == torch_sent)
		return 0;
	if (!want) {
		pkt[1] = 0x602;
		torch_sent = 0;
		torch_cmd("LED_TORCH_OFF", pkt, 0xc);
		return -EBUSY;
	}
	pkt[3] = want;
	torch_sent = want;
	return torch_cmd("LED_TORCH_ON", pkt, 0x10);
}

static void torch_guard_fn(struct work_struct *w);
static DECLARE_DELAYED_WORK(torch_guard_work, torch_guard_fn);

static void torch_guard_fn(struct work_struct *w)
{
	mutex_lock(&vc_isp);
	if (torch_on && isp_live) {
		if (torch_apply() == -EBUSY) {
			torch_on = 0;
			torch_release();
		} else
			schedule_delayed_work(&torch_guard_work, 2 * HZ);
	}
	mutex_unlock(&vc_isp);
}

static int torch_set(const char *val, const struct kernel_param *kp)
{
	u32 pkt[0x40 / 4] = { 0, 0x602, 0 };
	int on, r = 0;

	if (kstrtoint(val, 0, &on))
		return -EINVAL;
	mutex_lock(&vc_isp);
	pkt[2] = torch_ch;
	if (on) {
		if (!isp_live) {
			r = isp_bringup();
			if (!r)
				torch_up = 1;
		}
		if (!torch_on)
			torch_sent = -1;
		if (!r)
			r = torch_apply();
	} else if (isp_live) {
		r = torch_cmd("LED_TORCH_OFF", pkt, 0xc);
		torch_sent = 0;
	}
	torch_on = on && !r;
	torch_release();
	mutex_unlock(&vc_isp);
	if (torch_on)
		mod_delayed_work(system_wq, &torch_guard_work, 2 * HZ);
	return r;
}

static int torch_get(char *buf, const struct kernel_param *kp)
{
	return sprintf(buf, "%d\n", torch_on);
}

static const struct kernel_param_ops torch_ops = { .set = torch_set, .get = torch_get };
module_param_cb(torch, &torch_ops, NULL, 0644);

static int rawcmd_set(const char *val, const struct kernel_param *kp)
{
	u32 pkt[0x100 / 4] = { 0 };
	char tmp[128], *p = tmp, *t;
	int n = 1, r;

	strscpy(tmp, val, sizeof(tmp));
	while ((t = strsep(&p, " \n")) && n < 16) {
		if (!*t)
			continue;
		if (kstrtou32(t, 16, &pkt[n]))
			return -EINVAL;
		n++;
	}
	if (n < 2)
		return -EINVAL;
	mutex_lock(&vc_isp);
	r = torch_cmd("RAWCMD", pkt, sizeof(pkt));
	torch_release();
	mutex_unlock(&vc_isp);
	return 0;
}

static const struct kernel_param_ops rawcmd_ops = { .set = rawcmd_set };
module_param_cb(rawcmd, &rawcmd_ops, NULL, 0200);

static int __init ispprobe_init(void)
{
	int i, ret = 0;

	pmgr = ioremap(PMGR_BASE, PMGR_SIZE);
	if (!pmgr)
		return -ENOMEM;
	if (rtmux_on) {
		u32 v = readl(pmgr + 0x802b0);

		writel((v & ~0xfu) | 0xf, pmgr + 0x802b0);
		mdelay(5);
		pr_info("ispprobe: rtmux 0x%08x -> 0x%08x\n", v, readl(pmgr + 0x802b0));
		iounmap(pmgr);
		return -EAGAIN;
	}
	for (i = 0; i < ARRAY_SIZE(pds); i++) {
		ret = pd_on(i);
		if (ret)
			goto out;
	}
	dprx_reset();
	isp = ioremap(ISP_BASE, 0x3681000);
	dart[0] = ioremap(DART0_PA, 0x4000);
	smmu = ioremap(SMMU_PA, 0x4000);
	if (pfdart)
		dart[1] = ioremap(DART1_PA, 0x4000);
	if (!isp || !dart[0] || !smmu) {
		ret = -ENOMEM;
		goto out;
	}
	pr_info("ispprobe: version 0x%08x (rev %u)\n", ird(ISP_VER), ird(ISP_VER) >> 16);
	gpio_log("initial");
	if (step < 3) {
		if (step >= 2)
			dart_log("read");
		goto out;
	}
	pdev = platform_device_register_simple("ispprobe", -1, NULL, 0);
	if (IS_ERR(pdev)) {
		ret = PTR_ERR(pdev);
		pdev = NULL;
		goto out;
	}
	dev = &pdev->dev;
	ret = dma_coerce_mask_and_coherent(dev, DMA_BIT_MASK(36));
	if (ret)
		goto out;
	ret = dart_init();
	if (ret)
		goto out;
	ret = fw_load();
	if (ret)
		goto out;
	if (step >= 7) {
		ret = sensor_power();
		if (ret)
			goto out;
	}
	if (pmubase) {
		u32 k;
		for (k = 0; k < 0x4000; k += SZ_4K)
			if (dart_map4k(PMU_IOVA + k, PMU_PA + k))
				pr_err("ispprobe: pmu map failed\n");
		pr_info("ispprobe: ISP power regs 0x%llx mapped at iova 0x%x\n", PMU_PA, PMU_IOVA);
	}
	if (dsid) {
		static const u64 dpa[4] = { 0x200014000ULL, 0x200014000ULL, 0x200014000ULL, 0x2000d4000ULL };
		int n;
		for (n = 0; n < 4; n++)
			if (dart_map4k(DSID_IOVA + n * SZ_4K, dpa[n]))
				pr_err("ispprobe: dsid map failed\n");
	}
	dart_enable();
	if (step < 4)
		goto out;
	ret = cpu_start();
	if (ret || step < 5)
		goto out;
	ret = stage_args();
	if (ret)
		goto out;
	ret = stage_chans();
	if (!ret && step >= 6) {
		iwr(ISP_MBOX_EN, ird(ISP_MBOX_EN));
		first_cmds();
		pr_info("ispprobe: %d fw log lines, %d shared allocs\n", term_lines, nsm);
	} else {
		msleep(300);
		chans_dump();
	}
	gpio_log("end");
	dart_log("end");
out:
	if (v4l2 && vcam_ok) {
		keep = 1;
		isp_live = vprep_ok;
		if (idle_off) {
			isp_shutdown();
			pr_info("ispprobe: ISP powered down until stream on\n");
		}
	}
	if (!keep)
		teardown();
	pr_info("ispprobe: done (%d)%s\n", ret, vcam_ok ? ", /dev/video ready" : "");
	if (!keep) {
		iounmap(pmgr);
		release_firmware(fw_keep);
		fw_keep = NULL;
	}
	return keep ? 0 : -EAGAIN;
}

static void __exit ispprobe_exit(void)
{
	cancel_delayed_work_sync(&torch_guard_work);
	cancel_delayed_work_sync(&torch_idle_work);
	if (vcam_ok)
		vcam_unregister();
	teardown();
	iounmap(pmgr);
	release_firmware(fw_keep);
}

module_init(ispprobe_init);
module_exit(ispprobe_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("A11 ISP probe");
