// SPDX-License-Identifier: GPL-2.0-only
#include <linux/kthread.h>
#include <media/v4l2-device.h>
#include <media/v4l2-ioctl.h>
#include <media/v4l2-fh.h>
#include <media/videobuf2-v4l2.h>
#include <media/videobuf2-vmalloc.h>

struct vcbuf {
	struct vb2_v4l2_buffer vb;
	struct list_head list;
};

static const struct { u32 w, h; } vsizes[] = { { 640, 480 }, { 1280, 720 }, { 1280, 960 } };
static const struct v4l2_fract vivals[] = { { 1, 30 }, { 1, 15 }, { 2, 15 }, { 1, 5 } };

static struct v4l2_device vc_v4l2;
static struct video_device vc_vdev;
static struct vb2_queue vc_q;
static DEFINE_MUTEX(vc_lock);
static DEFINE_MUTEX(vc_isp);
static int torch_on;
static int vtest;
module_param(vtest, int, 0644);
static int enc_cpu = 5;
module_param(enc_cpu, int, 0644);
static int vflip, hflip;
module_param(vflip, int, 0644);
module_param(hflip, int, 0644);

static void vc_flip_plane(u8 *p, int w, int h, bool v, bool hz)
{
	int x, y;
	u8 t;

	if (v)
		for (y = 0; y < h / 2; y++) {
			u8 *a = p + y * w, *b = p + (h - 1 - y) * w;

			for (x = 0; x < w; x++) {
				t = a[x]; a[x] = b[x]; b[x] = t;
			}
		}
	if (hz)
		for (y = 0; y < h; y++) {
			u8 *a = p + y * w;

			for (x = 0; x < w / 2; x++) {
				t = a[x]; a[x] = a[w - 1 - x]; a[w - 1 - x] = t;
			}
		}
}
static u64 vc_st_t, vc_st_scale, vc_st_enc;
static u32 vc_st_n;
static int vc_st_isp;
static DEFINE_SPINLOCK(vc_qlock);
static LIST_HEAD(vc_bufs);
static struct task_struct *vc_thread;
static u32 vc_w = 640, vc_h = 480, vc_seq;
static struct v4l2_fract vc_tpf = { 1, 30 };
static u8 *vc_y, *vc_u, *vc_v;
static struct jenc *vc_jenc;

static u32 vc_sizeimage(u32 w, u32 h)
{
	return w * h;
}

static void vc_pick(u32 *w, u32 *h)
{
	int i, best = 0;
	u32 bd = ~0u;

	for (i = 0; i < ARRAY_SIZE(vsizes); i++) {
		u32 d = abs((int)vsizes[i].w - (int)*w) + abs((int)vsizes[i].h - (int)*h);

		if (d < bd) {
			bd = d;
			best = i;
		}
	}
	*w = vsizes[best].w;
	*h = vsizes[best].h;
}

static void vc_fill_fmt(struct v4l2_pix_format *pix)
{
	vc_pick(&pix->width, &pix->height);
	pix->pixelformat = V4L2_PIX_FMT_MJPEG;
	pix->field = V4L2_FIELD_NONE;
	pix->bytesperline = 0;
	pix->sizeimage = vc_sizeimage(pix->width, pix->height);
	pix->colorspace = V4L2_COLORSPACE_JPEG;
	pix->ycbcr_enc = V4L2_YCBCR_ENC_DEFAULT;
	pix->quantization = V4L2_QUANTIZATION_DEFAULT;
	pix->xfer_func = V4L2_XFER_FUNC_DEFAULT;
	pix->flags = 0;
	pix->priv = 0;
}

static int vc_querycap(struct file *file, void *priv, struct v4l2_capability *cap)
{
	strscpy(cap->driver, "ip8cam", sizeof(cap->driver));
	strscpy(cap->card, "iPhone 8 camera", sizeof(cap->card));
	strscpy(cap->bus_info, "platform:ip8cam", sizeof(cap->bus_info));
	return 0;
}

static int vc_enum_fmt(struct file *file, void *priv, struct v4l2_fmtdesc *f)
{
	if (f->index)
		return -EINVAL;
	f->pixelformat = V4L2_PIX_FMT_MJPEG;
	f->flags = V4L2_FMT_FLAG_COMPRESSED;
	return 0;
}

