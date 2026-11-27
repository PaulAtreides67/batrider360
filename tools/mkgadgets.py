"""GADGETS art for the 360: Baffo's Batrider MAME layout v0.4 (ref/gadgets_baffo04/0.4: design baf, Lua Olifante &
DUBS, rank start bar Miquel) laid out on the 360's 720p canvases, plus the new panels built from Baffo's own frames.

usage: python3 tools/mkgadgets.py <project dir>
       python3 tools/mkgadgets.py <project dir> --previews <yoko chase .ppm> <yoko original .ppm> <tate chase .ppm>
         (the PC harness's BR_GADGETS_PNG canvases -> work/gadgets_yoko_chase.png, gadgets_yoko_original.png,
          gadgets_tate_chase.png)

Writes build/gen/gadgets_art.h for core/gadgets_draw.c:
- per screen (YOKO 1280x720, TATE 720x1280, viewer-upright) the static canvas: Baffo's wallpaper, every panel frame
  (RGB, deflated), and the CHASE! panels as a separate RGBA layer (shown only in a CHASE! credit);
- the rectangles the live values go in (ga_rect), the sprites they use (pre-scaled, RGBA, deflated: Baffo's digits,
  portraits, items, medals, stick, button, checkbox, minus);
- the titles and row labels (ga_text): drawn by the 360 at run time with the board's own font, because the font is
  ROM data and must not be in the .xex (official-art rule: only Baffo's frames + the game's font/art).
Also work/gadgets_layout_<screen>.png (frames + rectangles outlined) for checking the placement.
"""
import sys
import zlib

from PIL import Image, ImageDraw

P = sys.argv[1]
A = P + '/ref/gadgets_baffo04/0.4/'


def img(f):
    return Image.open(A + f).convert('RGBA')


def scaled(im, s):
    return im.resize((max(1, round(im.width * s)), max(1, round(im.height * s))), Image.LANCZOS)


def blank(im, box):
    ImageDraw.Draw(im).rectangle(box, fill=(0, 0, 0, 255))
    return im


# ---------------------------------------------------------------- frames (native Baffo pixels)

GRID = (28, 28, 28, 255)


def list_frame(n, width, pitch=39, h=None):
    """Secret bosses' frame, any width, n rows: title box and body blank (titles and rows drawn by the 360).
    test 21: pitch = the row pitch, h = the height (default 112 + n rows + the bottom band)"""
    src = img('secret_conditions.png')
    if h is None:
        h = 112 + n * pitch + 33
    col = Image.new('RGBA', (246, h), (0, 0, 0, 0))
    for y in range(112, h - 33, 39):
        th = min(39, h - 33 - y)
        col.alpha_composite(src.crop((0, 112, 246, 112 + th)), (0, y))
    col.alpha_composite(src.crop((0, 0, 246, 112)), (0, 0))
    col.alpha_composite(src.crop((0, 580, 246, 613)), (0, h - 33))
    p = Image.new('RGBA', (width, h), (0, 0, 0, 0))
    p.alpha_composite(col.crop((0, 0, 110, h)), (0, 0))
    for x in range(110, width - 110, 26):
        p.alpha_composite(col.crop((110, 0, 136, h)), (x, 0))
    p.alpha_composite(col.crop((136, 0, 246, h)), (width - 110, 0))
    d = ImageDraw.Draw(p)
    d.rectangle((12, 12, width - 12, 66), fill=(0, 0, 0, 255))
    d.rectangle((22, 108, width - 22, h - 26), fill=(0, 0, 0, 255))
    for x in range(20, width - 20, 41):
        d.rectangle((x, 108, x + 1, h - 26), fill=GRID)
    for y in range(108 + pitch, h - 26, pitch):
        d.rectangle((22, y, width - 22, y + 1), fill=GRID)
    return p


INPUT_SRC = 'input_display.png'
INPUT_GAP = 8


def content_box(src, box):
    """the bounding box (in src) of what is drawn in box, the frame's black and grid left out"""
    x0, y0, x1, y1 = box
    xs, ys = [], []
    for y in range(y0, y1):
        for x in range(x0, x1):
            r, g, b, a = src.getpixel((x, y))
            if a and r + g + b > 3 * GRID[0] + 6:
                xs.append(x)
                ys.append(y)
    return min(xs), min(ys), max(xs) + 1, max(ys) + 1


def vstretch(strip, h):
    """a frame's edge strip (Baffo's 160 rows) made h rows: its top and bottom halves, the space between filled from
    rows 20..80 over and over"""
    p = Image.new('RGBA', (strip.width, h), (0, 0, 0, 0))
    for y in range(80, h - 80, 60):
        p.alpha_composite(strip.crop((0, 20, strip.width, 80)), (0, y))
    p.alpha_composite(strip.crop((0, 0, strip.width, 80)), (0, 0))
    p.alpha_composite(strip.crop((0, 80, strip.width, 160)), (0, h - 80))
    return p


