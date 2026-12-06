// SPDX-License-Identifier: GPL-2.0-only

static const unsigned char jzz[64] = {
	0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
	12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
	35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
	58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

static const unsigned char jq_lum[64] = {
	16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55,
	14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62,
	18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92,
	49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99,
};

static const unsigned char jq_chr[64] = {
	17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99,
	24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99,
	99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
	99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
};

static const unsigned char jb_dcl[16] = { 0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 };
static const unsigned char jb_dcc[16] = { 0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0 };
static const unsigned char jv_dc[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
static const unsigned char jb_acl[16] = { 0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d };
static const unsigned char jv_acl[162] = {
	0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07,
	0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xa1, 0x08, 0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0,
	0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0a, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x25, 0x26, 0x27, 0x28,
	0x29, 0x2a, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
	0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69,
	0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
	0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7,
	0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5,
	0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe1, 0xe2,
	0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8,
	0xf9, 0xfa,
};
static const unsigned char jb_acc[16] = { 0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77 };
static const unsigned char jv_acc[162] = {
	0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71,
	0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0,
	0x15, 0x62, 0x72, 0xd1, 0x0a, 0x16, 0x24, 0x34, 0xe1, 0x25, 0xf1, 0x17, 0x18, 0x19, 0x1a, 0x26,
	0x27, 0x28, 0x29, 0x2a, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
	0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68,
	0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
	0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5,
	0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3,
	0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda,
	0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8,
	0xf9, 0xfa,
};


struct jhuff { unsigned short code[256]; unsigned char len[256]; };

struct jenc {
	unsigned char ql[64], qc[64];
	unsigned int rl[64], rc[64];
	struct jhuff dcl, dcc, acl, acc;
	unsigned char *out;
	unsigned int pos, cap;
	unsigned int bitbuf, bitcnt;
	int over;
};

static void jhuff_build(struct jhuff *h, const unsigned char *bits, const unsigned char *vals)
{
	unsigned int code = 0, k = 0, l, i;

	for (l = 1; l <= 16; l++) {
		for (i = 0; i < bits[l - 1]; i++) {
			h->code[vals[k]] = code;
			h->len[vals[k]] = l;
			code++;
			k++;
		}
		code <<= 1;
	}
}

static void jenc_init(struct jenc *e, int quality)
{
	int i, s = quality < 50 ? 5000 / quality : 200 - quality * 2;

	for (i = 0; i < 64; i++) {
		int a = (jq_lum[i] * s + 50) / 100, b = (jq_chr[i] * s + 50) / 100;

		e->ql[i] = a < 1 ? 1 : a > 255 ? 255 : a;
		e->qc[i] = b < 1 ? 1 : b > 255 ? 255 : b;
		e->rl[i] = ((1u << 24) + e->ql[i] * 4) / (e->ql[i] * 8);
		e->rc[i] = ((1u << 24) + e->qc[i] * 4) / (e->qc[i] * 8);
	}
	jhuff_build(&e->dcl, jb_dcl, jv_dc);
	jhuff_build(&e->dcc, jb_dcc, jv_dc);
	jhuff_build(&e->acl, jb_acl, jv_acl);
	jhuff_build(&e->acc, jb_acc, jv_acc);
}

static void jput(struct jenc *e, unsigned char b)
{
	if (e->pos < e->cap)
		e->out[e->pos++] = b;
	else
		e->over = 1;
}

static void jput16(struct jenc *e, unsigned int v)
{
	jput(e, v >> 8);
	jput(e, v & 0xff);
}

static void jbits(struct jenc *e, unsigned int code, unsigned int len)
{
	e->bitbuf = (e->bitbuf << len) | (code & ((1u << len) - 1));
	e->bitcnt += len;
	while (e->bitcnt >= 8) {
		unsigned char b = (e->bitbuf >> (e->bitcnt - 8)) & 0xff;

		jput(e, b);
		if (b == 0xff)
			jput(e, 0);
		e->bitcnt -= 8;
	}
}

static void jflush(struct jenc *e)
{
	if (e->bitcnt)
		jbits(e, 0x7f, 8 - e->bitcnt);
}

static unsigned int jcat(int v)
{
	unsigned int n = 0, a = v < 0 ? -v : v;

	while (a) {
		n++;
		a >>= 1;
	}
	return n;
}

static void jvalue(struct jenc *e, int v, unsigned int n)
{
	if (v < 0)
		v += (1 << n) - 1;
	jbits(e, v, n);
}

#define JC_BITS 13
#define JP_BITS 2
#define JDS(x, n) (((x) + (1 << ((n) - 1))) >> (n))

static void jfdct(int *d)
{
	int i, *p;

	for (i = 0, p = d; i < 8; i++, p += 8) {
		int t0 = p[0] + p[7], t7 = p[0] - p[7], t1 = p[1] + p[6], t6 = p[1] - p[6];
		int t2 = p[2] + p[5], t5 = p[2] - p[5], t3 = p[3] + p[4], t4 = p[3] - p[4];
		int t10 = t0 + t3, t13 = t0 - t3, t11 = t1 + t2, t12 = t1 - t2, z1, z2, z3, z4, z5;

		p[0] = (t10 + t11) << JP_BITS;
		p[4] = (t10 - t11) << JP_BITS;
		z1 = (t12 + t13) * 4433;
		p[2] = JDS(z1 + t13 * 6270, JC_BITS - JP_BITS);
		p[6] = JDS(z1 - t12 * 15137, JC_BITS - JP_BITS);
		z1 = t4 + t7; z2 = t5 + t6; z3 = t4 + t6; z4 = t5 + t7;
		z5 = (z3 + z4) * 9633;
		t4 *= 2446; t5 *= 16819; t6 *= 25172; t7 *= 12299;
		z1 *= -7373; z2 *= -20995; z3 *= -16069; z4 *= -3196;
		z3 += z5; z4 += z5;
		p[7] = JDS(t4 + z1 + z3, JC_BITS - JP_BITS);
		p[5] = JDS(t5 + z2 + z4, JC_BITS - JP_BITS);
		p[3] = JDS(t6 + z2 + z3, JC_BITS - JP_BITS);
		p[1] = JDS(t7 + z1 + z4, JC_BITS - JP_BITS);
	}
	for (i = 0, p = d; i < 8; i++, p++) {
		int t0 = p[0] + p[56], t7 = p[0] - p[56], t1 = p[8] + p[48], t6 = p[8] - p[48];
		int t2 = p[16] + p[40], t5 = p[16] - p[40], t3 = p[24] + p[32], t4 = p[24] - p[32];
		int t10 = t0 + t3, t13 = t0 - t3, t11 = t1 + t2, t12 = t1 - t2, z1, z2, z3, z4, z5;

		p[0] = JDS(t10 + t11, JP_BITS);
		p[32] = JDS(t10 - t11, JP_BITS);
		z1 = (t12 + t13) * 4433;
		p[16] = JDS(z1 + t13 * 6270, JC_BITS + JP_BITS);
		p[48] = JDS(z1 - t12 * 15137, JC_BITS + JP_BITS);
		z1 = t4 + t7; z2 = t5 + t6; z3 = t4 + t6; z4 = t5 + t7;
		z5 = (z3 + z4) * 9633;
		t4 *= 2446; t5 *= 16819; t6 *= 25172; t7 *= 12299;
		z1 *= -7373; z2 *= -20995; z3 *= -16069; z4 *= -3196;
		z3 += z5; z4 += z5;
		p[56] = JDS(t4 + z1 + z3, JC_BITS + JP_BITS);
		p[40] = JDS(t5 + z2 + z4, JC_BITS + JP_BITS);
		p[24] = JDS(t6 + z2 + z3, JC_BITS + JP_BITS);
		p[8] = JDS(t7 + z1 + z4, JC_BITS + JP_BITS);
	}
}

static void jblock(struct jenc *e, const unsigned char *src, int stride, const unsigned char *q,
		   const struct jhuff *dc, const struct jhuff *ac, int *pred)
{
	int f[64], x, y, run, k;
	const unsigned int *rq = q == e->ql ? e->rl : e->rc;
	unsigned int n;

	for (y = 0; y < 8; y++)
		for (x = 0; x < 8; x++)
			f[y * 8 + x] = (int)src[y * stride + x] - 128;
	jfdct(f);
	for (k = 0; k < 64; k++) {
		int c = f[k];
		unsigned int m = (unsigned int)(((unsigned long long)(c < 0 ? -c : c) * rq[k] + (1u << 23)) >> 24);

		f[k] = c < 0 ? -(int)m : (int)m;
	}
	x = f[0] - *pred;
	*pred = f[0];
	n = jcat(x);
	jbits(e, dc->code[n], dc->len[n]);
	if (n)
		jvalue(e, x, n);
	run = 0;
	for (k = 1; k < 64; k++) {
		int c = f[jzz[k]];

		if (!c) {
			run++;
			continue;
		}
		while (run > 15) {
			jbits(e, ac->code[0xf0], ac->len[0xf0]);
			run -= 16;
		}
		n = jcat(c);
		jbits(e, ac->code[(run << 4) | n], ac->len[(run << 4) | n]);
		jvalue(e, c, n);
		run = 0;
	}
	if (run)
		jbits(e, ac->code[0], ac->len[0]);
}

static void jdht(struct jenc *e, int cls, const unsigned char *bits, const unsigned char *vals)
{
	int i, n = 0;

	for (i = 0; i < 16; i++)
		n += bits[i];
	jput(e, cls);
	for (i = 0; i < 16; i++)
		jput(e, bits[i]);
	for (i = 0; i < n; i++)
		jput(e, vals[i]);
}

static unsigned int jpeg_encode(struct jenc *e, const unsigned char *py, const unsigned char *pu,
				const unsigned char *pv, int w, int h, unsigned char *out, unsigned int cap)
{
	int i, mx, my, py_, pu_, pv_;

	e->out = out;
	e->cap = cap;
	e->pos = 0;
	e->bitbuf = 0;
	e->bitcnt = 0;
	e->over = 0;
	jput16(e, 0xffd8);
	jput16(e, 0xffe0);
	jput16(e, 16);
	jput(e, 'J'); jput(e, 'F'); jput(e, 'I'); jput(e, 'F'); jput(e, 0);
	jput16(e, 0x0101); jput(e, 0); jput16(e, 1); jput16(e, 1); jput(e, 0); jput(e, 0);
	jput16(e, 0xffdb);
	jput16(e, 2 + 2 * 65);
	jput(e, 0);
	for (i = 0; i < 64; i++)
		jput(e, e->ql[jzz[i]]);
	jput(e, 1);
	for (i = 0; i < 64; i++)
		jput(e, e->qc[jzz[i]]);
	jput16(e, 0xffc0);
	jput16(e, 17);
	jput(e, 8);
	jput16(e, h);
	jput16(e, w);
	jput(e, 3);
	jput(e, 1); jput(e, 0x22); jput(e, 0);
	jput(e, 2); jput(e, 0x11); jput(e, 1);
	jput(e, 3); jput(e, 0x11); jput(e, 1);
	jput16(e, 0xffc4);
	jput16(e, 2 + 4 * 17 + 12 + 12 + 162 + 162);
	jdht(e, 0x00, jb_dcl, jv_dc);
	jdht(e, 0x10, jb_acl, jv_acl);
	jdht(e, 0x01, jb_dcc, jv_dc);
	jdht(e, 0x11, jb_acc, jv_acc);
	jput16(e, 0xffda);
	jput16(e, 12);
	jput(e, 3);
	jput(e, 1); jput(e, 0x00);
	jput(e, 2); jput(e, 0x11);
	jput(e, 3); jput(e, 0x11);
	jput(e, 0); jput(e, 63); jput(e, 0);
	py_ = pu_ = pv_ = 0;
	for (my = 0; my < h / 16 && !e->over; my++)
		for (mx = 0; mx < w / 16; mx++) {
			const unsigned char *yb = py + my * 16 * w + mx * 16;

			jblock(e, yb, w, e->ql, &e->dcl, &e->acl, &py_);
			jblock(e, yb + 8, w, e->ql, &e->dcl, &e->acl, &py_);
			jblock(e, yb + 8 * w, w, e->ql, &e->dcl, &e->acl, &py_);
			jblock(e, yb + 8 * w + 8, w, e->ql, &e->dcl, &e->acl, &py_);
			jblock(e, pu + my * 8 * (w / 2) + mx * 8, w / 2, e->qc, &e->dcc, &e->acc, &pu_);
			jblock(e, pv + my * 8 * (w / 2) + mx * 8, w / 2, e->qc, &e->dcc, &e->acc, &pv_);
		}
	jflush(e);
	jput16(e, 0xffd9);
	return e->over ? 0 : e->pos;
}

static unsigned char ylut[256], clut[256];

static void lut_init(void)
{
	int i;

	for (i = 0; i < 256; i++) {
		int v = (i - 16) * 1000 / 219, c;

		v = v < 0 ? 0 : v > 1000 ? 1000 : v;
		v = v + (int)((long long)300 * v * (1000 - v) / 1000 * (2 * v - 1000) / 1000000);
		v = v < 0 ? 0 : v > 1000 ? 1000 : v;
		ylut[i] = v * 255 / 1000;
		c = 128 + (i - 128) * 255 * 125 / (224 * 100);
		clut[i] = c < 0 ? 0 : c > 255 ? 255 : c;
	}
}

static unsigned short sx0[2048], sx1[2048], cx0[1024], cx1[1024];

static void nv12_scale(const unsigned char *src, int s, int sh, int cx, int cy, int cw, int ch,
		       unsigned char *py, unsigned char *pu, unsigned char *pv, int w, int h)
{
	const unsigned char *uv = src + s * sh;
	int x, y, i, j;

	if (w > 2048)
		return;
	for (x = 0; x < w; x++) {
		int a = cx + (int)((long long)x * cw / w), b = cx + (int)((long long)(x + 1) * cw / w);

		if (b <= a)
			b = a + 1;
		if (b - a > 4)
			b = a + 4;
		sx0[x] = a;
		sx1[x] = b;
	}
	for (x = 0; x < w / 2; x++) {
		int a = (cx + (int)((long long)(2 * x) * cw / w)) / 2;
		int b = (cx + (int)((long long)(2 * x + 2) * cw / w)) / 2;

		if (b <= a)
			b = a + 1;
		if (b - a > 4)
			b = a + 4;
		cx0[x] = a;
		cx1[x] = b;
	}
	for (y = 0; y < h; y++) {
		int y0 = cy + (int)((long long)y * ch / h), y1 = cy + (int)((long long)(y + 1) * ch / h);
		unsigned char *o = py + y * w;

		if (y1 <= y0)
			y1 = y0 + 1;
		if (y1 - y0 > 2)
			y1 = y0 + 2;
		if (y1 - y0 == 2) {
			const unsigned char *r0 = src + y0 * s, *r1 = r0 + s;

			for (x = 0; x < w; x++) {
				unsigned int sum = 0, n = (sx1[x] - sx0[x]) * 2;

				for (i = sx0[x]; i < sx1[x]; i++)
					sum += r0[i] + r1[i];
				o[x] = ylut[(sum + n / 2) / n];
			}
		} else {
			const unsigned char *r0 = src + y0 * s;

			for (x = 0; x < w; x++) {
				unsigned int sum = 0, n = sx1[x] - sx0[x];

				for (i = sx0[x]; i < sx1[x]; i++)
					sum += r0[i];
				o[x] = ylut[(sum + n / 2) / n];
			}
		}
	}
	for (y = 0; y < h / 2; y++) {
		int y0 = (cy + (int)((long long)(2 * y) * ch / h)) / 2;
		int y1 = (cy + (int)((long long)(2 * y + 2) * ch / h)) / 2;
		unsigned char *ou = pu + y * (w / 2), *ov = pv + y * (w / 2);

		if (y1 <= y0)
			y1 = y0 + 1;
		if (y1 - y0 > 2)
			y1 = y0 + 2;
		for (x = 0; x < w / 2; x++) {
			unsigned int su = 0, sv = 0, n = 0;

			for (j = y0; j < y1; j++) {
				const unsigned char *r = uv + j * s;

				for (i = cx0[x]; i < cx1[x]; i++, n++) {
					su += r[2 * i];
					sv += r[2 * i + 1];
				}
			}
			ou[x] = clut[(su + n / 2) / n];
			ov[x] = clut[(sv + n / 2) / n];
		}
	}
}