static int vc_g_fmt(struct file *file, void *priv, struct v4l2_format *f)
{
	f->fmt.pix.width = vc_w;
	f->fmt.pix.height = vc_h;
	vc_fill_fmt(&f->fmt.pix);
	return 0;
}

static int vc_try_fmt(struct file *file, void *priv, struct v4l2_format *f)
{
	vc_fill_fmt(&f->fmt.pix);
	return 0;
}

static int vc_s_fmt(struct file *file, void *priv, struct v4l2_format *f)
{
	if (vb2_is_busy(&vc_q))
		return -EBUSY;
	vc_fill_fmt(&f->fmt.pix);
	vc_w = f->fmt.pix.width;
	vc_h = f->fmt.pix.height;
	return 0;
}

static int vc_enum_framesizes(struct file *file, void *priv, struct v4l2_frmsizeenum *fs)
{
	if (fs->pixel_format != V4L2_PIX_FMT_MJPEG || fs->index >= ARRAY_SIZE(vsizes))
		return -EINVAL;
	fs->type = V4L2_FRMSIZE_TYPE_DISCRETE;
	fs->discrete.width = vsizes[fs->index].w;
	fs->discrete.height = vsizes[fs->index].h;
	return 0;
}

static int vc_enum_frameintervals(struct file *file, void *priv, struct v4l2_frmivalenum *fi)
{
	u32 w = fi->width, h = fi->height;

	if (fi->pixel_format != V4L2_PIX_FMT_MJPEG || fi->index >= ARRAY_SIZE(vivals))
		return -EINVAL;
	vc_pick(&w, &h);
	if (w != fi->width || h != fi->height)
		return -EINVAL;
	fi->type = V4L2_FRMIVAL_TYPE_DISCRETE;
	fi->discrete = vivals[fi->index];
	return 0;
}

static int vc_g_parm(struct file *file, void *priv, struct v4l2_streamparm *a)
{
	if (a->type != V4L2_BUF_TYPE_VIDEO_CAPTURE)
		return -EINVAL;
	memset(&a->parm.capture, 0, sizeof(a->parm.capture));
	a->parm.capture.capability = V4L2_CAP_TIMEPERFRAME;
	a->parm.capture.timeperframe = vc_tpf;
	a->parm.capture.readbuffers = 2;
	return 0;
}

static int vc_s_parm(struct file *file, void *priv, struct v4l2_streamparm *a)
{
	struct v4l2_fract t;

	if (a->type != V4L2_BUF_TYPE_VIDEO_CAPTURE)
		return -EINVAL;
	t = a->parm.capture.timeperframe;
	if (t.numerator && t.denominator)
		vc_tpf = t;
	return vc_g_parm(file, priv, a);
}

static int vc_enum_input(struct file *file, void *priv, struct v4l2_input *in)
{
	if (in->index)
		return -EINVAL;
	strscpy(in->name, "Camera", sizeof(in->name));
	in->type = V4L2_INPUT_TYPE_CAMERA;
	return 0;
}

static int vc_g_input(struct file *file, void *priv, unsigned int *i)
{
	*i = 0;
	return 0;
}

static int vc_s_input(struct file *file, void *priv, unsigned int i)
{
	return i ? -EINVAL : 0;
}

static const struct v4l2_ioctl_ops vc_ioctl_ops = {
	.vidioc_querycap = vc_querycap,
	.vidioc_enum_fmt_vid_cap = vc_enum_fmt,
	.vidioc_g_fmt_vid_cap = vc_g_fmt,
	.vidioc_s_fmt_vid_cap = vc_s_fmt,
	.vidioc_try_fmt_vid_cap = vc_try_fmt,
	.vidioc_enum_framesizes = vc_enum_framesizes,
	.vidioc_enum_frameintervals = vc_enum_frameintervals,
	.vidioc_g_parm = vc_g_parm,
	.vidioc_s_parm = vc_s_parm,
	.vidioc_enum_input = vc_enum_input,
	.vidioc_g_input = vc_g_input,
	.vidioc_s_input = vc_s_input,
	.vidioc_reqbufs = vb2_ioctl_reqbufs,
	.vidioc_create_bufs = vb2_ioctl_create_bufs,
	.vidioc_prepare_buf = vb2_ioctl_prepare_buf,
	.vidioc_querybuf = vb2_ioctl_querybuf,
	.vidioc_qbuf = vb2_ioctl_qbuf,
	.vidioc_dqbuf = vb2_ioctl_dqbuf,
	.vidioc_expbuf = vb2_ioctl_expbuf,
	.vidioc_streamon = vb2_ioctl_streamon,
	.vidioc_streamoff = vb2_ioctl_streamoff,
};

