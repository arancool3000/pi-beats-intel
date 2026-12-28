#define V static inline __attribute__((always_inline))
V void rc(uint32x4_t *a, uint32x4_t *e, uint32x4_t w) { uint32x4_t r; __asm__("sha1h %s1, %s0\n\tsha1c %q0, %s2, %3.4s" : "+w"(*a), "=&w"(r) : "w"(*e), "w"(w)); *e = r; }
V void rp(uint32x4_t *a, uint32x4_t *e, uint32x4_t w) { uint32x4_t r; __asm__("sha1h %s1, %s0\n\tsha1p %q0, %s2, %3.4s" : "+w"(*a), "=&w"(r) : "w"(*e), "w"(w)); *e = r; }
V void rm(uint32x4_t *a, uint32x4_t *e, uint32x4_t w) { uint32x4_t r; __asm__("sha1h %s1, %s0\n\tsha1m %q0, %s2, %3.4s" : "+w"(*a), "=&w"(r) : "w"(*e), "w"(w)); *e = r; }
V void r2(uint32x4_t *a, uint32x4_t *e, uint32x4_t w) { uint32x4_t r; __asm__("mov %2.16b, %0.16b\n\tsha256h %q0, %q1, %3.4s\n\tsha256h2 %q1, %q2, %3.4s" : "+w"(*a), "+w"(*e), "=&w"(r) : "w"(w)); }
static __attribute__((noinline)) void sha11(uint32_t (*st)[8], const uint8_t **p, size_t blocks) {
const uint8_t *p0=p[0]; uint32x4_t a0=vld1q_u32(st[0]), e0=vld1q_lane_u32(st[0]+4,vdupq_n_u32(0),0);
const uint32x4_t k0=vdupq_n_u32(0x5A827999),k1=vdupq_n_u32(0x6ED9EBA1),k2=vdupq_n_u32(0x8F1BBCDC),k3=vdupq_n_u32(0xCA62C1D6);
while (blocks--) {
uint32x4_t s0=a0, t0=e0; uint8x16x4_t m0=vld1q_u8_x4(p0); p0+=64;uint32x4_t w00=vreinterpretq_u32_u8(vrev32q_u8(m0.val[0]));uint32x4_t w01=vreinterpretq_u32_u8(vrev32q_u8(m0.val[1]));uint32x4_t w02=vreinterpretq_u32_u8(vrev32q_u8(m0.val[2]));uint32x4_t w03=vreinterpretq_u32_u8(vrev32q_u8(m0.val[3]));
uint32x4_t x0_0=vaddq_u32(w00,k0);
rc(&a0,&e0,x0_0);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
uint32x4_t x0_1=vaddq_u32(w01,k0);
rc(&a0,&e0,x0_1);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
uint32x4_t x0_2=vaddq_u32(w02,k0);
rc(&a0,&e0,x0_2);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
uint32x4_t x0_3=vaddq_u32(w03,k0);
rc(&a0,&e0,x0_3);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
uint32x4_t x0_4=vaddq_u32(w00,k0);
rc(&a0,&e0,x0_4);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
uint32x4_t x0_5=vaddq_u32(w01,k1);
rp(&a0,&e0,x0_5);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
uint32x4_t x0_6=vaddq_u32(w02,k1);
rp(&a0,&e0,x0_6);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
uint32x4_t x0_7=vaddq_u32(w03,k1);
rp(&a0,&e0,x0_7);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
uint32x4_t x0_8=vaddq_u32(w00,k1);
rp(&a0,&e0,x0_8);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
uint32x4_t x0_9=vaddq_u32(w01,k1);
rp(&a0,&e0,x0_9);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
uint32x4_t x0_10=vaddq_u32(w02,k2);
rm(&a0,&e0,x0_10);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
uint32x4_t x0_11=vaddq_u32(w03,k2);
rm(&a0,&e0,x0_11);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
uint32x4_t x0_12=vaddq_u32(w00,k2);
rm(&a0,&e0,x0_12);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
uint32x4_t x0_13=vaddq_u32(w01,k2);
rm(&a0,&e0,x0_13);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
uint32x4_t x0_14=vaddq_u32(w02,k2);
rm(&a0,&e0,x0_14);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
uint32x4_t x0_15=vaddq_u32(w03,k3);
rp(&a0,&e0,x0_15);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
uint32x4_t x0_16=vaddq_u32(w00,k3);
rp(&a0,&e0,x0_16);
uint32x4_t x0_17=vaddq_u32(w01,k3);
rp(&a0,&e0,x0_17);
uint32x4_t x0_18=vaddq_u32(w02,k3);
rp(&a0,&e0,x0_18);
uint32x4_t x0_19=vaddq_u32(w03,k3);
rp(&a0,&e0,x0_19);
a0=vaddq_u32(a0,s0); e0=vaddq_u32(e0,t0);
}
vst1q_u32(st[0],a0); st[0][4]=vgetq_lane_u32(e0,0);
}
static __attribute__((noinline)) void sha2561(uint32_t (*st)[8], const uint8_t **p, size_t blocks) {
const uint8_t *p0=p[0]; uint32x4_t a0=vld1q_u32(st[0]), e0=vld1q_u32(st[0]+4);
while (blocks--) {
uint32x4_t s0=a0, t0=e0; uint8x16x4_t m0=vld1q_u8_x4(p0); p0+=64;uint32x4_t w00=vreinterpretq_u32_u8(vrev32q_u8(m0.val[0]));uint32x4_t w01=vreinterpretq_u32_u8(vrev32q_u8(m0.val[1]));uint32x4_t w02=vreinterpretq_u32_u8(vrev32q_u8(m0.val[2]));uint32x4_t w03=vreinterpretq_u32_u8(vrev32q_u8(m0.val[3]));
{ uint32x4_t c=vld1q_u32(K256+0);
uint32x4_t x0_0=vaddq_u32(w00,c);
r2(&a0,&e0,x0_0);
w00=vsha256su1q_u32(vsha256su0q_u32(w00,w01),w02,w03);
}
{ uint32x4_t c=vld1q_u32(K256+4);
uint32x4_t x0_1=vaddq_u32(w01,c);
r2(&a0,&e0,x0_1);
w01=vsha256su1q_u32(vsha256su0q_u32(w01,w02),w03,w00);
}
{ uint32x4_t c=vld1q_u32(K256+8);
uint32x4_t x0_2=vaddq_u32(w02,c);
r2(&a0,&e0,x0_2);
w02=vsha256su1q_u32(vsha256su0q_u32(w02,w03),w00,w01);
}
{ uint32x4_t c=vld1q_u32(K256+12);
uint32x4_t x0_3=vaddq_u32(w03,c);
r2(&a0,&e0,x0_3);
w03=vsha256su1q_u32(vsha256su0q_u32(w03,w00),w01,w02);
}
{ uint32x4_t c=vld1q_u32(K256+16);
uint32x4_t x0_4=vaddq_u32(w00,c);
r2(&a0,&e0,x0_4);
w00=vsha256su1q_u32(vsha256su0q_u32(w00,w01),w02,w03);
}
{ uint32x4_t c=vld1q_u32(K256+20);
uint32x4_t x0_5=vaddq_u32(w01,c);
r2(&a0,&e0,x0_5);
w01=vsha256su1q_u32(vsha256su0q_u32(w01,w02),w03,w00);
}
{ uint32x4_t c=vld1q_u32(K256+24);
uint32x4_t x0_6=vaddq_u32(w02,c);
r2(&a0,&e0,x0_6);
w02=vsha256su1q_u32(vsha256su0q_u32(w02,w03),w00,w01);
}
{ uint32x4_t c=vld1q_u32(K256+28);
uint32x4_t x0_7=vaddq_u32(w03,c);
r2(&a0,&e0,x0_7);
w03=vsha256su1q_u32(vsha256su0q_u32(w03,w00),w01,w02);
}
{ uint32x4_t c=vld1q_u32(K256+32);
uint32x4_t x0_8=vaddq_u32(w00,c);
r2(&a0,&e0,x0_8);
w00=vsha256su1q_u32(vsha256su0q_u32(w00,w01),w02,w03);
}
{ uint32x4_t c=vld1q_u32(K256+36);
uint32x4_t x0_9=vaddq_u32(w01,c);
r2(&a0,&e0,x0_9);
w01=vsha256su1q_u32(vsha256su0q_u32(w01,w02),w03,w00);
}
{ uint32x4_t c=vld1q_u32(K256+40);
uint32x4_t x0_10=vaddq_u32(w02,c);
r2(&a0,&e0,x0_10);
w02=vsha256su1q_u32(vsha256su0q_u32(w02,w03),w00,w01);
}
{ uint32x4_t c=vld1q_u32(K256+44);
uint32x4_t x0_11=vaddq_u32(w03,c);
r2(&a0,&e0,x0_11);
w03=vsha256su1q_u32(vsha256su0q_u32(w03,w00),w01,w02);
}
{ uint32x4_t c=vld1q_u32(K256+48);
uint32x4_t x0_12=vaddq_u32(w00,c);
r2(&a0,&e0,x0_12);
}
{ uint32x4_t c=vld1q_u32(K256+52);
uint32x4_t x0_13=vaddq_u32(w01,c);
r2(&a0,&e0,x0_13);
}
{ uint32x4_t c=vld1q_u32(K256+56);
uint32x4_t x0_14=vaddq_u32(w02,c);
r2(&a0,&e0,x0_14);
}
{ uint32x4_t c=vld1q_u32(K256+60);
uint32x4_t x0_15=vaddq_u32(w03,c);
r2(&a0,&e0,x0_15);
}
a0=vaddq_u32(a0,s0); e0=vaddq_u32(e0,t0);
}
vst1q_u32(st[0],a0); vst1q_u32(st[0]+4,e0);
}
static __attribute__((noinline)) void sha12(uint32_t (*st)[8], const uint8_t **p, size_t blocks) {
const uint8_t *p0=p[0]; uint32x4_t a0=vld1q_u32(st[0]), e0=vld1q_lane_u32(st[0]+4,vdupq_n_u32(0),0);
const uint8_t *p1=p[1]; uint32x4_t a1=vld1q_u32(st[1]), e1=vld1q_lane_u32(st[1]+4,vdupq_n_u32(0),0);
const uint32x4_t k0=vdupq_n_u32(0x5A827999),k1=vdupq_n_u32(0x6ED9EBA1),k2=vdupq_n_u32(0x8F1BBCDC),k3=vdupq_n_u32(0xCA62C1D6);
while (blocks--) {
uint32x4_t s0=a0, t0=e0; uint8x16x4_t m0=vld1q_u8_x4(p0); p0+=64;uint32x4_t w00=vreinterpretq_u32_u8(vrev32q_u8(m0.val[0]));uint32x4_t w01=vreinterpretq_u32_u8(vrev32q_u8(m0.val[1]));uint32x4_t w02=vreinterpretq_u32_u8(vrev32q_u8(m0.val[2]));uint32x4_t w03=vreinterpretq_u32_u8(vrev32q_u8(m0.val[3]));
uint32x4_t s1=a1, t1=e1; uint8x16x4_t m1=vld1q_u8_x4(p1); p1+=64;uint32x4_t w10=vreinterpretq_u32_u8(vrev32q_u8(m1.val[0]));uint32x4_t w11=vreinterpretq_u32_u8(vrev32q_u8(m1.val[1]));uint32x4_t w12=vreinterpretq_u32_u8(vrev32q_u8(m1.val[2]));uint32x4_t w13=vreinterpretq_u32_u8(vrev32q_u8(m1.val[3]));
uint32x4_t x0_0=vaddq_u32(w00,k0);
uint32x4_t x1_0=vaddq_u32(w10,k0);
rc(&a0,&e0,x0_0);
rc(&a1,&e1,x1_0);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
w10=vsha1su1q_u32(vsha1su0q_u32(w10,w11,w12),w13);
uint32x4_t x0_1=vaddq_u32(w01,k0);
uint32x4_t x1_1=vaddq_u32(w11,k0);
rc(&a0,&e0,x0_1);
rc(&a1,&e1,x1_1);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
w11=vsha1su1q_u32(vsha1su0q_u32(w11,w12,w13),w10);
uint32x4_t x0_2=vaddq_u32(w02,k0);
uint32x4_t x1_2=vaddq_u32(w12,k0);
rc(&a0,&e0,x0_2);
rc(&a1,&e1,x1_2);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
w12=vsha1su1q_u32(vsha1su0q_u32(w12,w13,w10),w11);
uint32x4_t x0_3=vaddq_u32(w03,k0);
uint32x4_t x1_3=vaddq_u32(w13,k0);
rc(&a0,&e0,x0_3);
rc(&a1,&e1,x1_3);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
w13=vsha1su1q_u32(vsha1su0q_u32(w13,w10,w11),w12);
uint32x4_t x0_4=vaddq_u32(w00,k0);
uint32x4_t x1_4=vaddq_u32(w10,k0);
rc(&a0,&e0,x0_4);
rc(&a1,&e1,x1_4);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
w10=vsha1su1q_u32(vsha1su0q_u32(w10,w11,w12),w13);
uint32x4_t x0_5=vaddq_u32(w01,k1);
uint32x4_t x1_5=vaddq_u32(w11,k1);
rp(&a0,&e0,x0_5);
rp(&a1,&e1,x1_5);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
w11=vsha1su1q_u32(vsha1su0q_u32(w11,w12,w13),w10);
uint32x4_t x0_6=vaddq_u32(w02,k1);
uint32x4_t x1_6=vaddq_u32(w12,k1);
rp(&a0,&e0,x0_6);
rp(&a1,&e1,x1_6);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
w12=vsha1su1q_u32(vsha1su0q_u32(w12,w13,w10),w11);
uint32x4_t x0_7=vaddq_u32(w03,k1);
uint32x4_t x1_7=vaddq_u32(w13,k1);
rp(&a0,&e0,x0_7);
rp(&a1,&e1,x1_7);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
w13=vsha1su1q_u32(vsha1su0q_u32(w13,w10,w11),w12);
uint32x4_t x0_8=vaddq_u32(w00,k1);
uint32x4_t x1_8=vaddq_u32(w10,k1);
rp(&a0,&e0,x0_8);
rp(&a1,&e1,x1_8);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
w10=vsha1su1q_u32(vsha1su0q_u32(w10,w11,w12),w13);
uint32x4_t x0_9=vaddq_u32(w01,k1);
uint32x4_t x1_9=vaddq_u32(w11,k1);
rp(&a0,&e0,x0_9);
rp(&a1,&e1,x1_9);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
w11=vsha1su1q_u32(vsha1su0q_u32(w11,w12,w13),w10);
uint32x4_t x0_10=vaddq_u32(w02,k2);
uint32x4_t x1_10=vaddq_u32(w12,k2);
rm(&a0,&e0,x0_10);
rm(&a1,&e1,x1_10);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
w12=vsha1su1q_u32(vsha1su0q_u32(w12,w13,w10),w11);
uint32x4_t x0_11=vaddq_u32(w03,k2);
uint32x4_t x1_11=vaddq_u32(w13,k2);
rm(&a0,&e0,x0_11);
rm(&a1,&e1,x1_11);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
w13=vsha1su1q_u32(vsha1su0q_u32(w13,w10,w11),w12);
uint32x4_t x0_12=vaddq_u32(w00,k2);
uint32x4_t x1_12=vaddq_u32(w10,k2);
rm(&a0,&e0,x0_12);
rm(&a1,&e1,x1_12);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
w10=vsha1su1q_u32(vsha1su0q_u32(w10,w11,w12),w13);
uint32x4_t x0_13=vaddq_u32(w01,k2);
uint32x4_t x1_13=vaddq_u32(w11,k2);
rm(&a0,&e0,x0_13);
rm(&a1,&e1,x1_13);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
w11=vsha1su1q_u32(vsha1su0q_u32(w11,w12,w13),w10);
uint32x4_t x0_14=vaddq_u32(w02,k2);
uint32x4_t x1_14=vaddq_u32(w12,k2);
rm(&a0,&e0,x0_14);
rm(&a1,&e1,x1_14);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
w12=vsha1su1q_u32(vsha1su0q_u32(w12,w13,w10),w11);
uint32x4_t x0_15=vaddq_u32(w03,k3);
uint32x4_t x1_15=vaddq_u32(w13,k3);
rp(&a0,&e0,x0_15);
rp(&a1,&e1,x1_15);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
w13=vsha1su1q_u32(vsha1su0q_u32(w13,w10,w11),w12);
uint32x4_t x0_16=vaddq_u32(w00,k3);
uint32x4_t x1_16=vaddq_u32(w10,k3);
rp(&a0,&e0,x0_16);
rp(&a1,&e1,x1_16);
uint32x4_t x0_17=vaddq_u32(w01,k3);
uint32x4_t x1_17=vaddq_u32(w11,k3);
rp(&a0,&e0,x0_17);
rp(&a1,&e1,x1_17);
uint32x4_t x0_18=vaddq_u32(w02,k3);
uint32x4_t x1_18=vaddq_u32(w12,k3);
rp(&a0,&e0,x0_18);
rp(&a1,&e1,x1_18);
uint32x4_t x0_19=vaddq_u32(w03,k3);
uint32x4_t x1_19=vaddq_u32(w13,k3);
rp(&a0,&e0,x0_19);
rp(&a1,&e1,x1_19);
a0=vaddq_u32(a0,s0); e0=vaddq_u32(e0,t0);
a1=vaddq_u32(a1,s1); e1=vaddq_u32(e1,t1);
}
vst1q_u32(st[0],a0); st[0][4]=vgetq_lane_u32(e0,0);
vst1q_u32(st[1],a1); st[1][4]=vgetq_lane_u32(e1,0);
}
static __attribute__((noinline)) void sha2562(uint32_t (*st)[8], const uint8_t **p, size_t blocks) {
const uint8_t *p0=p[0]; uint32x4_t a0=vld1q_u32(st[0]), e0=vld1q_u32(st[0]+4);
const uint8_t *p1=p[1]; uint32x4_t a1=vld1q_u32(st[1]), e1=vld1q_u32(st[1]+4);
while (blocks--) {
uint32x4_t s0=a0, t0=e0; uint8x16x4_t m0=vld1q_u8_x4(p0); p0+=64;uint32x4_t w00=vreinterpretq_u32_u8(vrev32q_u8(m0.val[0]));uint32x4_t w01=vreinterpretq_u32_u8(vrev32q_u8(m0.val[1]));uint32x4_t w02=vreinterpretq_u32_u8(vrev32q_u8(m0.val[2]));uint32x4_t w03=vreinterpretq_u32_u8(vrev32q_u8(m0.val[3]));
uint32x4_t s1=a1, t1=e1; uint8x16x4_t m1=vld1q_u8_x4(p1); p1+=64;uint32x4_t w10=vreinterpretq_u32_u8(vrev32q_u8(m1.val[0]));uint32x4_t w11=vreinterpretq_u32_u8(vrev32q_u8(m1.val[1]));uint32x4_t w12=vreinterpretq_u32_u8(vrev32q_u8(m1.val[2]));uint32x4_t w13=vreinterpretq_u32_u8(vrev32q_u8(m1.val[3]));
{ uint32x4_t c=vld1q_u32(K256+0);
uint32x4_t x0_0=vaddq_u32(w00,c);
uint32x4_t x1_0=vaddq_u32(w10,c);
r2(&a0,&e0,x0_0);
r2(&a1,&e1,x1_0);
w00=vsha256su1q_u32(vsha256su0q_u32(w00,w01),w02,w03);
w10=vsha256su1q_u32(vsha256su0q_u32(w10,w11),w12,w13);
}
{ uint32x4_t c=vld1q_u32(K256+4);
uint32x4_t x0_1=vaddq_u32(w01,c);
uint32x4_t x1_1=vaddq_u32(w11,c);
r2(&a0,&e0,x0_1);
r2(&a1,&e1,x1_1);
w01=vsha256su1q_u32(vsha256su0q_u32(w01,w02),w03,w00);
w11=vsha256su1q_u32(vsha256su0q_u32(w11,w12),w13,w10);
}
{ uint32x4_t c=vld1q_u32(K256+8);
uint32x4_t x0_2=vaddq_u32(w02,c);
uint32x4_t x1_2=vaddq_u32(w12,c);
r2(&a0,&e0,x0_2);
r2(&a1,&e1,x1_2);
w02=vsha256su1q_u32(vsha256su0q_u32(w02,w03),w00,w01);
w12=vsha256su1q_u32(vsha256su0q_u32(w12,w13),w10,w11);
}
{ uint32x4_t c=vld1q_u32(K256+12);
uint32x4_t x0_3=vaddq_u32(w03,c);
uint32x4_t x1_3=vaddq_u32(w13,c);
r2(&a0,&e0,x0_3);
r2(&a1,&e1,x1_3);
w03=vsha256su1q_u32(vsha256su0q_u32(w03,w00),w01,w02);
w13=vsha256su1q_u32(vsha256su0q_u32(w13,w10),w11,w12);
}
{ uint32x4_t c=vld1q_u32(K256+16);
uint32x4_t x0_4=vaddq_u32(w00,c);
uint32x4_t x1_4=vaddq_u32(w10,c);
r2(&a0,&e0,x0_4);
r2(&a1,&e1,x1_4);
w00=vsha256su1q_u32(vsha256su0q_u32(w00,w01),w02,w03);
w10=vsha256su1q_u32(vsha256su0q_u32(w10,w11),w12,w13);
}
{ uint32x4_t c=vld1q_u32(K256+20);
uint32x4_t x0_5=vaddq_u32(w01,c);
uint32x4_t x1_5=vaddq_u32(w11,c);
r2(&a0,&e0,x0_5);
r2(&a1,&e1,x1_5);
w01=vsha256su1q_u32(vsha256su0q_u32(w01,w02),w03,w00);
w11=vsha256su1q_u32(vsha256su0q_u32(w11,w12),w13,w10);
}
{ uint32x4_t c=vld1q_u32(K256+24);
uint32x4_t x0_6=vaddq_u32(w02,c);
uint32x4_t x1_6=vaddq_u32(w12,c);
r2(&a0,&e0,x0_6);
r2(&a1,&e1,x1_6);
w02=vsha256su1q_u32(vsha256su0q_u32(w02,w03),w00,w01);
w12=vsha256su1q_u32(vsha256su0q_u32(w12,w13),w10,w11);
}
{ uint32x4_t c=vld1q_u32(K256+28);
uint32x4_t x0_7=vaddq_u32(w03,c);
uint32x4_t x1_7=vaddq_u32(w13,c);
r2(&a0,&e0,x0_7);
r2(&a1,&e1,x1_7);
w03=vsha256su1q_u32(vsha256su0q_u32(w03,w00),w01,w02);
w13=vsha256su1q_u32(vsha256su0q_u32(w13,w10),w11,w12);
}
{ uint32x4_t c=vld1q_u32(K256+32);
uint32x4_t x0_8=vaddq_u32(w00,c);
uint32x4_t x1_8=vaddq_u32(w10,c);
r2(&a0,&e0,x0_8);
r2(&a1,&e1,x1_8);
w00=vsha256su1q_u32(vsha256su0q_u32(w00,w01),w02,w03);
w10=vsha256su1q_u32(vsha256su0q_u32(w10,w11),w12,w13);
}
{ uint32x4_t c=vld1q_u32(K256+36);
uint32x4_t x0_9=vaddq_u32(w01,c);
uint32x4_t x1_9=vaddq_u32(w11,c);
r2(&a0,&e0,x0_9);
r2(&a1,&e1,x1_9);
w01=vsha256su1q_u32(vsha256su0q_u32(w01,w02),w03,w00);
w11=vsha256su1q_u32(vsha256su0q_u32(w11,w12),w13,w10);
}
{ uint32x4_t c=vld1q_u32(K256+40);
uint32x4_t x0_10=vaddq_u32(w02,c);
uint32x4_t x1_10=vaddq_u32(w12,c);
r2(&a0,&e0,x0_10);
r2(&a1,&e1,x1_10);
w02=vsha256su1q_u32(vsha256su0q_u32(w02,w03),w00,w01);
w12=vsha256su1q_u32(vsha256su0q_u32(w12,w13),w10,w11);
}
{ uint32x4_t c=vld1q_u32(K256+44);
uint32x4_t x0_11=vaddq_u32(w03,c);
uint32x4_t x1_11=vaddq_u32(w13,c);
r2(&a0,&e0,x0_11);
r2(&a1,&e1,x1_11);
w03=vsha256su1q_u32(vsha256su0q_u32(w03,w00),w01,w02);
w13=vsha256su1q_u32(vsha256su0q_u32(w13,w10),w11,w12);
}
{ uint32x4_t c=vld1q_u32(K256+48);
uint32x4_t x0_12=vaddq_u32(w00,c);
uint32x4_t x1_12=vaddq_u32(w10,c);
r2(&a0,&e0,x0_12);
r2(&a1,&e1,x1_12);
}
{ uint32x4_t c=vld1q_u32(K256+52);
uint32x4_t x0_13=vaddq_u32(w01,c);
uint32x4_t x1_13=vaddq_u32(w11,c);
r2(&a0,&e0,x0_13);
r2(&a1,&e1,x1_13);
}
{ uint32x4_t c=vld1q_u32(K256+56);
uint32x4_t x0_14=vaddq_u32(w02,c);
uint32x4_t x1_14=vaddq_u32(w12,c);
r2(&a0,&e0,x0_14);
r2(&a1,&e1,x1_14);
}
{ uint32x4_t c=vld1q_u32(K256+60);
uint32x4_t x0_15=vaddq_u32(w03,c);
uint32x4_t x1_15=vaddq_u32(w13,c);
r2(&a0,&e0,x0_15);
r2(&a1,&e1,x1_15);
}
a0=vaddq_u32(a0,s0); e0=vaddq_u32(e0,t0);
a1=vaddq_u32(a1,s1); e1=vaddq_u32(e1,t1);
}
vst1q_u32(st[0],a0); vst1q_u32(st[0]+4,e0);
vst1q_u32(st[1],a1); vst1q_u32(st[1]+4,e1);
}
static __attribute__((noinline)) void sha13(uint32_t (*st)[8], const uint8_t **p, size_t blocks) {
const uint8_t *p0=p[0]; uint32x4_t a0=vld1q_u32(st[0]), e0=vld1q_lane_u32(st[0]+4,vdupq_n_u32(0),0);
const uint8_t *p1=p[1]; uint32x4_t a1=vld1q_u32(st[1]), e1=vld1q_lane_u32(st[1]+4,vdupq_n_u32(0),0);
const uint8_t *p2=p[2]; uint32x4_t a2=vld1q_u32(st[2]), e2=vld1q_lane_u32(st[2]+4,vdupq_n_u32(0),0);
const uint32x4_t k0=vdupq_n_u32(0x5A827999),k1=vdupq_n_u32(0x6ED9EBA1),k2=vdupq_n_u32(0x8F1BBCDC),k3=vdupq_n_u32(0xCA62C1D6);
while (blocks--) {
uint32x4_t s0=a0, t0=e0; uint8x16x4_t m0=vld1q_u8_x4(p0); p0+=64;uint32x4_t w00=vreinterpretq_u32_u8(vrev32q_u8(m0.val[0]));uint32x4_t w01=vreinterpretq_u32_u8(vrev32q_u8(m0.val[1]));uint32x4_t w02=vreinterpretq_u32_u8(vrev32q_u8(m0.val[2]));uint32x4_t w03=vreinterpretq_u32_u8(vrev32q_u8(m0.val[3]));
uint32x4_t s1=a1, t1=e1; uint8x16x4_t m1=vld1q_u8_x4(p1); p1+=64;uint32x4_t w10=vreinterpretq_u32_u8(vrev32q_u8(m1.val[0]));uint32x4_t w11=vreinterpretq_u32_u8(vrev32q_u8(m1.val[1]));uint32x4_t w12=vreinterpretq_u32_u8(vrev32q_u8(m1.val[2]));uint32x4_t w13=vreinterpretq_u32_u8(vrev32q_u8(m1.val[3]));
uint32x4_t s2=a2, t2=e2; uint8x16x4_t m2=vld1q_u8_x4(p2); p2+=64;uint32x4_t w20=vreinterpretq_u32_u8(vrev32q_u8(m2.val[0]));uint32x4_t w21=vreinterpretq_u32_u8(vrev32q_u8(m2.val[1]));uint32x4_t w22=vreinterpretq_u32_u8(vrev32q_u8(m2.val[2]));uint32x4_t w23=vreinterpretq_u32_u8(vrev32q_u8(m2.val[3]));
uint32x4_t x0_0=vaddq_u32(w00,k0);
uint32x4_t x1_0=vaddq_u32(w10,k0);
uint32x4_t x2_0=vaddq_u32(w20,k0);
rc(&a0,&e0,x0_0);
rc(&a1,&e1,x1_0);
rc(&a2,&e2,x2_0);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
w10=vsha1su1q_u32(vsha1su0q_u32(w10,w11,w12),w13);
w20=vsha1su1q_u32(vsha1su0q_u32(w20,w21,w22),w23);
uint32x4_t x0_1=vaddq_u32(w01,k0);
uint32x4_t x1_1=vaddq_u32(w11,k0);
uint32x4_t x2_1=vaddq_u32(w21,k0);
rc(&a0,&e0,x0_1);
rc(&a1,&e1,x1_1);
rc(&a2,&e2,x2_1);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
w11=vsha1su1q_u32(vsha1su0q_u32(w11,w12,w13),w10);
w21=vsha1su1q_u32(vsha1su0q_u32(w21,w22,w23),w20);
uint32x4_t x0_2=vaddq_u32(w02,k0);
uint32x4_t x1_2=vaddq_u32(w12,k0);
uint32x4_t x2_2=vaddq_u32(w22,k0);
rc(&a0,&e0,x0_2);
rc(&a1,&e1,x1_2);
rc(&a2,&e2,x2_2);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
w12=vsha1su1q_u32(vsha1su0q_u32(w12,w13,w10),w11);
w22=vsha1su1q_u32(vsha1su0q_u32(w22,w23,w20),w21);
uint32x4_t x0_3=vaddq_u32(w03,k0);
uint32x4_t x1_3=vaddq_u32(w13,k0);
uint32x4_t x2_3=vaddq_u32(w23,k0);
rc(&a0,&e0,x0_3);
rc(&a1,&e1,x1_3);
rc(&a2,&e2,x2_3);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
w13=vsha1su1q_u32(vsha1su0q_u32(w13,w10,w11),w12);
w23=vsha1su1q_u32(vsha1su0q_u32(w23,w20,w21),w22);
uint32x4_t x0_4=vaddq_u32(w00,k0);
uint32x4_t x1_4=vaddq_u32(w10,k0);
uint32x4_t x2_4=vaddq_u32(w20,k0);
rc(&a0,&e0,x0_4);
rc(&a1,&e1,x1_4);
rc(&a2,&e2,x2_4);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
w10=vsha1su1q_u32(vsha1su0q_u32(w10,w11,w12),w13);
w20=vsha1su1q_u32(vsha1su0q_u32(w20,w21,w22),w23);
uint32x4_t x0_5=vaddq_u32(w01,k1);
uint32x4_t x1_5=vaddq_u32(w11,k1);
uint32x4_t x2_5=vaddq_u32(w21,k1);
rp(&a0,&e0,x0_5);
rp(&a1,&e1,x1_5);
rp(&a2,&e2,x2_5);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
w11=vsha1su1q_u32(vsha1su0q_u32(w11,w12,w13),w10);
w21=vsha1su1q_u32(vsha1su0q_u32(w21,w22,w23),w20);
uint32x4_t x0_6=vaddq_u32(w02,k1);
uint32x4_t x1_6=vaddq_u32(w12,k1);
uint32x4_t x2_6=vaddq_u32(w22,k1);
rp(&a0,&e0,x0_6);
rp(&a1,&e1,x1_6);
rp(&a2,&e2,x2_6);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
w12=vsha1su1q_u32(vsha1su0q_u32(w12,w13,w10),w11);
w22=vsha1su1q_u32(vsha1su0q_u32(w22,w23,w20),w21);
uint32x4_t x0_7=vaddq_u32(w03,k1);
uint32x4_t x1_7=vaddq_u32(w13,k1);
uint32x4_t x2_7=vaddq_u32(w23,k1);
rp(&a0,&e0,x0_7);
rp(&a1,&e1,x1_7);
rp(&a2,&e2,x2_7);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
w13=vsha1su1q_u32(vsha1su0q_u32(w13,w10,w11),w12);
w23=vsha1su1q_u32(vsha1su0q_u32(w23,w20,w21),w22);
uint32x4_t x0_8=vaddq_u32(w00,k1);
uint32x4_t x1_8=vaddq_u32(w10,k1);
uint32x4_t x2_8=vaddq_u32(w20,k1);
rp(&a0,&e0,x0_8);
rp(&a1,&e1,x1_8);
rp(&a2,&e2,x2_8);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
w10=vsha1su1q_u32(vsha1su0q_u32(w10,w11,w12),w13);
w20=vsha1su1q_u32(vsha1su0q_u32(w20,w21,w22),w23);
uint32x4_t x0_9=vaddq_u32(w01,k1);
uint32x4_t x1_9=vaddq_u32(w11,k1);
uint32x4_t x2_9=vaddq_u32(w21,k1);
rp(&a0,&e0,x0_9);
rp(&a1,&e1,x1_9);
rp(&a2,&e2,x2_9);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
w11=vsha1su1q_u32(vsha1su0q_u32(w11,w12,w13),w10);
w21=vsha1su1q_u32(vsha1su0q_u32(w21,w22,w23),w20);
uint32x4_t x0_10=vaddq_u32(w02,k2);
uint32x4_t x1_10=vaddq_u32(w12,k2);
uint32x4_t x2_10=vaddq_u32(w22,k2);
rm(&a0,&e0,x0_10);
rm(&a1,&e1,x1_10);
rm(&a2,&e2,x2_10);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
w12=vsha1su1q_u32(vsha1su0q_u32(w12,w13,w10),w11);
w22=vsha1su1q_u32(vsha1su0q_u32(w22,w23,w20),w21);
uint32x4_t x0_11=vaddq_u32(w03,k2);
uint32x4_t x1_11=vaddq_u32(w13,k2);
uint32x4_t x2_11=vaddq_u32(w23,k2);
rm(&a0,&e0,x0_11);
rm(&a1,&e1,x1_11);
rm(&a2,&e2,x2_11);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
w13=vsha1su1q_u32(vsha1su0q_u32(w13,w10,w11),w12);
w23=vsha1su1q_u32(vsha1su0q_u32(w23,w20,w21),w22);
uint32x4_t x0_12=vaddq_u32(w00,k2);
uint32x4_t x1_12=vaddq_u32(w10,k2);
uint32x4_t x2_12=vaddq_u32(w20,k2);
rm(&a0,&e0,x0_12);
rm(&a1,&e1,x1_12);
rm(&a2,&e2,x2_12);
w00=vsha1su1q_u32(vsha1su0q_u32(w00,w01,w02),w03);
w10=vsha1su1q_u32(vsha1su0q_u32(w10,w11,w12),w13);
w20=vsha1su1q_u32(vsha1su0q_u32(w20,w21,w22),w23);
uint32x4_t x0_13=vaddq_u32(w01,k2);
uint32x4_t x1_13=vaddq_u32(w11,k2);
uint32x4_t x2_13=vaddq_u32(w21,k2);
rm(&a0,&e0,x0_13);
rm(&a1,&e1,x1_13);
rm(&a2,&e2,x2_13);
w01=vsha1su1q_u32(vsha1su0q_u32(w01,w02,w03),w00);
w11=vsha1su1q_u32(vsha1su0q_u32(w11,w12,w13),w10);
w21=vsha1su1q_u32(vsha1su0q_u32(w21,w22,w23),w20);
uint32x4_t x0_14=vaddq_u32(w02,k2);
uint32x4_t x1_14=vaddq_u32(w12,k2);
uint32x4_t x2_14=vaddq_u32(w22,k2);
rm(&a0,&e0,x0_14);
rm(&a1,&e1,x1_14);
rm(&a2,&e2,x2_14);
w02=vsha1su1q_u32(vsha1su0q_u32(w02,w03,w00),w01);
w12=vsha1su1q_u32(vsha1su0q_u32(w12,w13,w10),w11);
w22=vsha1su1q_u32(vsha1su0q_u32(w22,w23,w20),w21);
uint32x4_t x0_15=vaddq_u32(w03,k3);
uint32x4_t x1_15=vaddq_u32(w13,k3);
uint32x4_t x2_15=vaddq_u32(w23,k3);
rp(&a0,&e0,x0_15);
rp(&a1,&e1,x1_15);
rp(&a2,&e2,x2_15);
w03=vsha1su1q_u32(vsha1su0q_u32(w03,w00,w01),w02);
w13=vsha1su1q_u32(vsha1su0q_u32(w13,w10,w11),w12);
w23=vsha1su1q_u32(vsha1su0q_u32(w23,w20,w21),w22);
uint32x4_t x0_16=vaddq_u32(w00,k3);
uint32x4_t x1_16=vaddq_u32(w10,k3);
uint32x4_t x2_16=vaddq_u32(w20,k3);
rp(&a0,&e0,x0_16);
rp(&a1,&e1,x1_16);
rp(&a2,&e2,x2_16);
uint32x4_t x0_17=vaddq_u32(w01,k3);
uint32x4_t x1_17=vaddq_u32(w11,k3);
uint32x4_t x2_17=vaddq_u32(w21,k3);
rp(&a0,&e0,x0_17);
rp(&a1,&e1,x1_17);
rp(&a2,&e2,x2_17);
uint32x4_t x0_18=vaddq_u32(w02,k3);
uint32x4_t x1_18=vaddq_u32(w12,k3);
uint32x4_t x2_18=vaddq_u32(w22,k3);
rp(&a0,&e0,x0_18);
rp(&a1,&e1,x1_18);
rp(&a2,&e2,x2_18);
uint32x4_t x0_19=vaddq_u32(w03,k3);
uint32x4_t x1_19=vaddq_u32(w13,k3);
uint32x4_t x2_19=vaddq_u32(w23,k3);
rp(&a0,&e0,x0_19);
rp(&a1,&e1,x1_19);
rp(&a2,&e2,x2_19);
a0=vaddq_u32(a0,s0); e0=vaddq_u32(e0,t0);
a1=vaddq_u32(a1,s1); e1=vaddq_u32(e1,t1);
a2=vaddq_u32(a2,s2); e2=vaddq_u32(e2,t2);
}
vst1q_u32(st[0],a0); st[0][4]=vgetq_lane_u32(e0,0);
vst1q_u32(st[1],a1); st[1][4]=vgetq_lane_u32(e1,0);
vst1q_u32(st[2],a2); st[2][4]=vgetq_lane_u32(e2,0);
}
static __attribute__((noinline)) void sha2563(uint32_t (*st)[8], const uint8_t **p, size_t blocks) {
const uint8_t *p0=p[0]; uint32x4_t a0=vld1q_u32(st[0]), e0=vld1q_u32(st[0]+4);
const uint8_t *p1=p[1]; uint32x4_t a1=vld1q_u32(st[1]), e1=vld1q_u32(st[1]+4);
const uint8_t *p2=p[2]; uint32x4_t a2=vld1q_u32(st[2]), e2=vld1q_u32(st[2]+4);
while (blocks--) {
uint32x4_t s0=a0, t0=e0; uint8x16x4_t m0=vld1q_u8_x4(p0); p0+=64;uint32x4_t w00=vreinterpretq_u32_u8(vrev32q_u8(m0.val[0]));uint32x4_t w01=vreinterpretq_u32_u8(vrev32q_u8(m0.val[1]));uint32x4_t w02=vreinterpretq_u32_u8(vrev32q_u8(m0.val[2]));uint32x4_t w03=vreinterpretq_u32_u8(vrev32q_u8(m0.val[3]));
uint32x4_t s1=a1, t1=e1; uint8x16x4_t m1=vld1q_u8_x4(p1); p1+=64;uint32x4_t w10=vreinterpretq_u32_u8(vrev32q_u8(m1.val[0]));uint32x4_t w11=vreinterpretq_u32_u8(vrev32q_u8(m1.val[1]));uint32x4_t w12=vreinterpretq_u32_u8(vrev32q_u8(m1.val[2]));uint32x4_t w13=vreinterpretq_u32_u8(vrev32q_u8(m1.val[3]));
uint32x4_t s2=a2, t2=e2; uint8x16x4_t m2=vld1q_u8_x4(p2); p2+=64;uint32x4_t w20=vreinterpretq_u32_u8(vrev32q_u8(m2.val[0]));uint32x4_t w21=vreinterpretq_u32_u8(vrev32q_u8(m2.val[1]));uint32x4_t w22=vreinterpretq_u32_u8(vrev32q_u8(m2.val[2]));uint32x4_t w23=vreinterpretq_u32_u8(vrev32q_u8(m2.val[3]));
{ uint32x4_t c=vld1q_u32(K256+0);
uint32x4_t x0_0=vaddq_u32(w00,c);
uint32x4_t x1_0=vaddq_u32(w10,c);
uint32x4_t x2_0=vaddq_u32(w20,c);
r2(&a0,&e0,x0_0);
r2(&a1,&e1,x1_0);
r2(&a2,&e2,x2_0);
w00=vsha256su1q_u32(vsha256su0q_u32(w00,w01),w02,w03);
w10=vsha256su1q_u32(vsha256su0q_u32(w10,w11),w12,w13);
w20=vsha256su1q_u32(vsha256su0q_u32(w20,w21),w22,w23);
}
{ uint32x4_t c=vld1q_u32(K256+4);
uint32x4_t x0_1=vaddq_u32(w01,c);
uint32x4_t x1_1=vaddq_u32(w11,c);
uint32x4_t x2_1=vaddq_u32(w21,c);
r2(&a0,&e0,x0_1);
r2(&a1,&e1,x1_1);
r2(&a2,&e2,x2_1);
w01=vsha256su1q_u32(vsha256su0q_u32(w01,w02),w03,w00);
w11=vsha256su1q_u32(vsha256su0q_u32(w11,w12),w13,w10);
w21=vsha256su1q_u32(vsha256su0q_u32(w21,w22),w23,w20);
}
{ uint32x4_t c=vld1q_u32(K256+8);
uint32x4_t x0_2=vaddq_u32(w02,c);
uint32x4_t x1_2=vaddq_u32(w12,c);
uint32x4_t x2_2=vaddq_u32(w22,c);
r2(&a0,&e0,x0_2);
r2(&a1,&e1,x1_2);
r2(&a2,&e2,x2_2);
w02=vsha256su1q_u32(vsha256su0q_u32(w02,w03),w00,w01);
w12=vsha256su1q_u32(vsha256su0q_u32(w12,w13),w10,w11);
w22=vsha256su1q_u32(vsha256su0q_u32(w22,w23),w20,w21);
}
{ uint32x4_t c=vld1q_u32(K256+12);
uint32x4_t x0_3=vaddq_u32(w03,c);
uint32x4_t x1_3=vaddq_u32(w13,c);
uint32x4_t x2_3=vaddq_u32(w23,c);
r2(&a0,&e0,x0_3);
r2(&a1,&e1,x1_3);
r2(&a2,&e2,x2_3);
w03=vsha256su1q_u32(vsha256su0q_u32(w03,w00),w01,w02);
w13=vsha256su1q_u32(vsha256su0q_u32(w13,w10),w11,w12);
w23=vsha256su1q_u32(vsha256su0q_u32(w23,w20),w21,w22);
}
{ uint32x4_t c=vld1q_u32(K256+16);
uint32x4_t x0_4=vaddq_u32(w00,c);
uint32x4_t x1_4=vaddq_u32(w10,c);
uint32x4_t x2_4=vaddq_u32(w20,c);
r2(&a0,&e0,x0_4);
r2(&a1,&e1,x1_4);
r2(&a2,&e2,x2_4);
w00=vsha256su1q_u32(vsha256su0q_u32(w00,w01),w02,w03);
w10=vsha256su1q_u32(vsha256su0q_u32(w10,w11),w12,w13);
w20=vsha256su1q_u32(vsha256su0q_u32(w20,w21),w22,w23);
}
{ uint32x4_t c=vld1q_u32(K256+20);
uint32x4_t x0_5=vaddq_u32(w01,c);
uint32x4_t x1_5=vaddq_u32(w11,c);
uint32x4_t x2_5=vaddq_u32(w21,c);
r2(&a0,&e0,x0_5);
r2(&a1,&e1,x1_5);
r2(&a2,&e2,x2_5);
w01=vsha256su1q_u32(vsha256su0q_u32(w01,w02),w03,w00);
w11=vsha256su1q_u32(vsha256su0q_u32(w11,w12),w13,w10);
w21=vsha256su1q_u32(vsha256su0q_u32(w21,w22),w23,w20);
}
{ uint32x4_t c=vld1q_u32(K256+24);
uint32x4_t x0_6=vaddq_u32(w02,c);
uint32x4_t x1_6=vaddq_u32(w12,c);
uint32x4_t x2_6=vaddq_u32(w22,c);
r2(&a0,&e0,x0_6);
r2(&a1,&e1,x1_6);
r2(&a2,&e2,x2_6);
w02=vsha256su1q_u32(vsha256su0q_u32(w02,w03),w00,w01);
w12=vsha256su1q_u32(vsha256su0q_u32(w12,w13),w10,w11);
w22=vsha256su1q_u32(vsha256su0q_u32(w22,w23),w20,w21);
}
{ uint32x4_t c=vld1q_u32(K256+28);
uint32x4_t x0_7=vaddq_u32(w03,c);
uint32x4_t x1_7=vaddq_u32(w13,c);
uint32x4_t x2_7=vaddq_u32(w23,c);
r2(&a0,&e0,x0_7);
r2(&a1,&e1,x1_7);
r2(&a2,&e2,x2_7);
w03=vsha256su1q_u32(vsha256su0q_u32(w03,w00),w01,w02);
w13=vsha256su1q_u32(vsha256su0q_u32(w13,w10),w11,w12);
w23=vsha256su1q_u32(vsha256su0q_u32(w23,w20),w21,w22);
}
{ uint32x4_t c=vld1q_u32(K256+32);
uint32x4_t x0_8=vaddq_u32(w00,c);
uint32x4_t x1_8=vaddq_u32(w10,c);
uint32x4_t x2_8=vaddq_u32(w20,c);
r2(&a0,&e0,x0_8);
r2(&a1,&e1,x1_8);
r2(&a2,&e2,x2_8);
w00=vsha256su1q_u32(vsha256su0q_u32(w00,w01),w02,w03);
w10=vsha256su1q_u32(vsha256su0q_u32(w10,w11),w12,w13);
w20=vsha256su1q_u32(vsha256su0q_u32(w20,w21),w22,w23);
}
{ uint32x4_t c=vld1q_u32(K256+36);
uint32x4_t x0_9=vaddq_u32(w01,c);
uint32x4_t x1_9=vaddq_u32(w11,c);
uint32x4_t x2_9=vaddq_u32(w21,c);
r2(&a0,&e0,x0_9);
r2(&a1,&e1,x1_9);
r2(&a2,&e2,x2_9);
w01=vsha256su1q_u32(vsha256su0q_u32(w01,w02),w03,w00);
w11=vsha256su1q_u32(vsha256su0q_u32(w11,w12),w13,w10);
w21=vsha256su1q_u32(vsha256su0q_u32(w21,w22),w23,w20);
}
{ uint32x4_t c=vld1q_u32(K256+40);
uint32x4_t x0_10=vaddq_u32(w02,c);
uint32x4_t x1_10=vaddq_u32(w12,c);
uint32x4_t x2_10=vaddq_u32(w22,c);
r2(&a0,&e0,x0_10);
r2(&a1,&e1,x1_10);
r2(&a2,&e2,x2_10);
w02=vsha256su1q_u32(vsha256su0q_u32(w02,w03),w00,w01);
w12=vsha256su1q_u32(vsha256su0q_u32(w12,w13),w10,w11);
w22=vsha256su1q_u32(vsha256su0q_u32(w22,w23),w20,w21);
}
{ uint32x4_t c=vld1q_u32(K256+44);
uint32x4_t x0_11=vaddq_u32(w03,c);
uint32x4_t x1_11=vaddq_u32(w13,c);
uint32x4_t x2_11=vaddq_u32(w23,c);
r2(&a0,&e0,x0_11);
r2(&a1,&e1,x1_11);
r2(&a2,&e2,x2_11);
w03=vsha256su1q_u32(vsha256su0q_u32(w03,w00),w01,w02);
w13=vsha256su1q_u32(vsha256su0q_u32(w13,w10),w11,w12);
w23=vsha256su1q_u32(vsha256su0q_u32(w23,w20),w21,w22);
}
{ uint32x4_t c=vld1q_u32(K256+48);
uint32x4_t x0_12=vaddq_u32(w00,c);
uint32x4_t x1_12=vaddq_u32(w10,c);
uint32x4_t x2_12=vaddq_u32(w20,c);
r2(&a0,&e0,x0_12);
r2(&a1,&e1,x1_12);
r2(&a2,&e2,x2_12);
}
{ uint32x4_t c=vld1q_u32(K256+52);
uint32x4_t x0_13=vaddq_u32(w01,c);
uint32x4_t x1_13=vaddq_u32(w11,c);
uint32x4_t x2_13=vaddq_u32(w21,c);
r2(&a0,&e0,x0_13);
r2(&a1,&e1,x1_13);
r2(&a2,&e2,x2_13);
}
{ uint32x4_t c=vld1q_u32(K256+56);
uint32x4_t x0_14=vaddq_u32(w02,c);
uint32x4_t x1_14=vaddq_u32(w12,c);
uint32x4_t x2_14=vaddq_u32(w22,c);
r2(&a0,&e0,x0_14);
r2(&a1,&e1,x1_14);
r2(&a2,&e2,x2_14);
}
{ uint32x4_t c=vld1q_u32(K256+60);
uint32x4_t x0_15=vaddq_u32(w03,c);
uint32x4_t x1_15=vaddq_u32(w13,c);
uint32x4_t x2_15=vaddq_u32(w23,c);
r2(&a0,&e0,x0_15);
r2(&a1,&e1,x1_15);
r2(&a2,&e2,x2_15);
}
a0=vaddq_u32(a0,s0); e0=vaddq_u32(e0,t0);
a1=vaddq_u32(a1,s1); e1=vaddq_u32(e1,t1);
a2=vaddq_u32(a2,s2); e2=vaddq_u32(e2,t2);
}
vst1q_u32(st[0],a0); vst1q_u32(st[0]+4,e0);
vst1q_u32(st[1],a1); vst1q_u32(st[1]+4,e1);
vst1q_u32(st[2],a2); vst1q_u32(st[2]+4,e2);
}