def input_frame_v():
    """v0.20 (user: the controller gadget vertical for 16:9): Baffo's input display stood up, the stick's box above the
    four buttons' boxes, in the frame's own edges and grid. Returns the frame and where the stick and the buttons'
    pieces went (offsets from the source picture)."""
    src = img(INPUT_SRC)
    st = content_box(src, (8, 10, 110, 150))
    bt = content_box(src, (110, 10, 269, 150))
    sw, sh, bw, bh = st[2] - st[0], st[3] - st[1], bt[2] - bt[0], bt[3] - bt[1]
    w = 8 + 2 * INPUT_GAP + max(sw, bw) + 9
    h = 10 + sh + bh + 3 * INPUT_GAP + 9
    p = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(p)
    d.rectangle((8, 10, w - 10, h - 10), fill=(0, 0, 0, 255))
    for x in range(38, w - 9, 37):
        d.rectangle((x, 10, x + 1, h - 10), fill=GRID)
    for y in range(13, h - 9, 37):
        d.rectangle((8, y, w - 10, y + 1), fill=GRID)
    p.alpha_composite(vstretch(src.crop((0, 0, 8, 160)), h), (0, 0))
    p.alpha_composite(vstretch(src.crop((269, 0, 278, 160)), h), (w - 9, 0))
    half = w // 2
    for (y0, y1, dy) in ((0, 10, 0), (151, 160, h - 9)):
        p.alpha_composite(src.crop((0, y0, half, y1)), (0, dy))
        p.alpha_composite(src.crop((278 - (w - half), y0, 278, y1)), (half, dy))
    so = ((w - sw) // 2, 10 + INPUT_GAP)
    bo = ((w - bw) // 2, so[1] + sh + INPUT_GAP)
    p.alpha_composite(src.crop(st), so)
    p.alpha_composite(src.crop(bt), bo)
    return p, (so[0] - st[0], so[1] - st[1]), (bo[0] - bt[0], bo[1] - bt[1])


COUNT_SLOTS = [(28 + 81 * i, 121) for i in range(6)]
COUNT_SRC = ['powerup_drops.png', 'big_powerup_drops.png', 'option_drops.png', 'bomb_drops.png',
             'big_bomb_drops.png', '1up_drops.png']


def count_frame():
    """Item Drops' frame for the Item Count row: title blank, each slot its drop counter's icon (from Baffo's
    counter panels) and room for the count"""
    p = img('next_drop.png')
    blank(p, (124, 50, 392, 84))
    for (sx, sy), f in zip(COUNT_SLOTS, COUNT_SRC):
        icon = img(f).crop((14, 22, 104, 112)).resize((40, 40), Image.LANCZOS)
        p.alpha_composite(icon, (sx + 2, sy + 2))
    return p


def chain_frame():
    """test 21: the Chain bar with the multiplier at its end (x3) and the forward arrow and C after the count"""
    """test 21 (fix): the bar frame stays whole. Baffo's count box sat on the bar's bottom edge, so it moves down 10 px
    (its own art, 190 px frame); the bar's edge is put back where it was, from the edge's own pixels."""
    src = img('rank_bar.png')
    p = Image.new('RGBA', (src.width, 190), (0, 0, 0, 0))
    p.alpha_composite(src, (0, 0))
    box = src.crop((170, 132, 345, 178))
    blank(box, (0, 12, 15, 40))         # the rank bar's % sign (its pieces start left of the box), all of it
    blank(p, (112, 32, 400, 70))        # the title
    blank(p, (170, 128, 345, 178))      # the count box's old place
    edge = src.crop((20, 128, 120, 140))
    p.alpha_composite(edge, (170, 128))
    p.alpha_composite(edge, (270, 128))
    p.alpha_composite(box, (170, 142))
    return p


def lives_frame():
    p = img('1up_drops.png')
    blank(p, (124, 30, 202, 104))
    return p


def music_box(wn, hn):
    """the Music panel (test 6): extend_box's frame (Baffo's rank_bar box) stretched to wn x hn native pixels"""
    src = img('rank_bar.png').crop((158, 136, 356, 177))
    c = 10                                  # corner kept as is
    p = Image.new('RGBA', (wn, hn), (0, 0, 0, 0))
    cols = [(0, c, 0), (c, src.width - c, None), (src.width - c, src.width, wn - c)]
    rows = [(0, c, 0), (c, src.height - c, None), (src.height - c, src.height, hn - c)]
    for (x0, x1, dx) in cols:
        for (y0, y1, dy) in rows:
            piece = src.crop((x0, y0, x1, y1))
            w = (wn - 2 * c) if dx is None else x1 - x0
            h = (hn - 2 * c) if dy is None else y1 - y0
            p.alpha_composite(piece.resize((w, h), Image.NEAREST), (c if dx is None else dx, c if dy is None else dy))
    blank(p, (8, 6, wn - 9, hn - 7))
    return p


def music_panel(sc, x, y, w, h, lines):
    """the tune playing: the sound ROM's title and its composer, drawn by the 360 (gadgets_draw.c)"""
    sc.panel('MUSIC')
    m = sc.put(music_box(w, h), 1, x, y)
    if lines == 1:
        sc.rect('MUSIC_0', m(10, 4, w - 20, h - 8))
    else:
        ih = (h - 12) // 2
        sc.rect('MUSIC_0', m(10, 6, w - 20, ih))
        sc.rect('MUSIC_1', m(10, 6 + ih, w - 20, ih))
    return m


MEDAL_EXTRA = 250


def medal_plate():
    """One medal gadget (as ibara360's): Medal Lv.'s title over Medal drops' frame widened. Left: the F1 icon and
    its count box (Baffo's); right: a second box for the next medal's picture, then its value."""
    md = img('medal_drops.png')
    w = md.width + MEDAL_EXTRA
    body = Image.new('RGBA', (w, md.height), (0, 0, 0, 0))
    body.alpha_composite(md.crop((0, 0, 206, md.height)), (0, 0))
    for x in range(206, w - 20, 8):
        body.alpha_composite(md.crop((198, 0, 206, md.height)), (x, 0))
    body.alpha_composite(md.crop((206, 0, md.width, md.height)), (w - 20, 0))
    blank(body, (204, 22, w - 24, 112))
    box = md.crop((116, 16, 208, 108))
    body.alpha_composite(box, (214, 16))
    title = img('next_medal.png').crop((0, 0, 199, 62))
    p = Image.new('RGBA', (w, 52 + md.height), (0, 0, 0, 0))
    p.alpha_composite(body, (0, 52))
    p.alpha_composite(title, ((w - 199) // 2, 0))
    return p


# ---------------------------------------------------------------- layout

RECTS = []          # names, in order
SPR = {}            # name -> RGBA image
TEXT = []           # (screen, layer, x, y, scale, tint, string)
FLAT = set()        # test 37 fix round 1: indices in TEXT drawn unstretched on a 4:3 screen (the stretch would not fit)
TINTS = ['white', 'red', 'yellow', 'amber', 'blue', 'green', 'cyan', 'grey']   # grey = test 21 (the last bomb, dim)


def sprite(name, im):
    if name not in SPR:
        SPR[name] = im
    assert SPR[name].size == im.size, 'sprite %s made twice in two sizes (give the screen its own tag)' % name
    return name


# test 21: the panels, by their bit in GAD_P_ (gadgets.h); the order is the C enum's
PANELS = ['PLAYER', 'CONTROLLER', 'CHARGE', 'STATUS', 'WEAPON', 'MUSIC', 'RANK', 'DROPS', 'COUNT', 'MEDAL', 'BOSS',
          'SECRET', 'STAGES', 'CHASE']


class Screen:
    def __init__(self, idx, w, h, wallpaper, game, xs=1.0, wk=None, clean=False):
        """test 37 (user): w = the DESIGN width, xs = the 4:3 stretch (4/3; 1.0 for 16:9 and TATE). Every x in the
        layout functions is a design pixel: put() and the rect mapper stretch it, so the canvas (self.w wide) is the
        front buffer and rects / text / sprites are in canvas pixels."""
        self.idx, self.h, self.game, self.xs = idx, h, game, xs
        self.w = round(w * xs)
        src = img(wallpaper)
        if clean:                           # test 37 fix round 1 (user): the wallpaper's Batrider / Raizing logo blanked
            ImageDraw.Draw(src).rectangle((1640, 1012, 1919, 1079), fill=(0, 0, 0, 255))
        self.bg = src.resize((self.w, h), Image.LANCZOS)
        self.wall = self.bg.copy()          # the wallpaper alone: a switched-off panel shows it (test 21)
        self.chase = Image.new('RGBA', (self.w, h), (0, 0, 0, 0))
        self.rects = {}
        self.cur = None                     # the panel whose frames are being put
        self.boxes = {}                     # panel -> [x0, y0, x1, y1] of its frames on the static canvas
        self.sfx = ''                       # test 37 (user): co-op's per-player rect suffix ('_P1' / '_P2')
        self.wk = wk or 'YTY'[idx]          # the WEAPON tick's sprite tag

    def panel(self, name):
        self.cur = PANELS.index(name)

    def put(self, im, s, x, y, layer=0):
        """a frame at design (x, y), scale s; returns a mapper native -> canvas rect"""
        sim = scaled(im, s)
        if self.xs != 1:                    # test 37 (user): the 4:3 stretch
            sim = sim.resize((round(sim.width * self.xs), sim.height), Image.LANCZOS)
        px, py = round(x * self.xs), round(y)
        (self.chase if layer else self.bg).alpha_composite(sim, (px, py))
        if self.cur is not None and not layer:
            b = self.boxes.get(self.cur, [px, py, px + sim.width, py + sim.height])
            self.boxes[self.cur] = [min(b[0], px), min(b[1], py), max(b[2], px + sim.width), max(b[3], py + sim.height)]

        def m(nx, ny, nw=0, nh=0):
            return (round((x + nx * s) * self.xs), round(y + ny * s), max(1, round(nw * s * self.xs)), max(1, round(nh * s)))
        m.s, m.x, m.y, m.w, m.h = s, x, y, sim.width, sim.height
        return m

    def rect(self, name, r):
        name += self.sfx
        if name not in RECTS:
            RECTS.append(name)
        self.rects[name] = r

    def get(self, name):
        """test 37 (user): a rect of this panel set (the suffix of the player being put)"""
        return self.rects[name + self.sfx]

    def text(self, layer, x, y, scale, tint, s, flat=False):
        TEXT.append((self.idx, layer, round(x), round(y), scale, TINTS.index(tint), s))
        if flat and self.xs != 1:
            FLAT.add(len(TEXT) - 1)     # test 37 fix round 1: drawn unstretched (8 px advance), see flat_for

    def adv(self, scale, flat=False):
        """test 37 (user: the 4:3 text stretched): a glyph's advance in front-buffer px. 4:3 screens: the board
        font's 8 columns stretched 4/3 = (32 * scale + 1) // 3 (gadgets_draw.c tadv()); else 8 * scale."""
        return (32 * scale + 1) // 3 if self.xs != 1 and not flat else 8 * scale

    def flat_for(self, scale, s, box_w):
        """test 37 fix round 1 (user): a 4:3 text is stretched only if its stretched width fits its box (box_w less the
        same 4 px margin gadgets_draw.c's fit() keeps); otherwise it is drawn unstretched"""
        return self.xs != 1 and self.adv(scale) * len(s) > box_w - 4

    def ctext(self, layer, box, scale, tint, s):
        x0, y0, w, h = box
        flat = self.flat_for(scale, s, w)
        self.text(layer, x0 + (w - self.adv(scale, flat) * len(s)) // 2, y0 + (h - 8 * scale) // 2, scale, tint, s, flat)


def digit_sprites(tag, w, h):
    for c in '0123456789abcdef':
        sprite('D%s_%s' % (tag, c), img(c + '.png').resize((w, h), Image.LANCZOS))
    sprite('D%s_minus' % tag, img('minus.png').resize((w, h), Image.LANCZOS))


PORTRAIT_FILES = ['b1', 'b2', 'b3', 'b4', 'b5', 'b6', 'b7', 'b8', 'b9', 'b10', 'b11', 'b10', 'b11', 'b12', 'b13',
                  'b14', 'b15', 'b16']


def portraits(tag, w, h):
    for i, f in enumerate(PORTRAIT_FILES):
        sprite('PT%s_%d' % (tag, i), img(f + '.png').resize((w, h), Image.LANCZOS))


ITEM_FILES = ['item_medal.jpg', 'item_small_shot.jpg', 'item_option.jpg', 'item_large_shot.jpg']
MEDAL_FILES = ['Item_%d.png' % v for v in (100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 2000, 3000, 4000,
                                           5000, 6000, 7000, 8000, 9000, 10000)]
STICK = {0: 'c', 1: 'n', 2: 's', 4: 'w', 8: 'e', 5: 'nw', 6: 'sw', 10: 'se', 9: 'ne'}


def items(tag, w, h=None):
    """test 37 (user): w x h (the 4:3 screens' rects are not square); h defaults to w"""
    for i, f in enumerate(ITEM_FILES):
        sprite('IT%s_%d' % (tag, i), img(f).resize((w, w if h is None else h), Image.LANCZOS))


def medals(tag, w, h=None):
    for i, f in enumerate(MEDAL_FILES):
        sprite('MD%s_%d' % (tag, i), img(f).resize((w, w if h is None else h), Image.NEAREST))


def input_panel(sc, tag, s, x, y, upright=False):
    """upright (v0.20, 16:9): input_frame_v's tall frame, the stick above the buttons"""
    sc.panel('CONTROLLER')
    if upright:
        im, (sx, sy), (bx, by) = input_frame_v()
    else:
        im, (sx, sy), (bx, by) = img(INPUT_SRC), (0, 0), (0, 0)
    m = sc.put(im, s, x, y)
    sc.rect('IN_STICK', m(22 + sx, 43 + sy, 71, 71))
    for n, (px, py) in zip('ABCS', [(125, 34), (203, 34), (125, 93), (203, 93)]):
        sc.rect('IN_' + n, m(px + bx, py + by, 36, 36))
    st = sc.get('IN_STICK')
    for k, f in STICK.items():
        sprite('ST%s_%d' % (tag, k), img('stick_%s.png' % f).resize((st[2], st[3]), Image.LANCZOS))
    b = sc.get('IN_A')
    sprite('BT%s' % tag, img('square.png').resize((b[2], b[3]), Image.LANCZOS))
    return m


def profile_panel(sc, tag, s, x, y, label=None):
    """label (test 37 (user), co-op): the title plate's own lettering is blanked and 'Player N' drawn in its place"""
    sc.panel('PLAYER')
    im = img('profile.png')
    if label:
        blank(im, (14, 14, 468, 56))
    m = sc.put(im, s, x, y)
    sc.rect('PL_MAIN', m(38, 121, 164, 191))
    sc.rect('PL_NEXT', m(214, 121, 109, 127))
    sc.rect('PL_THIRD', m(332, 121, 109, 127))
    sc.rect('PL_TYPE', m(400, 265, 50, 42))
    if label and s >= 0.4:
        sc.ctext(0, m(14, 14, 454, 42), 2, 'white', label)
    elif label:                             # test 37 fix round 1: a small profile's title at size 2, centred on its plate
        bx = m(14, 14, 454, 42)
        flat = sc.flat_for(2, label, bx[2])
        sc.text(0, bx[0] + (bx[2] - sc.adv(2, flat) * len(label)) // 2, round(y + 35 * s - 8), 2, 'white', label, flat)
    r_main, r_next, r_type = sc.get('PL_MAIN'), sc.get('PL_NEXT'), sc.get('PL_TYPE')
    portraits(tag + 'M', r_main[2], r_main[3])
    portraits(tag + 'S', r_next[2], r_next[3])
    digit_sprites(tag + 'T', r_type[2], r_type[3])
    return m


def rank_panel(sc, tag, s, x, y, title=None, tsc=2):
    """title (test 37 fix round 1): the title's own lettering blanked and the name drawn by the 360 at size tsc (Baffo's
    small pixel art turned to mush at 0.38)"""
    sc.panel('RANK')
    im = img('rank_bar.png')
    if title:
        blank(im, (112, 32, 400, 70))
    m = sc.put(im, s, x, y)
    if title:
        sc.ctext(0, m(112, 32, 288, 38), tsc, 'red', title)
    sc.rect('RANK_BAR', m(17, 104, 490, 30))
    for i, dx in enumerate([189, 216, 250, 272, 296, 320]):
        sc.rect('RANK_D%d' % i, m(dx, 145, 28.6, 24))
    r = sc.get('RANK_D0')
    digit_sprites(tag + 'R', r[2], r[3])
    return m


def drops_panel(sc, tag, s, x, y):
    sc.panel('DROPS')
    m = sc.put(img('next_drop.png'), s, x, y)
    for i in range(6):
        sc.rect('NEXT_%d' % i, m(33 + 81 * i, 131, 49, 49))
    r = sc.get('NEXT_0')
    items(tag, r[2], r[3])
    return m


def rank_vertical(sc, tag, s, x, y, title):
    """test 37 fix round 2 (user: Rank Bar vertical): Baffo's frame turned clockwise, so the bar fills from the top and the
    digits stack with the most significant at the top. The title is stacked letter by letter in the board font. The
    runtime must fill RANK_BAR downwards and centre '100.00' on the stacked digits (see REPORT_G1.md)."""
    sc.panel('RANK')
    im = img('rank_bar.png')
    blank(im, (112, 32, 400, 70))           # the title's own lettering (rank_panel's box)
    im = im.transpose(Image.ROTATE_270)     # PIL ROTATE_270 = clockwise 90 degrees: 177 x 524
    m = sc.put(im, s, x, y)
    tb = m(107, 112, 38, 288)               # the title, now down the right edge
    for i, ch in enumerate(title):
        if ch != ' ':
            sc.text(0, tb[0] + (tb[2] - 8) // 2, tb[1] + 8 * i, 1, 'red', ch)
    sc.rect('RANK_BAR', m(43, 17, 30, 490))
    for i, dy in enumerate([189, 216, 250, 272, 296, 320]):
        sc.rect('RANK_D%d' % i, m(8, dy, 24, 28.6))
    r = sc.get('RANK_D0')
    digit_sprites(tag + 'R', r[2], r[3])
    return m


def drops_vertical(sc, tag, s, x, y, title):
    """test 37 fix round 2 (user: Item Drops vertical): Baffo's frame turned clockwise, the six drop slots one above the
    other; the title stacked letter by letter in the board font (its baked lettering blanked, as count_frame does)"""
    sc.panel('DROPS')
    im = img('next_drop.png')
    blank(im, (124, 50, 392, 84))           # the title's own lettering (count_frame's box)
    im = im.transpose(Image.ROTATE_270)     # 221 x 520
    m = sc.put(im, s, x, y)
    tb = m(137, 124, 34, 268)
    for i, ch in enumerate(title):
        if ch != ' ':
            sc.text(0, tb[0] + (tb[2] - 8) // 2, tb[1] + 8 * i, 1, 'white', ch)
    for i in range(6):
        sc.rect('NEXT_%d' % i, m(41, 33 + 81 * i, 49, 49))
    r = sc.get('NEXT_0')
    items(tag, r[2], r[3])
    return m


def count_panel(sc, s, x, y):
    sc.panel('COUNT')
    m = sc.put(count_frame(), s, x, y)
    sc.ctext(0, m(118, 44, 280, 46), 2 if s > 0.5 else 1, 'white', 'Item Count')
    for i, (sx, sy) in enumerate(COUNT_SLOTS):
        sc.rect('CNT_%d' % i, m(sx + 2, sy + 2, 58, 58))
    return m


def medal_panel(sc, tag, s, x, y):
    sc.panel('MEDAL')
    p = medal_plate()
    m = sc.put(p, s, x, y)
    sc.rect('MEDAL_CNT', m(124, 52 + 22, 80, 80))
    sc.rect('MEDAL_PIC', m(224, 52 + 26, 72, 72))
    sc.rect('MEDAL_VAL', m(310, 52 + 30, p.width - 330, 64))
    r = sc.get('MEDAL_PIC')
    medals(tag, r[2], r[3])
    return m


def boss_panel(sc, tag, s, x, y):
    sc.panel('BOSS')
    m = sc.put(img('boss_info.png'), s, x, y)
    for i, dx in enumerate([46, 84, 122]):
        sc.rect('BOSS_HP%d' % i, m(dx, 210, 38, 32))
    for i, dx in enumerate([46, 84, 122]):
        sc.rect('BOSS_T%d' % i, m(dx, 349, 38, 32))
    r = sc.get('BOSS_HP0')
    digit_sprites(tag + 'B', r[2], r[3])
    return m


def secret_panel(sc, tag, s, x, y):
    sc.panel('SECRET')
    m = sc.put(img('secret_conditions.png'), s, x, y)
    for i in range(12):
        sc.rect('COND_%d' % i, m(197, 123 + 39 * i, 23, 23))
    r = sc.get('COND_0')
    sprite('CK%s_1' % tag, img('checked.png').resize((r[2], round(r[3] * 31 / 23)), Image.LANCZOS))
    sprite('CK%s_2' % tag, img('minus.png').resize((r[2], r[3]), Image.LANCZOS))
    return m


def charge_panel(sc, s, x, y):
    sc.panel('CHARGE')
    m = sc.put(img('shot_charge.png'), s, x, y)
    sc.rect('CHARGE_V', m(7, 16, 13, 414))
    return m


# test 21: STATUS = Course, Enemies, Bullets, Extend, Sp.Extend (the 1UP / BOMB secret extends); WEAPON gets Bomb
# test 22: the label is Sp.Extend, on the row's top line; its value "1UP0/3 B0/3" (88 px) is right-aligned on the bottom line
# (label + value on one line = 160 px, wider than the row in every layout: 147 px 16:9, 117 px TATE)
# test 39 (user): Enemies out; Invincible at the bottom (its value: the frames left, amber while invincible)
LIST_ROWS = {'STATUS': ['Course', 'Bullets', 'Extend', 'Sp.Extend', 'Invincible'],
             'WEAPON': ['Shot', 'Options', 'Formation', 'Bombs', 'Bomb', 'Sp.Power', 'Sp.Option']}
LIST_TINT = {'STATUS': ('Status', 'yellow'), 'WEAPON': ('Weapon', 'green')}
ROW_TINT = {'Sp.Power': 'red', 'Sp.Option': 'red', 'Bomb': 'amber'}


def list_panel(sc, name, s, x, y, cw, pitch=39, h=None, tsc=None):
    """a list panel of canvas width cw: title + row labels drawn by the 360, values right-aligned in VAL rects.
    test 21: pitch / h of the rows; WEAPON's Bomb row gets a gauge (WBOMB) between its label and its frame count"""
    sc.panel(name)
    rows = LIST_ROWS[name]
    nw = round(cw / s)
    m = sc.put(list_frame(len(rows), nw, pitch, h), s, x, y)
    title, tint = LIST_TINT[name]
    fs = tsc or (2 if s >= 0.5 else 1)     # test 37 fix round 1: tsc = the title size where a list is small
    sc.ctext(0, m(12, 12, nw - 24, 54), fs, tint, title)
    for i, lab in enumerate(rows):
        r = m(26, 108 + pitch * i, nw - 52, pitch)
        flat = sc.flat_for(1, lab, r[2])     # test 37 fix round 1: unstretched when the label would not fit its row
        if lab == 'Sp.Extend':              # test 22: two lines (the value is on the bottom line, gadgets_draw.c sp_extend)
            sc.text(0, r[0], r[1] + 1, 1, 'white', lab, flat)
        else:
            sc.text(0, r[0], r[1] + (r[3] - 8) // 2, 1, ROW_TINT.get(lab, 'white'), lab, flat)
        sc.rect('%s_%d' % (name, i), r)
    if name == 'WEAPON':                    # Sp.Power / Sp.Option's tick
        h = sc.get('WEAPON_0')[3] - 4
        sprite('WK%s' % sc.wk, img('checked.png').resize((round(max(4, h * 21 // 31) * sc.xs), h), Image.LANCZOS))
        r = sc.get('WEAPON_4')              # the Bomb row: the gauge's bar, 6 px high, between label and count
        dx = round(40 * sc.xs)              # test 37 (user): the 4:3 stretch
        sc.rect('WBOMB', (r[0] + dx, r[1] + r[3] // 2 - 3, r[2] - dx - round(36 * sc.xs), 6))
    return m


def stages_panel(sc, s, x, y, cw, ch):
    """STAGES (ibara's): 7 rows of name + score, then TOTAL; rows of two text lines"""
    sc.panel('STAGES')
    nw = round(cw / s)
    n = 8
    pitch = max(39, round((ch / s - 112 - 33) / n))
    m = sc.put(list_frame(n, nw, pitch), s, x, y)
    sc.ctext(0, m(12, 12, nw - 24, 54), 2 if s >= 0.5 else 1, 'red', 'Stages')
    for i in range(n):
        sc.rect('STG_%d' % i, m(24, 108 + pitch * i, nw - 48, pitch))
    return m


def chase_panels(sc, s, x, y, lives_dx, lives_dy, lives_s):
    """test 21: the CHASE! group, compact: the Chain frame (bar with xN at its right end inside the frame, count, forward
    arrow, C) and the Lives frame beside the count row (lives_dx, lives_dy in canvas px from the frame's corner,
    lives_s its scale). CHASE!'s Next Extend is STATUS's Extend row now."""
    sc.panel('CHASE')
    m = sc.put(chain_frame(), s, x, y, 1)
    fs = 2 if s >= 0.5 else 1
    sc.ctext(1, m(108, 28, 296, 48), fs, 'blue', 'Chain')
    sc.rect('CH_BAR', m(17, 104, 396, 30))             # the bar stops short of the multiplier
    sc.rect('CH_MULT', m(420, 100, 88, 38))            # xN inside the bar slot, at its right end
    sc.rect('CH_CHAIN', m(170, 146, 175, 36))
    sc.rect('CH_FWD', m(352, 148, 40, 28))
    sc.rect('CH_C', m(400, 148, 40, 28))
    ml = sc.put(lives_frame(), lives_s, x + lives_dx, y + lives_dy, 1)
    sc.rect('CH_LIVES', ml(120, 26, 86, 82))


# v0.20: the upright controller (input_frame_v, 180 x 240 native) between Current Player and the shot charge bar.
# test 21 (user: fill the gaps above and below it): its height = Current Player's (PROF_S 0.46, 167 px; was 0.5) and the
# charge bar moves to the right edge; the controller's frame is 240 native, so its scale is 167 / 240.
PROF_S = 0.46
PROF_H = round(364 * PROF_S)                  # 167
INPUT_V_S, INPUT_V_X, INPUT_V_Y = PROF_H / 240, 230, 4
CHARGE_X = 357
LEFT_Y = 180                                  # STATUS and WEAPON's top (16:9)
WEAPON_ROWS_H = 112 + 7 * 39 + 33             # 418 native: STATUS is made the same height


def yoko():
    sc = Screen(0, 1280, 720, 'background_yoko.png', (370, 0, 540, 720))
    # LEFT: Current Player + input, shot charge, Status + Weapon, CHASE! (compact), BGM strip at the bottom left
    profile_panel(sc, 'Y', PROF_S, 4, 4)
    input_panel(sc, 'Y', INPUT_V_S, INPUT_V_X, INPUT_V_Y, True)
    charge_panel(sc, PROF_H / 446, CHARGE_X, 4)
    list_panel(sc, 'STATUS', 0.55, 4, LEFT_Y, 176, 54, WEAPON_ROWS_H)
    list_panel(sc, 'WEAPON', 0.55, 186, LEFT_Y, 176, 39, WEAPON_ROWS_H)
    chase_panels(sc, 0.66, 4, 430, 112, 128, 0.5)      # Lives under the count row (test 21: 0.5, as first shown)
    music_panel(sc, 4, 691, 358, 25, 1)                 # test 21: bottom-left corner
    # RIGHT: Rank Bar, Item Drops, Item Count packed; the medal gadget; Boss Info, Secret bosses, Stages
    rank_panel(sc, 'Y', 0.6, 938, 0)
    drops_panel(sc, 'Y', 0.6, 939, 86)
    mc = count_panel(sc, 0.6, 939, 198)
    # v0.20 (user: the medal gadget more centred): on the column's axis, in the middle of the gap above Secret bosses
    ms, mw, mh = 0.55, medal_plate().width, medal_plate().height
    medal_panel(sc, 'Y', ms, mc.x + (mc.w - mw * ms) / 2, mc.y + mc.h + (442 - mc.y - mc.h - mh * ms) / 2)
    boss_panel(sc, 'Y', 0.5, 912, 440)          # v0.20 (user): Boss Info and Secret bosses swapped
    secret_panel(sc, 'Y', 0.45, 1029, 442)
    stages_panel(sc, 0.5, 1140, 440, 138, 278)
    return sc


def yoko_original():
    """v0.20 (user: the improved arcade gadgets for vanilla Batrider = release/batrider_arcade_gadgets' layout,
    batrider-chase tools/mame/mkgadgets_mame.py yoko_original()): 16:9 in an ORIGINAL program. The CHASE! corner (lower
    left) gets Medal Lv. and Item Count; the right column is Rank Bar + Item Drops over Secret bosses, Boss Info and
    Stages. Tag O = its own sprite sizes; Y where a panel is yoko()'s size."""
    sc = Screen(2, 1280, 720, 'background_yoko.png', (370, 0, 540, 720))
    profile_panel(sc, 'Y', PROF_S, 4, 4)
    input_panel(sc, 'Y', INPUT_V_S, INPUT_V_X, INPUT_V_Y, True)
    charge_panel(sc, PROF_H / 446, CHARGE_X, 4)
    list_panel(sc, 'STATUS', 0.55, 4, LEFT_Y, 176, 54, WEAPON_ROWS_H)
    list_panel(sc, 'WEAPON', 0.55, 186, LEFT_Y, 176, 39, WEAPON_ROWS_H)
    # test 22 (user): centred on the left column's axis (STATUS 4..180, WEAPON 186..362: x = 183), from the scaled widths
    medal_panel(sc, 'O', 0.6, round((4 + 362 - medal_plate().width * 0.6) / 2), 420)   # test 21: smaller, room for BGM
    count_panel(sc, 0.6, round((4 + 362 - count_frame().width * 0.6) / 2), 540)
    music_panel(sc, 4, 690, 358, 26, 1)                 # test 21: bottom-left corner
    rank_panel(sc, 'O', 0.69, 914, 0)
    drops_panel(sc, 'O', 0.69, 915, 99)
    secret_panel(sc, 'O', 0.72, 912, 262)
    boss_panel(sc, 'Y', 0.5, 1129, 264)
    stages_panel(sc, 0.5, 1093, 488, 185, 230)
    return sc


def tate():
    sc = Screen(1, 720, 1280, 'background_tate.png', (0, 160, 720, 960))
    # TOP strip (720 x 160): Current Player + input, Rank Bar over Item Drops, Boss Info, shot charge
    profile_panel(sc, 'T', 0.42, 2, 3)
    input_panel(sc, 'T', 0.42, 208, 2)
    medal_panel(sc, 'T', 0.26, 208, 74)
    rank_panel(sc, 'T', 0.42, 338, 0)
    drops_panel(sc, 'T', 0.42, 339, 62)
    boss_panel(sc, 'T', 0.34, 562, 4)
    charge_panel(sc, 0.34, 644, 4)
    # BOTTOM strip: Item Count, Status, Weapon, CHASE!
    count_panel(sc, 0.42, 2, 1122)
    # test 21: STATUS and WEAPON the same height (WEAPON's 7 rows at pitch 34)
    list_panel(sc, 'STATUS', 0.4, 222, 1121, 138, 47, 383)
    list_panel(sc, 'WEAPON', 0.4, 360, 1121, 138, 34, 383)
    chase_panels(sc, 0.38, 500, 1120, 0, 74, 0.3)      # no room beside the count in TATE: Lives under it
    music_panel(sc, 4, 1228, 214, 48, 2)
    return sc


# ---------------------------------------------------------------- test 37 (user): 4:3 and co-op layouts (PREVIEWS ONLY)
# 4:3 = the 1280x720 front buffer squeezed to 4:3 on the TV: designed on 960x720 square pixels. Every x of these functions
# is a DESIGN pixel: Screen.put and the rect mapper stretch it by X43 into the front buffer (Screen.xs), so the rects,
# the text and the sprites (made from the rects) are front-buffer pixels. The game is at the left, x 0..539 design
# (0..719 front). The runtime text is NOT stretched (8 px glyphs = 6 px on the TV): see REPORT_G1.md.
# CHASE! is one player's (chase_kill is P1-only, batrider-chase src/chase.s), so the co-op layouts are ORIGINAL-only.
X43 = 4 / 3
A43, B43, W43 = 544, 754, 205     # the two columns (design x) and their width


def input_s(h):
    """the upright controller at canvas height h"""
    return h / input_frame_v()[0].height


def wd(native, s):
    """a frame's width at scale s, as Screen.put makes it (design px)"""
    return round(native * s)


def yoko43(chase):
    """test 37 (user): 4:3 single player. Column A (design x 544..748): Current Player + input, Status, Weapon, then Medal
    Lv. + Item Count (CHASE!: its Chain + Lives in their place). Column B (754..959): Rank Bar, Item Drops, Boss Info and
    Secret bosses side by side, Stages, BGM at the bottom; the shot charge at the right edge, beside the secret bosses."""
    sc = Screen(3 if chase else 4, 960, 720, 'background_yoko.png', (0, 0, 540, 720), X43, 'Q', clean=True)  # GAD_43 / GAD_43_ORIG
    profile_panel(sc, 'Q', 0.27, A43, 4)                       # 130 x 98
    input_panel(sc, 'Q', input_s(98), A43 + 132, 4, True)      # 98 tall
    list_panel(sc, 'STATUS', 0.5, A43, 106, W43, 39)           # 5 rows: 170 tall, to 276
    list_panel(sc, 'WEAPON', 0.5, A43, 280, W43, 39)           # 7 rows: 209 tall, to 489
    if chase:
        chase_panels(sc, 0.39, A43, 493, 0, 80, 0.4)           # Chain 204 x 74; Lives under it (90 x 54), to 627
        music_panel(sc, A43, 640, W43, 24, 1)                  # fix round 1: BGM under the chase group (was bottom right)
    else:
        medal_panel(sc, 'Q', 0.43, A43, 493)                   # 205 x 80, to 573
        count_panel(sc, 0.39, A43, 577)                        # 203 x 86, to 663
        music_panel(sc, A43, 668, W43, 24, 1)                  # fix round 1: BGM in the gap under Item Count
    rank_panel(sc, 'Q', 0.38, B43, 0, 'Rank Bar')              # 199 x 67
    drops_panel(sc, 'Q', 0.38, B43, 70)                        # 198 x 84, to 154
    boss_panel(sc, 'Q', 0.36, B43, 158)                        # 82 x 161, to 319
    secret_panel(sc, 'Q', 0.4, B43 + 88, 158)                  # 98 x 245, to 403
    charge_panel(sc, 0.36, 946, 158)                           # 10 x 160 at the right edge
    stages_panel(sc, 0.42, B43, 410, 200, 280)                 # 8 rows (7 stages + TOTAL), to 689
    return sc


def coop169():
    """test 37 (user): co-op 16:9, ORIGINAL program. P1's set on the left (x 4..367), P2's mirrored on the right
    (913..1276): Current Player + input + shot charge, Status, Weapon, Medal Lv., Item Count. Shared: Rank Bar and Item
    Drops top left, Boss Info and Secret bosses top right. No Stages and no BGM (no room beside the two sets)."""
    sc = Screen(5, 1280, 720, 'background_yoko.png', (370, 0, 540, 720), 1.0, 'C', clean=True)
    rank_panel(sc, 'C', 0.45, 4, 0, 'Rank Bar')                # 236 x 80
    drops_panel(sc, 'C', 0.45, 4, 84)                          # 234 x 99, to 183
    boss_panel(sc, 'C', 0.4, 1185, 0)                          # 91 x 179
    secret_panel(sc, 'C', 0.4, 1083, 0)                        # fix round 1: 98 x 245 (as the 4:3 single), left of Boss Info
    coop169_sets(sc)
    return sc


def coop169_sets(sc):
    """the two players' sets of co-op 16:9 (fix round 2: shared by the variants), from y 249 (below Secret bosses)"""
    for p2 in (False, True):
        sc.sfx = '_P2' if p2 else '_P1'
        tag = 'CB' if p2 else 'CA'

        def X(x, w):                       # P2's panel: the mirror of P1's (right edge = 1280 - left edge - width)
            return 1280 - x - w if p2 else x
        pw = wd(482, 0.46)
        profile_panel(sc, tag, 0.46, X(4, pw), 249, 'Player 2' if p2 else 'Player 1')     # 222 x 167, to 416
        iw = wd(input_frame_v()[0].width, INPUT_V_S)
        input_panel(sc, tag, INPUT_V_S, X(230, iw), 249, True)
        charge_panel(sc, PROF_H / 446, X(357, wd(27, PROF_H / 446)), 249)
        list_panel(sc, 'STATUS', 0.5, X(4, 176), 420, 176, 54, WEAPON_ROWS_H)                 # to 629
        list_panel(sc, 'WEAPON', 0.5, X(186, 176), 420, 176, 39, WEAPON_ROWS_H)
        mw = wd(medal_plate().width, 0.4)
        medal_panel(sc, tag, 0.4, X(4, mw), 633)                                            # 190 x 74, to 707
        cw = wd(count_frame().width, 0.3)
        count_panel(sc, 0.3, X(200, cw), 633)                                                # 156 x 66, to 699
    sc.sfx = ''


def coop169_half():
    """test 37 fix round 2 (user, variant A): Rank Bar and Item Drops at half their length (0.3: Item Count's width), side
    by side at the top left (0..66); BGM in the strip under them (y 70). The gap under that (94..249) is too short for
    Stages: its rows are two text lines, which need about 190 px of height at a legible size. Boss Info and Secret bosses as
    in coop169; the player sets from y 249."""
    sc = Screen(7, 1280, 720, 'background_yoko.png', (370, 0, 540, 720), 1.0, 'C', clean=True)
    rank_panel(sc, 'H', 0.3, 4, 0, 'Rank Bar', tsc=1)          # 157 x 53 (the title at size 1: 11 px box)
    drops_panel(sc, 'H', 0.3, 165, 0)                          # 156 x 66, to 321
    music_panel(sc, 4, 70, 358, 24, 1)                         # the BGM strip, 358 wide, to 94
    boss_panel(sc, 'C', 0.4, 1185, 0)
    secret_panel(sc, 'C', 0.4, 1083, 0)
    coop169_sets(sc)
    return sc


def coop169_vert():
    """test 37 fix round 2 (user, variant B): Rank Bar standing up (x 4..78, 0..220), Item Drops as a vertical column of
    slots (x 82..175, 0..218), Stages beside them (x 179..355, 0..228, the 8 rows as the 4:3 screens). BGM does not fit
    the freed strip beside a readable line, so it is dropped here. Boss Info and Secret bosses as in coop169; sets from 249."""
    sc = Screen(8, 1280, 720, 'background_yoko.png', (370, 0, 540, 720), 1.0, 'C', clean=True)
    rank_vertical(sc, 'V', 0.42, 4, 0, 'Rank Bar')             # 74 x 220
    drops_vertical(sc, 'V', 0.42, 82, 0, 'Item Drops')         # 93 x 218
    stages_panel(sc, 0.5, 179, 0, 176, 228)                    # 176 x 228, to 228
    boss_panel(sc, 'C', 0.4, 1185, 0)
    secret_panel(sc, 'C', 0.4, 1083, 0)
    coop169_sets(sc)
    return sc


def coop169_final():
    """test 37 fix round 3 (user picked variant B, with changes): Rank Bar and Item Drops stand as a pair centred in the
    top-left column (x 97..270, both 220 px tall, top and bottom aligned); Stages moves to the top right, in the gap left
    of Secret bosses (x 913..1073, 0..228), above Player 2. Secret bosses (1083..1181) and Boss Info (1185..1276) as before.
    The player sets from y 249. No BGM (as variant B)."""
    sc = Screen(5, 1280, 720, 'background_yoko.png', (370, 0, 540, 720), 1.0, 'C', clean=True)   # GAD_COOP
    rank_vertical(sc, 'W', 220 / 524, 72, 0, 'Rank Bar')        # 74 x 220, 72..146 (fix round 5: gap 55)
    drops_vertical(sc, 'W', 220 / 520, 201, 0, 'Item Drops')    # 94 x 220, 201..295 (pair centred on x ~184)
    stages_panel(sc, 0.5, 913, 0, 160, 228)                     # 160 x 228, left of Secret bosses
    boss_panel(sc, 'C', 0.4, 1185, 0)
    secret_panel(sc, 'C', 0.4, 1083, 0)
    coop169_sets(sc)
    return sc


def widen(im, extra, x0, x1):
    """fix round 2: the frame made `extra` px wider by repeating its own columns x0..x1 (a flat part of the frame)"""
    h = im.height
    out = Image.new('RGBA', (im.width + extra, h), (0, 0, 0, 0))
    out.paste(im.crop((0, 0, x1, h)), (0, 0))
    strip, sw, pos, rem = im.crop((x0, 0, x1, h)), x1 - x0, x1, extra
    while rem > 0:
        w = min(sw, rem)
        out.paste(strip.crop((0, 0, w, h)), (pos, 0))
        pos, rem = pos + w, rem - w
    out.paste(im.crop((x1, 0, im.width, h)), (pos, 0))
    return out


def rank_wide(sc, tag, s, x, y, width, title):
    """fix round 2 (user: Rank Bar across the full width): Baffo's frame with its flat middle (native x 100..120) repeated
    to `width` design px; the bar and the digits move with the right part; the title is drawn over the whole width in
    the board font at size 2 (the baked title blanked, as rank_panel)"""
    sc.panel('RANK')
    im = img('rank_bar.png')
    extra = round(width / s) - im.width
    im = widen(im, extra, 100, 120)
    blank(im, (112, 32, 400 + extra, 70))
    m = sc.put(im, s, x, y)
    sc.ctext(0, m(112, 32, 288 + extra, 38), 2, 'red', title)
    sc.rect('RANK_BAR', m(17, 104, 490 + extra, 30))
    for i, dx in enumerate([189, 216, 250, 272, 296, 320]):
        sc.rect('RANK_D%d' % i, m(dx + extra, 145, 28.6, 24))
    r = sc.get('RANK_D0')
    digit_sprites(tag + 'R', r[2], r[3])
    return m


def boss_horizontal(sc, tag, s, x, y):
    """fix round 3 (user): the plate is a list-style frame built from Baffo's secret-conditions pieces (list_frame: the
    title band, the body and the bottom band repeated/stretched), 224 x 114 design px; its title 'Boss Info' is drawn in
    the board font at size 2 like the other plates; the digits sit inside the body with margin."""
    sc.panel('BOSS')
    h_native = 271                          # 271 x 0.42 = 114 design px
    nw = round(224 / s)
    m = sc.put(list_frame(1, nw, 200, h_native), s, x, y)
    sc.ctext(0, m(12, 12, nw - 24, 54), 2, 'red', 'Boss Info')

    def C(dx, dy, dw=0, dh=0):
        return (round((x + dx) * sc.xs), round(y + dy), max(1, round(dw * sc.xs)), max(1, round(dh)))
    # fix round 4 (user): digits 14 x 14 (the 4:3 single's Boss Info size), each group centred in its half of the plate
    for i in range(3):
        sc.rect('BOSS_HP%d' % i, C(32 + 17 * i, 66, 14, 14))
        sc.rect('BOSS_T%d' % i, C(144 + 17 * i, 66, 14, 14))
    r = sc.get('BOSS_HP0')
    digit_sprites(tag + 'B', r[2], r[3])
    for dx, dy, tint, st in ((16, 48, 'red', 'Hit Points'), (84, 72, 'white', 'hp'),
                             (148, 48, 'yellow', 'Timer'), (196, 72, 'white', 's')):
        cx, cy = C(dx, dy)[:2]
        sc.text(0, cx, cy, 1, tint, st, sc.flat_for(1, st, round((224 - dx) * sc.xs)))   # fix round 1: fits the plate


def drops_titled(sc, tag, s, x, y, title, tsc):
    """fix round 3 (user, co-op 4:3): Item Drops with its baked lettering blanked and the name drawn in the board font
    (as rank_wide's title)"""
    sc.panel('DROPS')
    im = img('next_drop.png')
    blank(im, (124, 50, 392, 84))
    m = sc.put(im, s, x, y)
    sc.ctext(0, m(124, 50, 268, 34), tsc, 'white', title)
    for i in range(6):
        sc.rect('NEXT_%d' % i, m(33 + 81 * i, 131, 49, 49))
    r = sc.get('NEXT_0')
    items(tag, r[2], r[3])
    return m


def coop43():
    """test 37 (user): co-op 4:3, ORIGINAL program. Column A (544..748) = P1's set, column B (754..958) = P2's set, the same
    stack in each: Current Player + input, Status, Weapon, Medal Lv., Item Count. Shared, across the top: Rank Bar (A) and
    Item Drops (B). Fix round 1: Rank Bar + Item Drops stack in column A, Boss Info (required) at the top of column B, and
    the two sets start under them. Secret bosses, Stages, the shot charge and BGM do not fit beside two full sets: dropped."""
    sc = Screen(6, 960, 720, 'background_yoko.png', (0, 0, 540, 720), X43, 'K', clean=True)     # GAD_COOP_43
    rank_wide(sc, 'K', 0.38, A43, 0, 959 - A43, 'Rank Bar')    # fix round 2: the full panel width, 415 x 67
    boss_horizontal(sc, 'K', 0.42, 959 - 224, 71)              # fix round 3: 224 x 114, to 185
    # 156 x 66: centred on Boss Info vertically (y 95..161) and in the space left of it horizontally (fix round 4)
    drops_titled(sc, 'K', 0.3, A43 + (959 - 224 - A43 - wd(520, 0.3)) // 2, 71 + (114 - 66) // 2, 'Item Drops', 1)
    for p2, x0 in ((False, A43), (True, B43)):
        sc.sfx = '_P2' if p2 else '_P1'
        tag = 'KB' if p2 else 'KA'
        profile_panel(sc, tag, 0.265, x0, 189, 'Player 2' if p2 else 'Player 1')  # 128 x 96, to 285
        input_panel(sc, tag, input_s(96), x0 + 129, 189, True)                     # 72 x 96
        list_panel(sc, 'STATUS', 0.38, x0, 289, W43, 39, tsc=2)                    # 129 tall, to 418 (title size 2)
        list_panel(sc, 'WEAPON', 0.38, x0, 422, W43, 39, tsc=2)                    # 159 tall, to 581
        medal_panel(sc, tag, 0.34, x0 + (W43 - wd(medal_plate().width, 0.34)) // 2, 585)   # 162 x 63, centred, to 648
        count_panel(sc, 0.3, x0 + (W43 - wd(count_frame().width, 0.3)) // 2, 652)          # 156 x 66, centred, to 718
    sc.sfx = ''
    return sc


# ---------------------------------------------------------------- output

MENU_S = 0.5    # the menus' frames on the 480 x 640 upright game texture (test 11)


def menu_kit():
    """Test 11 (user: the menus with the gadgets' borders and font): Secret bosses' frame (list_frame's source) in
    nine pieces at MENU_S, for core/menudraw.c to build a frame of any size the way list_frame does: top band (title
    plate), a body row band repeated down, the bottom band; each left (110 native), a middle (26, repeated across),
    right (110)."""
    src = img('secret_conditions.png')
    bands = {'T': (0, 112), 'B': (112, 151), 'E': (580, 613)}
    cols = {'L': (0, 110), 'M': (110, 136), 'R': (136, 246)}
    for bn, (y0, y1) in bands.items():
        for cn, (x0, x1) in cols.items():
            sprite('MK_%s%s' % (bn, cn), scaled(src.crop((x0, y0, x1, y1)), MENU_S))


def c_bytes(name, data):
    z = zlib.compress(bytes(data), 9)
    out = ['static const unsigned char %s[%d] = {' % (name, len(z))]
    for i in range(0, len(z), 24):
        out.append(''.join('%d,' % b for b in z[i:i + 24]))
    out.append('};')
    return '\n'.join(out), len(z)


def main():
    # test 37: the rows are the layout ids of core/gadgets.h (GAD_YOKO .. GAD_COOP_43), in that order
    screens = [yoko(), tate(), yoko_original(), yoko43(True), yoko43(False), coop169_final(), coop43()]
    for i, sc in enumerate(screens):
        assert sc.idx == i, 'layout %d is screen %d' % (i, sc.idx)
    menu_kit()
    L = ['/* generated by tools/mkgadgets.py from ref/gadgets_baffo04/0.4 (Baffo\'s Batrider layout v0.4): do not edit */',
         '#ifndef BR_GADGETS_ART_H', '#define BR_GADGETS_ART_H', '#include <stdint.h>', '']
    L.append('enum {')
    L += ['\tGA_%s,' % n for n in RECTS]
    L.append('\tGA_N };')
    L.append('/* x, y, w, h on each screen (w 0 = not on that screen) */')
    L.append('static const int16_t ga_rect[GAD_LAYOUTS][GA_N][4] = {')
    for sc in screens:
        L.append('\t{ ' + ' '.join('{%d,%d,%d,%d},' % sc.rects.get(n, (0, 0, 0, 0)) for n in RECTS) + ' },')
    L.append('};')
    # sprites
    names = list(SPR)
    blob = bytearray()
    L.append('enum {')
    L += ['\tGS_%s,' % n for n in names]
    L.append('\tGS_N };')
    L.append('static const struct { uint16_t w, h; uint32_t off; } ga_spr[GS_N] = {')
    for n in names:
        im = SPR[n]
        L.append('\t{ %d, %d, %d },' % (im.width, im.height, len(blob)))
        blob += im.tobytes()                # RGBA
    L.append('};')
    L.append('enum { GA_SPR_RAW = %d };' % len(blob))
    s, n = c_bytes('ga_spr_z', blob)
    L.append(s)
    total = n
    # test 21: each panel's frames on the static canvas (x, y, w, h; w 0 = not on that screen), and the wallpaper alone
    L.append('/* test 21: GAD_P_ bit order (gadgets.h); each screen\'s frames box on the static canvas */')
    L.append('static const int16_t ga_panel[GAD_LAYOUTS][GAD_P_N][4] = {')
    for sc in screens:
        cells = []
        for k in range(len(PANELS)):
            b = sc.boxes.get(k)
            cells.append('{%d,%d,%d,%d}' % (b[0], b[1], b[2] - b[0], b[3] - b[1]) if b else '{0,0,0,0}')
        L.append('\t{ ' + ', '.join(cells) + ' },')
    L.append('};')
    # test 37 fix round 1 (user): identical wallpapers share one baked array (ga_wall_of = the array's layout index)
    wall_src, seen = [], {}
    for sc in screens:
        rgb = Image.new('RGB', (sc.w, sc.h))
        rgb.paste(sc.wall.convert('RGB'))
        key = rgb.tobytes()
        if key in seen:
            wall_src.append(seen[key])
            continue
        seen[key] = sc.idx
        wall_src.append(sc.idx)
        s, n = c_bytes('ga_wall%d_z' % sc.idx, key)
        L.append(s)
        total += n
    L.append('static const int ga_wall_of[GAD_LAYOUTS] = { %s };' % ', '.join(str(i) for i in wall_src))
    L.append('static const uint8_t *const ga_wall_z[GAD_LAYOUTS] = { %s };' %
             ', '.join('ga_wall%d_z' % i for i in wall_src))
    L.append('static const size_t ga_wall_n[GAD_LAYOUTS] = { %s };' % ', '.join('sizeof ga_wall%d_z' % i for i in wall_src))
    for sc in screens:
        rgb = Image.new('RGB', (sc.w, sc.h))
        rgb.paste(sc.bg.convert('RGB'))
        s, n = c_bytes('ga_bg%d_z' % sc.idx, rgb.tobytes())
        L.append(s)
        total += n
        bb = sc.chase.getbbox() or (0, 0, 1, 1)
        L.append('static const int16_t ga_chase%d_box[4] = { %d, %d, %d, %d };' % (sc.idx, bb[0], bb[1],
                                                                               bb[2] - bb[0], bb[3] - bb[1]))
        s, n = c_bytes('ga_chase%d_z' % sc.idx, sc.chase.crop(bb).tobytes())
        L.append(s)
        total += n
    pix = max(max(1, (sc.chase.getbbox() or (0, 0, 1, 1))[2] - (sc.chase.getbbox() or (0, 0, 1, 1))[0]) *
              max(1, (sc.chase.getbbox() or (0, 0, 1, 1))[3] - (sc.chase.getbbox() or (0, 0, 1, 1))[1]) for sc in screens)
    L.append('enum { GA_CHASE_PIX = %d };' % pix)
    L.append('typedef struct { uint8_t screen, layer, scale, tint; int16_t x, y; const char *s; uint8_t flat; } GaText;')
    L.append('static const GaText ga_text[] = {')
    for i, (scr, layer, x, y, scale, tint, st) in enumerate(TEXT):
        L.append('\t{ %d, %d, %d, %d, %d, %d, "%s", %d },' % (scr, layer, scale, tint, x, y, st, i in FLAT))
    L.append('};')
    L.append('#endif')
    open(P + '/build/gen/gadgets_art.h', 'w', newline='\n').write('\n'.join(L) + '\n')
    for sc in screens:
        im = sc.bg.copy()
        im.alpha_composite(sc.chase)
        d = ImageDraw.Draw(im)
        for n, (x, y, w, h) in sc.rects.items():
            d.rectangle((x, y, x + w - 1, y + h - 1), outline=(255, 0, 255, 255))
        gx, gy, gw, gh = sc.game
        d.rectangle((gx, gy, gx + gw - 1, gy + gh - 1), outline=(0, 255, 255, 255), width=2)
        for (scr, layer, x, y, scale, tint, st) in TEXT:
            if scr == sc.idx:
                d.rectangle((x, y, x + 8 * scale * len(st) - 1, y + 8 * scale - 1), outline=(255, 255, 0, 255))
        im.convert('RGB').save(P + '/work/gadgets_layout_%s.png' % (
            'yoko', 'tate', 'yoko_original', 'yoko43', 'yoko43_original', 'coop169', 'coop43')[sc.idx])
    print('gadgets_art.h: %d rects, %d sprites (%d bytes raw), %d bytes deflated' % (len(RECTS), len(names),
                                                                                    len(blob), total))


# ---------------------------------------------------------------- test 37 (user): previews of the new layouts
# The values are samples (the 360 draws the real ones). The font is the board's, from a harness glyph dump
# (work/glyph/g00300.bin, 64 bytes a tile, drawn as gadgets_draw.c's font_take / text); the game picture is a crop of
# work/gadgets_mock4.png (the 16:9 mock's game area, 810 x 1080 = the game as the TV shows it).

PV_TINT = {'white': ((255, 255, 255), (150, 150, 160)), 'red': ((255, 120, 120), (200, 0, 0)),
           'yellow': ((255, 255, 170), (230, 190, 0)), 'amber': ((255, 210, 120), (230, 120, 0)),
           'blue': ((170, 220, 255), (40, 110, 255)), 'green': ((180, 255, 180), (0, 170, 0)),
           'cyan': ((170, 255, 255), (0, 170, 200)), 'grey': ((110, 110, 110), (60, 60, 60))}   # gadgets_draw.c tints
PV_STAGES = ['M.CITY', 'AIRPORT', 'SKY HIGH', 'S.SYSTEM', 'HIGH WAY', 'Z.CITY', 'BUILDING']
PV_SCORES = ['1053200', '2210450', '987600', '-', '-', '-', '-']


def pv_text(d, GL, x, y, scale, tint, s):
    hi, lo = PV_TINT[tint]
    for i, ch in enumerate(s):
        g = GL[ord(ch) * 64: ord(ch) * 64 + 64]
        for yy in range(8):
            for xx in range(8):
                v = g[xx * 8 + (7 - yy)]
                if not v:
                    continue
                if v >= 9:
                    c = (30, 30, 30, 255)
                else:
                    t = max(0, v - 2) / 6
                    c = tuple(round(hi[k] + (lo[k] - hi[k]) * t) for k in range(3)) + (255,)
                px, py = x + (i * 8 + xx) * scale, y + yy * scale
                d.rectangle((px, py, px + scale - 1, py + scale - 1), fill=c)


def pv_fs(r, s):
    """the largest scale (<= 3) the value s fits in the rect r"""
    return max(1, min(3, (r[3] - 4) // 8, (r[2] - 4) // (8 * max(1, len(s)))))


def pv_in(d, GL, r, align, scale, tint, s):
    """a value in a rect, as gadgets_draw.c text_in (align -1 left, 0 centre, 1 right; scale None = fit)"""
    k = pv_fs(r, s) if scale is None else scale
    w = 8 * k * len(s)
    x = r[0] + 2 if align < 0 else (r[0] + r[2] - 2 - w if align > 0 else r[0] + (r[2] - w) // 2)
    pv_text(d, GL, x, r[1] + (r[3] - 8 * k) // 2, k, tint, s)


def pv_paste(cv, im, r):
    cv.alpha_composite(im.resize((max(1, r[2]), max(1, r[3])), Image.LANCZOS), (r[0], r[1]))


def pv_values(cv, d, sc, GL):
    """sample pictures and values in the panels' rects (base names; co-op's _P1 / _P2 by their suffix)"""
    for key, r in sc.rects.items():
        pl = 2 if key.endswith('_P2') else 1
        b = key[:-3] if key.endswith(('_P1', '_P2')) else key
        x0, y0, w, h = r
        if b == 'PL_MAIN':
            pv_paste(cv, img('b%d.png' % (3 * pl)), r)
        elif b == 'PL_NEXT':
            pv_paste(cv, img('b%d.png' % (5 * pl)), r)
        elif b == 'PL_THIRD':
            pv_paste(cv, img('b%d.png' % (9 + pl)), r)
        elif b == 'PL_TYPE':
            pv_in(d, GL, r, 0, None, 'white', 'A' if pl == 1 else 'B')
        elif b == 'IN_STICK':
            pv_paste(cv, img('stick_c.png'), r)
        elif b == 'IN_A':
            pv_paste(cv, img('square.png'), r)
        elif b == 'CHARGE_V':
            d.rectangle((x0, y0 + h * 2 // 5, x0 + w - 1, y0 + h - 1), fill=(255, 0, 0, 255))
        elif b == 'RANK_BAR' and h > w:     # fix round 2: the standing bar fills from the top
            d.rectangle((x0, y0, x0 + w - 1, y0 + h * 62 // 100 - 1), fill=(255, 0, 0, 255))
        elif b == 'RANK_BAR':
            d.rectangle((x0, y0, x0 + w * 62 // 100 - 1, y0 + h - 1), fill=(255, 0, 0, 255))
        elif b.startswith('RANK_D'):
            pv_paste(cv, img('%s.png' % '421700'[int(b[-1])]), r)
        elif b.startswith('NEXT_'):
            pv_paste(cv, img(ITEM_FILES[int(b[-1]) % 4]), r)
        elif b.startswith('CNT_'):
            n = str([2, 1, 3, 4, 0, 0][int(b[-1])])
            k = 2 if h >= 30 else 1
            pv_text(d, GL, x0 + w - 2 - 8 * k * len(n), y0 + h - 2 - 8 * k, k, 'red' if n == '3' else 'white', n)
        elif b == 'MEDAL_CNT':
            pv_in(d, GL, r, 0, None, 'white', '2')
        elif b == 'MEDAL_PIC':
            pv_paste(cv, img('Item_1000.png'), r)
        elif b == 'MEDAL_VAL':
            pv_in(d, GL, r, 0, None, 'yellow', '1000')
        elif b.startswith('BOSS_HP'):
            pv_paste(cv, img('%s.png' % '250'[int(b[-1])]), r)
        elif b.startswith('BOSS_T'):
            pv_paste(cv, img('%s.png' % '045'[int(b[-1])]), r)
        elif b.startswith('COND_'):
            i = int(b[5:])
            if i in (0, 2, 5):
                hh = round(h * 31 / 23)
                cv.alpha_composite(img('checked.png').resize((w, hh), Image.LANCZOS), (x0, y0 + h - hh))
            elif i == 9:
                pv_paste(cv, img('minus.png'), r)
        elif b == 'STATUS_0':
            pv_in(d, GL, r, 1, 1, 'white', 'NORMAL')
        elif b == 'STATUS_1':                       # test 39: Bullets
            pv_in(d, GL, r, 1, 1, 'white', '87')
        elif b == 'STATUS_2':                       # test 39: Extend
            pv_in(d, GL, r, 1, 1, 'white', '412300')
        elif b == 'STATUS_3':                       # test 39: Sp.Extend (was slot 4): the value on the bottom line (gadgets_draw sp_extend)
            y = y0 + h - 9
            kx = x0 + w - 2 - 8 * 4
            pv_text(d, GL, kx, y, 1, 'white', 'B3/3')
            pv_text(d, GL, kx - 8 - 8 * 6, y, 1, 'white', '1UP1/3')
        elif b == 'STATUS_4':                       # test 39: Invincible, frames left (sample: amber while invincible)
            pv_in(d, GL, r, 1, 1, 'amber', '120F')
        elif b == 'WEAPON_0':
            pv_in(d, GL, r, 1, 1, 'white', 'LV 3')
        elif b == 'WEAPON_1':
            pv_in(d, GL, r, 1, 1, 'white', '2')
        elif b == 'WEAPON_2':
            pv_in(d, GL, r, 1, 1, 'white', 'BACK')
        elif b == 'WEAPON_3':
            pv_in(d, GL, r, 1, 1, 'white', '3')
        elif b == 'WEAPON_4':
            pv_in(d, GL, r, 1, 1, 'grey', '3F')
        elif b == 'WBOMB':
            d.rectangle((x0, y0, x0 + w - 1, y0 + h - 1), fill=(16, 16, 16, 255))
            d.rectangle((x0, y0, x0 + w * 60 // 100 - 1, y0 + h - 1), fill=(224, 160, 0, 255))
        elif b in ('WEAPON_5', 'WEAPON_6'):
            sz = h - 6
            xx, yy = x0 + w - sz - 2, y0 + 3
            d.rectangle((xx, yy, xx + sz - 1, yy + sz - 1), outline=(0x94, 0x94, 0x94, 255))
            if b == 'WEAPON_5':
                cv.alpha_composite(img('checked.png').resize((max(4, sz * 21 // 31), sz), Image.LANCZOS),
                                   (xx + (sz - max(4, sz * 21 // 31)) // 2, yy))
        elif b.startswith('STG_'):
            i = int(b[4:])
            top, bot = (x0, y0, w, h // 2), (x0, y0 + h // 2, w, h - h // 2)
            if i == 7:
                pv_in(d, GL, top, -1, 1, 'amber', 'TOTAL')
                pv_in(d, GL, bot, 1, 1, 'amber', '4251250')
            else:
                pv_in(d, GL, top, -1, 1, 'white' if i < 3 else 'green', PV_STAGES[i])
                pv_in(d, GL, bot, 1, 1, 'white', PV_SCORES[i])
        elif b == 'MUSIC_0':
            pv_in(d, GL, r, -1, 1, 'amber', 'BGM')
            pv_in(d, GL, (x0 + 32, y0, w - 32, h), -1, 1, 'white', 'M.CITY')
            pv_in(d, GL, r, 1, 1, 'green', 'Olifante & DUBS')
        elif b == 'CH_BAR':
            d.rectangle((x0, y0, x0 + w * 55 // 100 - 1, y0 + h - 1), fill=(0x28, 0x6E, 0xFF, 255))
        elif b == 'CH_CHAIN':
            pv_in(d, GL, r, 0, None, 'white', '57')
        elif b == 'CH_MULT':
            pv_in(d, GL, r, 0, None, 'white', 'x4')
        elif b == 'CH_C':
            pv_in(d, GL, r, 0, None, 'amber', 'C')
        elif b == 'CH_FWD':
            pv_in(d, GL, r, 0, None, 'amber', '^')
        elif b == 'CH_LIVES':
            pv_in(d, GL, r, 0, None, 'white', '4')


def pv_canvas(sc, GL):
    """the canvas (front-buffer pixels) as the game would draw it: static frames and titles, sample values"""
    cv = sc.bg.copy().convert('RGBA')
    if sc.chase.getbbox():
        cv.alpha_composite(sc.chase)
    gx, gy, gw, gh = sc.game
    ImageDraw.Draw(cv).rectangle((round(gx * sc.xs), gy, round((gx + gw) * sc.xs) - 1, gy + gh - 1), fill=(0, 0, 0, 255))
    d = ImageDraw.Draw(cv)
    for (scr, layer, x, y, scale, tint, s) in TEXT:
        if scr == sc.idx:
            pv_text(d, GL, x, y, scale, TINTS[tint], s)
    pv_values(cv, d, sc, GL)
    return cv


def pv_save(cv, sc, game, path):
    """the TV: 16:9 = the canvas at 1920 x 1080; 4:3 = the canvas squeezed to 1440 x 1080, centred, black bars"""
    gx = round(sc.game[0] * sc.xs)
    if sc.xs != 1:
        page = Image.new('RGBA', (1920, 1080), (0, 0, 0, 255))
        page.paste(cv.resize((1440, 1080), Image.LANCZOS), (240, 0))
        k, ox = 1440 / sc.w, 240
    else:
        page = cv.resize((1920, 1080), Image.LANCZOS)
        k, ox = 1920 / sc.w, 0
    page.paste(game, (ox + round(gx * k), 0))
    page.convert('RGB').save(path)


def pv_boxes(cv, sc):
    d = ImageDraw.Draw(cv)
    for n, (x, y, w, h) in sc.rects.items():
        d.rectangle((x, y, x + w - 1, y + h - 1), outline=(255, 0, 255, 255))
    gx, gy, gw, gh = sc.game
    d.rectangle((round(gx * sc.xs), gy, round((gx + gw) * sc.xs) - 1, gy + gh - 1), outline=(0, 255, 255, 255), width=2)
    for (scr, layer, x, y, scale, tint, st) in TEXT:
        if scr == sc.idx:
            d.rectangle((x, y, x + 8 * scale * len(st) - 1, y + 8 * scale - 1), outline=(255, 255, 0, 255))


def previews43():
    """test 37 (user): work/t37/g1/preview_<name>.png (1920 x 1080 as the TV shows it) and _boxes.png (rects outlined)"""
    GL = open(P + '/work/glyph/g00300.bin', 'rb').read()
    game = Image.open(P + '/work/gadgets_mock4.png').convert('RGBA').crop((555, 0, 1365, 1080))
    out = P + '/work/t37/g1/'
    for sc, name in ((yoko43(False), 'preview_43_single_original'), (yoko43(True), 'preview_43_single_chase'),
                     (coop169_final(), 'preview_coop_169'), (coop43(), 'preview_coop_43'),
                     (coop169_vert(), 'preview_coop_169_vert')):
        cv = pv_canvas(sc, GL)
        pv_save(cv, sc, game, out + name + '.png')
        bx = cv.copy()
        pv_boxes(bx, sc)
        pv_save(bx, sc, game, out + name + '_boxes.png')
        print('%s: %d rects' % (name, len(sc.rects)))


if len(sys.argv) > 2 and sys.argv[2] == '--previews':
    for src, dst in zip(sys.argv[3:6], ['yoko_chase', 'yoko_original', 'tate_chase']):
        Image.open(src).convert('RGB').save(P + '/work/gadgets_%s.png' % dst)
elif len(sys.argv) > 2 and sys.argv[2] == '--previews43':
    previews43()
else:
    main()