static const struct v4l2_file_operations vc_fops = {
	.owner = THIS_MODULE,
	.open = v4l2_fh_open,
	.release = vb2_fop_release,
	.unlocked_ioctl = video_ioctl2,
	.mmap = vb2_fop_mmap,
	.poll = vb2_fop_poll,
	.read = vb2_fop_read,
};

static void vc_crop(u32 w, u32 h, int *cx, int *cy, int *cw, int *ch)
{
	int real_h = s_h * s_vmul;

	if ((u64)w * real_h > (u64)h * s_w) {
		*cw = s_w;
		*cx = 0;
		*ch = (int)((u64)s_w * h / w / s_vmul);
		*cy = (s_h - *ch) / 2;
	} else {
		*ch = s_h;
		*cy = 0;
		*cw = (int)((u64)real_h * w / h);
		*cx = (s_w - *cw) / 2;
	}
}

static void vc_deliver(void)
{
	struct vcbuf *b = NULL;
	unsigned long fl;
	int cx, cy, cw, ch;
	u32 n;
	u64 t0, t1, t2;

	spin_lock_irqsave(&vc_qlock, fl);
	if (!list_empty(&vc_bufs)) {
		b = list_first_entry(&vc_bufs, struct vcbuf, list);
		list_del(&b->list);
	}
	spin_unlock_irqrestore(&vc_qlock, fl);
	if (!b)
		return;
	vc_crop(vc_w, vc_h, &cx, &cy, &cw, &ch);
	t0 = ktime_get_ns();
	nv12_scale(vstage, s_stride, s_h, cx, cy, cw, ch, vc_y, vc_u, vc_v, vc_w, vc_h);
	if (vflip || hflip) {
		vc_flip_plane(vc_y, vc_w, vc_h, vflip, hflip);
		vc_flip_plane(vc_u, vc_w / 2, vc_h / 2, vflip, hflip);
		vc_flip_plane(vc_v, vc_w / 2, vc_h / 2, vflip, hflip);
	}
	if (vtest) {
		static const u8 bars[8][3] = { {235,128,128}, {210,16,146}, {170,166,16}, {145,54,34},
					       {106,202,222}, {81,90,240}, {41,240,110}, {16,128,128} };
		int x, y;

		for (y = 0; y < vc_h; y++)
			for (x = 0; x < vc_w; x++)
				vc_y[y * vc_w + x] = bars[x * 8 / vc_w][0];
		for (y = 0; y < vc_h / 2; y++)
			for (x = 0; x < vc_w / 2; x++) {
				vc_u[y * (vc_w / 2) + x] = bars[x * 16 / vc_w][1];
				vc_v[y * (vc_w / 2) + x] = bars[x * 16 / vc_w][2];
			}
	}
	t1 = ktime_get_ns();
	n = jpeg_encode(vc_jenc, vc_y, vc_u, vc_v, vc_w, vc_h, vb2_plane_vaddr(&b->vb.vb2_buf, 0),
			vb2_plane_size(&b->vb.vb2_buf, 0));
	t2 = ktime_get_ns();
	vc_st_scale += t1 - t0;
	vc_st_enc += t2 - t1;
	vc_st_n++;
	if (t2 - vc_st_t > NSEC_PER_SEC * 3) {
		if (vc_st_t)
			pr_info("ispprobe: 3s: isp %d frames, sent %u, scale %llu us, jpeg %llu us, %u bytes\n",
				nframes - vc_st_isp, vc_st_n, vc_st_scale / 1000 / vc_st_n, vc_st_enc / 1000 / vc_st_n, n);
		vc_st_t = t2;
		vc_st_isp = nframes;
		vc_st_n = 0;
		vc_st_scale = vc_st_enc = 0;
	}
	vb2_set_plane_payload(&b->vb.vb2_buf, 0, n);
	b->vb.vb2_buf.timestamp = ktime_get_ns();
	b->vb.sequence = vc_seq++;
	b->vb.field = V4L2_FIELD_NONE;
	vb2_buffer_done(&b->vb.vb2_buf, n ? VB2_BUF_STATE_DONE : VB2_BUF_STATE_ERROR);
}

