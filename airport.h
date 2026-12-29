// Orthographic projection. Convex faces use scanline filling.
typedef struct {
  double x, y;
} P;
static double yaw = -.23, tilt = .91, zoom = 1, panx, panz, cs, sn, ct, st,
              scale, cx, cy, ox, oz;
static int flat, night, mode, wide, drag, lastx, lasty, focus;
static const Color colors[] = {BLUE, BLUE, GREEN, ORANGE, ORANGE};
static P project(double x, double z, double h) {
  x -= ox;
  z -= oz;
  return (P){cx + (x * cs - z * sn) * scale,
             cy + ((x * sn + z * cs) * st - h * ct) * scale};
}
static void poly(P *v, int n, Color color) {
  int lo = H + offset, hi = -20000;
  for (int i = 0; i < n; i++) {
    lo = min2(lo, (int)floor(v[i].y));
    hi = max2(hi, (int)ceil(v[i].y));
  }
  for (int y = max2(lo, top + offset); y < min2(hi, bottom + offset); y++) {
    double l = 1e6, r = -1e6;
    for (int i = 0; i < n; i++) {
      P a = v[i], b = v[(i + 1) % n];
      if ((a.y <= y) == (b.y <= y))
        continue;
      double x = a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
      if (x < l)
        l = x;
      if (x > r)
        r = x;
    }
    if (l <= r)
      rect((int)l, y, 1 + (int)r - (int)l, 1, color);
  }
}
static Color light(Color k) { return night ? blend(k, 0x041535, 170) : k; }
static void quad(double x, double z, double w, double d, double h, Color k) {
  P v[] = {project(x, z, h), project(x + w, z, h), project(x + w, z + d, h),
           project(x, z + d, h)};
  poly(v, 4, k);
}
static void block(double x, double z, double w, double d, double h, Color k) {
  double a = sn > 0 ? x + w : x, b = cs > 0 ? z + d : z;
  P v[] = {project(a, z, 0), project(a, z + d, 0), project(a, z + d, h),
           project(a, z, h)};
  P u[] = {project(x, b, 0), project(x + w, b, 0), project(x + w, b, h),
           project(x, b, h)};
  poly(v, 4, light(blend(k, INK, 125)));
  poly(u, 4, light(blend(k, INK, 75)));
  quad(x, z, w, d, h, light(k));
}
static void spot(P p, int r, Color k) {
  roundbox(p.x - r, p.y - r, 2 * r, 2 * r, r, k);
}
static void jet(double x, double z, double h, double angle, Color k) {
  double dx = cos(angle), dz = sin(angle);
#define PT(a, b, c) project(x + dx * (a) - dz * (b), z + dz * (a) + dx * (b), c)
  P shadow[] = {PT(-25, -6, 0), PT(34, -6, 0), PT(34, 5, 0), PT(-25, 5, 0)};
  poly(shadow, 4, 0x485862);
  for (int d = -1; d <= 1; d += 2) {
    P wing[] = {PT(11, 0, h), PT(-14, d * 36, h), PT(-20, d * 36, h),
                PT(-9, 0, h)};
    poly(wing, 4, 0xcddbe9);
    P tail[] = {PT(-18, 0, h), PT(-32, d * 15, h), PT(-36, d * 15, h),
                PT(-29, 0, h)};
    poly(tail, 4, k);
    spot(PT(2, d * 14, h), max2(2, scale * 4), 0x8ba4b8);
    spot(PT(5, d * 14, h), max2(1, scale * 3), INK);
    spot(PT(-15, d * 36, h), 2, d == 1 ? RED : 0x33ffc2);
  }
  P body[] = {PT(36, 0, h),  PT(30, 4, h),   PT(22, 5, h),  PT(-21, 5, h),
              PT(-35, 0, h), PT(-21, -5, h), PT(22, -5, h), PT(30, -4, h)};
  poly(body, 8, WHITE);
  P fin[] = {PT(-35, 0, h), PT(-34, 0, h + 14), PT(-29, 0, h + 14),
             PT(-18, 0, h)};
  poly(fin, 4, k);
  spot(PT(27, 0, h), max2(1, scale * 2.7), INK);
  for (int i = -14; i < 22; i += 4)
    spot(PT(i, cs > 0 ? 3 : -3, h + 1), 1, GRAY);
#undef PT
}
static void position(Flight *f, double *x, double *z, double *h, double *a) {
  int g = f->gate - 1, r = f->runway;
  double gx = 366 + g % 3 * 134, gz = g < 3 ? 221 : 339, rz = r ? 448 : 112,
         az = r ? 390 : 170;
  *h = 3;
  *a = g < 3 ? 1.57 : -1.57;
  *x = gx;
  *z = gz;
  if (f->state == PARK || f->state == OUT)
    return;
  int land = f->state == LAND;
  double t = land ? f->p : 1 - f->p;
  double side = r ? 790 : 210;
  P route[] = {{r ? 1100 : -100, rz},
               {r ? 778 : 222, rz},
               {r ? 173 : 827, rz},
               {r ? 173 : 827, az},
               {side, az},
               {side, g < 3 ? 181 : 379},
               {gx, g < 3 ? 181 : 379},
               {gx, gz}};
  double times[] = {0, .22, .46, .55, .67, .79, .92, 1};
  int i = 0;
  while (i < 6 && t > times[i + 1])
    i++;
  P u = route[i], v = route[i + 1];
  double p = (t - times[i]) / (times[i + 1] - times[i]);
  *x = u.x + (v.x - u.x) * p;
  *z = u.y + (v.y - u.y) * p;
  *a = atan2(v.y - u.y, v.x - u.x) + (land ? 0 : 3.14159);
  *h += max2(0, (.22 - t) * 310);
}
static void camera(int m) {
  mode = m;
  panx = panz = 0;
  zoom = 1;
  yaw = (double[]){-.22, -.58, -.65, .24}[m];
  tilt = (double[]){.95, .49, .38, .72}[m];
}
static void drawfield(State *s, int w, int h) {
  int old = top, end = bottom;
  top = max2(top, 169 - offset);
  bottom = min2(bottom, 169 + h - offset);
  cx = w / 2 + 18;
  cy = 169 + h / 2;
  cs = flat ? 1 : cos(yaw);
  sn = flat ? 0 : sin(yaw);
  st = flat ? 1 : sin(tilt);
  ct = flat ? 0 : cos(tilt);
  scale = zoom * fmin(w / 1010., h / 560.) *
          (flat ? 1 : (double[]){1, 2.4, 1.8, 2}[mode]);
  ox = 500;
  oz = 280;
  if (!flat && mode == 1) {
    int i = focus && s->f[focus].id[0] ? focus
            : s->busy[0]               ? s->busy[0]
            : s->busy[1]               ? s->busy[1]
                                       : 0;
    double ht, a;
    if (i && s->f[i].state != WAIT)
      position(&s->f[i], &ox, &oz, &ht, &a);
  }
  if (mode == 2 && !flat)
    ox = 302;
  ox += panx;
  oz += panz;
  rect(0, 169, W, h, light(0x789e67));
  for (int x = -1400; x < 2400; x += 100)
    quad(x, -1600, 50, 3700, 0, light(0x85ad70));
  for (int r = 0; r < 2; r++) {
    int z = r ? 448 : 112, az = r ? 390 : 170;
    quad(158, 111, 30, 338, 0, light(0xa6afab));
    quad(812, 111, 30, 338, 0, light(0xa6afab));
    quad(159, az - 12, 681, 25, 0, light(0x969e9e));
    quad(173, az, 655, 2, 0, 0xfde18c);
    quad(85, z - 34, 830, 68, 0, light(0xc6d0d3));
    quad(90, z - 30, 820, 60, 0, light(0x303b4c));
    for (int x = 130; x < 890; x += 41)
      quad(x, z, 20, 2, 0, WHITE);
    for (int i = 0; i < 7; i++)
      for (int j = 0; j < 2; j++)
        quad(j ? 880 : 97, z - 23 + i * 7, 22, 4, 0, WHITE);
    for (int x = 94; x < 910; x += 13)
      for (int d = -1; d <= 1; d += 2)
        spot(project(x, z + d * 29, 0), night ? 2 : 1,
             night ? 0xffdd94 : WHITE);
    P pt = project(r ? 853 : 140, z, 0);
    center(pt.x, pt.y, -13, WHITE, rw[r]);
  }
  for (int i = 0; i < 270; i++) {
    int x = (i * 8231 % 1049), z = i * 371 % 563;
    if (x > 53 && x < 954 && z > 61 && z < 496)
      continue;
    P p = project(x, z, 5);
    spot(p, 8 * scale, light(0x345f3b));
    spot(project(x - 3, z, 10), 7 * scale, light(0x508743));
  }
  quad(278, 186, 444, 188, 0, light(0xb3bcbb));
  for (int i = 0; i < 6; i++) {
    int x = 366 + i % 3 * 134, z = i < 3 ? 221 : 339;
    quad(x - 38, z - 33, 76, 66, 0, light(0xa2acad));
    quad(x, z - 33, 2, 66, 0, 0xffdd78);
    P p = project(x - 47, z, 0);
    roundbox(p.x - 12, p.y - 8, 25, 16, 3, INK);
    center(p.x, p.y, -11, WHITE, fmt("A%d", i + 1));
  }
  if (!flat) {
    for (int i = 0; i < 2; i++) {
      int x = i ? 757 : 243;
      block(x - 19, 264, 38, 32, 14, 0xdde9f3);
      block(x - 8, 271, 16, 18, 88, 0xe9eff7);
      block(x - 17, 263, 34, 34, 18, 0xd8e1ec);
      P p = project(x, 280, 89);
      spot(p, 21 * scale, 0x264965);
      spot(project(x, 280, 96), 19 * scale, 0xcaddeb);
      spot(project(x, 280, 103), 3, RED);
    }
    block(305, 259, 390, 42, 33, 0xaec5d7);
    for (int i = 0; i < 25; i++)
      block(310 + i * 15, 260, 12, 40, 35, 0xdae6ed);
    block(423, 252, 154, 56, 43, WHITE);
  } else
    quad(305, 254, 390, 52, 0, 0xe4ebf1);
  P title = project(500, 280, flat ? 0 : 44);
  center(title.x, title.y, -14, INK, "AEROFLOW");
  for (int i = s->head; i; i = s->f[i].next) {
    Flight *f = &s->f[i];
    if (f->state == WAIT)
      continue;
    double x, z, ht, a;
    position(f, &x, &z, &ht, &a);
    if (flat)
      ht = 0;
    Color k = f->priority ? RED : colors[f->state];
    jet(x, z, ht, a, k);
    if (f->state == LAND || f->state == TAKE) {
      P p = project(x, z, ht);
      roundbox(p.x - 37, p.y - 46, 74, 21, 5, k);
      center(p.x, p.y - 36, -13, WHITE, f->id);
    }
  }
  if (s->weather == 2)
    for (int y = top; y < bottom; y++)
      for (int x = 18; x < 18 + w; x++)
        px[y][x] = blend(px[y][x], 0xe0ebf2, 129);
  if (s->weather == 1)
    for (int i = 0; i < 190; i++)
      rect(18 + i * 877 % w, 169 + (int)(i * 391 + s->t * 220) % h, 1, 10,
           0xc9dcfc);
  top = old;
  bottom = end;
  rect(0, 169, 18, h, BG);
  rect(w + 18, 169, W - w - 18, h, BG);
}