static int vc_thread_fn(void *arg)
{
	while (!kthread_should_stop()) {
		mutex_lock(&vc_isp);
		service();
		stream_recycle();
		mutex_unlock(&vc_isp);
		usleep_range(1000, 2000);
	}
	return 0;
}

static struct task_struct *vc_enc_thread;

static int vc_enc_fn(void *arg)
{
	while (!kthread_should_stop()) {
		if (READ_ONCE(vframe_ready)) {
			smp_rmb();
			vc_deliver();
			smp_wmb();
			WRITE_ONCE(vframe_ready, 0);
		} else {
			usleep_range(1000, 2000);
		}
	}
	return 0;
}

static void vc_return_all(enum vb2_buffer_state st)
{
	struct vcbuf *b, *t;
	unsigned long fl;

	spin_lock_irqsave(&vc_qlock, fl);
	list_for_each_entry_safe(b, t, &vc_bufs, list) {
		list_del(&b->list);
		vb2_buffer_done(&b->vb.vb2_buf, st);
	}
	spin_unlock_irqrestore(&vc_qlock, fl);
}

static int vc_queue_setup(struct vb2_queue *q, unsigned int *nb, unsigned int *np,
			  unsigned int sizes[], struct device *alloc_devs[])
{
	u32 sz = vc_sizeimage(vc_w, vc_h);

	if (*np)
		return sizes[0] < sz ? -EINVAL : 0;
	*np = 1;
	sizes[0] = sz;
	return 0;
}

static int vc_buf_prepare(struct vb2_buffer *vb)
{
	return vb2_plane_size(vb, 0) < vc_sizeimage(vc_w, vc_h) ? -EINVAL : 0;
}

static void vc_buf_queue(struct vb2_buffer *vb)
{
	struct vcbuf *b = container_of(to_vb2_v4l2_buffer(vb), struct vcbuf, vb);
	unsigned long fl;

	spin_lock_irqsave(&vc_qlock, fl);
	list_add_tail(&b->list, &vc_bufs);
	spin_unlock_irqrestore(&vc_qlock, fl);
}

static int vc_start(struct vb2_queue *q, unsigned int count)
{
	int ret;

	vc_y = vmalloc(vc_w * vc_h);
	vc_u = vmalloc(vc_w * vc_h / 4);
	vc_v = vmalloc(vc_w * vc_h / 4);
	if (!vc_y || !vc_u || !vc_v) {
		ret = -ENOMEM;
		goto fail;
	}
	vc_seq = 0;
	vframe_ready = 0;
	vstreaming = 1;
	mutex_lock(&vc_isp);
	ret = isp_live ? 0 : isp_bringup();
	if (!ret && (s_w * 2 < vc_w || !s_h))
		ret = -EIO;
	if (!ret)
		ret = stream_start();
	mutex_unlock(&vc_isp);
	if (ret)
		goto fail;
	vc_enc_thread = kthread_create(vc_enc_fn, NULL, "ip8enc");
	if (IS_ERR(vc_enc_thread)) {
		vc_enc_thread = NULL;
	} else {
		if (enc_cpu >= 0 && cpu_online(enc_cpu))
			kthread_bind(vc_enc_thread, enc_cpu);
		set_user_nice(vc_enc_thread, -10);
		wake_up_process(vc_enc_thread);
	}
	vc_thread = kthread_run(vc_thread_fn, NULL, "ip8cam");
	if (IS_ERR(vc_thread)) {
		ret = PTR_ERR(vc_thread);
		vc_thread = NULL;
		if (vc_enc_thread) {
			kthread_stop(vc_enc_thread);
			vc_enc_thread = NULL;
		}
		mutex_lock(&vc_isp);
		stream_stop();
		mutex_unlock(&vc_isp);
		goto fail;
	}
	pr_info("ispprobe: v4l2 stream on %ux%u\n", vc_w, vc_h);
	return 0;
fail:
	vstreaming = 0;
	vfree(vc_y); vfree(vc_u); vfree(vc_v);
	vc_y = vc_u = vc_v = NULL;
	vc_return_all(VB2_BUF_STATE_QUEUED);
	return ret;
}

static void vc_stop(struct vb2_queue *q)
{
	if (vc_thread) {
		kthread_stop(vc_thread);
		vc_thread = NULL;
	}
	if (vc_enc_thread) {
		kthread_stop(vc_enc_thread);
		vc_enc_thread = NULL;
	}
	vstreaming = 0;
	mutex_lock(&vc_isp);
	if (isp_live) {
		stream_stop();
		if (idle_off && !torch_on)
			isp_shutdown();
	}
	mutex_unlock(&vc_isp);
	vframe_ready = 0;
	vc_return_all(VB2_BUF_STATE_ERROR);
	vfree(vc_y); vfree(vc_u); vfree(vc_v);
	vc_y = vc_u = vc_v = NULL;
	pr_info("ispprobe: v4l2 stream off, %u frames\n", vc_seq);
}

static const struct vb2_ops vc_qops = {
	.queue_setup = vc_queue_setup,
	.buf_prepare = vc_buf_prepare,
	.buf_queue = vc_buf_queue,
	.start_streaming = vc_start,
	.stop_streaming = vc_stop,
};

static void vc_vdev_release(struct video_device *vd)
{
}

static int vcam_register(void)
{
	int ret;

	vstage = vmalloc(s_stride * s_h * 3 / 2);
	vc_jenc = kzalloc(sizeof(*vc_jenc), GFP_KERNEL);
	if (!vstage || !vc_jenc)
		return -ENOMEM;
	jenc_init(vc_jenc, 85);
	lut_init();
	strscpy(vc_v4l2.name, "ip8cam", sizeof(vc_v4l2.name));
	ret = v4l2_device_register(dev, &vc_v4l2);
	if (ret)
		return ret;
	vc_q.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	vc_q.io_modes = VB2_MMAP | VB2_READ;
	vc_q.drv_priv = NULL;
	vc_q.buf_struct_size = sizeof(struct vcbuf);
	vc_q.ops = &vc_qops;
	vc_q.mem_ops = &vb2_vmalloc_memops;
	vc_q.timestamp_flags = V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC;
	vc_q.min_queued_buffers = 1;
	vc_q.lock = &vc_lock;
	vc_q.dev = dev;
	ret = vb2_queue_init(&vc_q);
	if (ret)
		goto err;
	strscpy(vc_vdev.name, "ip8cam", sizeof(vc_vdev.name));
	vc_vdev.v4l2_dev = &vc_v4l2;
	vc_vdev.fops = &vc_fops;
	vc_vdev.ioctl_ops = &vc_ioctl_ops;
	vc_vdev.release = vc_vdev_release;
	vc_vdev.lock = &vc_lock;
	vc_vdev.queue = &vc_q;
	vc_vdev.device_caps = V4L2_CAP_VIDEO_CAPTURE | V4L2_CAP_STREAMING | V4L2_CAP_READWRITE;
	ret = video_register_device(&vc_vdev, VFL_TYPE_VIDEO, -1);
	if (ret)
		goto err;
	pr_info("ispprobe: registered %s (stream %ux%u stride %u)\n",
		video_device_node_name(&vc_vdev), s_w, s_h, s_stride);
	return 0;
err:
	v4l2_device_unregister(&vc_v4l2);
	return ret;
}

static void vcam_unregister(void)
{
	video_unregister_device(&vc_vdev);
	v4l2_device_unregister(&vc_v4l2);
	vfree(vstage);
	vstage = NULL;
	kfree(vc_jenc);
	vc_jenc = NULL;
}
